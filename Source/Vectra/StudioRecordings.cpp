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

namespace
{
    struct FStudioLevels
    {
        float Effects=1.f, Environment=1.f, Notices=1.f;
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

bool Vectra::CopyRecording(const TCHAR* Name,TArray<float>& Mono)
{
    static const FRoomRecordings Bank;
    Mono.Reset();
    if (const auto* Data=Bank.Takes.Find(Name))
    {
        Mono.SetNumUninitialized(Data->Num());
        for (int32 I=0;I<Mono.Num();++I) Mono[I]=(*Data)[I]*(1.f/32768.f);
        return true;
    }
    return false;
}

void Vectra::PlayFixture(UWorld* World,const TCHAR* Name,FVector Location,float Gain,float Speed)
{
    if(!IsValid(World) || World->bIsTearingDown || !World->AllowAudioPlayback() || Location.ContainsNaN()) return;
    if(FParse::Param(FCommandLine::Get(),TEXT("nosound"))) return;
    Gain*=FxGain(World);
    if(Gain<=0.f) return;
    TArray<float> Samples;
    if(!CopyRecording(Name,Samples)) return;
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
    }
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
}

float Vectra::FxGain(UWorld* World) { return StudioMix(World).Effects; }
float Vectra::AmbienceGain(UWorld* World) { return StudioMix(World).Environment; }
float Vectra::NoticeGain(UWorld* World) { return StudioMix(World).Notices; }
void Vectra::SetFxGain(UWorld* World,float Level) { SetLevel(StudioMix(World).Effects,TEXT("EffectsGain"),Level); }
void Vectra::SetAmbienceGain(UWorld* World,float Level) { SetLevel(StudioMix(World).Environment,TEXT("EnvironmentGain"),Level); }
void Vectra::SetNoticeGain(UWorld* World,float Level) { SetLevel(StudioMix(World).Notices,TEXT("InterfaceGain"),Level); }
