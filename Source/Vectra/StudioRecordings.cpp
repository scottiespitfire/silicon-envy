#include "StudioRecordings.h"
#include "Engine/World.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWaveProcedural.h"
#include "TimerManager.h"
#include "HAL/FileManager.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"
#include "Async/MappedFileHandle.h"
#include "HAL/PlatformFileManager.h"

namespace
{
    struct FStudioLevels
    {
        float Effects=1.f, Environment=1.f, Notices=1.f, Machine=1.f, Dialogue=1.f, Media=1.f;
    };

    FStudioLevels& StudioMix(UWorld* World)
    {
        static TMap<TWeakObjectPtr<UWorld>,FStudioLevels> Levels;
        const TWeakObjectPtr<UWorld> Key(World);
        if (auto* Entry=Levels.Find(Key)) return *Entry;
        for (auto It=Levels.CreateIterator(); It; ++It)
            if (!It.Key().IsValid()) It.RemoveCurrent();
        return Levels.Add(Key,FStudioLevels{});
    }

    void SetLevel(float& Value, const TCHAR* Key, float Level)
    {
        if (!FMath::IsFinite(Level)) return;
        Value=FMath::Clamp(Level,0.f,1.f);
        if (GConfig)
        {
            GConfig->SetFloat(TEXT("Workshop"),Key,Value,GGameUserSettingsIni);
            GConfig->Flush(false,GGameUserSettingsIni);
        }
    }

    struct FRoomRecordings
    {
        TMap<FString,TArray<int16>> Takes;
        bool Load()
        {
            const FString Source=FPaths::ProjectContentDir()/TEXT("WorkshopAudio/Rooms.pcm");
            const int64 Size=IFileManager::Get().FileSize(*Source);
            TArray<uint8> Bytes;
            if (Size<12 || Size>16*1024*1024 || !FFileHelper::LoadFileToArray(Bytes,*Source)) return false;
            FMemoryReader Reader(Bytes);
            uint32 Magic=0, Rate=0, Count=0;
            Reader<<Magic<<Rate<<Count;
            if (Magic!=0x31525856u || Rate!=48000 || Count==0 || Count>256) return false;
            for (uint32 N=0;N<Count;++N)
            {
                ANSICHAR Label[17]={};
                uint32 Length=0;
                Reader.Serialize(Label,16);
                Reader<<Length;
                if (Reader.IsError() || !Label[0] || Length<2 || Length>24*Rate ||
                    Reader.TotalSize()-Reader.Tell()<int64(Length)*2) return false;
                const FString Name(ANSI_TO_TCHAR(Label));
                if (Takes.Contains(Name)) return false;
                auto& Samples=Takes.Add(Name);
                Samples.SetNumUninitialized(Length);
                Reader.Serialize(Samples.GetData(),Length*2);
            }
            return !Reader.IsError() && Reader.AtEnd();
        }
        FRoomRecordings()
        {
            if (!Load())
            {
                Takes.Reset();
                UE_LOG(LogTemp,Warning,TEXT("Rooms.pcm missing or corrupt. Using fallback audio."));
            }
            else UE_LOG(LogTemp,Display,TEXT("VECTRA_ROOM_TAKES %d"),Takes.Num());
        }
    };
}

namespace
{
    // Address the long stereo programs directly in the read-only file.
    // Short effects and reports remain resident for immediate playback.
    // If mapping isn't supported, use the same checked reader for every clip.
    struct FStudioPage
    {
        TUniquePtr<IMappedFileHandle> Mapping;
        TUniquePtr<IMappedFileRegion> Region;
        TMap<FString,TArray<int16>> Clips;
        TMap<FString,TConstArrayView<int16>> Programs;
        bool Read(FArchive& File,int64& Resident)
        {
            uint32 Magic=0,Rate=0,Count=0;
            File<<Magic<<Rate<<Count;
            if(Magic!=0x31425645u || Rate!=48000 || Count==0 || Count>256) return false;
            for(uint32 I=0;I<Count;++I)
            {
                if(File.TotalSize()-File.Tell()<20) return false;
                ANSICHAR Label[17]={};
                uint32 Length=0;
                File.Serialize(Label,16);
                File<<Length;
                const FString Key(ANSI_TO_TCHAR(Label));
                const bool Song=Key.StartsWith(TEXT("Song"));
                if(File.IsError() || Key.IsEmpty() || Clips.Contains(Key) || Programs.Contains(Key) ||
                   Length<2 || Length>(Song ? 2*Rate*600 : Rate*12) ||
                   (Song && (Length%2 || Length<Rate*2)) ||
                   File.TotalSize()-File.Tell()<int64(Length)*2) return false;
                if(Song && Region)
                {
                    const int64 Offset=File.Tell();
                    const auto* Audio=reinterpret_cast<const int16*>(Region->GetMappedPtr()+Offset);
                    Programs.Add(Key,TConstArrayView<int16>(Audio,int32(Length)));
                    Region->PreloadHint(Offset,FMath::Min<int64>(int64(Length)*2,2*Rate*4));
                    File.Seek(Offset+int64(Length)*2);
                }
                else
                {
                    // Bound the aggregate fallback on systems without mapping.
                    Resident+=int64(Length)*2;
                    if(Resident>640ll*1024*1024) return false;
                    auto& Data=Clips.Add(Key);
                    Data.SetNumUninitialized(Length);
                    File.Serialize(Data.GetData(),Length*2);
                }
                if(File.IsError()) return false;
            }
            return File.AtEnd();
        }
        bool Open(const FString& Path,int64& Resident)
        {
            TUniquePtr<FArchive> File(IFileManager::Get().CreateFileReader(*Path));
            const bool Sized=File && File->TotalSize()>=12 && File->TotalSize()<=384*1024*1024;
            if(Sized)
            {
                auto Open=FPlatformFileManager::Get().GetPlatformFile().OpenMappedEx2(*Path);
                if(Open.HasValue())
                {
                    Mapping=Open.StealValue();
                    if(Mapping && Mapping->GetFileSize()==File->TotalSize())
                        Region.Reset(Mapping->MapRegion());
                    if(Region && Region->GetMappedSize()!=File->TotalSize()) Region.Reset();
                }
            }
            return Sized && Read(*File,Resident);
        }
    };

    // Validate a complete page before exposing any of its names. A broken
    // expansion cannot shadow or invalidate earlier takes. Mappings live
    // longer than the non-owning stereo views used by the audio thread.
    struct FMasters
    {
        TArray<TUniquePtr<FStudioPage>> Pages;
        TMap<FString,TArray<int16>> Clips;
        TMap<FString,TConstArrayView<int16>> Programs;
        FMasters()
        {
            if(FParse::Param(FCommandLine::Get(),TEXT("ClassicAudio"))) return;
            const FString Folder=FPaths::ProjectContentDir()/TEXT("WorkshopAudio");
            int64 Resident=0;
            for(int32 Part=0;Part<16;++Part)
            {
                const FString Name=Part ? FString::Printf(TEXT("Airwaves%02d.pcm"),Part) : FString(TEXT("Airwaves.pcm"));
                const FString Path=Folder/Name;
                if(!IFileManager::Get().FileExists(*Path)) break;
                auto Page=MakeUnique<FStudioPage>();
                if(!Page->Open(Path,Resident))
                {
                    UE_LOG(LogTemp,Warning,TEXT("Invalid or oversized audio page %s. Earlier pages remain active."),*Name);
                    break;
                }
                auto Unique=[this](const auto& Entries)
                {
                    for(const auto& Item : Entries)
                        if(Clips.Contains(Item.Key) || Programs.Contains(Item.Key)) return false;
                    return true;
                };
                if(!Unique(Page->Clips) || !Unique(Page->Programs))
                {
                    UE_LOG(LogTemp,Warning,TEXT("Duplicate audio key in %s. Expansion ignored."),*Name);
                    break;
                }
                UE_LOG(LogTemp,Display,TEXT("VECTRA_AIRWAVES %d clips at 48000 Hz, %d mapped programs (%s)"),
                    Page->Clips.Num()+Page->Programs.Num(),Page->Programs.Num(),*Name);
                Clips.Append(MoveTemp(Page->Clips));
                Programs.Append(MoveTemp(Page->Programs));
                Pages.Add(MoveTemp(Page));
            }
        }
    };
    const FMasters& StudioBank()
    {
        static const FMasters Bank;
        return Bank;
    }
}

const TArray<int16>* Vectra::StudioMaster(const TCHAR* Name)
{
    return StudioBank().Clips.Find(Name);
}

TConstArrayView<int16> Vectra::StudioProgram(const TCHAR* Name)
{
    const auto& Bank=StudioBank();
    if(const auto* View=Bank.Programs.Find(Name)) return *View;
    if(const auto* Data=Bank.Clips.Find(Name)) return TConstArrayView<int16>(*Data);
    return {};
}

bool Vectra::CopyRecording(const TCHAR* Name,TArray<float>& Mono)
{
    static const FRoomRecordings Bank;
    Mono.Reset();
    const auto* Data=StudioMaster(Name);
    if(!Data) Data=Bank.Takes.Find(Name);
    if(Data)
    {
        Mono.SetNumUninitialized(Data->Num());
        for (int32 I=0;I<Mono.Num();++I) Mono[I]=(*Data)[I]*(1.f/32768.f);
        return true;
    }
    return false;
}

UAudioComponent* Vectra::PlayFixture(UWorld* World,const TCHAR* Name,FVector Location,float Gain,float Speed)
{
    if(!IsValid(World) || World->bIsTearingDown || !World->AllowAudioPlayback() || Location.ContainsNaN()) return nullptr;
    if(FParse::Param(FCommandLine::Get(),TEXT("nosound"))) return nullptr;
    Gain*=FxGain(World);
    if(Gain<=0.f) return nullptr;
    TArray<float> Samples;
    if(!CopyRecording(Name,Samples)) return nullptr;
    TArray<int16> Data;
    Data.Reserve(Samples.Num());
    for (float Sample:Samples) Data.Add(int16(Sample*32767.f));
    auto* Wave=NewObject<USoundWaveProcedural>();
    Wave->SetSampleRate(48000);
    Wave->NumChannels=1;
    Wave->Duration=float(Data.Num())/48000.f;
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Data.GetData()),Data.Num()*sizeof(int16));
    auto* Att=NewObject<USoundAttenuation>(Wave);
    auto& S=Att->Attenuation;
    S.bSpatialize=true;
    S.bAttenuate=true;
    S.AttenuationShapeExtents=FVector(90.,0.,0.);
    S.FalloffDistance=520.f;
    S.NonSpatializedRadiusStart=58.f;
    S.NonSpatializedRadiusEnd=14.f;
    static int32 FixtureTake=0;
    FRandomStream TakeRng(int32(++FixtureTake*1103515245u + 12345u));
    Speed*=TakeRng.FRandRange(.978f,1.024f);
    if(auto* Channel=UGameplayStatics::SpawnSoundAtLocation(World,Wave,Location,FRotator::ZeroRotator,Gain,Speed,0.f,Att))
    {
        FTimerHandle Handle;
        World->GetTimerManager().SetTimer(Handle,FTimerDelegate::CreateWeakLambda(Channel,[Channel](){Channel->Stop();}),Wave->Duration/Speed+.065f,false);
        return Channel;
    }
    return nullptr;
}

void Vectra::ReadStudioMix(UWorld* World)
{
    if (!GConfig) return;
    auto Read=[](const TCHAR* Key)
    {
        float Gain=1.f;
        GConfig->GetFloat(TEXT("Workshop"),Key,Gain,GGameUserSettingsIni);
        return FMath::IsFinite(Gain) ? FMath::Clamp(Gain,0.f,1.f) : 1.f;
    };
    auto& Levels=StudioMix(World);
    Levels.Effects=Read(TEXT("EffectsGain"));
    Levels.Environment=Read(TEXT("EnvironmentGain"));
    Levels.Notices=Read(TEXT("InterfaceGain"));
    // Preserve legacy listening levels until a channel is adjusted separately.
    auto Inherit=[&](const TCHAR* Key,float Old){
        float Value=Old;
        if(!GConfig->GetFloat(TEXT("Workshop"),Key,Value,GGameUserSettingsIni))
        {
            // Snapshot the inherited value once so changing Interface or
            // Effects will not silently alter a different bus on restart.
            GConfig->SetFloat(TEXT("Workshop"),Key,Old,GGameUserSettingsIni);
            return Old;
        }
        return FMath::IsFinite(Value) ? FMath::Clamp(Value,0.f,1.f) : Old;
    };
    Levels.Machine=Inherit(TEXT("MachineryGain"),Levels.Effects);
    Levels.Dialogue=Inherit(TEXT("DialogueGain"),Levels.Notices);
    Levels.Media=Inherit(TEXT("EntertainmentGain"),1.f);
}

float Vectra::MachineGain54(UWorld* W){return StudioMix(W).Machine;}
float Vectra::DialogueGain54(UWorld* W){return StudioMix(W).Dialogue;}
float Vectra::MediaGain54(UWorld* W){return StudioMix(W).Media;}
void Vectra::SetMachineGain54(UWorld* W,float V){SetLevel(StudioMix(W).Machine,TEXT("MachineryGain"),V);}
void Vectra::SetDialogueGain54(UWorld* W,float V){SetLevel(StudioMix(W).Dialogue,TEXT("DialogueGain"),V);}
void Vectra::SetMediaGain54(UWorld* W,float V){SetLevel(StudioMix(W).Media,TEXT("EntertainmentGain"),V);}
float Vectra::FxGain(UWorld* World) { return StudioMix(World).Effects; }
float Vectra::AmbienceGain(UWorld* World) { return StudioMix(World).Environment; }
float Vectra::NoticeGain(UWorld* World) { return StudioMix(World).Notices; }
void Vectra::SetFxGain(UWorld* World,float Level) { SetLevel(StudioMix(World).Effects,TEXT("EffectsGain"),Level); }
void Vectra::SetAmbienceGain(UWorld* World,float Level) { SetLevel(StudioMix(World).Environment,TEXT("EnvironmentGain"),Level); }
void Vectra::SetNoticeGain(UWorld* World,float Level) { SetLevel(StudioMix(World).Notices,TEXT("InterfaceGain"),Level); }
