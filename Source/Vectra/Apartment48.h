#pragma once
#include "Entry36.h"
#include "LivingWorld48.h"
#include "VisitFounder.h"

namespace Vectra
{
    // Cosmetic only. Pickup and payment still belong to the company clock.
    struct FApartment48
    {
        FEntry36 Hall;
        FVisitFounder Courier;
        TWeakObjectPtr<AActor> Gallery;
        TWeakObjectPtr<USceneComponent> SideBox, Shade, Transit;
        TWeakObjectPtr<UMaterialInstanceDynamic> Photo;
        TWeakObjectPtr<UPointLightComponent> WorkLight;
        bool Open=false, Manual=false, Peek=false, Brownout=false, Init=false;
        bool Collected=false, Arrived=false, Outbound=false;
        int LastGear=0;
        double LastDoorSound=-1., LastMenuStep=-1.;
        bool Accessible() const {return Open && Yaw>=.8;}
        unsigned LastRevision=0;
        int PriorImage=-1, PriorMemory=-1, PriorPrice=-1, PriorFans=-1, PriorScore=-1;
        FString PriorMaker;
        double PullAt=-10., Yaw=0., Departure=-20., Previous=-1., ReviewAt=-1., PriorFov=78.;
        int Page=-1, Step=-1, Focus=0, Profile=-1, ReviewChapter=-1, DragPart50=-1;
        FString Notice, Label;
        FLiving48 PreviousLife{};
        void Reset();
        void Landing(AActor* Room,UStaticMesh* Cube,UStaticMesh* Disc,UMaterialInterface* Surface);
        void Exhibit(AActor* Room,UStaticMesh* Cube,UStaticMesh* Disc,UMaterialInterface* Surface,
            const FLiving48& Life,const FString& Maker,const FString& Model,const FString& Job,
            UTexture* Image,int Fans,int Score);
    };
}
