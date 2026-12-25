#pragma once
class AActor;
class UStaticMesh;
class UMaterialInterface;
class UCameraComponent;

namespace Vectra
{
    AActor* FurnishApartment(AActor* Home,UStaticMesh* Cube,UStaticMesh* Cylinder,UStaticMesh* Ball,UMaterialInterface* Paint);
    void UpdateBreak(AActor* Item,UCameraComponent* Eyes,double Elapsed,bool ReducedMotion,float Breath=0.f,float Used=0.f);
}
