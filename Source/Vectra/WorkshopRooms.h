#pragma once
#include "CoreMinimal.h"

class AActor;
class UStaticMesh;
class UMaterialInterface;
namespace WorkshopMovement { struct FSeats; }

namespace Vectra
{
    struct FWorkshopEquipment;
    void SetWorkshopEquipment(AActor* Rig,const FWorkshopEquipment& Gear);
    // Independent worktop offsets are in bench-local centimetres.
    void SetWorkshopBay(AActor* Rig,bool Inset,const FWorkshopEquipment& Gear,FVector Pose,
                        const WorkshopMovement::FSeats* Layout=nullptr);
    // Carried-item clearance follows each fixture at its actual preview pose.
    struct FWorkshopBayFixtures
    {
        bool bBench,bComputer,bInset;
        FTransform Transform=FTransform::Identity,ComputerTransform=FTransform::Identity;
    };
    FWorkshopBayFixtures GetWorkshopBayFixtures(const AActor* Rig);
    // Called after BuildOffice, in the same local centimetre space.
    void BuildRooms(AActor* Rig, UStaticMesh* Cube, UStaticMesh* Cylinder, UStaticMesh* Sphere, UMaterialInterface* Paint);
    void UpdateDeskLead(AActor* Office,const FTransform& DeskPose,bool IsCustom);
    // 0 closes the panel, 1 fully opens it. The controller owns timing and collision.
    void SetPatioDoor(AActor* Rig, float Fraction);
    void UseToolDocks(AActor* Rig, bool Active);
    void SetDriverAtRest(AActor* Rig, bool AtRest);
    void SetLabWindow(AActor* Rig, float Fraction);
}
