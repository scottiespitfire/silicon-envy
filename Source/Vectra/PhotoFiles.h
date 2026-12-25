#pragma once
#include "AlbumIndex.h"
#include "CoreMinimal.h"

namespace Vectra
{
    // Film is local to one company slot. Only the compact index participates
    // in frequent autosaves. Exports in Saved/Photos are entirely separate.
    namespace Film
    {
        constexpr int32 Width=1280, Height=720;
        bool Write(int32 Slot, const TArray<FColor>& Pixels, FGuid& Id);
        bool Read(int32 Slot, const FGuid& Id, TArray<FColor>& Pixels);
#if !UE_BUILD_SHIPPING
        bool DamageFixture(int32 Slot, const FGuid& Id);
#endif
    }
    void RetireFilm(int32 Slot,const FAlbumIndex& Retired,const FAlbumIndex& Backup,const FAlbumIndex& Current);
}
