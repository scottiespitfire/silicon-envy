#pragma once

#include "CoreMinimal.h"

class AActor;
class APlayerController;
class UStaticMesh;
class UMaterialInterface;

namespace Vectra
{
    // RadioRig uses the cabinet's original office coordinates. Move its
    // root by the same rigid delta as the console, including the pivot.
    inline constexpr double RadioConsoleHeight=78.;
    inline FVector RadioLocation() { return FVector(11.,-190.,RadioConsoleHeight+9.); }
    inline FVector RadioLocation(const FTransform& RigToSpace)
    {
        return RigToSpace.TransformPosition(RadioLocation());
    }
    // Eye and unit gaze in office space. Check walls and TV separately.
    bool AimRadio(FVector OfficeEye,FVector OfficeAim,const FTransform& RigToOffice);

    void BuildRadioProp(AActor* Rig, UStaticMesh* Cube, UStaticMesh* Cylinder,
                        UStaticMesh* Sphere, UMaterialInterface* Paint);
    void SetRadioIndicator(AActor* Rig, int32 Station);
    void SetRadioVolume(AActor* Rig,int32 Volume);
    bool AdjustRadioVolume(AActor* Rig,APlayerController* Player,int32& Volume);
}
