#pragma once

#include "CoreTypes.h"
#include "UObject/WeakObjectPtrTemplates.h"

class AActor;
class UStaticMesh;
class UMaterialInterface;

namespace Vectra
{
    void MatchDeliveryFinish(AActor* Stock,AActor* ReferenceRig);
    // The carton carries up to twelve pieces in five packages. The
    // chips share one carrier during transfer, then leave it one at a time.
    struct FDeliveryPieces
    {
        static constexpr int32 Count = 12;
        static constexpr int32 Packages = 5;
        TWeakObjectPtr<AActor> Insert;
        TWeakObjectPtr<AActor> Organizer;
        TWeakObjectPtr<AActor> Items[Packages];
        int32 CoolerLayout = 2;
    };

    struct FDeliveryProps
    {
        AActor* GearBox = nullptr;
        AActor* PrinterBox = nullptr;
        AActor* Parcel = nullptr;
        // BoxContents is the fitted insert. Each package moves independently.
        AActor* OpenCarton = nullptr;
        AActor* BoxContents = nullptr;
        AActor* Stock = nullptr;
        AActor* BenchKit = nullptr;
        AActor* Carry = nullptr;
        FDeliveryPieces Pieces;
    };

    // Carry starts at world zero with its pivot in the middle of the tray.
    FDeliveryProps BuildDelivery(AActor* Office, UStaticMesh* Cube, UStaticMesh* Cylinder, UMaterialInterface* Paint);

    // Unpacked includes the moving package, counting only the purchased chips. Hide the open box, then
    // show Stock. Pass 1 for reduced motion or on a direct state restoration.
    void UpdateDeliveryPieces(const FDeliveryPieces& Pieces, bool bOpen, int32 Unpacked, float Progress, int32 PurchasedChips);
    void UpdateBenchKit(AActor* BenchKit, int32 Fitted, int32 ChipsFitted, int32 PurchasedChips);
    void UpdateDeliveryCoolers(FDeliveryPieces& Pieces, AActor* Stock, AActor* Carry, AActor* BenchKit, int32 Layout);
}
