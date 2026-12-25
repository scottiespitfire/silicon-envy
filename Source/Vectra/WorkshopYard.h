#pragma once

class AActor;
class UStaticMesh;
class UMaterialInterface;

namespace Vectra
{
    void BuildYard(AActor* Rig, UStaticMesh* Cube, UStaticMesh* Cylinder, UStaticMesh* Sphere, UMaterialInterface* Paint);
}
