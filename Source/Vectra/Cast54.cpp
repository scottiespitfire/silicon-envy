#include "Cast54.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWaveProcedural.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Misc/Crc.h"
#include "Serialization/Archive.h"
#include "StudioRecordings.h"

namespace Vectra::Cast54
{
namespace
{
    struct FLine
    {
        const TCHAR *Key,*Actor,*Script;
        uint32 Length,Checksum;
    };
    constexpr FLine Cast[]={
        #include "CastLines54.inl"
    };
    const FLine* Find(const TCHAR* Key)
    {
        if(Key) for(const auto& L:Cast) if(!FCString::Strcmp(Key,L.Key)) return &L;
        return nullptr;
    }

    // One page per character. Directory order and per-entry integrity match
    // the local catalog. Optional private data never gates a save or quest.
    struct FEntry
    {
        FString Path;
        int64 Offset=0;
        TSharedPtr<const TArray<int16>> PCM;
        uint64 Last=0;
        bool Failed=false;
    };
    struct FPages
    {
        TMap<FString,FEntry> Directory;
        uint64 Clock=0;
        int32 Resident=0;
        FPages()
        {
            if(FParse::Param(FCommandLine::Get(),TEXT("ClassicAudio"))) return;
            const FString Folder=FPaths::ProjectContentDir()/TEXT("WorkshopAudio");
            for(int32 Id=0;Id<64;++Id)
            {
                const FString Path=Folder/FString::Printf(TEXT("Cast%02d.pcm"),Id);
                if(IFileManager::Get().FileExists(*Path)) Open(Path);
            }
            UE_LOG(LogTemp,Display,TEXT("CAST54 indexed %d lines"),Directory.Num());
        }
        void Open(const FString& Path)
        {
            TUniquePtr<FArchive> In(IFileManager::Get().CreateFileReader(*Path));
            if(!In || In->TotalSize()<12 || In->TotalSize()>64*1024*1024) return;
            uint32 Magic=0,Rate=0,Count=0;
            *In<<Magic<<Rate<<Count;
            if(Magic!=0x34354356u || Rate!=48000 || !Count || Count>512 || int64(12+Count*24)>In->TotalSize()) return;
            int64 Offset=12+Count*24;
            TMap<FString,FEntry> Added;
            for(uint32 I=0;I<Count;++I)
            {
                ANSICHAR Label[16]{};
                uint32 N=0,CRC=0;
                In->Serialize(Label,16);
                *In<<N<<CRC;
                if(In->IsError() || Label[15]) return;
                const FString Key(ANSI_TO_TCHAR(Label));
                auto* L=Find(*Key);
                if(!L || !N || N>12*48000 || N!=L->Length || CRC!=L->Checksum ||
                   Added.Contains(Key) || Directory.Contains(Key)) return;
                FEntry& Row=Added.Add(Key);
                Row.Path=Path;
                Row.Offset=Offset;
                Offset+=N*2;
            }
            if(Offset==In->TotalSize()) Directory.Append(MoveTemp(Added));
        }
        TSharedPtr<const TArray<int16>> Read(const TCHAR* Key)
        {
            auto* E=Directory.Find(Key);
            if(!E || E->Failed) return {};
            E->Last=++Clock;
            if(E->PCM) return E->PCM;
            const auto& L=*Find(Key);
            TUniquePtr<FArchive> In(IFileManager::Get().CreateFileReader(*E->Path));
            E->Failed=true;
            if(!In || E->Offset+L.Length*2>In->TotalSize()) return {};
            In->Seek(E->Offset);
            auto Data=MakeShared<TArray<int16>>();
            Data->SetNumUninitialized(int32(L.Length));
            In->Serialize(Data->GetData(),L.Length*2);
            if(In->IsError() || FCrc::MemCrc32(Data->GetData(),int32(L.Length*2))!=L.Checksum) return {};
            // Bound cache retention to 4 MiB. A playing receiver can keep its
            // own reference to an evicted clip until that segment ends.
            while(Resident+int32(L.Length)>2*1024*1024)
            {
                FEntry* Old=nullptr;
                for(auto& P:Directory)
                    if(P.Value.PCM && (!Old || P.Value.Last<Old->Last)) Old=&P.Value;
                if(!Old) break;
                Resident-=Old->PCM->Num();
                Old->PCM.Reset();
            }
            E->Failed=false;
            E->PCM=Data;
            Resident+=int32(L.Length);
            return E->PCM;
        }
    };
    FPages& Pages(){ check(IsInGameThread()); static FPages P; return P; }

    UAudioComponent* Spawn(UWorld* W,TConstArrayView<int16> PCM,float Gain,const FVector* P,bool Preview)
    {
        if(!IsValid(W) || W->bIsTearingDown || !W->AllowAudioPlayback() || PCM.IsEmpty() ||
           !(Gain>0.f) || (P && P->ContainsNaN())) return nullptr;
        auto* Wave=NewObject<USoundWaveProcedural>();
        Wave->SetSampleRate(48000);
        Wave->NumChannels=1;
        Wave->Duration=PCM.Num()/48000.f;
        Wave->bLooping=false;
        Wave->QueueAudio(reinterpret_cast<const uint8*>(PCM.GetData()),PCM.Num()*2);
        UAudioComponent* Voice=nullptr;
        if(P)
        {
            auto* Att=NewObject<USoundAttenuation>(Wave);
            auto& S=Att->Attenuation;
            S.bSpatialize=true;
            S.bAttenuate=true;
            S.AttenuationShapeExtents=FVector(175.,0.,0.);
            S.FalloffDistance=620.f;
            S.NonSpatializedRadiusStart=68.f;
            S.NonSpatializedRadiusEnd=18.f;
            Voice=UGameplayStatics::SpawnSoundAtLocation(W,Wave,*P,FRotator::ZeroRotator,Gain,1.f,0.f,Att);
        }
        else Voice=UGameplayStatics::SpawnSound2D(W,Wave,Gain);
        if(Voice)
        {
            if(Preview) Voice->bIsUISound=true;
            FTimerHandle Handle;
            W->GetTimerManager().SetTimer(Handle,FTimerDelegate::CreateWeakLambda(Voice,[Voice](){Voice->Stop();}),Wave->Duration+.06f,false);
        }
        return Voice;
    }
}
TSharedPtr<const TArray<int16>> Samples(const TCHAR* Key){ return Key?Pages().Read(Key):nullptr; }
const TCHAR* Caption(const TCHAR* Key){ auto* L=Find(Key); return L ? L->Script : TEXT(""); }
const TCHAR* Speaker(const TCHAR* Key){ auto* L=Find(Key); return L ? L->Actor : TEXT(""); }
int32 Frames(const TCHAR* Key)
{
    const auto* E=Key ? Pages().Directory.Find(Key) : nullptr;
    return E && !E->Failed ? int32(Find(Key)->Length) : 0;
}
bool Available(const TCHAR* Key){return Frames(Key)>0;}
UAudioComponent* Play(UWorld* W,const TCHAR* Key,float Gain,const FVector* P,bool Preview)
{
    const auto PCM=Samples(Key);
    return PCM ? Spawn(W,MakeArrayView(*PCM),Gain,P,Preview) : nullptr;
}
UAudioComponent* SampleBus(UWorld* W,int32 Bus,float Level)
{
    if(Bus==4)
    {
        TArray<float> Clip;
        if(!CopyRecording(TEXT("FaultBearing"),Clip)) return nullptr;
        TArray<int16> Segment;
        for(int32 I=0;I<FMath::Min(Clip.Num(),96000);++I)
            Segment.Add(int16(Clip[I]*32767.f*FMath::Clamp(float(96000-I)/2400.f,0.f,1.f)));
        return Spawn(W,Segment,Level*.12f,nullptr,true);
    }
    return Play(W,Bus==3?TEXT("SamCoffee"):TEXT("AirPizza"),Level*.21f,nullptr,true);
}
}
