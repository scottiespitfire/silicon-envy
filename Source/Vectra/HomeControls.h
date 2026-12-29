#pragma once

#include "CoreMinimal.h"
#include "WorkshopMovement.h"
#include "PrintPlacement.h"
#include "WorkshopAudio.h"

class AActor;
class UMaterialInterface;
class UStaticMesh;
class UWorld;

namespace Vectra
{
    class FCompanySimulation;
    class FKitchen;
    struct FInWorldTime;

    // Floor layer. Test the actual woven border including end fringe.
    // Desks and chairs can overlap the floor layer, walls and thresholds cannot.
    inline bool FitsRug(double X,double Y,double Yaw)
    {
        if (!FMath::IsFinite(X) || !FMath::IsFinite(Y) || !FMath::IsFinite(Yaw)) return false;
        const double Angle=FMath::DegreesToRadians(Yaw);
        const double C=FMath::Abs(FMath::Cos(Angle)), S=FMath::Abs(FMath::Sin(Angle));
        const double W=101.*C+117.12*S, H=101.*S+117.12*C;
        return X-W>=-425. && X+W<=55. &&
            ((Y-H>=-206. && Y+H<=210.) || (Y-H>=230. && Y+H<=694.));
    }

    struct FLayoutPreset;
    struct FWorkshopBindings;
    FString PlacementDirections54(const FWorkshopBindings& Keys);
    FString PlacementDropHint54(const FWorkshopBindings& Keys);
    class FHomeControls
    {
    public:
        using FSeats=WorkshopMovement::FSeats;
        FSeats Seats, DraftSeats;
        FContactAudio Contacts;
        const FSeats& Seating() const {return Decorating() ? DraftSeats : Seats;}
        bool SeatsChanged() const {return Seating()!=Seats;}
        static const TCHAR* SeatIssue(const FSeats& Positions,uint8 Layout,const FVector* Person=nullptr);
        // Pose is the resolved bench centre in apartment cm and yaw in degrees.
        static const TCHAR* RoomIssue(const FSeats& Positions,uint8 Layout,FVector Pose,bool HasBench,const FVector* Person=nullptr);
        bool SwapStations();
        void ShowSeats(const FSeats& Positions);
        void PlaceSeat(const FSeats& Positions);
        void BeginRug(FVector Pose);
        FVector CurrentRug() const;
        void StageRug(FVector Pose);
        bool StageLayout(const FLayoutPreset& Plan);
        bool AimSofa(FVector Eye,FVector Aim,double& SeatY) const;
        static FTransform ConsoleDelta(const FSeats& P);
        bool AimConsole(FVector Eye,FVector Direction) const;
        static FTransform DeskTransform(const FSeats& P,uint8 Layout);
        FTransform DeskPose() const;
        bool AimDesk(FVector Eye,FVector Aim) const;
        bool AimChair(FVector Eye,FVector Aim) const;
        FVector SeatLocation(double Y,double Z) const;
        bool bHasBench=true;
        // The layout has its own save field. Only the committed pose is serialized.
        bool bBayInset=false;
        bool BayInset() const { return Decorating() ? bPreviewInset : bBayInset; }
        void SetIndoorCat(bool Inside,FVector Foot) { bIndoorCat=Inside; CatFoot=Foot; }
        const TCHAR* LiveRoomIssue(const FSeats& Positions,uint8 Layout,FVector Pose,bool HasBench,const FVector* Person=nullptr) const;
        void SetBayOccupant(FVector Position) { BayOccupant=Position; }
        const FString& PlacementIssue() const { return BayIssue; }
        // XY in apartment space, Z carries yaw in degrees. A zero custom flag
        // retains the two legacy stops for old companies and quick previews.
        bool bFreeBay=false;
        FVector SavedBay{0.,460.,0.};
        bool CustomBay() const { return Decorating() ? bDraftFree : bFreeBay; }
        bool bFloatingBay=false;
        FVector FloatingBay{0.,460.,0.};
        FVector BayPose() const
        {
            if(Decorating() && bFloatingBay) return FloatingBay;
            return PlacedBay();
        }
        double BayYaw() const { return BayPose().Z; }
        FQuat BayTurn() const { return FRotator(0.,BayYaw(),0.).Quaternion(); }
        FVector BayPoint(const FVector& Point) const
        {
            const FVector Base(0.,460.,0.);
            return Base+BayOffset()+BayTurn().RotateVector(Point-Base);
        }
        void MoveBay(FVector Pose);
        bool BayChanged() const
        {
            return Decorating() && (bDraftFree!=bFreeBay || bPreviewInset!=bBayInset ||
                (bDraftFree && !SavedBay.Equals(DraftBay,.00001)));
        }
        static const TCHAR* BlockedBay(FVector Pose,const FVector* Occupant=nullptr);
        FVector BayOffset() const;
        void Setup(AActor* Office,UStaticMesh* Cube,UStaticMesh* Cylinder,UMaterialInterface* Surface,AActor* Radio=nullptr);
        void SetMoveIn(uint8 Bits);
        uint8 MoveInMask() const { return MoveInBits; }
        bool MoveInReady(int32 Bit) const { return (MoveInBits & (1u << Bit)) != 0; }
        void SetBounce51(float Multiplier);
        void BindInspectionLights(const TArray<TObjectPtr<AActor>>& Stands);
        void Power48(bool Lost);
        void Update(const FInWorldTime& Time,bool ReducedMotion=false);
        // Office-local eye and unit camera direction. The same command path as
        // the PC calendar settles pending tests and couriers before waking up.
        bool Interact(FVector Eye,FVector Aim,bool Pressed,FString& Prompt,FString& Status,
                      bool& AdvanceHour,bool& AdvanceDay);

        bool BagVisible() const;
        static FVector BagCenter() { return {-271.,-186.,21.}; }
        FVector PlantSoil() const;
        FVector DeskSoil() const;
        const TCHAR* PlantName(bool Desk) const;
        int32 AimPlant(FVector Eye,FVector Direction) const;
        double PickedAt=0.;
        bool Harvested(double Now) const;
        void TendPlant(FKitchen& Kitchen,FCompanySimulation& Sim,bool Desk,WorkshopMovement::EChair Chair,
                       bool Pressed,bool Muted,UWorld* World,FString& Prompt,FString& Status);
        WorkshopMovement::EChair UpdateChair(float Delta,bool ReducedMotion);
        bool SpinChair(bool bReducedMotion);
        bool ChairSpinning() const;
        bool ChairTucked() const { return Seats.CustomChair && Seats.Swivel().Overlaps(Seats.Desk(DeskOffset().X)); }
        bool ChairInteract(FVector Eye,FVector Aim,bool Pressed,FString& Prompt,FString& Status);
        void UpdateSupplies(const FCompanySimulation& Sim,bool InCompany=true);
        void SetNewsMilestone(const FString& Line1,const FString& Line2);
        void ResetNewsMilestone();
        bool FirstSaleVisible() const;
        FString NewsGuide(double Seconds) const;
        FString NewsCaption(const FInWorldTime& Time) const;
        int32 NewsVoice(const FInWorldTime& Time) const;
#if !UE_BUILD_SHIPPING
        bool BroadcastingSale() const;
#endif
        int32 TVChannel() const;
        int32 FeatureVoice(double& ShotAge) const;
        const TCHAR* TVTitle() const;
        int32 RadarHour() const;
        void StepProgram(int32 Step);
        FVector TVLocation() const;
        static constexpr uint32 WallTV=1u<<28;
        bool OnStand() const {return (DecorPreview()&WallTV)==0;}
        bool AimTV(FVector Eye,FVector Direction) const;
        void PreviewTV();
        void NextChannel(bool Extra=false);
#if !UE_BUILD_SHIPPING
        void FollowRoom(uint32 Bits,int32 Channel);
        void ToggleWorkLamp();
        FVector WorkLamp() const;
#endif
        bool QuizAnswer(int32 Slot);
        bool QuizAdvance();
        bool QuizRevealed() const;
        bool QuizFinished() const;
        int32 QuizRound() const;
        int32 QuizScore() const;
        // Bits 0..19 retain every original switch and decor choice. The two
        // three-bit rug coordinates default to zero for all previous saves.
        uint32 Pack() const { return Choices; }
        static constexpr bool Valid(uint32 Bits)
        {
            if((Bits&(1u<<29)) || ((Bits>>20)&7u)==7u) return false;
            for(int I : {5,7,9,12,14,16,18})
                if(((Bits>>I)&3u)==3u) return false;
            return true;
        }
        bool Restore(uint32 Bits);
        // Committed layout is separate from the original switch/color bits.
        // A saved chair records its intended stop, never an interpolated pose.
        static constexpr int32 DeskRow=8, FloorRow=9, ChairRow=10, BenchRow=11, DecorRows=12;
        static constexpr uint8 DeskMask=3, WoodMask=12, RotateRug=16, RotateBooks=32, ChairOut=64, RotatePot=128;
        static bool ValidLayout(uint8 Layout,uint32 Bits);
        uint8 Layout() const { return CommittedLayout; }
        uint8 LayoutPreview() const { return Decorating() ? DraftLayout : CommittedLayout; }
        // The original preset is the chair rail even with an independent desk.
        FVector DeskOffset() const { return {WorkshopMovement::HomeOffset(LayoutPreview()&DeskMask),0.,0.}; }
        bool RugTurned() const { return (LayoutPreview()&RotateRug)!=0; }
        void RestoreLayout(uint8 Layout);
        void RotateDecor();
        bool CanUndoDecor() const { return !Edits.IsEmpty(); }
        void UndoDecor();
        // The ordinary Build draft keeps its existing, multi-edit history.
        // A single direct drop gets one undo on foot, only for this company.
        void MarkDirectDrop54() { bDirectDrop54=true; }
        bool BeginPlacementUndo54(FVector Person,FVector Rug);
        void InvalidatePlacementUndo54() { LastPlacement54.Reset(); }
        bool CanUndoPlacement54() const { return LastPlacement54.IsSet(); }

        // Preview updates the scene but never the save, even during autosave.
        static constexpr int32 RugRow=4, RugStepCm=15;
        FVector RugOffset() const;
        void SetRugPose(FVector Pose);
        bool CanNudgeRug(int32 Forward,int32 Right) const;
        void NudgeRug(int32 Forward,int32 Right);
        static bool AtAccentWall(FVector Eye,FVector Direction);
        bool BeginDecor(bool WithRoller=false);
        // Inventory stays with the delivery system until EndDecor(true) succeeds.
        bool BeginInstall(FVector Person,bool Printer=false,int32 Tool=0);
        int32 InstallingTool() const {return Install==EInstall::Tool ? BoxTool : 0;}
        static FVector ToolDelta(const FSeats& P,int32 Item)
        {
            return FVector(P.ToolX[Item],P.ToolY[Item],0.);
        }
        FVector ComputerPoint(FVector Local) const
        {
            return BayPoint(Local+ToolDelta(Seating(),1));
        }
        bool Installing() const { return Install!=EInstall::None; }
        bool InstallingPrinter() const { return Install==EInstall::Printer; }
        bool Painting() const { return ActiveRow==DecorRows; }
        static constexpr int Lanes=5;
        static FVector PaintEdge(bool UpperRight);
        void PickPaint(int Color);
        int PaintIndex() const { return PaintChoice; }
        void Roll(int Strip,float Seconds);
        int FirstUnpainted() const;
        int PaintPercent() const;
        bool Decorating() const { return ActiveRow!=INDEX_NONE; }
        int32 DecorRow() const { return ActiveRow; }
        uint32 DecorPreview() const { return Decorating() ? Preview : Choices; }
        bool DecorChanged(int32 Row) const;
        int32 DecorIndex(int32 Row) const;
        static const TCHAR* DecorName(int32 Row,int32 Option);
        static FLinearColor DecorTint(int32 Row,int32 Option);
        void PreviewDecor(int32 Row,int32 Delta);
        void ResetDecor();
        void DecorCamera(FVector& Position,FRotator& Facing) const;
        void EndDecor(bool Apply);

    private:
        enum class EInstall : uint8 { None, Bench, Printer, Tool };
        int32 BoxTool=0;
        EInstall Install=EInstall::None;
        bool bBenchBeforeInstall=false;
        static const TCHAR* LivingIssue(const FSeats& Positions,uint8 Layout,const FVector* Person,
                                        const WorkshopMovement::FTurned* Bench);
        static const TCHAR* BedroomIssue(const WorkshopMovement::FTurned* Desk,
                                         const WorkshopMovement::FTurned* Bench,const FVector* Person,double PrinterY=53.,const FSeats* Gear=nullptr);
        FVector PlacedBay() const;
        struct FHomeScene;
        TSharedPtr<FHomeScene> Scene;
        struct FEdit { uint32 Bits; uint8 Layout; bool Inset; int32 Row; bool Free; FVector Pose; FSeats Seating; FVector Rug,Origin; };
        FVector DraftRug{},DraftOrigin{},InitialRug{},InitialOrigin{};
        FVector RugBasis() const {return RugOffset()+FVector(0.,0.,RugTurned()?90.:0.);}
        TArray<FEdit> Edits;
        TOptional<FEdit> LastPlacement54;
        bool bDirectDrop54=false;
        uint8 CommittedLayout=0,DraftLayout=0;
        void Remember();
        void ShowDraft();
        uint32 Choices=0,Preview=0;
        uint8 MoveInBits=0x7F;
        bool bPreviewInset=false, bDraftFree=false;
        FVector DraftBay{0.,460.,0.};
        bool bIndoorCat=false;
        FVector CatFoot{};
        FVector BayOccupant{-295.,-32.,165.};
        FString BayIssue;
        int32 ActiveRow=INDEX_NONE;
        int PaintChoice=0;
        float Coverage[Lanes]{};
    };
}
