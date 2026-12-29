#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "CompanySimulation.h"
#include "CompanySave.h"
#include "WorkshopDelivery.h"
#include "SecondSpinProp.h"
#include "WorkshopShipping.h"
#include "Kitchen.h"
#include "PatioCourt.h"
#include "YardLife.h"
#include "HomeControls.h"
#include "Entertainment.h"
#include "LayoutPresets.h"
#include "Neighborhood.h"
#include "RealismGraphics.h"
#include "EnvironmentalAudio.h"
#include "GarageAudio49.h"
#include "MoveInProps.h"
#include "ApartmentKeys.h"
#include "FounderProfile.h"
#include "ArrivalLedger.h"
#include "Entry36.h"
#include "Apartment48.h"
#include "Phone3D.h"
#include "JulesBehavior.h"
#include "CarryHands.h"
#include "CoopBot.h"
#include "MarketTrend.h"
#include "PizzaBoxProp.h"
#include "BenchFeel39.h"
#include "BenchService41.h"
#include "WorkshopRuntime54.h"
#include "VectraLab.generated.h"

class UStaticMesh;
class UMaterialInterface;
class USceneComponent;
class ACameraActor;
class AWorkshopPawn;
class UAudioComponent;
class UWidgetComponent;
class UTextRenderComponent;

UCLASS()
class AVectraGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    AVectraGameMode();
    virtual void Tick(float DeltaSeconds) override;
    Vectra::FCompanySimulation Simulation;
    bool bCompanyPaused = false;
    bool bBotBenchAssist = false;
};

// One prototype moves between the bench, the player and the outbound box.
// The studio is constructed at play time. No external sample packs are required.
UCLASS()
class AVectraLab : public AHUD
{
    GENERATED_BODY()

public:
    AVectraLab();
    virtual void BeginPlay() override;
    virtual void DrawHUD() override;
    virtual void Tick(float DeltaSeconds) override;
    void AdvanceWorkshop54();
    bool ResolveWrite54(bool Wait);
    Vectra::FCompanyWriter54 CompanyWriter54;
    Vectra::FSiteStreaming54 Sites54;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

    // Editor-tunable visual polish controls for Cherry Hill Flats & smartphone.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual Polish|Apartment Lighting", meta = (ClampMin = "0.5", ClampMax = "8.0"))
    float SunSourceAngle = 2.65f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual Polish|Apartment Lighting", meta = (ClampMin = "0.0", ClampMax = "0.25"))
    float SunContactShadowLength = 0.085f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual Polish|Apartment Lighting", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float ApartmentAOIntensity = 0.52f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual Polish|Apartment Lighting", meta = (ClampMin = "5.0", ClampMax = "100.0"))
    float ApartmentAORadius = 26.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual Polish|Apartment Lighting", meta = (ClampMin = "0.0", ClampMax = "3.0"))
    float BounceLightMultiplier = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual Polish|Apartment Lighting", meta = (ClampMin = "0.08", ClampMax = "1.2"))
    float MonitorScreenBrightness = 0.32f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual Polish|Phone", meta = (ClampMin = "0.0", ClampMax = "5.0"))
    float PhoneScreenGlowIntensity = 1.35f;

    // Relay benchmark silicon lottery, thermal/instability thresholds, and live 3D fan spin tuning.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relay Benchmark|Tuning", meta = (ClampMin = "0.75", ClampMax = "1.0"))
    float SiliconQualityMin = 0.88f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relay Benchmark|Tuning", meta = (ClampMin = "1.0", ClampMax = "1.30"))
    float SiliconQualityMax = 1.14f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relay Benchmark|Tuning", meta = (ClampMin = "75.0", ClampMax = "95.0"))
    float ThermalThrottleTempC = 88.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relay Benchmark|Tuning", meta = (ClampMin = "80.0", ClampMax = "98.0"))
    float ArtifactStartTempC = 92.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relay Benchmark|Tuning", meta = (ClampMin = "85.0", ClampMax = "105.0"))
    float InstabilityCrashTempC = 95.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relay Benchmark|Tuning", meta = (ClampMin = "95.0", ClampMax = "115.0"))
    float ScorchedVrmTempC = 102.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relay Benchmark|Tuning", meta = (ClampMin = "0.05", ClampMax = "2.0"))
    float FanSpinDegreesPerRPM = 0.32f;

    UFUNCTION(BlueprintCallable, Category = "Visual Polish")
    void ApplyVisualPolish();

private:
    friend class FVectraDrag;
    TSharedPtr<class FVectraDrag> Drag;
    UPROPERTY() TObjectPtr<UStaticMesh> BoxMesh;
    UPROPERTY() TObjectPtr<UStaticMesh> RoundMesh;
    UPROPERTY() TObjectPtr<UStaticMesh> SphereMesh;
    UPROPERTY() TObjectPtr<UMaterialInterface> Surface;
    UPROPERTY() TObjectPtr<USceneComponent> Pivot;
    UPROPERTY() TObjectPtr<USceneComponent> Shroud;
    UPROPERTY() TObjectPtr<USceneComponent> Board;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> Fans;
    UPROPERTY() TObjectPtr<USceneComponent> GpuDie;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> MemoryBanks;
    UPROPERTY() TObjectPtr<USceneComponent> Cooler;
    double FitAt = -10.;
    // Full memory layout, reflowed, padded, then pasted. A fitted cooler
    // implies a prepared card. Only a partially prepared PCB needs saving.
    uint8 Prep[Vectra::BoardCount]{};
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> HeatPads;
    UPROPERTY() TObjectPtr<USceneComponent> ThermalPaste;
    UPROPERTY() TObjectPtr<USceneComponent> CoolerPeelFilm;
    UPROPERTY() TObjectPtr<USceneComponent> LiquidMetalSpillMesh;
    UPROPERTY() TObjectPtr<USceneComponent> VrmScorchMesh;
    UPROPERTY() TObjectPtr<AActor> BenchSparkLight;
    double ReflowUntil=-10., UnplugAt37=-10., ConnectAt=-10., FilmPeelAt=-10., OptimalStepPulseAt=-10., SparkFlashAt=-10., LastPasteSoundAt=-10.;
    int32 ReflowDesign=INDEX_NONE;
    float ReflowLiveTempC=25.f;
    bool bReflowHeatActive=false;
    bool bReflowScorchTriggered=false;
    FVector2D ToolSmoothedPixel=FVector2D(800.,450.);
    FVector2D ToolVel=FVector2D::ZeroVector;
    int32 LastHeldToolId=0;
    double SyringeGripAt40=-1.;
    uint8 BenchRepairSlot[Vectra::BoardCount]{};
    Vectra::FRunBook37 Runs37{};
    Vectra::FBenchRunSummary Outcome37{};
    void Diagnose37(const Vectra::FRun37& Run,bool Notify);
    void ArmRelay37();
    void ResetJobTune40();
    void RecordRelay37(bool Aborted);
    void SaveBoard37(Vectra::FWorkshopProgress& Work);
    void LoadBoard37(const Vectra::FWorkshopProgress& Work);
    bool ReadyRig37() const;
    void Pin37();
    void FaultSound37();
    void PowerSound37();
    uint16 DiePaintMask[Vectra::BoardCount]{};
    float ChipReflowTempC[Vectra::BoardCount][9]{};
    float PadAlignSum[Vectra::BoardCount]{};
    uint8 PadAlignCount[Vectra::BoardCount]{};
    FVector2D PlacedPadOffset[Vectra::BoardCount][8]{};
    float PlacedPadYaw[Vectra::BoardCount][8]{};
    float PlacedPadCov[Vectra::BoardCount][8]{};
    bool PlacedPadOverhang[Vectra::BoardCount][8]{};
    // 256x256 MS-Paint-style thermal paste / liquid metal canvas over GPU die + SMD collar.
    static constexpr int32 PasteCanvasRes = 256;
    TArray<uint8> PasteMask[Vectra::BoardCount];
    TArray<uint8> PasteKindMask[Vectra::BoardCount]; // 0 = empty, 1 = std paste, 2 = liquid metal
    UPROPERTY() TObjectPtr<UTexture2D> PasteCanvasTex;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> PasteCanvasMat;
    int32 PasteCanvasDesign = INDEX_NONE;
    bool bPasteCanvasDirty = true;
    bool bAlcoholEraser = false;
    bool bHadPrevPasteUV = false;
    FVector2D PrevPasteUV = FVector2D::ZeroVector;
    float BenchZoomAlpha = 0.f;
    float PrevBenchZoomAlpha = 0.f;
    FVector2D BenchZoomPan = FVector2D::ZeroVector;
    FVector2D DragAnchorWorldXY = FVector2D::ZeroVector;
    bool bHasDragAnchor = false;
    bool bPadLatched = false;
    bool bPadWasDown = false;
    FVector2D PadPickOrigin = FVector2D::ZeroVector;
    float SyringePlungerPress = 0.f;
    UPROPERTY() TObjectPtr<USceneComponent> AlcoholSwabProp;
    void ClearPasteCanvas(int32 DesignIndex);
    void RecomputePasteStats(int32 DesignIndex);
    void FillPasteCanvas(int32 DesignIndex, bool bLiquidMetal);
    void StampPasteCanvas(int32 DesignIndex, FVector2D FromUV, FVector2D ToUV, bool bLiquidMetal, bool bErase);
    void RefreshPasteCanvasTexture(int32 DesignIndex);
    void RecomputePadStats(int32 DesignIndex, int32 ChipCount);
    bool ShouldBlockOrbitDrag(FVector2D P) const;
    Vectra::FAssemblyDefects AssemblyDefects[Vectra::BoardCount]{};
    bool bAssemblyDefectsInit[Vectra::BoardCount]{};
    Vectra::FAssemblyDefects CurrentAssemblyDefects(int32 DesignIndex=INDEX_NONE);
    void ResetAssemblyDefects(int32 DesignIndex, bool bFreshBuild);
    bool CoolerFilmBlocksDrag() const;
    bool PreparingBoard() const;
    bool NeedsStencil() const;
    bool bToolHeld=false, bDriverPicked=false;
    bool bStenciled[Vectra::BoardCount]{};
    Vectra::FPadRun PlacedPads[Vectra::BoardCount]{};
    float ToolCharge=0.f;
    Vectra::Bench39::FGesture40 Gesture40{};
    Vectra::FBenchService41 Service41{};
    bool bServiceDesk41=false;
    int32 CompanyPage42=INDEX_NONE,Study42=1,Trial42=0;
    double StudyAt42=-1.;
    FString StudyNote42;
    int32 Asset43=0,Quote43=INDEX_NONE;
    unsigned PriceRev43=0;
    FString AssetNote43;
    UPROPERTY() TObjectPtr<AActor> GarageSpace44;
    bool bAtGarage44=false;
    uint8 GarageStyle45=0;
    int32 GaragePreview45=INDEX_NONE;
    Vectra::FGarageAudio49 GarageAudio49;
    double GarageTalkUntil48=-1.;
    FString GarageReply48;
    UPROPERTY() TObjectPtr<UAudioComponent> FloorMotor45;
    int GarageLastStage45=INDEX_NONE, GarageLastContact45=INDEX_NONE;
    void UpdateFloorMix45();
    int32 Confirm44=INDEX_NONE;
    unsigned Rev44=0;
    FString Note44;
    int32 Order45=0,Action45=INDEX_NONE,Quantity45=1;
    unsigned QuoteRev45=0;
    Vectra::FLine45 QuotedLine45;
    Vectra::FLine45::FContext QuotedTerms45;
    int32 QuotedBuyer45=INDEX_NONE,QuotedUnits45=0;
    FString LineNote45;
    FVector HomeAnchor44=FVector::ZeroVector;
    FRotator HomeLook44=FRotator::ZeroRotator;
    void ToggleGarage44();
    void UpdateGarageRoute49();
    bool QuickMenu49();
    enum class EQuick49 : uint8 { None, Jobs, Phone, Decor, Camera, Album, Guide, Peek, Round, Ball, Practice, Bot, Look, Mode, Wave, Chat };
    EQuick49 QuickAction49=EQuick49::None, PendingQuick49=EQuick49::None;
    bool QuickOpen49=false, QuickJobs49=false;
    int QuickRow49=0;
    void ReturnHome44();
    void WalkGarage44();
    int32 ServiceJob41=0, ServiceChoice41=0;
    UPROPERTY() TObjectPtr<AActor> ReturnCard45;
    int32 ReturnJob45=INDEX_NONE, ReturnShown45=INDEX_NONE;
    bool bReturnWork45=false, bReturnReady45=false;
    float ReturnStroke45=0.f;
    unsigned ReturnRev45=0;
    bool DrawReturn45(bool AtMat,bool EmptyHands);
    void ResetReturn45();
    float PrintProgress() const;
    double PrintAt=-10.;
    void RefreshParts(bool bAnimate);
    static FVector MemoryPad(int32 Index);
    FTransform BenchPose() const;

    UPROPERTY() TObjectPtr<ACameraActor> ViewCamera;
    UPROPERTY() TObjectPtr<AActor> Office;
    UPROPERTY() TObjectPtr<USceneComponent> HarborRotor;
    bool bHarborOn = false;
    float HarborSpeed = 0.f;
    float HarborAngle = 0.f;
    UPROPERTY() TObjectPtr<AWorkshopPawn> Walker;
    UPROPERTY() TObjectPtr<AActor> ReferenceRig;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> ReferenceMemoryBanks;
    UPROPERTY() TObjectPtr<AActor> Parcel;
    UPROPERTY() TObjectPtr<AActor> OpenCarton;
    UPROPERTY() TObjectPtr<AActor> BoxContents;
    UPROPERTY() TObjectPtr<AActor> Stock;
    UPROPERTY() TObjectPtr<ACameraActor> TransferCamera;
    bool bCartonOpen = false;
    Vectra::FDeliveryPieces DeliveryPieces;
    int32 DisplayedPieces = -1;
    int32 DisplayedMemory = -1;
    int32 DisplayedBench = -1;
    bool bPiecesOpen = false;
    bool bRepeatUnpack = false;
    double UnpackAt = -10.;
    int32 DropSound = -1;

    UPROPERTY() TObjectPtr<AActor> RadioRig;
    UPROPERTY() TObjectPtr<UAudioComponent> RadioChannel;
    UPROPERTY() TObjectPtr<UAudioComponent> BenchVoice;
    Vectra::FEnvironmentalAudio Environment;
    int32 RadioStation = 1;
    bool bRoomTone46=true;
    int32 MusicLevel = 7;
    int32 RadioVolume=10;
    int32 DisplayedEquipment=-2;
    Vectra::FSecondSpinProp SpinProp;
    bool bSpinApp=false, bSpinPending=false;
    int32 SpinQuote=0;
    double SpinDue=0.;
    uint8 SpinPlace=0, SpinLit=0;
    bool BuySpinLamp(int32 Price);
    uint8 SpinTarget(FVector Eye,FVector Direction) const;
    FTransform SpinPose(uint8 Spot) const;
    Vectra::FEquipmentDelivery WaitingEquipment;
    int32 ArrivedEquipment=0;
#if !UE_BUILD_SHIPPING
    int32 DeliveryVisits=0;
#endif
    UPROPERTY() TObjectPtr<AActor> GearBox;
    UPROPERTY() TObjectPtr<AActor> PrinterBox;
    char PendingModel[21]{};
    uint8 PendingFinish=0;
    bool bWorkshopApp=false, bGroceryPending=false;
    int32 GearRow=0;
    bool bMusicDrag = false;
    void TuneRadio(int32 Station);
    void MixRadio();
    // A single interruptible line across the phone, board and garage.
    TWeakObjectPtr<UAudioComponent> Dialogue54;
    TSharedPtr<const TArray<int16>> LinePCM54;
    FString LineKey54;
    double LineStart54=0., LineEnd54=0.;
    bool bDialogue54=false,bJobMessage54=false;
    FString PendingMessage54;
    double MessageAt54=0.;
    void JobMessage54(const TCHAR* Key,float Delay);
    bool Speak54(const TCHAR* Key,FVector At=FVector::ZeroVector);
    void Move54(FVector At);
    void Hush54();
    void Monitor54();
    void Subtitles54() const;
    bool Speaking54() const;
    float Mouth54() const;
    int32 ShopRow = 0;
    bool bHouseholdShop=false;
    int32 HouseholdRow=0;
    double LastLeafSound=-10.;
    bool bMailOpen = false;
    Vectra::FRelayInput54 RelayInput54;
    FVector2D AssistCoords54=FVector2D::ZeroVector;
    bool bZoomLatched54=false, bAssistPointer54=false, bChatCursor54=false;
    bool bWaitPrimary54=false, bWaitSecondary54=false;
    bool Press54(const FKey& K) const;
    bool Down54(const FKey& K) const;
    bool Undo54() const;
    void PrepareControls54();
    bool bSettings = false;
    bool bSettingsKeys = false;
    bool bSettingsGraphics = false;
    int32 GraphicsRow=0, LastZone=INDEX_NONE;
    bool bSettingsAudio=false;
    int32 AudioRow=0, AudioDrag=INDEX_NONE;
    TWeakObjectPtr<UAudioComponent> AudioPreview;
    FVector2D GraphicsKeyPointer=FVector2D(-1.,-1.);
    FRealismGraphics Graphics;
    double NextReflexCheck=0.;
    double FPSStart=0.;
    int32 FPSCount=0, MeasuredFPS=0;
    void ApplyGraphics();
    bool bTitle = false;
    bool bSaveFailed = false;
    enum class EPrompt { None, Replace, Menu, Exit, FailedExit, FailedMenu, DiscardExit, DiscardMenu };
    EPrompt Confirmation = EPrompt::None;
    int32 ActiveSlot = INDEX_NONE;
    int32 SelectedSlot = 0;
    int32 TitleCursor=0;
    int32 TitleLastSlot=0;
    bool bTitleSlots=false, bTitleNew=false;
    double TitleFocusAt=-1.;
    FVector2D TitlePointer=FVector2D(-1.,-1.);
    Vectra::FCompanySave Slots[3];
    Vectra::ESaveStatus SlotStatus[3]{};
    double NextSaveAt = 0.;
    unsigned LastSaveRevision = 0;
    FString MenuNotice;
    void OpenTitle();
    void StartSlot(bool bNew);
    bool SaveProgress(bool bForce);
    bool PayHome36(bool Rent);
    Vectra::FCompanySave CaptureCompany();
    void EnterCompany(const Vectra::FCompanySave& Record,bool bNew,bool Visiting);
    friend struct FCompanyVisit;
    TSharedPtr<struct FCompanyVisit> CompanyVisit;
    bool bRemoteHands=false;
    void StartVisit();
    bool TickVisit();
    void ShowPartnerCargo();
    bool VisitBlocksWork() const;
    enum class EMatOp : uint8 { None, Stencil, Part, Heat, Pad, Paste, Screw, Lead, Test, Pin, Undo, Select, Stand, Count };
    bool GuestMat() const;
    bool IsCoopGuest() const;
    bool WaitingForMat() const;
    bool RequestMat(EMatOp Op,int32 Detail=0);
    void FinishSession(bool bQuit);
    void Ask(EPrompt Request);
    bool bSpeedDrag = false;
    uint8 ReadMail = 0;
    bool bReducedMotion = false;
    bool bAutomated = false;
    bool bRouteAudio = false;
    bool bHoldingPart = false;
    bool bDropPart = false;
    bool bPartLatched = false;
    bool bOrdersTab = false;
    bool bSupplierTab = false;
    void UpdateBrandStripe();
    void UpdateEditionPrint();
    TWeakObjectPtr<UTextRenderComponent> SampleModel[2], SampleMaker[2], BoxModel, BoxMaker;
    FString PrintedModel, PrintedMaker;
    int32 PrintedMemory=0;
    bool bPairView=true, bPairReady=false, bBrandView=false, bBrandSelect=true;
    int32 PairChoice=INDEX_NONE, BrandField=0;
    Vectra::FProductIdentity BrandDraft;
    int32 LogoDraft=0, CaseDraft=0, BoxDraft=0, FinishFocus=0, AppliedLook=INDEX_NONE;
    int32 VenturePage=-1, VentureRow=0;
    FString VentureNote;
    char CatNameDraft[21]{};
    FString BrandError;
    bool bDesktop = true;
    bool bAllApps50 = false;
    bool bMarketTab = false;
    int32 MarketRange = 0;
    bool bCashStatement = false;
    int32 VisualStudy=0;
    int32 LastVisualStage=-1;
    void RefreshVisualStage();
    bool bCalendar = false;
    bool bAdvanceDay = false;
    bool bAdvanceHour = false;
    bool bWaitForReply=false;
    bool bWaitForDusk = false;
    Vectra::FYardLife YardLife;
    Vectra::FPatioCourt Court;
    Vectra::FKitchen Kitchen;
    Vectra::FHomeControls Home;
    Vectra::FEntertainment Entertainment;
    Vectra::FNeighborhood Neighborhood;
    bool bPatioOpen = false;
    Vectra::FRailSetup InstrumentSetup{},PreviousRail{};
    bool bPhoneOpen=false;
    int32 PhoneTab=0; // 0 Home, 1 Mail, 2 Orders, 3 Slice, 4 Move-In, 5 Shop, 6 Goals/Records
    int32 PhoneHomeCursor=0, PhonePizzaRow=0, PhoneGearRow=0, PhoneShopRow=0, PhoneGoalsPage=0;
    Vectra::FFounderProfile FounderProfile{}, FounderDraft{};
    Vectra::FApartmentKeys ArrivalKeys;
    Vectra::FApartment48 Block48;
    Vectra::FLiving48 Living48;
    void ResetLiving48();
    void UpdateLiving48();
    bool LocalBoard48();
    void CloseBoard48();
    Vectra::FEntry36 Entry36;
    bool bEntry36=false, bGuided36=true;
    uint8 EliReply36=0;
    Vectra::FLedger36 Ledger36;
    double KeyPickupAt=-1.;
    FString FounderName, FounderBusiness;
    int32 FounderFocus=INDEX_NONE;
    bool bMakingFounder=false, bReplaceFounder=false;
    uint8 MoveInBits=0x7F;
    // A lid and a placement preview are temporary. Only the committed mask is saved.
    int32 OpenMovingBox=INDEX_NONE, PendingCarton=INDEX_NONE;
    double LidAt=0.;
    bool bArrivalAlert=false, bPhoneCursor=false;
    void ShowCartons(uint8 Mask);
    bool SettleCartons(uint8 Mask);
    void FoldCarton();
    uint8 PizzaState=0, PizzaKind=0, PizzaSlices=0;
#if !UE_BUILD_SHIPPING
    FString WalkPrompt46;
    bool bRecordPrompt46=false;
#endif
    bool bPizzaEverOrdered=false;
    double PizzaDue=0.;
    Vectra::FGpuTuning ActiveTuning=Vectra::FGpuTuning::Stock();
    Vectra::FGpuTuning LastPassingTuning=Vectra::FGpuTuning::Stock();
    Vectra::FGpuTuning LastTestedTuning=Vectra::FGpuTuning::Stock();
    bool HasLastPassing=false;
    bool bEvalPendingAfterRun=false;
    bool bCraftEvaluated=false;
    double CraftAt=-10.,CraftSoundAt=-10.;
    FString CraftLabel;
    FVector2D CraftAnchor{0.,0.};
    int32 CraftDelta=0;
    bool bCraftWarning=false;
    void CraftNotice(const FString& Label,int32 Delta,FVector2D Anchor,bool Warning=false);
    void SetCraftStep(int32 Bit,bool Clean,const TCHAR* Label,FVector2D Point,bool Warn=false);
    bool bBotChatEscConsumed=false;
    bool bBinnedDie=false;
    float SiliconQuality[Vectra::BoardCount]{1.f,1.f,1.f};
    bool bSiliconRolled[Vectra::BoardCount]{};
    bool bInspectSilicon=false;
    int32 LastSiliconJobIndex=INDEX_NONE;
    Vectra::EBenchFailReason BenchFailState=Vectra::EBenchFailReason::None;
    float BenchFailProgress=0.f;
    float BenchFailTempC=0.f;
    float BenchFailClockMHz=0.f;
    FString BenchFailDetail, BenchAdvice46;
    bool bRelayGuide46=false;
    bool bVrmScorched[Vectra::BoardCount]{};
    int32 TuneFocus37=INDEX_NONE;
    Vectra::FRelayPanel39 RelayPanel39{};
    bool bAlbum39=false;
    int32 AlbumJob39=0;
    int32 TuningDragSlider=INDEX_NONE;
    double Cooling37=-10.;
    float CurrentFanRPM=0.f;
    Vectra::FBenchTuningConfig GetBenchTuningConfig() const;
    float CurrentSiliconQuality(int32 DesignIndex=INDEX_NONE);
    void RollSiliconQuality(int32 DesignIndex);
    void ResetBenchFailure();
    void TickLiveBenchmarkSafety();
    double DriverPer=.21;
    Vectra::FPersonalRecords PersonalRecords{};
    uint8 MasteryFlags=0;
    uint16 BonusEarnedUSD=0;
    int32 LastRecordedBenchScore=0;
    FString PhoneFeedbackText, ToastText;
    double PhoneFeedbackUntil=-10., ToastUntil=-10.;
    void ShowToast(const FString& Message,float Duration=2.8f);
    void UnpackAndPlace(int32 BoxIndex);
    Vectra::FMoveInProps MoveInProps;
    Vectra::FPhone3DRig Phone3D;
    Vectra::FJulesBehavior JulesBehavior;
    uint8 JulesTopics=0;
    Vectra::FCarryHandsRig CarryHands;
    Vectra::FCoopBot CoopBot;
    Vectra::FPizzaBoxProp PizzaBox;
    bool bRailUndo=false, bInspectWeather=false;
    int32 SlidingRail=0, RailPreview=0;
    double LastRailAim=0., CupAngle=0.;
    int32 RailReadout=INDEX_NONE;
    TWeakObjectPtr<USceneComponent> RailParts[6];
    void UpdateInstruments();
    bool HandleInstruments(bool Allowed);
    bool bWindowOpen = false;
    float DoorOpen = 0.f;
    float WindowOpen = 0.f;
    UPROPERTY() TObjectPtr<AActor> Cigarette;
    double BreakStarted = -1.;
    float CigaretteUsed = 0.f;
    float Breath = 0.f;
    float Puff = 0.f;
    bool bInhaling = false;
    double ExhaleAt = -10.;
    void DrawBreath(double Now);
    Vectra::FShippingProps Shipping;
    Vectra::EDispatch PreviousDispatch = Vectra::EDispatch::Bench;
    void UpdateApartment();
    int32 InboxRow = 0;
    float LookSpeed = 1.f;
    double StationReadyAt = 0.;
    FVector2D PartPointer = FVector2D::ZeroVector;
    void ToggleSettings();
    void CloseDecor(bool Apply);
    void RenderDesktopCanvas(UCanvas* TargetCanvas, float Left, float Top, float Scale, float Dt, bool bInteractive,
                             bool bInMouse = false, float InMX = -1000.f, float InMY = -1000.f, bool bInClick = false);
    void RefreshMonitorScreen(bool bForce = false);
    FString LastMonitorSignature;
    double NextMonitorPaintAt = 0.;
    bool bMonitorPaintedOnce = false;
    bool CanMoveTools() const;
    bool CanMoveItem(int32 Item) const;
    void StartToolMove(int32 Item=0);
    void FrameWorktop(FVector& Position,FRotator& Facing) const;
    int32 ToolItem=0;
    FVector2D ToolOffset=FVector2D::ZeroVector, WorkCursor{-1.,-1.};
    bool bFollowTool=false;
    FVector2D WorkGrip=FVector2D::ZeroVector;
    WorkshopMovement::FSeats DisplayedWorktop;
    FVector CachedRigPort=FVector::ZeroVector;
    FString WorktopWarning;
    void StartPrinterMove();
    bool CanMovePrinter() const;
    bool AimPrinter(FVector Local,FVector Aim) const;
    void FramePrinter(FVector& Position,FRotator& Facing) const;
    void InstallEquipment(int32 Item);
    bool bMovePrinter=false;
    Vectra::FLayoutPresets Presets{};
    bool bLayoutShelf=false;
    int32 LayoutSlot=0,LayoutOverwrite=INDEX_NONE,PotItem=INDEX_NONE;
    FString LayoutMessage;
    FVector PotPreview=FVector::ZeroVector;
    FVector2D PotMouse{-1.,-1.};
    void StartPlantMove(int32 Index);
    Vectra::FLayoutPreset CaptureLayout() const;
    bool RecallLayout(int32 Index);
    bool StoreLayout(int32 Index);
    void CloseArcade();
    FVector PrinterPreview{-20.,53.,83.};
    FVector2D PrinterMouse{-1.,-1.};
    FVector FreeRug{-80.,0.,0.}, RugPreview{}, RugGrip=FVector::ZeroVector;
    FVector2D RugMouse=FVector2D::ZeroVector;
    bool bRugMove=false, bRugGrid=true, bRugEye=false, bRugNorth=false;
    bool bMoveBay=false,bMoveSofa=false,bMoveChair=false,bMoveConsole=false,bMoveDesk=false;
    const TCHAR* SeatBlock=nullptr;
    void StartSeatMove(bool Sofa,bool Console=false,bool Desk=false);
    double RugOrbit=0.;
    void ApplyRug(FVector Pose);
    FVector RugDraft() const;
    void SavePreferences();
    UPROPERTY() TObjectPtr<AActor> BenchKit;
    UPROPERTY() TObjectPtr<AActor> Carry;
    Vectra::EKit PreviousKit = Vectra::EKit::Empty;
    enum class EView { Desk, Lab, Walk, Test };
    EView View = EView::Walk;
    bool bOnSofa = false;
    bool bTVDecor=false, bTVFocus=false;
    void FrameTVPreview(FVector& Position,FRotator& Facing) const;
    UPROPERTY() TObjectPtr<AVectraGameMode> Mode;
    double ArrivedAt = 0;
    double AllowClickAt = 0;
    float FanAngle = 0;
    bool bMuted = false;
    bool bExploded = false;
    bool bDragging = false;
    float Gap = 0.0f;
    float PreviousX = 0.0f;
    float PreviousY = 0.0f;
    float Tilt = 0.0f;
    bool bRigConnected = false;
    bool bUnplugPower37=false;
    bool bRiserSeated=false, bBenchGuide=false;
    bool bBenchKeyPart=false, bBenchKeyTool=false, bBenchEnterDown=false;
    double PadAt=-10., PasteAt=-10.;
    UPROPERTY() TObjectPtr<USceneComponent> ReflowHead;
    UPROPERTY() TObjectPtr<USceneComponent> PasteTool;
    UPROPERTY() TObjectPtr<USceneComponent> PowerPod37;
    UPROPERTY() TObjectPtr<USceneComponent> PowerKey37;
    FVector2D PowerPoint37=FVector2D(-100.,-100.);
    double PressedPower37=-10.;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> BenchPickups;
    UPROPERTY() TObjectPtr<class UProceduralMeshComponent> PickupLead;
    void ShowBenchTool(int32 Kind,FVector2D At);
    void UpdatePickupLead(const FTransform& Connector,bool bAuxiliary);
    bool bTestLog = false;
    int32 LogLayout = 0;
    float LogPosition = .62f;
    bool bBuyerReplied = false;
    UPROPERTY() TObjectPtr<USceneComponent> BenchDriver;
    uint8 ScrewCount[Vectra::BoardCount]{};
    int32 TurnFirst=0, TurnLast=0;
    uint8 ScrewOrder[Vectra::BoardCount]={0xe4,0xe4,0xe4};
    double DriverStart=-1.;
    double SettingsStart=-1.;
    void PauseInteractions(bool Paused,bool Muted);
    static FVector ScrewPosition(int32 Index);
    void TurnDriver(bool All,bool Reverse=false);
    void UpdateDriver();
    bool IsSecured() const;
    int32 PlotIndex = 0;
    UPROPERTY() TObjectPtr<AActor> Harness;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> HarnessLinks;
    void CreateHarness();
    void UpdateHarness();
    void ConnectRig();
    bool SeatRigLead();
    void StartTest();
    void ViewTest();
    void DrawRigDisplay();
    UPROPERTY() TObjectPtr<UWidgetComponent> BenchWidget;
    // The world glass samples telemetry. Relay's simulation and the focused HUD run independently.
    double NextGlassSample53 = 0.;
    float GlassGain53 = -1.f;
    bool bSampledLive53 = false;
    void SyncBenchWidget();
    void DragBoard(float X, float Y);
    float Turn = 0.0f;
    FVector LabCenter = FVector::ZeroVector;
    UPROPERTY() TArray<TObjectPtr<AActor>> BayLights;
    FVector LastWalkPosition = FVector::ZeroVector;
    double StepDistance = 0.;
    int32 StepIndex = 0;
    bool bWalkHints = false;
    bool bDeskVisited = false;
    void SyncWorkshop();
    double ShowResultUntil = 0.;
    void DrawWalk();
    void CreateStage();
    void CreateCard();
    void UpdateCard();
    void UpdateFans();
    void SetView(EView Next);
    void OfficeCamera();
    void Cue(int32 Kind);
#if !UE_BUILD_SHIPPING
    void TestOrder(bool bSkip);
    void TestWalk();
    void TestGraphics();
    void TestLife();
    void TestFounder();
    void TestStarter();
    void TestHome();
    void TestNeighborhood();
    void TestMonitorPilot();
    void TestDispatch(float Start, bool bPinned, bool bSkip, TSharedRef<bool> Passed);
    bool ShippedPropsMatch(int32 Chips) const;
    void TestWorkshopMix();
    void TestCompanySaves();
    bool bTestPointer = false;
    bool bTestPress = false;
    bool bTestHeld = false;
    FVector2D TestPointer;
#endif
};
