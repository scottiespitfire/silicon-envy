#pragma once

#include "CoreMinimal.h"

class USceneComponent;
namespace VectraHardware { struct FHardware; struct FMetalwork; }

// Centimetres. The contact is at the origin, handle towards +Z.
// IDs match BenchDocks. The swab uses the alternate syringe slot.
namespace BenchToolMeshes
{
    int32 Sections(int32 Kind);
    void Append(VectraHardware::FMetalwork& Out,int32 Kind,int32 Section,const FTransform& Pose,
                FLinearColor& Tint,float& Roughness,float& Metallic);
    void Build(USceneComponent* Root,int32 Kind,VectraHardware::FHardware& Hardware);
}
