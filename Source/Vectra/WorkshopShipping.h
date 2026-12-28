#pragma once

#include "CoreMinimal.h"
#include "Math/Transform.h"
#include "Math/UnrealMathUtility.h"
#include "Math/Vector.h"
#include "UObject/WeakObjectPtrTemplates.h"

class AActor;
class UAudioComponent;
class UCameraComponent;
class UMaterialInterface;
class UStaticMesh;
class UWorld;

namespace Vectra
{
    enum class EDispatch;
    struct FContactAudio;

    // Office-local anchors remain valid when the card or parcel leaves the desk.
    struct FShippingProps
    {
        TWeakObjectPtr<AActor> Office;
        TWeakObjectPtr<AActor> Carton;
        TWeakObjectPtr<AActor> Printer;
        TWeakObjectPtr<AActor> Label;
        TWeakObjectPtr<AActor> Parcel;
        // Transient animation only. The simulation owns the paid and packed state.
        double TransferAt=-1.;
        FTransform TransferFrom=FTransform::Identity;
    };

    void MatchOpenMailer(const FShippingProps& Props,const FString& Maker,const FString& Model,int32 MemoryGB);
    FShippingProps BuildShipping(AActor* Office, UStaticMesh* Cube, UStaticMesh* Cylinder, UMaterialInterface* Paint);

    // Desk-local cm. The label feeds toward -X, even after a desk rotation.
    // Reserve the whole stroke ahead of time so a valid save can always print.
    inline const TCHAR* PrinterSpotIssue(double X,double Y)
    {
        if(!FMath::IsFinite(X) || !FMath::IsFinite(Y)) return TEXT("Invalid printer position");
        // The top measures 79 x 180 cm, with a rounded edge. Leave a 1 cm
        // margin for the 16 x 16 housing and the tilted 11.2 x 8.7 label.
        if(X< -30.5 || X>30.5 || Y< -81. || Y>81.) return TEXT("Keep the printer on the desktop");
        if(X< -20.) return TEXT("Move back from the edge for the label");
        const auto Blocked=[X,Y](double Left,double Right,double Low,double High)
        {
            const bool Housing=X-8.<Right && X+8.>Left && Y-8.<High && Y+8.>Low;
            const bool Label=X-18.5<Right && X-7.8>Left && Y-4.4<High && Y+4.4>Low;
            return Housing || Label;
        };
        // The open carton reserves the inclined lid sweep as well as its base.
        if(Blocked(-2.5,30.,33.,73.)) return TEXT("Keep the mailer and its lid clear");
        if(Blocked(-20.,-8.,13.,21.) || Blocked(-9.,9.,7.8,17.5))
            return TEXT("Leave room for the mouse and cord");
        if(Blocked(-21.5,-6.5,-32.,4.) || Blocked(-8.,39.,-14.5,8.5) ||
           Blocked(15.,35.,-46.,18.)) return TEXT("Keep the keyboard, display and cables clear");
        if(Blocked(-33.,-13.,-82.,-63.)) return TEXT("Keep the notepad and pen clear");
        if(Blocked(-13.5,-.5,-66.,-51.5)) return TEXT("Leave room for the mug");
        if(Blocked(5.,39.,-88.,-54.)) return TEXT("Leave the desk fan clear");
        return nullptr;
    }

    // Normalized elapsed time. A restored print or Reduced Motion uses 1.
    // The pose is relative to the printer, including its output slot angle.
    inline constexpr float LabelFeedSeconds=1.3f;
    inline constexpr double LabelTransferSeconds=.23;
    FTransform PrintedLabelPose(float PrintProgress);
    // Trigger at paper contact on the carton, including a reduced-motion placement.
    UAudioComponent* PlayLabelPress(UWorld* World,const FVector& WorldPoint,FContactAudio* Contacts=nullptr);

    // World pose for a carried equipment carton. The stack by the door
    // stays under delivery control and never follows a desk preview.
    FTransform HeldEquipmentPose(AActor* Office,UCameraComponent* Camera,const FTransform& DeskPose,bool Large);

    // The HUD selects installed memory and hides the lab rig after lift.
    // Here we control the complete card, mailer and printed label in the room.
    // DeskPose maps original desk coordinates to the current office-local pose.
    void UpdateShipping(const FShippingProps& Props, EDispatch Dispatch, AActor* ReferenceRig,
                        UCameraComponent* Camera, bool bWalking, float PrintProgress=1.f,
                        const FTransform& DeskPose=FTransform::Identity,
                        FVector PrinterSpot=FVector(-20.,53.,83.),bool HasMailer=true,bool InTransit=false);
}
