#include "PhotoFiles.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Crc.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

namespace Vectra::Film
{
    constexpr uint32 Magic=0x31474D49; // IMG1, tightly packed BGRA8
    constexpr int32 DataBytes=Width*Height*sizeof(FColor);
    constexpr int32 FileBytes=DataBytes+4+4+16+4;

    static FString Path(int32 Slot,const FGuid& Id)
    {
        const bool QA=FParse::Param(FCommandLine::Get(),TEXT("VectraSaveTest")) ||
            FParse::Param(FCommandLine::Get(),TEXT("VectraStarterTest"));
        return FPaths::Combine(FPaths::ProjectSavedDir(),QA ? TEXT("SaveGamesQA") : TEXT("SaveGames/Contracts"),
            FString::Printf(TEXT("Album%d"),Slot+1),Id.ToString(EGuidFormats::Digits)+TEXT(".film"));
    }

    bool Read(int32 Slot,const FGuid& Id,TArray<FColor>& Pixels)
    {
        Pixels.Reset();
        if(Slot<0 || Slot>2 || !Id.IsValid()) return false;
        auto& Disk=FPlatformFileManager::Get().GetPlatformFile();
        TUniquePtr<IFileHandle> File(Disk.OpenRead(*Path(Slot,Id)));
        if(!File || File->Size()!=FileBytes) return false;
        TArray<uint8> Bytes;
        Bytes.SetNumUninitialized(FileBytes);
        if(!File->Read(Bytes.GetData(),FileBytes)) return false;
        FMemoryReader Reader(Bytes,true);
        uint32 Tag=0,Sum=0;
        int32 SavedSlot=-1;
        FGuid SavedId;
        Reader << Tag << SavedSlot << SavedId;
        if(Tag!=Magic || SavedSlot!=Slot || SavedId!=Id) return false;
        const int64 Start=Reader.Tell();
        Reader.Seek(FileBytes-4);
        Reader << Sum;
        if(Reader.IsError() || Start!=FileBytes-4-DataBytes || Sum!=FCrc::MemCrc32(Bytes.GetData(),FileBytes-4))
            return false;
        Pixels.SetNumUninitialized(Width*Height);
        FMemory::Memcpy(Pixels.GetData(),Bytes.GetData()+Start,DataBytes);
        return true;
    }

    bool Write(int32 Slot,const TArray<FColor>& Pixels,FGuid& Id)
    {
        if(Slot<0 || Slot>2 || Pixels.Num()!=Width*Height) return false;
        auto& Disk=FPlatformFileManager::Get().GetPlatformFile();
        FGuid Key=FGuid::NewGuid();
        const FString Name=Path(Slot,Key);
        if(!Key.IsValid() || Disk.FileExists(*Name) || !Disk.CreateDirectoryTree(*FPaths::GetPath(Name))) return false;
        TArray<uint8> Bytes;
        Bytes.Reserve(FileBytes);
        uint32 Tag=Magic;
        FMemoryWriter Writer(Bytes,true);
        Writer << Tag << Slot << Key;
        Bytes.Append(reinterpret_cast<const uint8*>(Pixels.GetData()),DataBytes);
        Writer.Seek(Bytes.Num());
        uint32 Sum=FCrc::MemCrc32(Bytes.GetData(),Bytes.Num());
        Writer << Sum;
        if(Writer.IsError() || Bytes.Num()!=FileBytes) return false;
        // A fresh key has no reader until the validated index is committed.
        // Never overwrite any frame reachable from a previous generation.
        TUniquePtr<IFileHandle> File(Disk.OpenWrite(*Name,false,false));
        if(!File) return false;
        const bool Written=File->Write(Bytes.GetData(),Bytes.Num()) && File->Flush(true);
        File.Reset();
        TArray<FColor> Check;
        if(!Written || !Read(Slot,Key,Check))
        {
            Disk.DeleteFile(*Name);
            return false;
        }
        Id=Key;
        return true;
    }

#if !UE_BUILD_SHIPPING
    bool DamageFixture(int32 Slot,const FGuid& Id)
    {
        if(!FParse::Param(FCommandLine::Get(),TEXT("VectraSaveTest")) ||
           !FParse::Param(FCommandLine::Get(),TEXT("VectraAlbumTest")) || Slot!=0 || !Id.IsValid()) return false;
        auto& Disk=FPlatformFileManager::Get().GetPlatformFile();
        const FString Name=Path(Slot,Id);
        if(Disk.FileSize(*Name)!=FileBytes) return false;
        TUniquePtr<IFileHandle> Source(Disk.OpenRead(*Name));
        uint8 Changed=0;
        if(!Source || !Source->Seek(32) || !Source->Read(&Changed,1)) return false;
        Source.Reset();
        Changed^=0x80;
        TUniquePtr<IFileHandle> File(Disk.OpenWrite(*Name,true,false));
        return File && File->Seek(32) && File->Write(&Changed,1);
    }
#endif
}

void Vectra::RetireFilm(int32 Slot,const FAlbumIndex& Retired,const FAlbumIndex& Backup,const FAlbumIndex& Current)
{
    if(Slot<0 || Slot>2 || !Retired.Valid() || !Backup.Valid() || !Current.Valid()) return;
    for(int32 I=0;I<Retired.Count;++I)
    {
        const FGuid& Key=Retired.Frames[I];
        bool Keep=false;
        for(const FAlbumIndex* Index:{&Current,&Backup})
            for(int32 J=0;J<Index->Count;++J) Keep |= Key==Index->Frames[J];
        if(!Keep) FPlatformFileManager::Get().GetPlatformFile().DeleteFile(*Film::Path(Slot,Key));
    }
}
