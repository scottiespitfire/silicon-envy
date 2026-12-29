// AVectraLab::DrawHUD, after camera input. Capture the current revision so
// a single input cannot fit a part and connect the completed board as well.
const int32 Design = Lab.Selection();
const auto& SampleSpec = Lab.Board();
const int32 Fitted = Sim.Fitted();
const int32 ChipCount = Lab.ChipsFitted();
const int32 ChipTotal = Lab.ChipsRequired();
const bool Complete = Sim.Assembled();
const bool Testing = Sim.IsRunning();
const bool Tested = Sim.HasResult();
const auto& Requested=Sim.BoardAt(Sim.Tier());
const bool Secured=IsSecured();
const bool Securing=DriverStart>=0.;
const bool PowerFault41=Sim.PowerDamaged41(Design);
const bool Exposed41=PowerFault41 && Fitted==2 && !Testing && !GuestMat();
if(!Exposed41 && Service41.Active())
{
    Service41={};
    bReflowHeatActive=bToolHeld=bBenchKeyTool=false;
    ToolCharge=0.f;
}
const bool TraceMatches40=Runs37.Latest.Id && Runs37.Latest.Job==Sim.JobIndex() && Runs37.Latest.Spec==SampleSpec;
const bool Eligible=Sim.MeetsSpec() && Secured && BenchFailState==Vectra::EBenchFailReason::None && !PowerFault41 &&
    (!TraceMatches40 || Runs37.Latest.Passed);
const auto& Baseline = Order.Reference();
const bool Pinned = Order.HasReference() && Baseline.MemoryGB==SampleSpec.MemoryGB;
// A layout and its thermal preparation travel together across views.
constexpr double ReflowSeconds=3.2;
const bool Reflowing=ReflowDesign==Design;
const bool Preparing=PreparingBoard() || Exposed41;
if(!Preparing || Prep[Design]!=0) Gesture40.Cool();
if(Fitted!=2 || Preparing || bBenchGuide || Pressed(EKeys::BackSpace)) Gesture40.Peeling=false;
const bool HandsOn=Sim.Equipment().Mask!=Vectra::EquipmentLegacy;
const bool QuickFit=!Sim.Starter() || Sim.Tier()>0;
const bool HasScrews=Complete && ScrewCount[Design]>0;
const bool Reversing=Securing && TurnLast<TurnFirst;

// Universal Right-Click Precision Zoom across ALL workbench steps (soldering, reflow, pads, TIM, cooler, screws).
PrevBenchZoomAlpha = BenchZoomAlpha;
if (!bAutomated && ViewCamera)
{
    const bool WantZoom = !bBenchGuide && !Gesture40.Peeling && PlayerOwner &&
        (Walker->Bindings.bToggleZoom ? bZoomLatched54 : Down54(EKeys::RightMouseButton));
    const FRotator BaseAim(-60., Home.BayYaw(), 0.);
    const float BaseFOV=Preparing ? 37.5f : 44.f;
    const double Wide40=800./FMath::Tan(FMath::DegreesToRadians(.5*BaseFOV));
    // Focus once on the pressed point. Following a moving brush with the
    // camera made a stroke chase its own contact, particularly after a turn.
    if(WantZoom && !Gesture40.ZoomHeld && BenchZoomAlpha<.025f)
    {
        const bool OnBoard40=Mouse && MX>=0.f && MX<1070.f && MY>=90.f && MY<799.f;
        Gesture40.AnchorX=OnBoard40 ? MX-800. : -220.;
        Gesture40.AnchorY=OnBoard40 ? 450.-MY : 0.;
        if(Preparing && Prep[Design]==2)
        {
            // Keep the entire die and its collar reachable during edge work.
            Gesture40.AnchorX=FMath::Clamp(Gesture40.AnchorX,-365.,-145.);
            Gesture40.AnchorY=FMath::Clamp(Gesture40.AnchorY,-102.,137.);
        }
        const auto Pose40=BenchPose();
        const FVector Eye40=Pose40.InverseTransformPosition(LabCenter+BaseAim.RotateVector({-87.5,9.722,-1.65}));
        const FVector Ray40=Pose40.InverseTransformVector(BaseAim.RotateVector({Wide40,Gesture40.AnchorX,Gesture40.AnchorY}));
        const double Plane40=Complete ? 2.24 : Fitted==3 ? 1.28 : Preparing ? -1.385 : -1.74;
        Gesture40.Depth=Ray40.Z<-.001 ? FMath::Clamp((Plane40-Eye40.Z)*Wide40/Ray40.Z,70.,104.) : 87.5;
    }
    Gesture40.ZoomHeld=WantZoom;
    BenchZoomAlpha=bReducedMotion ? (WantZoom ? 1.f : 0.f) : FMath::FInterpTo(BenchZoomAlpha,WantZoom ? 1.f : 0.f,Dt,12.f);
    if(!WantZoom && BenchZoomAlpha<.004f) BenchZoomAlpha=0.f;
    const double Advance40=32.5*BenchZoomAlpha;
    auto* LensComp=ViewCamera->GetCameraComponent();
    const float Fov40=FMath::Lerp(BaseFOV,24.f,BenchZoomAlpha);
    const double Tight40=800./FMath::Tan(FMath::DegreesToRadians(.5*Fov40));
    const auto Shift40=[&](double Pixel){return Vectra::Bench39::PivotPan(Pixel,Gesture40.Depth,Advance40,Wide40,Tight40);};
    const FVector ZoomEye=LabCenter+BaseAim.RotateVector({-87.5+Advance40,
        9.722+Shift40(Gesture40.AnchorX),-1.65+Shift40(Gesture40.AnchorY)});
    ViewCamera->SetActorLocationAndRotation(ZoomEye,BaseAim);
    if(LensComp->FieldOfView!=Fov40) LensComp->SetFieldOfView(Fov40);
    LensComp->PostProcessSettings.bOverride_DepthOfFieldFocalDistance = true;
    LensComp->PostProcessSettings.DepthOfFieldFocalDistance = FMath::Lerp(88.f, 55.f, BenchZoomAlpha);
    LensComp->PostProcessSettings.bOverride_DepthOfFieldFstop = true;
    LensComp->PostProcessSettings.DepthOfFieldFstop = FMath::Lerp(Preparing ? 2.8f : 4.2f, 5.6f, BenchZoomAlpha);
}
#include "BenchMotion.inl"

const FLinearColor BenchHover(.064f,.087f,.095f);
const FLinearColor BenchDim(.21f,.27f,.28f);
const auto StrokeBench = [&](float A,float B,float X,float Y,FLinearColor Tint,float Weight=1.5f)
{
    DrawLine(Left+A*Scale,Top+B*Scale,Left+X*Scale,Top+Y*Scale,Tint,Weight*Scale);
};
const auto BenchKey = [&](float X,float Y,float W,const FKey& DefaultKey,const TCHAR* Label,bool Primary=false)
{
    const FString Shortcut=BenchBindings.BenchLabel(DefaultKey);
    const bool Hover = Over(X,Y,W,46);
    if (Primary)
    {
        Round(X-1.f,Y-1.f,W+2.f,48.f,9.f,Hover ? HoverLime : Signal);
        Round(X,Y,W,46.f,8.f,Hover ? HoverLime : Signal);
        Box(X+8.f,Y,W-16.f,1.f,FLinearColor(1.f,1.f,1.f,0.35f));
    }
    else
    {
        Round(X-1.f,Y-1.f,W+2.f,48.f,9.f,Hover ? Signal.CopyWithNewOpacity(0.72f) : GlassEdge);
        Round(X,Y,W,46.f,8.f,Hover ? BenchHover : GlassCard.CopyWithNewOpacity(0.95f));
        Box(X+8.f,Y,W-16.f,1.f,Hover ? Signal.CopyWithNewOpacity(0.75f) : GlassSpec.CopyWithNewOpacity(0.85f));
    }
    const float KeyW = KeyPill(Shortcut,X+10.f,Y+10.f,25.f,Primary,Hover);
    Text(Label,X+KeyW+20.f,Y+13.f,18.f,Primary ? GlassBase : ReadoutWhite,0.f,true,W-KeyW-30.f);
    return ControlClick && Hover;
};

if (!InHand && (BenchKey(903,799,195,EKeys::H,bBenchGuide ? TEXT("Close guide") : TEXT("Field guide")) || Pressed(EKeys::H)))
{
    bBenchGuide=!bBenchGuide; Gesture40={}; Service41={}; bReflowHeatActive=bHadPrevPasteUV=false;
    ShowBenchTool(0,{});
    bPadLatched=bToolHeld=false; ToolCharge=0.f;
    bDragging=false;
    return;
}
if (bBenchGuide)
{
    const bool PowerLead=SampleSpec.PowerWatts>75;
    const int Row=Fitted==0 ? 0 : Fitted==1 ? 1 : Exposed41 ? 2 : Preparing ? 2+Prep[Design] :
        !Complete ? 5 : !Secured ? 6 : !bRigConnected ? 7 : 8;
    const FString Steps[]={
        NeedsStencil() ? TEXT("Sweep the stencil between both stops to print the chip footprints.") : TEXT("Drag the processor onto the square footprint. Follow the corner marks."),
        FString::Printf(TEXT("Fit %d memory packages, %d GB each. Start at M01."),ChipTotal,SampleSpec.PackageGB),
        Exposed41 ? TEXT("Hold the wand on the burnt stage. Release, confirm the quote, then retest.") :
        HandsOn ? TEXT("Release each chip at 215-235 \u00B0C. Final release finishes reflow.") : TEXT("Run the reflow head. Heat melts solder under the chips. Let it cool."),
        TEXT("Centre pads on memory in any order. Aim for 95%. Click a pad to lift it."),
        TEXT("Aim for 90% die coverage. Amber dots show gaps. Tape before applying metal."),
        TEXT("Pull the blue tab off the cooler. Seat the heatsink, then the fan shroud."),
        HandsOn ? TEXT("Drag the driver to any screw. Click the others. Tighten opposite corners in pairs.") : TEXT("Tighten the four captive screws. Start at any corner."),
        PowerLead ? TEXT("Drag or click to seat each lead. Fit the PCIe riser, then auxiliary power.") :
                    TEXT("Seat the PCIe riser. This board gets all its power from the slot."),
        FString::Printf(TEXT("%s opens Relay. %s runs the test. Target %d GB and %s points."),*BenchBindings.BenchLabel(EKeys::SpaceBar),*BenchBindings.RelayLabel(EKeys::SpaceBar),Requested.MemoryGB,*Digits(Sim.RequiredScore()))};
    Round(246,106,1108,652,8,Graphite);
    Readout(TEXT("ASSEMBLY   /   FIELD GUIDE"),286,144,20,Signal);
    Text(FString(UTF8_TO_TCHAR(Sim.Brand().Models[Design]))+TEXT("   ")+GB(SampleSpec.MemoryGB),1310,138,26,White,1,true,450);
    for (int I=0; I<9; ++I)
    {
        const float Y=199+I*49;
        if (Row==I) { Box(275,Y-8,1050,43,SurfaceUI); Box(275,Y-8,3,43,Signal); }
        Readout(FString::Printf(TEXT("%02d"),I+1),296,Y+1,20,Row==I ? Signal : MutedUI);
        Text(Steps[I],353,Y,22,Row==I ? White : MutedUI,0,Row==I,950);
    }
    Box(286,644,1028,1,Hairline);
#include "Guide37.inl"
    UpdateCard();
    return;
}

// The radial index follows the cradle's yaw. Printed orientation values
// also give a precise reading when inspecting a memory pad at an angle.
const float Bearing=FMath::DegreesToRadians(Turn-90.f);
for (int32 I=0; I<24; ++I)
{
    const float A=I*PI/12.f;
    const float U=FMath::Cos(A), V=FMath::Sin(A);
    const float Inner=I%6==0 ? 21.f : 25.f;
    StrokeBench(79+U*Inner,76+V*Inner,79+U*29,76+V*29,I%6==0 ? White : BenchDim);
}
StrokeBench(79,76,79+FMath::Cos(Bearing)*26,76+FMath::Sin(Bearing)*26,Signal,3);
Box(76,73,6,6,Signal);
Text(FString(UTF8_TO_TCHAR(Sim.Brand().Models[Design])),126,42,34,White,0,true,442);
Readout(FString::Printf(TEXT("YAW %+04d   TILT %+03d"),FMath::RoundToInt(Turn),FMath::RoundToInt(Tilt)),
        127,84,18,MutedUI);

// (Camera FOV, precision Right-Click zoom, and DOF are updated above before BenchMotion.inl.)

// (Floating 2D grey smoke blobs removed; liquid-metal spills render directly on the 256x256 die/SMD canvas.)

// Compact 5-stage progress breadcrumb bar at the top of the assembly view:
// PASTE -> CHIPS -> REFLOW -> TIM/PADS -> COOLER
{
    const int32 BreadStage=NeedsStencil() ? 0 :
        (Fitted<=1) ? 1 :
        (Preparing && Prep[Design]==0) ? 2 :
        (Preparing && Prep[Design]>=1) ? 3 : 4;
    const float BX=516.f, BY=44.f, BW=568.f, BH=38.f;
    GlassPanel(BX,BY,BW,BH,Signal,false,false,0.92f);
    Box(BX+8.f,BY,(BW-16.f)*FMath::Clamp((BreadStage+1)/5.f,0.f,1.f),2.f,Signal);
    static const TCHAR* Stages[5]={TEXT("SOLDER"),TEXT("CHIPS"),TEXT("REFLOW"),TEXT("CONTACT"),TEXT("COOLER")};
    const float SegW=BW/5.f;
    for (int32 S=0; S<5; ++S)
    {
        const float SX=BX+S*SegW;
        const bool Done=S<BreadStage || (S==4 && Complete);
        const bool Active=S==BreadStage && !(S==4 && Complete);
        if (Active) Round(SX+4.f,BY+5.f,SegW-8.f,BH-10.f,5.f,GlassWell);
        const FLinearColor Col=Active ? Signal : Done ? ReadoutWhite : GlassMicro;
        Round(SX+12.f,BY+16.f,6.f,6.f,3.f,Done || Active ? Signal : GlassSpec);
        MicroLabel(Stages[S],SX+24.f,BY+13.f,Col,0.f,12.f);
        if (S<4) Readout(TEXT("\u203A"),SX+SegW-7.f,BY+11.f,13.f,GlassSpec,.5f);
    }
}

// Keep the right-hand console narrow and leave the PCB unobstructed.
// Hide locked VRAM capacity padlock buttons so the header stays compact and focused.
const bool Compact=Sim.Starter() && Sim.Tier()==0 && !Complete;
const int32 UnlockedTiers=FMath::Clamp(Sim.Tier()+1,1,3);
const bool ShowTierSelector=!Compact && UnlockedTiers>1;
const float TopCardH=Compact ? 78.f : (ShowTierSelector ? 204.f : 148.f);
const float TopCardBottom=45.f+TopCardH;
if (!Compact)
{
    GlassPanel(1138,45,414,TopCardH,Signal,false,true,0.94f);
    Box(1146,45,68,2,Signal);
    Text(TEXT("Video Memory"),1156,59,19,ReadoutWhite,0,true,185);
    const bool SpecMatch=SampleSpec.MemoryGB==Requested.MemoryGB;
    Readout(SpecMatch ?
            FString::Printf(TEXT("%d / %d GB"),ChipCount*SampleSpec.PackageGB,SampleSpec.MemoryGB) :
            FString::Printf(TEXT("PREVIEW %d GB"),SampleSpec.MemoryGB),
            1534,60,18,
            !SpecMatch ? Swatch(0xF5BE56) : (ChipCount==ChipTotal ? Signal : ReadoutWhite),1);
    const float ChipPitch=378.f/ChipTotal;
    for (int32 I=0; I<ChipTotal; ++I)
    {
        const float X=1156.f+ChipPitch*I;
        Round(X,90,ChipPitch-4,6,2,I<ChipCount ? Signal : GlassBase);
        if (NeedsChip && I==ChipCount)
        {
            Round(X,90,ChipPitch-4,6,2,InHand && Aligned ? White : SocketTint);
            Box(X+2,92,ChipPitch-8,2,GlassBase);
        }
    }
}
else
{
    GlassPanel(1138,45,414,TopCardH,Signal,false,false,0.94f);
    Box(1146,45,62,2,Signal);
    MicroLabel(TEXT("VIDEO MEMORY"),1156,57,GlassMicro,0.f,11.5f);
    Readout(FString::Printf(TEXT("%d / %d GB"),ChipCount*SampleSpec.PackageGB,SampleSpec.MemoryGB),1156,74,19,ReadoutWhite);
    Readout(Digits(SampleSpec.PowerWatts)+TEXT(" W"),1534,74,18,GlassMicro,1);
    SegBar(1156,104,378,6,ChipTotal,float(ChipCount)/float(FMath::Max(1,ChipTotal)),Signal);
}
const FKey MemoryKeys[] = { EKeys::One, EKeys::Two, EKeys::Three };
int32 Chosen = INDEX_NONE;
if (ShowTierSelector)
{
    const float Gap=8.f;
    const float BtnW=(378.f-Gap*(UnlockedTiers-1))/float(UnlockedTiers);
    for (int32 I=0; I<UnlockedTiers; ++I)
    {
        const float X=1156.f+I*(BtnW+Gap);
        const bool Active=Design==I;
        const bool Hot=Over(X,106,BtnW,38);
        Round(X,106,BtnW,38,6,Active ? Signal : (Hot ? BenchHover : GlassWell));
        if (!Active) Box(X+6.f,106,BtnW-12.f,1.f,GlassSpec.CopyWithNewOpacity(0.55f));
        const float KW=KeyPill(FString::FromInt(I+1),X+8.f,114.f,20.f,Active,Hot);
        Text(GB(Sim.BoardAt(I).MemoryGB),X+KW+16.f,116.f,17.f,Active ? GlassBase : ReadoutWhite,0.f,true);
        if (Sim.WasTested(I))
        {
            const FLinearColor TickColor=Active ? GlassBase : Signal;
            StrokeBench(X+BtnW-22,126,X+BtnW-18,130,TickColor,2);
            StrokeBench(X+BtnW-18,130,X+BtnW-10,120,TickColor,2);
        }
        if (!Reflowing && !Securing && !Active && ((Hot && ControlClick) || Pressed(MemoryKeys[I]))) Chosen=I;
    }
}
if (!Compact)
{
    const float WellY=ShowTierSelector ? 154.f : 108.f;
    MetricWell(1154,WellY,382,54,6.f);
    if (Testing)
    {
        Text(TEXT("Switching designs stops this test."),1168,WellY+17,17,Signal,0,true,354);
    }
    else
    {
        MicroLabel(TEXT("POWER"),1170,WellY+9,GlassMicro,0.f,11.5f);
        MicroLabel(TEXT("BOOST"),1345,WellY+9,GlassMicro,.5f,11.5f);
        MicroLabel(TEXT("IN TRAY"),1520,WellY+9,GlassMicro,1.f,11.5f);
        Readout(Digits(SampleSpec.PowerWatts)+TEXT(" W"),1170,WellY+28,19,ReadoutWhite);
        Readout(Digits(SampleSpec.BoostMHz)+TEXT(" MHz"),1345,WellY+28,19,ReadoutWhite,.5f);
        Readout(Digits(Sim.CartCount(2)-ChipCount),1520,WellY+28,19,ReadoutWhite,1);
    }
}

bool Attach=false, Run=false, SaveReference=false, Recall=false, bPeeledFilmThisFrame=false;
#include "BenchTools.inl"
// Rehearse one gesture over the real contact. Never intercept a pick or draw over precision work.
if (bGuided36 && Compact && Fitted<2 && !GuestMat() && !bBenchGuide && !bDragging &&
    !InHand && !bToolHeld && !bBenchKeyTool && BenchZoomAlpha<.02f && !Click)
{
    const FVector2D Socket36=OnGlass(Seat);
    const double Phase36=bReducedMotion ? .64 : FMath::Fmod(double(Clock),2.6)/2.6;
    const auto Tint36=Signal.CopyWithNewOpacity(bReducedMotion ? .74f :
        .35f+.5f*float(FMath::Sin(Phase36*UE_DOUBLE_PI)));
    if (!StencilNow)
    {
        const FVector2D Tray36=MatSlot(Fitted,ChipCount);
        const FVector2D Path36=Socket36-Tray36;
        const FVector2D Toward36=Path36.GetSafeNormal();
        const FVector2D Across36(-Toward36.Y,Toward36.X);
        const double Sweep36=FMath::SmoothStep(0.,.86,Phase36);
        const FVector2D Tip36=Tray36+Path36*(.15+.76*Sweep36);
        for (int Side36 : {-1,1})
        {
            const FVector2D Tail36=Tip36-Toward36*10.+Across36*(6.*Side36);
            StrokeBench(Tail36.X,Tail36.Y,Tip36.X,Tip36.Y,Tint36,2.4f);
        }
    }
}
if (Exposed41)
{
#include "BenchService41.inl"
}
else if (StencilNow)
{
    Round(1094,738,454,51,5,Graphite);
    Text(TEXT("Drag between stops   /   Hold ")+ToolCaption+TEXT(" for assist"),1110,752,19,White,0,true,417);
}
else if (Preparing)
{
    CurrentAssemblyDefects(Design);
    const int Step=Prep[Design];
    bool TouchBoard=false;
    const TCHAR* Names[]={TEXT("Hot-Air Reflow"),TEXT("Memory Pads"),TEXT("Die contact")};
    const TCHAR* Actions[]={TEXT("Sweep Wand"),TEXT("Seat Pad"),TEXT("Paint Die")};
    // Decluttered dark-glass Assembly Step Card (only Step badge + Title, Hero Metric + Segmented Bar, Action Bar).
    const float PulseAlpha=FMath::Clamp(1.f-float((Clock-OptimalStepPulseAt)/0.85),0.f,1.f);
    const float CardY=TopCardBottom+12.f;
    const float CardH=(Step==2) ? 352.f : (Step==0 ? 298.f : 276.f);
    ToolBarY=CardY+CardH-102.f;
    bToolBarShowGuide=true;
    GlassPanel(1138,CardY,414,CardH,PulseAlpha>0.f ? HoverLime : Signal,true,true,0.95f);
    if (PulseAlpha>0.f) Round(1140,CardY+2.f,410,42.f,6.f,Signal.CopyWithNewOpacity(0.16f*PulseAlpha));
    // 1. Compact step badge (STEP X / 3) + clean geometric title
    Text(Names[Step],1156,CardY+16.f,20.f,ReadoutWhite,0.f,true,260.f);
    Round(1446,CardY+13.f,90.f,24.f,5.f,GlassWell);
    MicroLabel(FString::Printf(TEXT("STEP %d / 3"),Step+1),1491.f,CardY+19.f,Signal,.5f,11.5f);
    Box(1154,CardY+46.f,382,1.f,GlassSpec.CopyWithNewOpacity(0.55f));
    const float Phase=Reflowing ? FMath::Clamp(1.f-float((ReflowUntil-Sim.ElapsedSeconds())/ReflowSeconds),0.f,1.f) : Step>0 ? 1.f : 0.f;
    const auto FilmPoint=[&](FVector2D UV)
    {
        return OnGlass(FVector((UV.X-.5)*5.6,(UV.Y-.5)*5.6,-1.385));
    };
    FVector2D SpillUV=FVector2D::ZeroVector;
    bool HasSpillSite=false;
#include "BenchRework.inl"
    #include "BenchContact39.inl"
    int32 Nozzle40=INDEX_NONE;
    if(Step==0 && HandsOn && Mouse && !bBenchKeyTool && MX>0 && MX<1085 && MY>85 && MY<790)
    {
        // Measure on each package face, including the two sideways banks.
        const auto Ray40=Inspection.InverseTransformVector(ViewRay(FVector2D(MX,MY)));
        if(Ray40.Z<-.001 && LocalEye.Z>-1.37)
        {
            for(int32 Site40=0;Site40<=ChipCount;++Site40)
            {
                if(RepairSlot>=0 && Site40!=RepairSlot) continue;
                const double Height40=Site40==0 ? -1.385 : -1.474;
                const FVector Delta40=LocalEye+Ray40*((Height40-LocalEye.Z)/Ray40.Z)-
                    (Site40 ? MemoryPad(Site40-1) : FVector::ZeroVector);
                if(Vectra::Bench39::OnJoint(Site40,Delta40.X,Delta40.Y)) { Nozzle40=Site40; break; }
            }
        }
    }
    const auto HeatColor40=[&](float C)
    {
        const auto Band=Vectra::Bench39::Joint(C);
        return Band==Vectra::Bench39::EHeat::Scorched ? FaultRed :
            Band==Vectra::Bench39::EHeat::High ? WarnAmber :
            Band==Vectra::Bench39::EHeat::Target ? Signal : ReadoutWhite;
    };
    // Draw after the active nozzle has advanced so meter and badge agree
    // on the exact frame of a threshold crossing or a keyboard handoff.
    const auto DrawHeat40=[&](int32 Aimed40)
    {
        // Per-chip Hot-Air Reflow across GPU die (0) AND each installed VRAM chip (1..ChipCount).
        const int32 TotalChips=1+ChipCount;
        Vectra::Bench39::FHeatCount50 Joints50;
        float PeakChipTemp=25.f;
        for (int32 J=0; J<TotalChips; ++J)
        {
            const float CT=Reflowing ? (25.f+202.f*FMath::Sin(FMath::Clamp(Phase*1.25f,0.f,1.f)*PI*.5f)) : FMath::Max(25.f,ChipReflowTempC[Design][J]);
            PeakChipTemp=FMath::Max(PeakChipTemp,CT);
            const auto Grade39=Vectra::Bench39::Joint(CT);
            const bool ChipDone=Grade39==Vectra::Bench39::EHeat::Target || Grade39==Vectra::Bench39::EHeat::High;
            const bool ChipScorch=Grade39==Vectra::Bench39::EHeat::Scorched;
            Joints50.Read(CT);
            const float Sheen=FMath::Clamp((CT-165.f)/55.f,0.f,1.f);
            const FLinearColor JointCol=ChipScorch ? FaultRed : FMath::Lerp(Swatch(0x525A61),Swatch(0xF0F8FF),Sheen);
            const FVector Package=(J==0 ? FVector::ZeroVector : MemoryPad(J-1))+FVector(0.,0.,J==0 ? -1.385 : -1.474);
            const double HX=Vectra::Bench39::JointHalfX(J), HY=Vectra::Bench39::JointHalfY(J);
            const auto JP=OnGlass(Package);
            float TopEdge=float(JP.Y);
            for(double SX:{-1.,1.}) for(double SY:{-1.,1.})
            {
                const auto P=OnGlass(Package+FVector(HX*SX,HY*SY,0.));
                const auto U=OnGlass(Package+FVector(HX*SX*.63,HY*SY,0.));
                const auto V=OnGlass(Package+FVector(HX*SX,HY*SY*.63,0.));
                TopEdge=FMath::Min(TopEdge,float(P.Y));
                const auto Tint=Grade39==Vectra::Bench39::EHeat::High ? WarnAmber : ChipDone ? Signal : JointCol;
                StrokeBench(P.X,P.Y,U.X,U.Y,Tint,1.85f);
                StrokeBench(P.X,P.Y,V.X,V.Y,Tint,1.85f);
            }
            if(CT>50.f && !Reflowing)
                Readout(FString::Printf(TEXT("P%d\u00B0"),Vectra::Bench39::DisplayC40(CT)),JP.X,TopEdge-14.f,12.f,ChipScorch ? FaultRed : ChipDone && CT<=235.f ? Signal : WarnAmber,.5f);
        }
        const int32 Focus40=Aimed40>=0 ? Aimed40 : RepairSlot>=0 ? RepairSlot :
            (Gesture40.LastJoint>=0 && Gesture40.LastJoint<TotalChips ? Gesture40.LastJoint : 0);
        const float SiteTemp=Reflowing ? PeakChipTemp : FMath::Max(25.f,ChipReflowTempC[Design][Focus40]);
        const float DispTemp=Reflowing ? PeakChipTemp : FMath::Max(25.f,Gesture40.Live[Focus40]);
        const FString FocusID40=Focus40 ? FString::Printf(TEXT("M%02d"),Focus40) : FString(TEXT("GPU"));
        const FLinearColor TempCol=HeatColor40(DispTemp);
        const float WY=CardY+58.f;
        MetricWell(1154,WY,382,126,6.f);
        const bool Clear46=HandsOn && bToolHeld && !bBenchKeyTool && Aimed40<0;
        MicroLabel(FocusID40+(Clear46 ? TEXT("   /   HEAT OFF") : bBenchKeyTool ? TEXT("   /   ASSISTED") :
            TEXT("   LIVE   /   AIM 215-235 \u00B0C")),1168,WY+12,Clear46 ? WarnAmber : GlassMicro,0.f,11.f);
        MicroLabel(Joints50.Burnt ?
            FString::Printf(TEXT("%d SET  %d COLD  %d BURNT"),Joints50.Set,Joints50.Cold,Joints50.Burnt) :
            FString::Printf(TEXT("%d / %d SET"),Joints50.Set,TotalChips),1522,WY+12,
            Joints50.Burnt ? FaultRed : Joints50.Set==TotalChips ? Signal : TempCol,1.f,11.5f);
        HeroNum(FString::Printf(TEXT("%d \u00B0C"),Vectra::Bench39::DisplayC40(DispTemp)),1168,WY+30,40.f,TempCol);
        const auto PeakColor40=SiteTemp>250.f ? FaultRed : SiteTemp>235.f ? WarnAmber : SiteTemp>=215.f ? Signal : GlassMicro;
        Readout(FString::Printf(TEXT("PEAK  %d\u00B0C"),Vectra::Bench39::DisplayC40(SiteTemp)),1521,WY+40,19,PeakColor40,1.f);
        MicroLabel(SiteTemp>250.f ? TEXT("SCORCHED") : SiteTemp>235.f ? TEXT("ABOVE TARGET") :
            SiteTemp>=215.f ? TEXT("JOINT SET") : TEXT("NOT SET"),1521,WY+63,PeakColor40,1.f,11.f);
        const float GX=1168.f, GY=WY+84.f, GW=354.f, GH=12.f;
        const auto TempX=[&](float C){ return GX+GW*FMath::Clamp((C-25.f)/250.f,0.f,1.f); };
        Round(GX,GY,GW,GH,3.f,GlassBase);
        Box(TempX(215.f),GY-2.f,TempX(235.f)-TempX(215.f),GH+4.f,Signal.CopyWithNewOpacity(.32f));
        Box(TempX(215.f),GY-3.f,2.f,GH+6.f,Signal);
        Box(TempX(235.f),GY-3.f,2.f,GH+6.f,Signal);
        Box(TempX(250.f),GY,GX+GW-TempX(250.f),GH,FaultRed.CopyWithNewOpacity(.35f));
        Box(TempX(250.f),GY-3.f,2.f,GH+6.f,FaultRed);
        Round(GX,GY+2.f,FMath::Max(0.f,TempX(DispTemp)-GX),GH-4.f,2.f,TempCol);
        Box(TempX(SiteTemp)-1.25f,GY-5.f,2.5f,GH+10.f,PeakColor40);
        MicroLabel(TEXT("25\u00B0"),GX,GY+18.f,GlassMicro,0.f,10.5f);
        MicroLabel(TEXT("215\u00B0"),TempX(215.f),GY+18.f,Signal,.5f,10.5f);
        MicroLabel(TEXT("250\u00B0"),TempX(250.f),GY+18.f,FaultRed,.5f,10.5f);
        MicroLabel(TEXT("275\u00B0"),GX+GW,GY+18.f,GlassMicro,1.f,10.5f);
    };
    const bool ManualHeat40=Step==0 && !Reflowing && (!bAutomated || RepairSlot>=0) && !GuestMat();
    if (Step==0)
    {
        if(!ManualHeat40) DrawHeat40(Nozzle40);
    }
    else if (Step==1)
    {
        for (int I=0; I<ChipCount; ++I)
        {
            const auto P=OnGlass(MemoryPad(I)+FVector(0.,0.,-1.4));
            const float Half=13.f;
            if (HandsOn && PlacedPads[Design].Has(I)) continue;
            if (!HandsOn && ControlClick && Over(P.X-28,P.Y-28,56,56)) TouchBoard=true;
            StrokeBench(P.X-Half,P.Y,P.X+Half,P.Y,Signal,2);
            StrokeBench(P.X,P.Y-Half,P.X,P.Y+Half,Signal,2);
        }
        const float LiveCov=PadAlignCount[Design]>0 ? (PadAlignSum[Design]/float(FMath::Max(1,ChipCount))) : 0.f;
        const uint8 MisCount=AssemblyDefects[Design].MisalignedVramPads;
        const float WY=CardY+58.f;
        MetricWell(1154,WY,382,104,6.f);
        MicroLabel(FString::Printf(TEXT("%d / %d PADS"),PlacedPads[Design].Count(),ChipCount),1168,WY+12,Signal,0.f,12.f);
        if (MisCount>0) MicroLabel(FString::Printf(TEXT("%d OVERHANG"),int32(MisCount)),1522,WY+12,WarnAmber,1.f,11.5f);
        else MicroLabel(TEXT("VRAM COVERAGE"),1522,WY+12,GlassMicro,1.f,11.f);
        HeroNum(FString::Printf(TEXT("%.0f%%"),LiveCov),1168,WY+30,40.f,MisCount>0 ? WarnAmber : Signal);
        SegBar(1168,WY+82,354,8,FMath::Max(2,ChipCount),float(PlacedPads[Design].Count())/float(FMath::Max(1,ChipCount)),MisCount>0 ? WarnAmber : Signal);
    }
    else
    {
        // Step 2: GPU TIM / Liquid Metal selector + Barrier Tape toggle + Hero Die Coverage well
        auto& Def=AssemblyDefects[Design];
        const bool PasteSel=!Def.bUseLiquidMetal;
        const bool LmSel=Def.bUseLiquidMetal;
        const float SelY=CardY+56.f;
        const bool PasteBtnHot=!GuestMat() && Over(1154,SelY,186,32);
        const bool MetalKit=Sim.BuildSpec().Interface==2;
        const bool LmBtnHot=MetalKit && !GuestMat() && Over(1348,SelY,188,32);
        Round(1154,SelY,186,32,5,PasteSel ? Signal : (PasteBtnHot ? BenchHover : GlassWell));
        MicroLabel(Sim.BuildSpec().Interface==1 ? TEXT("PRO PASTE") : TEXT("STD PASTE"),1247,SelY+10,PasteSel ? GlassBase : ReadoutWhite,.5f,12.f);
        Round(1348,SelY,188,32,5,LmSel ? FLinearColor(.68f,.84f,.96f,1.f) : (LmBtnHot ? BenchHover : GlassWell));
        MicroLabel(MetalKit ? TEXT("LIQUID METAL") : TEXT("METAL / ORDER IN FOUNDRY"),1442,SelY+10,LmSel ? GlassBase : ReadoutWhite,.5f,11.5f);
        if (ControlClick && PasteBtnHot && (Def.bUseLiquidMetal || bAlcoholEraser))
        {
            Def.bUseLiquidMetal=false;
            bAlcoholEraser=bHadPrevPasteUV=false;
            ToolCharge=0.f;
            Cue(Vectra::UiAdjust);
        }
        if (ControlClick && LmBtnHot && (!Def.bUseLiquidMetal || bAlcoholEraser))
        {
            Def.bUseLiquidMetal=true;
            bAlcoholEraser=bHadPrevPasteUV=false;
            ToolCharge=0.f;
            Cue(Vectra::UiAdjust);
        }
        const float TapeY=SelY+38.f;
        if(!MetalKit && Mouse && Over(1348,SelY,188,32))
        {
            Round(744,SelY,381,50,4,GlassBase);
            Text(TEXT("Blueprint > Contact > Liquid metal"),756,SelY+6,16,ReadoutWhite,0,true,359);
            Text(TEXT("Choose before checkout. This kit uses paste."),756,SelY+27,14,GlassMicro,0,false,359);
        }
        const bool TapeHot=!GuestMat() && Over(1154,TapeY,186,32);
        const bool CleanHot=!GuestMat() && Over(1348,TapeY,188,32);
        Round(1154,TapeY,186,32,5,Def.bBarrierTapeApplied ? FLinearColor(.22f,.18f,.06f,1.f) : (TapeHot ? BenchHover : GlassWell));
        const float TapeKW=KeyPill(BenchBindings.BenchLabel(EKeys::B),1162,TapeY+5,21.f,false,TapeHot);
        Text(Def.bBarrierTapeApplied ? TEXT("Tape: ON") : TEXT("Barrier Tape"),
             1168+TapeKW,TapeY+7,14.f,Def.bBarrierTapeApplied ? WarnAmber : GlassMicro,0.f,Def.bBarrierTapeApplied,136.f);
        Round(1348,TapeY,188,32,5,bAlcoholEraser ? FLinearColor(.10f,.28f,.36f,1.f) : (CleanHot ? BenchHover : GlassWell));
        const float CleanKW=KeyPill(BenchBindings.BenchLabel(EKeys::C),1356,TapeY+5,21.f,false,CleanHot);
        Text(bAlcoholEraser ? TEXT("Alcohol Swab ON") : TEXT("Clean Die"),
             1362+CleanKW,TapeY+7,14.f,bAlcoholEraser ? FLinearColor(.52f,.94f,1.f) : GlassMicro,0.f,bAlcoholEraser,138.f);
        if (!GuestMat() && ((ControlClick && TapeHot) || Pressed(EKeys::B)))
        {
            if(Def.bLiquidMetalShort)
            {
                ShowToast(TEXT("Swab the exposed contacts before applying tape."),3.f);
                return;
            }
            Def.bBarrierTapeApplied=!Def.bBarrierTapeApplied;
            RecomputePasteStats(Design);
            if (Def.bLiquidMetalShort)
                SetCraftStep(Vectra::Craft::Contact,false,TEXT("Spill / clean die"),OnGlass(FVector::ZeroVector),true);
            else Cue(Vectra::UiAdjust);
        }
        if (!GuestMat() && ((ControlClick && CleanHot) || Pressed(EKeys::C)))
        {
            bAlcoholEraser=!bAlcoholEraser;
            bHadPrevPasteUV=false;
            ToolCharge=0.f;
            Cue(Vectra::UiAdjust);
        }
        const int32 DieCovPct=FMath::FloorToInt(FMath::Clamp(Def.ThermalPasteCoverage,0.f,1.f)*100.f);
        const float WY=TapeY+40.f;
        MetricWell(1154,WY,382,102,6.f);
        MicroLabel(bAlcoholEraser ? TEXT("ALCOHOL SWAB") : TEXT("DIE   /   AIM 90%"),1168,WY+12,
            bAlcoholEraser ? FLinearColor(.52f,.94f,1.f) : GlassMicro,0.f,11.5f);
        if (Def.bLiquidMetalShort) MicroLabel(bAlcoholEraser ? TEXT("HOLD ")+ToolCaption : BenchBindings.BenchLabel(EKeys::C)+TEXT("  SWAB SPILL"),1522,WY+12,FaultRed,1.f,11.5f);
        HeroNum(FString::Printf(TEXT("%d%%"),DieCovPct),1168,WY+28,40.f,Def.bLiquidMetalShort ? FaultRed : (Def.ThermalPasteCoverage>=.90f ? Signal : ReadoutWhite));
        SegBar(1168,WY+80,354,8,8,DieCovPct/100.f,Def.bLiquidMetalShort ? FaultRed : (Def.bUseLiquidMetal ? FLinearColor(.78f,.90f,1.f) : Signal));

#include "BenchFilmGuide.inl"
    }

    // Helper to finalize per-chip Hot-Air Reflow across GPU die + all installed VRAM chips.
    const FVector2D CraftDie=OnGlass(FVector(0.,0.,-1.37));
    const auto CommitSkillReflow=[&]()
    {
        auto& Def=AssemblyDefects[Design];
        const int32 TotalChips=1+ChipCount;
        float MinChipT=999.f, MaxChipT=25.f;
        int32 ColdCount=0;
        const unsigned Untouched52=Solo52 ? Vectra::FJointPlan52::Untouched(Def.EffectiveColdMask(),RepairSlot) : 0u;
        Def.ColdMask=0;
        BenchRepairSlot[Design]=0;
        for (int32 J=0; J<TotalChips; ++J)
        {
            const float CT=FMath::Max(25.f,ChipReflowTempC[Design][J]);
            MinChipT=FMath::Min(MinChipT,CT);
            MaxChipT=FMath::Max(MaxChipT,CT);
            if (CT<215.f || (Untouched52&(1u<<J))) { ++ColdCount; Def.ColdMask|=uint16(1u<<J); }
        }
        Def.PeakReflowTempC=MaxChipT;
        Def.TotalVramChips=uint8_t(ChipCount);
        if (MaxChipT>250.f)
        {
            Def.bColdSolderJoint=(ColdCount>0);
            Def.bBoardScorch=true;
            if (!bReflowScorchTriggered && RepairSlot<0)
            {
                SiliconQuality[Design]=FounderProfile.AfterScorch(CurrentSiliconQuality(Design));
                bReflowScorchTriggered=true;
            }
            SetCraftStep(Vectra::Craft::Joints,false,TEXT("Heat damage"),CraftDie,true);
            ShowToast(FString::Printf(TEXT("%d \u00B0C peak. Click a ! to repair the joint. Silicon wear remains."),Vectra::Bench39::DisplayC40(MaxChipT)),4.4f);
        }
        else if (ColdCount>0)
        {
            Def.bColdSolderJoint=true;
            Def.bBoardScorch=false;
            SetCraftStep(Vectra::Craft::Joints,false,TEXT("Cold joint"),CraftDie,true);
            ShowToast((Def.ColdMask&1u) ? FString(TEXT("GPU joint open. Select its ! before power-on.")) :
                FString::Printf(TEXT("M%02d offline. %d GB unavailable until reworked."),Def.FirstColdBank(),ColdCount*SampleSpec.PackageGB),4.4f);
        }
        else
        {
            Def.bColdSolderJoint=false;
            Def.bBoardScorch=false;
            const bool InRange=MinChipT>=215.f && MaxChipT<=235.f;
            if(InRange) OptimalStepPulseAt=Clock;
            SetCraftStep(Vectra::Craft::Joints,InRange,InRange ? TEXT("Clean reflow") : TEXT("Above target"),CraftDie,!InRange);
            if(InRange && RepairSlot>=0 && Solo52)
                ShowToast(RepairSlot ? FString::Printf(TEXT("M%02d reworked. Refit its pad and check memory in Relay."),RepairSlot) :
                    FString(TEXT("GPU reworked. Check die coverage before fitting the cooler.")),3.2f);
        }
        Prep[Design]=HandsOn && ChipCount>0 && PlacedPads[Design].Count()==ChipCount ? 2 : 1;
        bReflowHeatActive=false;
        bReflowScorchTriggered=false;
        Cooling37=Clock;
        ReflowLiveTempC=25.f;
        bToolHeld=false;
        ToolCharge=0.f;
        UpdateCard();
        ShowBenchTool(0,{});
    };

    if(Step!=0 && Clock>=Cooling37 && Clock-Cooling37<.48)
    {
        const float Fraction=float(Clock-Cooling37)/.48f;
        const bool Rework40=AssemblyDefects[Design].bBoardScorch || AssemblyDefects[Design].bColdSolderJoint;
        Text(Rework40 ? TEXT("Cooling  /  Check marked joints") : TEXT("Reflow complete  /  Cooling"),
            1154,ToolBarY+8.f,17,Rework40 ? WarnAmber : ReadoutWhite,0,true);
        SegBar(1154,ToolBarY+34.f,382,6,12,Fraction,Rework40 ? WarnAmber : Signal);
        UpdateCard(); ShowBenchTool(0,{});
        return;
    }
    if (Reflowing)
    {
        const TCHAR* PhaseText=Phase<.26f ? TEXT("Preheating") : Phase<.52f ? TEXT("Soaking") :
            Phase<.75f ? TEXT("Reflowing solder") : TEXT("Cooling");
        Text(PhaseText,1158,ToolBarY+10.f,20,Signal,0,true);
        Readout(FString::Printf(TEXT("%d%%"),int32(Phase*100.f)),1530,ToolBarY+10.f,20,ReadoutWhite,1);
    }
    else if (ManualHeat40)
    {
        // Per-chip Hot-Air Reflow wand following cursor over GPU die AND each VRAM module.
        const auto TargetPoint=OnGlass(FVector(0.,0.,-1.385));
        const int32 TotalChips=1+ChipCount;
        bool HeatingNow=false;
        int32 AimedChip=INDEX_NONE;
        if (HandsOn)
        {
            const bool Hot=PickupBay(1,bBenchKeyTool ? TEXT("Assisted sweep") : TEXT("Assist sweep"),
                bToolHeld ? CancelCaption : TEXT("HOLD ")+ToolCaption);
            BeginStroke(Hot && ControlClick);
            if (bBenchKeyTool)
            {
                AimedChip=INDEX_NONE;
                for (int32 J=0; J<TotalChips; ++J) if ((RepairSlot<0 || J==RepairSlot) && ChipReflowTempC[Design][J]<224.f) { AimedChip=J; break; }
            }
            else AimedChip=Nozzle40;
            if(RepairSlot>=0 && AimedChip!=RepairSlot) AimedChip=INDEX_NONE;
            int32 ReticleChip=AimedChip>=0 ? AimedChip : RepairSlot;
            if(ReticleChip<0)
                for(int32 J=0;J<TotalChips;++J)
                    if(ChipReflowTempC[Design][J]<215.f) { ReticleChip=J; break; }
            const auto AimPt=ReticleChip>0 ? OnGlass(MemoryPad(ReticleChip-1)+FVector(0.,0.,-1.474)) : TargetPoint;
            const auto Tint=bToolHeld && AimedChip!=INDEX_NONE ? White : StudioLime;
            if(!bToolHeld || AimedChip!=INDEX_NONE)
            for(int A : {-1,1}) for(int B : {-1,1})
            {
                const float X=AimPt.X+A*22, Y=AimPt.Y+B*22;
                StrokeBench(X,Y,X-A*9,Y,Tint,2);
                StrokeBench(X,Y,X,Y-B*9,Tint,2);
            }
            if (bToolHeld)
            {
                // Release stops heat. The wand stays ready for the next site.
                PickupPoint=bBenchKeyTool ? AimPt : FVector2D(MX,MY);
                HeatingNow=(bBenchKeyTool || ToolDown) && AimedChip!=INDEX_NONE;
                if(!bBenchKeyTool && Mouse && MX<1085 && MY>85 && MY<790)
                {
                    const auto TipTint46=AimedChip<0 ? WarnAmber : HeatingNow ? White : StudioLime;
                    for(float S46 : {-1.f,1.f})
                    {
                        StrokeBench(MX+4*S46,MY,MX+11*S46,MY,TipTint46,2.f);
                        StrokeBench(MX,MY+4*S46,MX,MY+11*S46,TipTint46,2.f);
                    }
                    if(AimedChip<0 && ToolDown)
                        MicroLabel(TEXT("OFF CHIP   /   HEAT OFF"),FMath::Clamp(MX,132.f,961.f),
                            FMath::Clamp(MY+28.f,123.f,751.f),WarnAmber,.5f,12.f);
                }
            }
        }
        else
        {
            const bool BtnHot=Over(1154,ToolBarY,382,44);
            const bool HoldKey=PlayerOwner && PlayerOwner->IsInputKeyDown(BenchBindings.Bench(EKeys::F));
            const bool HoldBtn=BtnHot && ToolDown;
            Round(1154,ToolBarY,382,44,6,(HoldKey || HoldBtn) ? HoverLime : (BtnHot ? HoverLime : Signal));
            const float KW=KeyPill(BenchBindings.BenchLabel(EKeys::F),1164,ToolBarY+10,24.f,true,HoldKey || HoldBtn);
            Text(TEXT("Hold to Sweep Wand"),1174+KW,ToolBarY+13,17,GlassBase,0,true,260);
            HeatingNow=HoldKey || HoldBtn;
            if (HeatingNow)
            {
                AimedChip=INDEX_NONE;
                for (int32 J=0; J<TotalChips; ++J) if ((RepairSlot<0 || J==RepairSlot) && ChipReflowTempC[Design][J]<224.f) { AimedChip=J; break; }
            }
        }

        if (HeatingNow && AimedChip!=INDEX_NONE)
        {
            if (!bReflowHeatActive && !bMuted) Vectra::PlayReflow(GetWorld(),LabCenter,Home.Contacts);
            bReflowHeatActive=true;
            float& CT=ChipReflowTempC[Design][AimedChip];
            if (CT<25.f) CT=25.f;
            const bool WasCold39=CT<215.f;
            ReflowLiveTempC=Gesture40.Heat(AimedChip,Dt,CT);
            DrawHeat40(AimedChip);
            const Vectra::Bench39::FHeatReading40 Reading40{ReflowLiveTempC,CT};
            if(WasCold39 && CT>=215.f && HandsOn && !bBenchKeyTool)
                Cue(Vectra::UiAdjust);
            ToolCharge=FMath::Clamp((Reading40.Live-25.f)/210.f,0.f,1.f);
            // Warm orange-red heat shimmer & faint rising flux-smoke wisps while heating!
            const auto ChipPt=AimedChip>0 ? OnGlass(MemoryPad(AimedChip-1)+FVector(0.,0.,-1.474)) : TargetPoint;
            const FVector2D BadgeAt=(bBenchKeyTool || !HandsOn) ? ChipPt : FVector2D(MX,MY);
            if (!bReducedMotion && Reading40.ShowFlux())
            {
                const float HeatVis=FMath::Clamp((Reading40.Live-110.f)/125.f,0.f,1.f);
                const float WaveT=float(FMath::Fmod(Clock*2.4,1.0));
                for (int32 Wisp=0; Wisp<4; ++Wisp)
                {
                    const float WT=FMath::Frac(WaveT+Wisp*.25f);
                    const float WX=BadgeAt.X+FMath::Sin(float(Clock*3.5)+Wisp*1.7f)*(8.f+WT*18.f);
                    const float WY=BadgeAt.Y-6.f-WT*42.f;
                    const float WR=5.f+WT*10.f;
                    Round(WX-WR,WY-WR*.6f,WR*2.f,WR*1.2f,WR*.6f,FLinearColor(.78f,.84f,.90f,(1.f-WT)*0.16f*HeatVis));
                }
                const float HaloR=18.f+6.f*FMath::Sin(float(Clock*14.0));
                Round(BadgeAt.X-HaloR,BadgeAt.Y-HaloR,HaloR*2.f,HaloR*2.f,HaloR,FLinearColor(1.f,.38f,.06f,0.12f*HeatVis));
            }
            const bool Scorched=CT>250.f;
            const FLinearColor BadgeCol=HeatColor40(Reading40.Live);
            const FString PackageID39=AimedChip ? FString::Printf(TEXT("M%02d"),AimedChip) : FString(TEXT("GPU"));
            using EHeatCue40=Vectra::Bench39::EHeatCue40;
            const TCHAR* HeatHint39=TEXT("HEAT");
            switch(Reading40.Cue())
            {
                case EHeatCue40::Warm: break;
                case EHeatCue40::Set: HeatHint39=TEXT("SET"); break;
                case EHeatCue40::Release: HeatHint39=bBenchKeyTool || !HandsOn ? TEXT("SET") : TEXT("RELEASE"); break;
                case EHeatCue40::Lift: HeatHint39=TEXT("LIFT"); break;
                case EHeatCue40::Burnt: HeatHint39=TEXT("BURNT"); break;
                case EHeatCue40::Repair: HeatHint39=TEXT("REWORK"); break;
            }
            Round(BadgeAt.X-79,BadgeAt.Y+36,158,26,4,Graphite);
            Readout(FString::Printf(TEXT("%s   %d\u00B0   %s"),*PackageID39,Vectra::Bench39::DisplayC40(Reading40.Live),HeatHint39),
                BadgeAt.X,BadgeAt.Y+42,14,BadgeCol,.5f);
            if (Scorched && !bReflowScorchTriggered)
            {
                bReflowScorchTriggered=true;
                AssemblyDefects[Design].bBoardScorch=true;
                SiliconQuality[Design]=FounderProfile.AfterScorch(CurrentSiliconQuality(Design));
                SetCraftStep(Vectra::Craft::Joints,false,TEXT("Heat damage"),CraftDie,true);
                ShowToast(PackageID39+TEXT(" scorched. Lift the wand. Rework restores the joint, but wear remains."),3.4f);
            }
        }
        else
        {
            bReflowHeatActive=false;
            float Idle40=25.f;
            ReflowLiveTempC=Gesture40.Heat(INDEX_NONE,Dt,Idle40);
            ToolCharge=0.f;
            DrawHeat40(AimedChip);
        }

        Vectra::Bench39::FHeatCount50 Sweep50;
        int32 HeatedAny=0;
        for (int32 J=0; J<TotalChips; ++J)
        {
            Sweep50.Read(ChipReflowTempC[Design][J]);
            if (ChipReflowTempC[Design][J]>=70.f) ++HeatedAny;
        }
        const bool Ready40=Sweep50.Releasable() || (RepairSlot>=0 && ChipReflowTempC[Design][RepairSlot]>=215.f);
        // A sweep that passes through empty space is still a held gesture.
        // Finish only after lifting, or when the accessible sweep ends.
        if(Vectra::Bench39::FinishHeat40(Ready40,HeatingNow,ToolDown,bBenchKeyTool))
        {
            CommitSkillReflow();
            return;
        }
        if(bBenchKeyTool)
            Text(TEXT("Assisted sweep   /   Release to pause"),1345,ToolBarY+60.f,15,GlassMicro,.5f,true,360);
        else if (HeatedAny>0)
        {
            const float EarlyY=ToolBarY+52.f;
            const bool DoneHot=Over(1154,EarlyY,382,34);
            Round(1154,EarlyY,382,34,5,DoneHot ? BenchHover : GlassWell);
            Text(Ready40 ? (Sweep50.Burnt || Sweep50.Cold ? TEXT("Release, then click ! to rework") : TEXT("Release to finish reflow")) :
                 FString::Printf(TEXT("Finish early   /   %d cold   /   %d burnt"),Sweep50.Cold,Sweep50.Burnt),
                 1345,EarlyY+8,14,Sweep50.Burnt ? FaultRed : Ready40 && !Sweep50.Cold ? Signal :
                 DoneHot ? WarnAmber : GlassMicro,.5f,true,360);
            if (!Ready40 && ControlClick && DoneHot) { CommitSkillReflow(); return; }
        }
        else if(HandsOn)
        {
            Text(bToolHeld ? TEXT("Hold over a chip. Release in green.") : TEXT("Manual   /   Pick up the wand on the left."),
                1154,ToolBarY+62.f,14,ReadoutWhite,0,false,378);
        }
    }
    else if (Step==2 && !bAutomated && !GuestMat())
    {
        // True MS-Paint 256x256 canvas for thermal paste / liquid metal + Isopropyl Alcohol Q-Tip eraser.
        const auto DieP=OnGlass(FVector(0.,0.,-1.37));
        auto& Def=AssemblyDefects[Design];
        bool PaintingNow=false;
        // The drawn outline, stroke and tip use this frame's identical camera
        // and cradle transform. Scene deprojection can trail an orbit by a frame.
        bool bOverDieCanvas=false;
        FVector2D CursorDieUV(.5,.5);
        const FVector BrushRay40=Inspection.InverseTransformVector(ViewRay(FVector2D(MX,MY)));
        if(Mouse && (!bDragging || Click) && MX>0 && MX<1085 && MY>85 && MY<790 && BrushRay40.Z<-.001 && LocalEye.Z>-1.385)
        {
            const FVector Hit40=LocalEye+BrushRay40*((-1.385-LocalEye.Z)/BrushRay40.Z);
            if(FMath::Abs(Hit40.X)<=2.8 && FMath::Abs(Hit40.Y)<=2.8)
            {
                bOverDieCanvas=true;
                CursorDieUV=FVector2D(.5+Hit40.X/5.6,.5+Hit40.Y/5.6);
            }
        }
        // Subtle live cursor brush reticle over the GPU die so the player sees exact paint/scrub contact.
        if (bOverDieCanvas && Mouse)
        {
            const double BrushR = (bAlcoholEraser ? 23. : (Def.bUseLiquidMetal ? 16. : 19.))/PasteCanvasRes;
            const double Edge40=FMath::Max(FMath::Abs(CursorDieUV.X-.5),FMath::Abs(CursorDieUV.Y-.5));
            const bool MetalRisk40=Def.bUseLiquidMetal && !Def.bBarrierTapeApplied && !bAlcoholEraser &&
                Edge40+BrushR*.72>.344;
            const bool Outside40=!bAlcoholEraser && Edge40>.321;
            const FLinearColor RetTint=MetalRisk40 ? FaultRed : Outside40 ? WarnAmber :
                bAlcoholEraser ? FLinearColor(.52f,.94f,1.f,.85f) : ToolDown ? Signal : ReadoutWhite;
            if(MetalRisk40 || Outside40)
            {
                const auto BrushAt40=FilmPoint(CursorDieUV);
                Round(BrushAt40.X-76,BrushAt40.Y+38,152,24,4,GlassBase);
                Readout(MetalRisk40 ? TEXT("SHORT RISK") : TEXT("OUTSIDE DIE"),BrushAt40.X,BrushAt40.Y+43,13,RetTint,.5f);
            }
            for (int32 Seg=0; Seg<16; ++Seg)
            {
                const float A0=Seg*2.f*PI/16.f, A1=(Seg+1)*2.f*PI/16.f;
                const auto P0=FilmPoint(CursorDieUV+FVector2D(FMath::Cos(A0),FMath::Sin(A0))*BrushR);
                const auto P1=FilmPoint(CursorDieUV+FVector2D(FMath::Cos(A1),FMath::Sin(A1))*BrushR);
                StrokeBench(P0.X,P0.Y,P1.X,P1.Y,RetTint,1.5f);
            }
        }
        // Helper building collision query params that always ignore held tool/syringe/swab meshes.
        const auto MakePadTraceParams=[&]()
        {
            FCollisionQueryParams Params(SCENE_QUERY_STAT(BenchPadTrace), true);
            for (const auto& ToolComp : BenchPickups)
                if (ToolComp)
                    for (USceneComponent* Child : ToolComp->GetAttachChildren())
                        if (auto* Prim = Cast<UPrimitiveComponent>(Child)) Params.AddIgnoredComponent(Prim);
            if (AlcoholSwabProp)
                for (USceneComponent* Child : AlcoholSwabProp->GetAttachChildren())
                    if (auto* Prim = Cast<UPrimitiveComponent>(Child)) Params.AddIgnoredComponent(Prim);
            if (PasteTool)
                for (USceneComponent* Child : PasteTool->GetAttachChildren())
                    if (auto* Prim = Cast<UPrimitiveComponent>(Child)) Params.AddIgnoredComponent(Prim);
            if (ReflowHead)
                for (USceneComponent* Child : ReflowHead->GetAttachChildren())
                    if (auto* Prim = Cast<UPrimitiveComponent>(Child)) Params.AddIgnoredComponent(Prim);
            return Params;
        };
        // Allow clicking an already-placed blue thermal pad even during GPU TIM (whether syringe is held or parked) to readjust it!
        if (HandsOn && !bOverDieCanvas && ControlClick)
        {
            int32 HitPad=INDEX_NONE;
            const FVector WorldRayDir=ViewRay(FVector2D(MX,MY)).GetSafeNormal();
            FHitResult HitRes;
            if (GetWorld() && GetWorld()->LineTraceSingleByChannel(HitRes,Eye,Eye+WorldRayDir*220.,ECC_Visibility,MakePadTraceParams()))
            {
                if (auto* HitComp=HitRes.GetComponent())
                    for (int32 I=0; I<ChipCount && I<HeatPads.Num(); ++I)
                        if (PlacedPads[Design].Has(I) && HeatPads[I].Get()==HitComp) { HitPad=I; break; }
            }
            if (HitPad==INDEX_NONE)
            {
                const FVector LocalRay=Inspection.InverseTransformVector(WorldRayDir);
                if (LocalRay.Z<-.001 && LocalEye.Z>-1.31)
                {
                    const FVector Hit=LocalEye+LocalRay*((-1.31-LocalEye.Z)/LocalRay.Z);
                    for (int32 I=0; I<ChipCount; ++I)
                    {
                        if (!PlacedPads[Design].Has(I)) continue;
                        const FVector PadCenter=MemoryPad(I)+FVector(PlacedPadOffset[Design][I].X,PlacedPadOffset[Design][I].Y,0.);
                        const FVector2D D=FVector2D(Hit.X-PadCenter.X,Hit.Y-PadCenter.Y).GetRotated(-PlacedPadYaw[Design][I]);
                        if (FMath::Abs(D.X)<=(I<4 ? 0.96 : 1.18) && FMath::Abs(D.Y)<=(I<4 ? 1.18 : 0.96))
                        { HitPad=I; break; }
                    }
                }
            }
            if (HitPad!=INDEX_NONE)
            {
                PlacedPads[Design].Remove(HitPad);
                PlacedPadOffset[Design][HitPad]=FVector2D::ZeroVector;
                PlacedPadYaw[Design][HitPad]=0.f;
                PlacedPadCov[Design][HitPad]=0.f;
                PlacedPadOverhang[Design][HitPad]=false;
                RecomputePadStats(Design,ChipCount);
                SetCraftStep(Vectra::Craft::Pads,false,TEXT("Pad lifted"),OnGlass(FVector::ZeroVector));
                Prep[Design]=1;
                bAlcoholEraser=false;
                bToolHeld=true;
                bPadLatched=false;
                PadPickOrigin=FVector2D(MX,MY);
                bBenchKeyTool=false;
                ToolCharge=0.f;
                bDragging=false;
                Cue(Vectra::UiInstrument);
                UpdateCard();
                return;
            }
        }
        const bool EnterHeldNow = PlayerOwner && PlayerOwner->IsInputKeyDown(ToolInput) && !bBenchGuide && !Pressed(EKeys::BackSpace);
        if (HandsOn)
        {
            const FString ToolLabel=bAlcoholEraser ? TEXT("Scrub Die (Alcohol)") :
                (Def.bUseLiquidMetal ? TEXT("Paint Liquid Metal") : TEXT("Paint Die"));
            const bool Hot=PickupBay(3,ToolLabel,bToolHeld ? TEXT("Hold ")+BenchBindings.Label(EKeys::LeftMouseButton) : BenchBindings.Label(EKeys::LeftMouseButton)+TEXT(" / ")+ToolCaption);
            BeginStroke(Hot && ControlClick);
            if (ToolDown && bOverDieCanvas)
            {
                bToolHeld=true;
                bBenchKeyTool=false;
                bDragging=false;
            }
            // Start on a fresh press, including when switching from the mouse
            // with the syringe still in hand. Never inherit the last pad press.
            else if (EnterHeldNow && (BenchEnter || (bToolHeld &&
                     (bBenchKeyTool || (Pressed(EKeys::Enter) && !Click && !bDragging)))))
            {
                if(!bBenchKeyTool)
                {
                    bHadPrevPasteUV=false;
                    ToolCharge=0.f;
                }
                bToolHeld=true;
                bBenchKeyTool=true;
                bDragging=false;
            }
            if (bToolHeld)
            {
                PickupPoint=bBenchKeyTool ? DieP : bOverDieCanvas ? FilmPoint(CursorDieUV) : FVector2D(MX,MY);
                PaintingNow=bBenchKeyTool || (ToolDown && bOverDieCanvas);
                if (!PaintingNow) bHadPrevPasteUV=false;
            }
            else bHadPrevPasteUV=false;
        }
        else
        {
            const bool BtnHot=Over(1154,ToolBarY,382,44);
            const bool HoldKey=PlayerOwner && (PlayerOwner->IsInputKeyDown(BenchBindings.Bench(EKeys::F)) ||
                PlayerOwner->IsInputKeyDown(ToolInput));
            const bool HoldBtn=BtnHot && ToolDown;
            const bool PaintMouse=ToolDown && bOverDieCanvas;
            Round(1154,ToolBarY,382,44,6,(HoldKey || HoldBtn || PaintMouse) ? HoverLime : (BtnHot ? HoverLime : Signal));
            const float KW=KeyPill(BenchBindings.Label(EKeys::LeftMouseButton),1164,ToolBarY+10,24.f,true,HoldKey || HoldBtn || PaintMouse);
            Text(bAlcoholEraser ? TEXT("Drag to Scrub Die") : TEXT("Hold to Paint Die"),1174+KW,ToolBarY+13,17,GlassBase,0,true,260);
            PaintingNow=HoldKey || HoldBtn || PaintMouse;
            if (!PaintingNow) bHadPrevPasteUV=false;
        }
        SyringePlungerPress=FMath::FInterpTo(SyringePlungerPress, (PaintingNow && !bAlcoholEraser) ? FMath::Clamp(0.25f+Def.ThermalPasteCoverage*0.75f,0.25f,1.f) : 0.f, Dt, 12.f);
        if (PaintingNow)
        {
            if (bBenchKeyTool || (!HandsOn && !bOverDieCanvas))
            {
                // A keyboard cleanup jumps between contaminated areas. Once
                // the last spot is gone, release the tool instead of wiping
                // a line back through the clean centre while Enter is down.
                if(HandsOn && bAlcoholEraser && !HasSpillSite && !bHadPrevPasteUV && ToolCharge>0.f)
                {
                    bToolHeld=false;
                    bBenchKeyTool=false;
                    ToolCharge=0.f;
                    SetCraftStep(Vectra::Craft::Contact,Def.ThermalPasteCoverage>=.90f,TEXT("Spill cleared"),CraftDie);
                    UpdateCard();
                    ShowBenchTool(0,{});
                    return;
                }
                // Smooth spiral fill when using keyboard hold
                ToolCharge=FMath::Min(1.f,ToolCharge+FMath::Min(Dt,.08f)*1.35f);
                const float Ang=ToolCharge*6.28318f*2.5f;
                const float Rad=0.28f*ToolCharge;
                const bool TargetSpill=bAlcoholEraser && HasSpillSite;
                if (!bMuted && !bAlcoholEraser && !bHadPrevPasteUV && Clock-LastPasteSoundAt>=.18)
                {
                    LastPasteSoundAt=Clock;
                    Vectra::PlayThermalPrep(GetWorld(),true,1,bReducedMotion);
                }
                const FVector2D CurUV=TargetSpill ? SpillUV : FVector2D(0.5+Rad*FMath::Cos(Ang),0.5+Rad*FMath::Sin(Ang));
                PickupPoint=FilmPoint(CurUV);
                StampPasteCanvas(Design,bHadPrevPasteUV && !TargetSpill ? PrevPasteUV : CurUV,CurUV,Def.bUseLiquidMetal,bAlcoholEraser);
                PrevPasteUV=CurUV;
                bHadPrevPasteUV=!TargetSpill;
                if (ToolCharge>=0.98f && !bAlcoholEraser && !Def.bLiquidMetalShort)
                {
                    FillPasteCanvas(Design,Def.bUseLiquidMetal);
                    Prep[Design]=HandsOn ? Vectra::Bench39::AfterPaste(PlacedPads[Design].Count(),ChipCount) : 3;
                    if(Prep[Design]==1) ShowToast(TEXT("Die coated. Fit the remaining pads on the marked memory chips."),2.8f);
                    bToolHeld=false; ToolCharge=0.f; bHadPrevPasteUV=false;
                    SetCraftStep(Vectra::Craft::Contact,true,TEXT("Full coverage"),CraftDie);
                    UpdateCard(); PresentPart(); ShowBenchTool(0,{}); return;
                }
            }
            else if (bOverDieCanvas)
            {
                const bool HadSpill=Def.bLiquidMetalShort;
                const bool StrokeSound39=!bAlcoholEraser && Vectra::Bench39::StrokeSound(!bHadPrevPasteUV,
                    (PrevPasteUV-CursorDieUV).SizeSquared(),Clock-LastPasteSoundAt);
                StampPasteCanvas(Design,bHadPrevPasteUV ? PrevPasteUV : CursorDieUV,CursorDieUV,Def.bUseLiquidMetal,bAlcoholEraser);
                PrevPasteUV=CursorDieUV;
                bHadPrevPasteUV=true;
                PasteAt=Clock-.65;
                if (!bMuted && StrokeSound39)
                {
                    LastPasteSoundAt=Clock;
                    Vectra::PlayThermalPrep(GetWorld(),true,1,bReducedMotion);
                }
                if (!HadSpill && Def.bLiquidMetalShort)
                {
                    SetCraftStep(Vectra::Craft::Contact,false,TEXT("Spill / clean die"),CraftDie,true);
                    ShowToast(FString(TEXT("Metal on contacts. Press "))+BenchBindings.BenchLabel(EKeys::C)+TEXT(" and swab the marked spill."),4.2f);
                }
                else if (HadSpill && !Def.bLiquidMetalShort && bAlcoholEraser)
                {
                    CraftNotice(TEXT("Spill cleared"),0,CraftDie);
                }
            }
            UpdateCard();
            if (!Def.bLiquidMetalShort)
            {
                const bool FullContact=Def.ThermalPasteCoverage>=.90f;
                if(FullContact && !(Sim.CraftMarksForJob(Sim.JobIndex())&Vectra::Craft::Contact))
                    OptimalStepPulseAt=Clock;
                SetCraftStep(Vectra::Craft::Contact,FullContact,FullContact ? TEXT("Clean contact") : TEXT("Below 90%"),CraftDie);
            }
        }
    }
    else if (HandsOn)
    {
        // Direct click on any already-placed blue thermal pad picks it back up with tweezers for free readjustment.
        bool bPickedUpPlacedPad=false;
        if (Step==1 && !bToolHeld && ControlClick && !GuestMat())
        {
            int32 HitPad=INDEX_NONE;
            const FVector WorldRayDir=ViewRay(FVector2D(MX,MY)).GetSafeNormal();
            FCollisionQueryParams PadParams(SCENE_QUERY_STAT(BenchPadRegrab), true);
            for (const auto& ToolComp : BenchPickups)
                if (ToolComp)
                    for (USceneComponent* Child : ToolComp->GetAttachChildren())
                        if (auto* Prim = Cast<UPrimitiveComponent>(Child)) PadParams.AddIgnoredComponent(Prim);
            if (AlcoholSwabProp)
                for (USceneComponent* Child : AlcoholSwabProp->GetAttachChildren())
                    if (auto* Prim = Cast<UPrimitiveComponent>(Child)) PadParams.AddIgnoredComponent(Prim);
            FHitResult HitRes;
            if (GetWorld() && GetWorld()->LineTraceSingleByChannel(HitRes,Eye,Eye+WorldRayDir*220.,ECC_Visibility,PadParams))
            {
                if (auto* HitComp=HitRes.GetComponent())
                    for (int32 I=0; I<ChipCount && I<HeatPads.Num(); ++I)
                        if (PlacedPads[Design].Has(I) && HeatPads[I].Get()==HitComp) { HitPad=I; break; }
            }
            if (HitPad==INDEX_NONE)
            {
                const FVector LocalRay=Inspection.InverseTransformVector(WorldRayDir);
                if (LocalRay.Z<-.001 && LocalEye.Z>-1.31)
                {
                    const FVector Hit=LocalEye+LocalRay*((-1.31-LocalEye.Z)/LocalRay.Z);
                    for (int32 I=0; I<ChipCount; ++I)
                    {
                        if (!PlacedPads[Design].Has(I)) continue;
                        const FVector PadCenter=MemoryPad(I)+FVector(PlacedPadOffset[Design][I].X,PlacedPadOffset[Design][I].Y,0.);
                        const FVector2D D=FVector2D(Hit.X-PadCenter.X,Hit.Y-PadCenter.Y).GetRotated(-PlacedPadYaw[Design][I]);
                        if (FMath::Abs(D.X)<=(I<4 ? 0.90 : 1.12) && FMath::Abs(D.Y)<=(I<4 ? 1.12 : 0.90))
                        { HitPad=I; break; }
                    }
                }
            }
            if (HitPad!=INDEX_NONE)
            {
                PlacedPads[Design].Remove(HitPad);
                PlacedPadOffset[Design][HitPad]=FVector2D::ZeroVector;
                PlacedPadYaw[Design][HitPad]=0.f;
                PlacedPadCov[Design][HitPad]=0.f;
                PlacedPadOverhang[Design][HitPad]=false;
                RecomputePadStats(Design,ChipCount);
                SetCraftStep(Vectra::Craft::Pads,false,TEXT("Pad lifted"),OnGlass(FVector::ZeroVector));
                bToolHeld=true;
                bPickedUpPlacedPad=true;
                bPadLatched=false;
                PadPickOrigin=FVector2D(MX,MY);
                bBenchKeyTool=false;
                ToolCharge=0.f;
                bDragging=false;
                Cue(Vectra::UiInstrument);
                UpdateCard();
            }
        }
        const int32 PadNumber=FMath::Max(0,PlacedPads[Design].Next(ChipCount));
        const auto TargetPoint=OnGlass((Step==1 ? MemoryPad(PadNumber) : FVector::ZeroVector)+FVector(0.,0.,Step==1 ? -1.31 : -1.37));
        const FString Label=Step==0 ? FString(TEXT("Sweep Wand")) :
            Step==1 ? FString(TEXT("Seat Pad")) :
            FString(TEXT("Paint Die"));
        const bool CompletedTool=bPickedUpPlacedPad ? false : UseTool(Step+1,TargetPoint,Label,Step==0 ? 1.35f : Step==1 ? 0.f : .68f);
        if (bPickedUpPlacedPad) { PickupKind=2; PickupPoint=FVector2D(MX,MY); }
        // Compute exact board-space XY offset where the player holds/releases the tweezers over PadTarget.
        const auto MeasurePadPlacement=[&](int32 TargetSocket, FVector2D& OutOffsetXY, float& OutAlignPct, bool& OutOverhang)
        {
            OutOffsetXY=FVector2D::ZeroVector;
            if (!bAutomated && !bBenchKeyTool && TargetSocket>=0 && TargetSocket<8)
            {
                const FVector Contact=MemoryPad(TargetSocket)+FVector(0.,0.,-1.31);
                const FVector LocalRay=Inspection.InverseTransformVector(ViewRay(FVector2D(MX,MY)));
                if (LocalRay.Z<-.001 && LocalEye.Z>Contact.Z)
                {
                    const FVector Delta=LocalEye+LocalRay*((Contact.Z-LocalEye.Z)/LocalRay.Z)-Contact;
                    OutOffsetXY=FVector2D(FMath::Clamp(Delta.X,-1.35,1.35), FMath::Clamp(Delta.Y,-1.45,1.45));
                }
            }
            const auto Fit39=Vectra::Bench39::PadFit(OutOffsetXY.X,OutOffsetXY.Y,TargetSocket>=4);
            OutOffsetXY=FVector2D(Fit39.X,Fit39.Y);
            OutAlignPct=Fit39.Coverage;
            OutOverhang=Fit39.Overhang;
        };
        // Live alignment feedback while holding tweezers + pad over a VRAM bank
        if (Step==1 && bToolHeld && PadTarget!=INDEX_NONE)
        {
            FVector2D LiveOffsetXY; float AlignPct=100.f; bool Overhang=false;
            MeasurePadPlacement(PadTarget,LiveOffsetXY,AlignPct,Overhang);
            const auto PadP=OnGlass(MemoryPad(PadTarget)+FVector(LiveOffsetXY.X,LiveOffsetXY.Y,-1.31));
            PickupPoint=PadP;
            Round(PadP.X-73,PadP.Y+28,146,24,4,Graphite);
            Readout(FString::Printf(TEXT("M%02d   %d%%   %s"),PadTarget+1,FMath::FloorToInt(AlignPct),
                Overhang ? TEXT("EDGE") : AlignPct>=95.f ? TEXT("SET") : TEXT("SHIFT")),
                PadP.X,PadP.Y+33,13,Overhang || AlignPct<95.f ? WarnAmber : Signal,.5f);
        }
        if (CompletedTool)
        {
            if (GuestMat())
            {
                RequestMat(Step==0 ? EMatOp::Heat : Step==1 ? EMatOp::Pad : EMatOp::Paste,Step==1 ? PadTarget : 0);
                if (Step==1) PadAt=Clock;
                if (Step==2) PasteAt=Clock-.65;
                if (Step>0 && !bMuted) Vectra::PlayThermalPrep(GetWorld(),Step==2,1,bReducedMotion);
                ShowBenchTool(0,{});
                return;
            }
            if (Step==0)
            {
                ReflowDesign=Design;
                ReflowUntil=Sim.ElapsedSeconds()+ReflowSeconds;
                if(!bMuted) Vectra::PlayReflow(GetWorld(),LabCenter,Home.Contacts);
            }
            else if (Step==1)
            {
                FVector2D DropOffsetXY; float AlignPct=100.f; bool Overhang=false;
                MeasurePadPlacement(PadTarget,DropOffsetXY,AlignPct,Overhang);
                if (!PlacedPads[Design].Place(PadTarget,ChipCount)) { ShowBenchTool(0,{}); return; }
                PlacedPadOffset[Design][PadTarget]=DropOffsetXY;
                PlacedPadYaw[Design][PadTarget]=(FMath::Abs(DropOffsetXY.X)>0.06 || FMath::Abs(DropOffsetXY.Y)>0.06)
                    ? FMath::Clamp(float((DropOffsetXY.X*0.72-DropOffsetXY.Y*0.48)*12.0),-14.f,14.f) : 0.f;
                PlacedPadCov[Design][PadTarget]=AlignPct;
                PlacedPadOverhang[Design][PadTarget]=Overhang;
                PadAt=Clock;
                RecomputePadStats(Design,ChipCount);
                if (Overhang || AlignPct<95.f)
                    CraftNotice(Overhang?TEXT("Pad overhang"):TEXT("Adjust pad for 95%"),0,OnGlass(MemoryPad(PadTarget)),true);
                else if (PlacedPads[Design].Count()<ChipCount)
                    CraftNotice(FString::Printf(TEXT("Pad %d   /   %.0f%% aligned"),PadTarget+1,AlignPct),0,OnGlass(MemoryPad(PadTarget)));
                if (Overhang) ShowToast(TEXT("Pad overhang. Click the pad to lift it and centre it on the chip."),3.0f);
                if (PlacedPads[Design].Count()==ChipCount)
                {
                    bool Precise=AssemblyDefects[Design].MisalignedVramPads==0;
                    for (int32 PadID=0; PadID<ChipCount; ++PadID)
                        Precise &= PlacedPadCov[Design][PadID]>=95.f;
                    if (Precise) OptimalStepPulseAt=Clock;
                    SetCraftStep(Vectra::Craft::Pads,Precise,Precise?TEXT("Precision pads"):TEXT("Recheck pads"),OnGlass(MemoryPad(PadTarget)));
                    const auto& Contact39=AssemblyDefects[Design];
                    Prep[Design]=Precise ? Vectra::Bench39::AfterPad(PlacedPads[Design].Count(),ChipCount,
                        Contact39.ThermalPasteCoverage,Contact39.bLiquidMetalShort) : 2;
                }
                if (!bMuted) Vectra::PlayThermalPrep(GetWorld(),false,1,bReducedMotion);
            }
            else
            {
                PasteAt=Clock-.65;
                FillPasteCanvas(Design,AssemblyDefects[Design].bUseLiquidMetal);
                Prep[Design]=3;
                if (!bMuted) Vectra::PlayThermalPrep(GetWorld(),true,1,bReducedMotion);
            }
            UpdateCard();
            ShowBenchTool(0,{});
            return;
        }
    }
    else if (BenchKey(1154,ToolBarY,382,EKeys::F,Actions[Step],true) || Pressed(EKeys::F) || TouchBoard)
    {
        if (Step==0)
        {
            ReflowDesign=Design;
            ReflowUntil=Sim.ElapsedSeconds()+ReflowSeconds;
            if(!bMuted) Vectra::PlayReflow(GetWorld(),LabCenter,Home.Contacts);
        }
        else
        {
            if (Step==1)
            {
                AssemblyDefects[Design].TotalVramChips=uint8_t(ChipCount);
                AssemblyDefects[Design].MissingVramPads=0;
                PadAt=GetWorld()->GetTimeSeconds();
            }
            else
            {
                FillPasteCanvas(Design,AssemblyDefects[Design].bUseLiquidMetal);
                PasteAt=GetWorld()->GetTimeSeconds();
            }
            ++Prep[Design];
            if (!bMuted) Vectra::PlayThermalPrep(GetWorld(),Prep[Design]==3,ChipCount,bReducedMotion);
        }
        UpdateCard();
        PresentPart();
        ShowBenchTool(0,{});
        return;
    }

    // The cooler locks both surfaces. Until then either task can be
    // resumed without losing the deposited material or the seated pads.
    if (!Reflowing && !GuestMat() && Step>=1)
    {
        const float SkipY=ToolBarY+52.f;
        const int32 OpenPads39=HandsOn ? FMath::Max(0,ChipCount-PlacedPads[Design].Count()) : 0;
        const bool PadsTab39=HandsOn && Step==2 && OpenPads39>0;
        const bool Split39=Step==1 || PadsTab39;
        auto& Contact39=AssemblyDefects[Design];
        const auto LeaveTool39=[&]()
        {
            bToolHeld=bPadLatched=bBenchKeyTool=bAlcoholEraser=bHadPrevPasteUV=bDragging=false;
            ToolCharge=SyringePlungerPress=0.f;
        };
        if (Split39)
        {
            const bool OtherHot=Over(1154,SkipY,186,34);
            Round(1154,SkipY,186,34,5,OtherHot ? BenchHover : GlassWell);
            const FString OtherTask=PadsTab39 ? FString::Printf(TEXT("Fit pads   /   %d left"),OpenPads39) :
                Contact39.bThermalPasteApplied ? FString(TEXT("Resume die")) : FString(TEXT("Apply paste first"));
            Text(OtherTask,1247,SkipY+8,14,OtherHot || PadsTab39 ? Signal : ReadoutWhite,.5f,true,172);
            if (ControlClick && OtherHot && !bPadLatched)
            {
                LeaveTool39();
                Contact39.TotalVramChips=uint8_t(ChipCount);
                Contact39.MissingVramPads=uint8_t(FMath::Max(0,ChipCount-PlacedPads[Design].Count()));
                Prep[Design]=PadsTab39 ? 1 : 2;
                Cue(Vectra::UiAdjust);
                UpdateCard(); ShowBenchTool(0,{}); return;
            }
        }
        const bool PreciseContact=Contact39.ThermalPasteCoverage>=.90f && !Contact39.bLiquidMetalShort;
        const bool GoodCov=Contact39.ThermalPasteCoverage>=.80f && !Contact39.bLiquidMetalShort;
        int WeakBank52=0;
        if(Solo52 && !Split39)
            for(int I=0;I<ChipCount;++I)
                if(PlacedPadCov[Design][I]<95.f || PlacedPadOverhang[Design][I])
                { WeakBank52=I+1; break; }
        const bool Ready39=GoodCov && !Split39 && Contact39.MisalignedVramPads==0 &&
            (!Solo52 || (PreciseContact && !Fault52 && !WeakBank52));
        const float MountX39=Split39 ? 1350.f : 1154.f;
        const float MountW39=Split39 ? 186.f : 382.f;
        const bool MountHot39=Over(MountX39,SkipY,MountW39,34);
        Round(MountX39,SkipY,MountW39,34,5,Ready39 ? (MountHot39 ? HoverLime : Signal) : (MountHot39 ? BenchHover : GlassWell));
        const FString MountLabel39=Contact39.bLiquidMetalShort ? FString(TEXT("Mount with spill")) :
            Solo52 && Fault52 ? FString(TEXT("Mount with joint fault")) :
            Split39 ? FString(TEXT("Mount with gaps")) : !GoodCov ? FString(TEXT("Mount with low coverage")) :
            WeakBank52 ? FString::Printf(TEXT("Mount anyway   /   M%02d %s"),WeakBank52,
                PlacedPadOverhang[Design][WeakBank52-1] ? TEXT("lifts cooler") : TEXT("below 95%")) :
            Contact39.MisalignedVramPads ? FString(TEXT("Mount with pad overhang")) :
            !Ready39 ? FString(TEXT("Mount anyway   /   Below 90% contact")) : FString(TEXT("Finish & Mount Cooler"));
        Text(MountLabel39,MountX39+MountW39*.5f,SkipY+8,14,Ready39 ? GlassBase : WarnAmber,.5f,true,MountW39-14.f);
        if (ControlClick && MountHot39 && !bPadLatched)
        {
            LeaveTool39();
            if(HandsOn || Step==1)
            {
                Contact39.TotalVramChips=uint8_t(ChipCount);
                Contact39.MissingVramPads=uint8_t(FMath::Max(0,ChipCount-PlacedPads[Design].Count()));
            }
            Prep[Design]=3;
            SetCraftStep(Vectra::Craft::Contact,PreciseContact,PreciseContact ? TEXT("Clean contact") :
                Contact39.bLiquidMetalShort ? TEXT("Metal on contacts") : TEXT("Below 90%"),CraftDie);
            if(!PreciseContact) Cue(Vectra::UiAdjust);
            UpdateCard(); PresentPart(); ShowBenchTool(0,{}); return;
        }
    }
}
else if (!Complete)
{
    CurrentAssemblyDefects(Design);
    const TCHAR* Parts[]={TEXT("GPU package"),Sim.Starter() ? TEXT("2 GB memory module") : TEXT("4 GB memory module"),TEXT("Heatsink"),TEXT("Fan assembly")};
    const bool Hot=Mouse && OverTray(FVector2D(MX,MY));
    const bool Match=InHand && Aligned;
    const int32 StepNumber=Fitted==0 ? 1 : Fitted==1 ? ChipCount+2 : ChipTotal+Fitted;
    // Protective plastic peel-film on heatsink coldplate: visible light-blue overlay + corner pull-tab on mat/tray.
    const bool FilmOn=(Fitted==2 && !GuestMat() && !AssemblyDefects[Design].bCoolerFilmRemoved);
    bool TabHot=false;
    if (Fitted==2 && !GuestMat())
    {
        const FVector2D FilmCenter=LooseParts ? MatSlot(2,0) : FVector2D(1345.,405.);
        const float OverlayW=55.f, OverlayH=48.f;
        const float TabX=FilmCenter.X+(LooseParts ? 58.f : 46.f);
        const float TabY=FilmCenter.Y-53.f;
        const bool AtTray40=BenchZoomAlpha<.025f;
        TabHot=AtTray40 && FilmOn && !InHand && OnFilmTab37(Sim,FVector2D(MX,MY));
        if(TabHot && ControlClick)
        {
            Gesture40.Peeling=true;
            Gesture40.PeelX=MX;
            Gesture40.PeelY=MY;
            bDragging=false;
        }
        const double PullX40=MX-Gesture40.PeelX,PullY40=MY-Gesture40.PeelY;
        const float Peel40=Gesture40.Peeling ? float(Vectra::Bench39::PeelProgress(PullX40,PullY40)) : 0.f;
        Gesture40.Pull=Peel40;
        const bool Tap40=PullX40*PullX40+PullY40*PullY40<=64.;
        const bool Pulled40=Gesture40.Peeling && Mouse && (Peel40>=.98f || (!ToolDown && Tap40));
        if(Gesture40.Peeling && (!Mouse || !ToolDown || Pulled40))
        {
            Gesture40.Peeling=false;
            if(!Pulled40 && Mouse) ShowToast(TEXT("Pull the blue tab up and right, or tap it to peel."),2.4f);
        }
        const double PeelElapsed2D=Clock-FilmPeelAt;
        const bool PeelAnim2D=!FilmOn && !bReducedMotion && PeelElapsed2D>=0. && PeelElapsed2D<0.35;
        if (AtTray40 && (FilmOn || PeelAnim2D) && !InHand)
        {
            // Distinct glossy translucent-blue protective plastic sheet + corner PEEL pull-tab,
            // visibly peeling and curling diagonally off the heatsink over 0.35s.
            const float PT=PeelAnim2D ? FMath::Clamp(float(PeelElapsed2D/0.35),0.f,1.f) : Peel40;
            const float Ease=PT*PT*(3.f-2.f*PT);
            const float Fade=1.f-Ease;
            const float ShiftX=Ease*78.f, ShiftY=-Ease*62.f;
            const float CurW=OverlayW*(1.f-Ease*0.46f), CurH=OverlayH*(1.f-Ease*0.36f);
            const float SX=FilmCenter.X-CurW*.5f+ShiftX;
            const float SY=FilmCenter.Y-CurH*.5f+ShiftY;
            Round(SX,SY,CurW,CurH,6,FLinearColor(.14f,.68f,.98f,.16f*Fade));
            const FVector2D Tip40=FilmTab40(LooseParts);
            StrokeBench(Tip40.X+ShiftX,Tip40.Y+ShiftY,TabX+ShiftX+2,TabY+ShiftY+17,FLinearColor(.52f,.92f,1.f,.88f*Fade),2.f);
            // Diagonal glossy plastic specular sheen bands across the translucent sheet
            StrokeBench(SX+CurW*.16f,SY+CurH-.08f*CurH,SX+CurW*.44f,SY+.08f*CurH,FLinearColor(.80f,.96f,1.f,.44f*Fade),5.f);
            StrokeBench(SX+CurW*.52f,SY+CurH-.08f*CurH,SX+CurW*.76f,SY+.08f*CurH,FLinearColor(.85f,.98f,1.f,.30f*Fade),3.f);
            // Crisp cyan-blue film edge border
            StrokeBench(SX,SY,SX+CurW,SY,FLinearColor(.52f,.92f,1.f,.88f*Fade),1.8f);
            StrokeBench(SX,SY+CurH,SX+CurW,SY+CurH,FLinearColor(.52f,.92f,1.f,.68f*Fade),1.5f);
            StrokeBench(SX,SY,SX,SY+CurH,FLinearColor(.52f,.92f,1.f,.68f*Fade),1.5f);
            StrokeBench(SX+CurW,SY,SX+CurW,SY+CurH,FLinearColor(.52f,.92f,1.f,.82f*Fade),1.5f);
            // Curled diagonal peel crease line while actively peeling off
            if (PeelAnim2D || Gesture40.Peeling)
                StrokeBench(SX,SY+CurH*(1.f-Ease*.55f),SX+CurW*(1.f-Ease*.35f),SY,FLinearColor(.92f,.99f,1.f,.88f*Fade),3.5f);
            const float TX=TabX+ShiftX*1.18f, TY=TabY+ShiftY*1.18f;
            if(FilmOn && !Pulled40)
            {
                const float X40=TabX+106.f,Y40=TabY-40.f;
                StrokeBench(TabX+63,TabY-4,X40,Y40,ReadoutWhite,2.f);
                StrokeBench(X40,Y40,X40-10,Y40,ReadoutWhite,2.f);
                StrokeBench(X40,Y40,X40-2,Y40+10,ReadoutWhite,2.f);
                Round(TabX-98,TabY-54,181,25,5,GlassBase);
                Readout(Gesture40.Peeling ? TEXT("KEEP PULLING") : TEXT("PULL TAB OR TAP"),
                    TabX-8,TabY-48,13,ReadoutWhite,.5f);
            }
            Round(TX-1.f,TY-1.f,66.f,26.f,5,FLinearColor(.86f,.97f,1.f,.92f*Fade));
            Round(TX,TY,64.f,24.f,4,TabHot ? FLinearColor(.58f,.95f,1.f,.96f*Fade) : FLinearColor(.24f,.78f,.98f,.92f*Fade));
            if (Fade>0.22f) Readout(TEXT("PEEL"),TX+32.f,TY+5.f,13,Graphite,.5f);
        }
        // For non-LooseParts tray, keep a compact peel bar right under the tray
        bool TrayFilmHot=false;
        if (!LooseParts)
        {
            TrayFilmHot=FilmOn && Over(1138,668,414,44);
            Round(1138,668,414,44,5,FilmOn ? (TrayFilmHot || TabHot ? FLinearColor(.16f,.42f,.54f,1.f) : SurfaceUI) : SurfaceUI);
            Box(1138,668,414,2,FilmOn ? FLinearColor(.35f,.85f,1.f) : Signal);
            Readout(BenchBindings.BenchLabel(EKeys::F),1156,681,17,FilmOn ? FLinearColor(.45f,.92f,1.f) : Signal);
            Text(FilmOn ? TEXT("Pull the blue tab up and right, or tap") : TEXT("Protective film peeled \u2014 drag heatsink"),
                 1182,680,16,FilmOn ? White : Signal,0,FilmOn,358);
        }
        const bool PeelTrigger=FilmOn && !InHand && (
            Pulled40 || (ControlClick && TrayFilmHot) ||
            (!bAutomated && Pressed(EKeys::F)) ||
            Pressed(EKeys::P));
        if (PeelTrigger)
        {
            AssemblyDefects[Design].bCoolerFilmRemoved=true;
            Gesture40.Peeling=false;
            FilmPeelAt=GetWorld()->GetTimeSeconds()-(Pulled40 && !Tap40 ? .35 : 0.);
            bPeeledFilmThisFrame=true;
            if (!bMuted) Vectra::PlayPlasticPeel(GetWorld());
            SetCraftStep(Vectra::Craft::Film,true,TEXT("Film removed"),OnGlass(FVector::ZeroVector));
            UpdateCard();
        }
    }
    if (LooseParts)
    {
        const FVector2D Slot=MatSlot(Fitted,ChipCount);
        const int Width=Fitted==1 ? 38 : Fitted==0 ? 61 : 187;
        const int Height=Fitted==1 ? 35 : 62;
        for (int SX : {-1,1}) for (int SY : {-1,1})
        {
            if(BenchZoomAlpha>=.025f) continue;
            const float X=Slot.X+SX*Width, Y=Slot.Y+SY*Height;
            const auto Color=Hot || Match ? White : Signal;
            StrokeBench(X,Y,X-SX*13,Y,Color,2);
            StrokeBench(X,Y,X,Y-SY*13,Color,2);
        }
        // Unified #16191C / #282D32 / #76B900 bottom-right Step Card (no stacked duplicate boxes).
        const bool ShowFilmRow=(Fitted==2 && !GuestMat());
        const float CardY=ShowFilmRow ? 688.f : 732.f;
        const float CardH=ShowFilmRow ? 104.f : 60.f;
        Box(1093,CardY-1.f,456,CardH+2.f,Hairline);
        Box(1094,CardY,454,CardH,SurfaceUI);
        Box(1094,CardY,454,2.f,FilmOn ? FLinearColor(.35f,.85f,1.f) : Signal);
        Readout(FString::Printf(TEXT("%02d/%02d"),StepNumber,ChipTotal+3),1110,CardY+19.f,18,Signal);
        const FString Action=BenchZoomAlpha>=.025f && !InHand ? FString(TEXT("Release zoom for tray")) : bBenchKeyPart ? ToolCaption+TEXT(" to fit   /   ")+CancelCaption+TEXT(" to cancel") :
            InHand ? (Match ? TEXT("Fit to board") : TEXT("Align with socket")) :
            FilmOn ? FString(TEXT("Pull blue tab up and right")) :
            Fitted==2 ? FString(TEXT("Drag Heatsink to board")) : FString(TEXT("Drag "))+Parts[Fitted];
        if (!InHand)
        {
            Text(Action,1178,CardY+8.f,19,White,0,true,QuickFit && !FilmOn ? 245 : 356);
            Readout(FilmOn ? FString(TEXT("Peel before fitting to prevent overheating")) : ToolCaption+TEXT(" to align"),
                    1178,CardY+34.f,14,FilmOn ? FLinearColor(.45f,.92f,1.f) : Signal);
        }
        else Text(Action,1178,CardY+20.f,20,White,0,true,349);
        if (QuickFit && !InHand && !FilmOn)
        {
            const bool FitHot=Over(1431,CardY+11.f,110,39);
            Round(1431,CardY+11.f,110,39,4,FitHot ? BenchHover : Graphite);
            Text(BenchBindings.BenchLabel(EKeys::F)+TEXT("   Fit"),1486,CardY+19.f,19,Signal,.5f,true,104);
            if (ControlClick && FitHot) PlacePart=true;
        }
        if (ShowFilmRow)
        {
            Box(1108,CardY+58.f,426,1.f,Hairline);
            const bool CardPeelHot=FilmOn && !InHand && Over(1108,CardY+65.f,426,32.f);
            Round(1108,CardY+65.f,426,32.f,4,FilmOn ? (CardPeelHot || TabHot ? FLinearColor(.16f,.42f,.54f,1.f) : Graphite) : Graphite);
            Readout(FilmOn ? BenchBindings.BenchLabel(EKeys::F)+TEXT("  /  PEEL COLDPLATE FILM") : FString(TEXT("COLDPLATE FILM PEELED  \u2713  READY TO MOUNT")),
                    1321,CardY+74.f,13,FilmOn ? FLinearColor(.52f,.93f,1.f) : Signal,.5f);
            if (FilmOn && !InHand && ControlClick && CardPeelHot)
            {
                AssemblyDefects[Design].bCoolerFilmRemoved=true;
                FilmPeelAt=GetWorld()->GetTimeSeconds();
                bPeeledFilmThisFrame=true;
                if (!bMuted) Vectra::PlayPlasticPeel(GetWorld());
                SetCraftStep(Vectra::Craft::Film,true,TEXT("Film removed"),OnGlass(FVector::ZeroVector));
                UpdateCard();
            }
        }
    }
    else
    {
    if (NeedsChip) Readout(SocketID,1160,269,20,SocketTint);
    Text(Parts[Fitted],NeedsChip ? 1207 : 1160,267,23,White,0,true,NeedsChip ? 191 : 234);
    Readout(FString::Printf(TEXT("PART %02d / %02d"),StepNumber,ChipTotal+3),1530,270,18,MutedUI,1);

    // Actual component geometry remains visible in the centre of the tray.
    Box(1138,300,22,210,Graphite);
    Box(1530,300,22,210,Graphite);
    Box(1138,510,414,150,Graphite);
    for (int32 I=0; I<4; ++I)
    {
        const float CX=I&1 ? 1528.f : 1160.f;
        const float CY=I&2 ? 508.f : 300.f;
        const FLinearColor Tint=NeedsChip ? (Match ? White : SocketTint) : (Hot || InHand ? Signal : MutedUI);
        Box(CX-(I&1 ? 14 : 0),CY,16,2,Tint);
        Box(CX,CY-(I&2 ? 14 : 0),2,16,Tint);
    }
    const bool ClearTray=InHand && (Match || PartPointer.X<875.);
    if (ClearTray)
    {
        Readout(Match ? TEXT("ALIGNED") : TEXT("IN HAND"),1345,382,24,Match ? Signal : White,.5f);
        Text(CancelCaption+TEXT(" to cancel"),1345,419,20,White,.5f);
    }
    const FString Prompt=BenchZoomAlpha>=.025f && !InHand ? FString(TEXT("Release zoom for tray")) : bBenchKeyPart ? ToolCaption+TEXT(" to fit") : Match ? (bPartLatched ? TEXT("Click to fit") : TEXT("Release to fit")) :
        InHand ? TEXT("Align with the markers") : TEXT("Drag or ")+ToolCaption+TEXT(" to align");
    Text(Prompt,1160,526,21,Match ? Signal : White,0,true,248);
    if (!InHand && QuickFit)
    {
        const bool FitHot=Over(1421,515,114,44);
        Box(1421,519,109,36,FitHot ? BenchHover : SurfaceUI);
        Text(BenchBindings.BenchLabel(EKeys::F)+TEXT("   Fit"),1476,527,19,Signal,.5f,true,102);
        if (ControlClick && FitHot) PlacePart=true;
    }
    if (!QuickFit && !InHand) Readout(TEXT("MANUAL"),1525,528,16,MutedUI,1);
    const FString Effect=NeedsChip ? FString::Printf(TEXT("%d of %d modules fitted. Next gives %d GB."),
        ChipCount,ChipTotal,(ChipCount+1)*SampleSpec.PackageGB) :
        Sim.WasTested(Design) ? FString(TEXT("Refit and retest after changing hardware.")) : Vectra::BuildReason(Fitted);
    Text(InHand && !ClearTray ? CancelCaption+TEXT(" to cancel") : Effect,
        1160,569,20,MutedUI,0,false,370);
    Box(1160,606,370,1,Hairline);
    Text(Vectra::DesignReason(SampleSpec,Sim.Required(2)),1160,620,20,MutedUI,0,false,370);
    }
}
else
{
    // Subtle translucent plastic film edge indicator when inspecting layers (E: Show layers) if left on!
    if (bExploded && Gap>.12f && !CurrentAssemblyDefects(Design).bCoolerFilmRemoved)
    {
        const auto FilmEdge=OnGlass(FVector(2.85,1.45,Gap*2.2-.55));
        Round(FilmEdge.X-62,FilmEdge.Y-14,124,28,4,FLinearColor(.18f,.62f,.82f,.42f));
        StrokeBench(FilmEdge.X-62,FilmEdge.Y-14,FilmEdge.X+62,FilmEdge.Y-14,FLinearColor(.55f,.92f,1.f,.85f),1.5f);
        Readout(TEXT("PLASTIC FILM ON"),FilmEdge.X,FilmEdge.Y-7,12,FLinearColor(.78f,.96f,1.f),.5f);
    }

    // Compact, focused Cooler / Bench Summary Card:
    // Hides unused 7k-11k scale during screw fastening and riser connection; shows crisp step flow:
    // Fasten Cooler (2 / 4 Screws) -> Connect PCIe Riser -> [SPACE] Run Relay.
    const bool LegacyPair=SampleSpec.PowerWatts>75 && !Sim.Starter() && Sim.Equipment().Mask==Vectra::EquipmentLegacy;
    const bool SeatingLead=(bRigConnected || bRiserSeated) && !bReducedMotion &&
        GetWorld()->GetTimeSeconds()-ConnectAt < (LegacyPair ? .38 : .24);
    const float SumY=TopCardBottom+12.f;
    const float SumH=Tested ? 330.f : (!Secured ? 236.f : 234.f);
    const auto Sale53=Eligible ? Runs37.Shipment53(Sim) : Vectra::FRunBook37::FShipment53{};
    const bool Certified50=Sale53.Certified;
    const int Turn50=Sale53.Turn;
    const bool Jae50=Sim.BuildSpec().Buyer==1 && Turn50>0;
    const bool TurnMiss50=Jae50 && Turn50<Sim.TurnGoal41(Sim.JobIndex());
    GlassPanel(1138,SumY,414,SumH,Tested ? (Eligible ? Signal : WarnAmber) : Signal,true,true,0.95f);

    const TCHAR* CardTitle=!Secured ? TEXT("Fasten Cooler") :
        (!bRigConnected && !Testing) ? (bRiserSeated ? TEXT("Connect Power Lead") : TEXT("Connect PCIe Riser")) :
        Tested ? (Eligible ? (Certified50 ? TEXT("Certified") : TEXT("Score only")) : TEXT("Below Spec")) :
        Testing ? TEXT("Relay Active") : TEXT("Run Relay");
    Text(CardTitle,1156,SumY+16.f,20.f,ReadoutWhite,0.f,true,240.f);

    const TCHAR* StatusTag=Testing ? TEXT("RUNNING") : bExploded ? TEXT("LAYERS") :
        !Secured ? TEXT("PH1 DRIVER") :
        SeatingLead ? TEXT("SEATING") : bRigConnected ? TEXT("CONNECTED") :
        bRiserSeated ? TEXT("RISER OK") : TEXT("UNPLUGGED");
    const bool StatusLime=(bRigConnected && !bExploded && !SeatingLead) || Testing;
    Round(1434,SumY+13.f,102.f,24.f,5.f,GlassWell);
    MicroLabel(StatusTag,1485.f,SumY+19.f,StatusLime ? Signal : GlassMicro,.5f,11.f);
    Box(1154,SumY+46.f,382,1.f,GlassSpec.CopyWithNewOpacity(0.55f));

    if (!Secured)
    {
        const int32 Corner=ScrewCount[Design];
        const float WY=SumY+58.f;
        MetricWell(1154,WY,382,102,6.f);
        MicroLabel(TEXT("CAPTIVE SCREWS"),1168,WY+12,GlassMicro,0.f,11.5f);
        MicroLabel(FString::Printf(TEXT("%d / 4 FASTENED"),Corner),1522,WY+12,Corner>0 ? Signal : WarnAmber,1.f,11.5f);
        HeroNum(FString::Printf(TEXT("%d / 4"),Corner),1168,WY+28,38.f,Corner==4 ? Signal : ReadoutWhite);
        SegBar(1168,WY+80,354,8,4,Corner/4.f,Signal);

        const bool DriverDrop=HandsOn && bDriverPicked && bToolHeld && !ToolDown;
        if (DriverDrop) bToolHeld=false;
        if (!bExploded && Gap<.03f)
        {
            const uint8 Packed=ScrewOrder[Design];
            for(int32 Slot=0; Slot<4; ++Slot)
            {
                const int32 I=(Packed>>(2*Slot))&3;
                const FVector2D P=OnGlass(ScrewPosition(I));
                const bool Next=Slot==Corner;
                const bool Hot=Slot>=Corner && Over(P.X-27,P.Y-27,54,54);
                const auto Color=Slot<Corner ? Signal : Hot ? HoverLime : WarnAmber;
                for(int32 J=0;J<24;++J)
                {
                    const double A=J*PI/12., B=(J+1)*PI/12.;
                    StrokeBench(P.X+17*FMath::Cos(A),P.Y+17*FMath::Sin(A),
                        P.X+17*FMath::Cos(B),P.Y+17*FMath::Sin(B),Color,Next || Hot ? 3.f : 1.5f);
                }
                if (DriverStart<0. && !Testing && (!HandsOn || bDriverPicked) &&
                    ((Hot && (ControlClick || DriverDrop)) || (Next && BenchEnter)))
                {
                    const int32 Delta=I^((Packed>>(2*Corner))&3);
                    ScrewOrder[Design]=uint8(Packed^(Delta<<(2*Slot))^(Delta<<(2*Corner)));
                    TurnDriver(false);
                    if (DriverStart>=0.) bToolHeld=false;
                    else ScrewOrder[Design]=Packed;
                }
            }
        }
    }
    else if (Tested)
    {
        const float WY=SumY+58.f;
        MetricWell(1154,WY,382,138,6.f);
        MicroLabel(TEXT("BENCHMARK SCORE"),1168,WY+12,GlassMicro,0.f,11.5f);
        MicroLabel(Eligible ? Money(Sim.ProjectedProfit(Design))+TEXT(" NET") : GB(Requested.MemoryGB)+TEXT(" REQ"),
            1522,WY+12,Eligible ? Signal : WarnAmber,1.f,11.5f);
        HeroNum(Digits(Lab.LastScore())+TEXT(" PTS"),1168,WY+28,36.f,Eligible ? Signal : WarnAmber);

        // Score scale shown ONLY once tested
        const int32 ScoreFloor=Sim.Starter() ? 7000 : 18000;
        const float SX=1168.f, SY=WY+82.f, SW=354.f;
        Round(SX,SY,SW,6,2,GlassBase);
        const float Rate=FMath::Clamp((Lab.LastScore()-ScoreFloor)/4000.f,0.f,1.f);
        Round(SX,SY,SW*Rate,6,2,Eligible ? Signal : WarnAmber);
        Box(SX+SW*Rate-1.5f,SY-5.f,3.f,16.f,ReadoutWhite);
        for (int32 I=0; I<=40; ++I)
        {
            const bool Major=I%10==0;
            const float X=SX+I*(SW/40.f);
            const bool Threshold=ScoreFloor+I*100==Sim.RequiredScore();
            Box(X,SY+9,Major ? 2 : 1,Major ? 8 : 4,Threshold ? Signal : GlassSpec);
            if (Major)
                MicroLabel(FString::FromInt(ScoreFloor/1000+I/10)+TEXT("K"),X,SY+22,
                    Threshold ? Signal : GlassMicro,I==0 ? 0.f : I==40 ? 1.f : .5f,10.5f);
        }

        const int32 InstalledVRAM=Lab.InstalledMemoryGB();
        const bool VramMet=InstalledVRAM>=Requested.MemoryGB;
        const bool ScoreMet=Lab.LastScore()>=Sim.RequiredScore();
        const FString StatusLine=Eligible ? FString(UTF8_TO_TCHAR(Sale53.Advice))
            : !VramMet ? FString::Printf(TEXT("Requires %d GB (%d GB fitted)"),Requested.MemoryGB,InstalledVRAM)
            : !ScoreMet ? FString::Printf(TEXT("Need %s PTS — tune in Relay"),*Digits(Sim.RequiredScore()))
            : !Secured ? TEXT("Fasten the cooler before pickup") : TEXT("Review the last run in Relay");
        if(Eligible)
        {
            const uint8 FinOrder=ScrewOrder[Design];
            const bool CrossTorque=(((FinOrder&3)^((FinOrder>>2)&3))==3);
            const FString Check53=FString::Printf(TEXT("Assembly marks %d/4   /   %s"),Sale53.Prep,
                !Certified50 ? TEXT("No stability award") : Sale53.Prep<3 ? TEXT("3 earn a review star") :
                !Sale53.Priority ? TEXT("Buyer goal pending") : CrossTorque ? TEXT("Cross-torque build") : TEXT("Certified"));
            Text(Check53,1158,WY+144.f,16.f,Sale53.Stars==5 ? Signal : WarnAmber,0,true,374);
        }
        Text(StatusLine,1158,WY+(Eligible ? 168.f : 146.f),16.f,Eligible ? ReadoutWhite : WarnAmber,0,false,374);
    }
    else
    {
        const float WY=SumY+58.f;
        MetricWell(1154,WY,382,98,6.f);
        MicroLabel(Testing ? TEXT("BENCHMARK PROGRESS") : TEXT("ORDER TARGET"),1168,WY+12,GlassMicro,0.f,11.5f);
        MicroLabel(GB(Requested.MemoryGB)+TEXT(" VRAM"),1522,WY+12,Signal,1.f,11.5f);
        HeroNum(Testing ? FString::Printf(TEXT("%d%%"),FMath::FloorToInt(Sim.Progress()*100.f)) : Digits(Sim.RequiredScore())+TEXT(" PTS"),
            1168,WY+28,36.f,Testing ? Signal : ReadoutWhite);
        if (Testing)
            SegBar(1168,WY+78,354,8,10,Sim.Progress(),Signal);
        else
            MicroLabel(SampleSpec.PowerWatts<=75 ? TEXT("60 W  \u2022  SLOT POWER") :
                (bRigConnected ? TEXT("RISER + AUX CONNECTED") :
                    bRiserSeated ? TEXT("AUX POWER DISCONNECTED") : TEXT("RISER + AUX REQUIRED")),
                1168,WY+76,SampleSpec.PowerWatts>75 && bRiserSeated && !bRigConnected ? WarnAmber : GlassMicro,0.f,11.f);
    }

    const float ActY=SumY+SumH-58.f;
    ToolBarY=ActY;
    bToolBarShowGuide=false;
    const bool PodShown40=!Testing && !GuestMat() && PowerPod37 && PowerPod37->IsVisible() &&
        !bToolHeld && !bExploded && PowerPoint37.X>60 && PowerPoint37.X<1062 &&
        PowerPoint37.Y>137 && PowerPoint37.Y<727;
    const bool PowerHot40=PodShown40 && Over(PowerPoint37.X-43.,PowerPoint37.Y-39.,86.,78.);
    if(PodShown40 && (PowerHot40 || (bRigConnected && !SeatingLead)))
    {
        const bool CanStart40=ReadyRig37() && !SeatingLead;
        const auto CapTint40=CanStart40 ? (PowerHot40 ? HoverLime : Signal) : WarnAmber;
        for(int Side40:{-1,1}) for(int End40:{-1,1})
        {
            const float X40=PowerPoint37.X+Side40*40.,Y40=PowerPoint37.Y+End40*36.;
            StrokeBench(X40,Y40,X40-Side40*12,Y40,CapTint40,2);
            StrokeBench(X40,Y40,X40,Y40-End40*12,CapTint40,2);
        }
        Round(PowerPoint37.X-79.,PowerPoint37.Y+38.,158,24,4,GlassBase);
        MicroLabel(CanStart40 ? (Tested ? TEXT("PRESS TO RETEST") : TEXT("PRESS TO TEST")) : !Secured ? TEXT("SEAT SCREWS") :
            bRiserSeated ? TEXT("CONNECT AUX") : TEXT("CHECK LEADS"),PowerPoint37.X,PowerPoint37.Y+44.f,
            CapTint40,.5f,12.f);
        if(PowerHot40 && ControlClick)
        {
            PressedPower37=Clock;
            if(ReadyRig37() && !SeatingLead && Sim.StartBenchmark(Revision))
            {
                LastTestedTuning=ActiveTuning;
                ArmRelay37();
                ViewTest();
                return;
            }
            Cue(Vectra::UiMiss);
            return;
        }
    }
    if (Testing || bRigConnected)
        Run=BenchKey(1154,ActY,382,EKeys::SpaceBar,Testing ? TEXT("View Live Test") :
            Tested ? TEXT("Open Relay") : TEXT("Open Relay to tune"),!Tested) || Pressed(EKeys::SpaceBar);
    else if (bExploded)
        Text(FString(TEXT("Close layers ["))+BenchBindings.BenchLabel(EKeys::E)+TEXT("] to connect rig"),1158,ActY+13,16,GlassMicro,0,true,370);
    else if (!Secured)
    {
        if (DriverStart>=0.)
        {
            const bool Zipping=Sim.Equipment().Has(Vectra::EquipDriver) && PlayerOwner && PlayerOwner->IsInputKeyDown(BenchBindings.Bench(EKeys::F)) && !Reversing;
            Text(Reversing ? TEXT("Releasing screws...") : Zipping ? TEXT("Zipping screws...") : TEXT("Tightening screw..."),1158,ActY+13,17,Signal,0,true);
        }
        else if (HandsOn && !bDriverPicked)
        {
            const bool DriverHot=PickupBay(4,TEXT("Pick Up PH1"),ToolCaption);
            if ((DriverHot && ControlClick) || BenchEnter)
            {
                bDriverPicked=true;
                PickupPoint=DriverHot ? FVector2D(MX,MY) : FVector2D(1040.,449.);
                bToolHeld=DriverHot && ControlClick && ToolDown;
                bDragging=false;
                Vectra::SetDriverAtRest(Office,false);
                Cue(Vectra::UiInstrument);
            }
        }
        else if (HandsOn)
        {
            const bool DriverHot=PickupBay(4,TEXT("Fasten Screw  \u2022  Drop"),CancelCaption);
            if (DriverHot && ControlClick)
            {
                bDriverPicked=bToolHeld=false;
                Vectra::SetDriverAtRest(Office,true);
                Cue(Vectra::UiBack);
            }
            if (bDriverPicked)
                PickupPoint=Mouse ? FVector2D(MX,MY) : OnGlass(ScrewPosition((ScrewOrder[Design]>>(2*ScrewCount[Design]))&3));
        }
        else if (QuickFit && (BenchKey(1154,ActY,382,EKeys::F,Sim.Equipment().Has(Vectra::EquipDriver) ? TEXT("Zip Screws") : TEXT("Fasten Screws"),true) || Pressed(EKeys::F)))
            TurnDriver(true);
        else if (!QuickFit) Text(TEXT("Click any loose screw"),1158,ActY+13,17,Signal,0,true,370);
    }
    else
    {
        const bool Separate=Sim.Starter() || HandsOn;
        const TCHAR* Action=!Separate ? TEXT("Connect Test Rig") : bRiserSeated ? TEXT("Connect Power") : TEXT("Seat PCIe Riser");
        if (!HandsOn) Attach=BenchKey(1154,ActY,382,EKeys::F,Action,!Tested) || Pressed(EKeys::F);
        if (Separate && Gap<.03f)
        {
            const auto P=OnGlass(bRiserSeated ? FVector(6.45,5.78,-.89) : FVector(-5.91,-3.32,-1.47));
            const bool Hot=Over(P.X-48,P.Y-48,96,96);
            if(HandsOn && !SeatingLead && (!bToolHeld || !Hot))
            {
                const auto Approach40=OnGlass(bRiserSeated ? FVector(10.25,5.78,-.89) : FVector(-10.11,-3.32,-1.47));
                const auto Axis40=(P-Approach40).GetSafeNormal();
                const FVector2D Wing40(-Axis40.Y,Axis40.X);
                const FVector2D End40=P-Axis40*30.;
                const FVector2D From40=End40-Axis40*28.;
                StrokeBench(From40.X,From40.Y,End40.X,End40.Y,Signal,2.f);
                for(double Side40:{-1.,1.})
                {
                    const auto Feather40=End40-Axis40*9.+Wing40*Side40*6.;
                    StrokeBench(Feather40.X,Feather40.Y,End40.X,End40.Y,Signal,2.f);
                }
                Round(P.X-66,P.Y-56,132,23,5,Graphite);
                MicroLabel(bRiserSeated ? TEXT("AUX POWER") : TEXT("PCIe RISER"),P.X,P.Y-50,Signal,.5f,11.f);
            }
            for (int SX : {-1,1}) for (int SY : {-1,1})
            {
                const float X=P.X+SX*26, Y=P.Y+SY*26;
                const FLinearColor RetCol=Hot ? Signal : Swatch(0xDCE4EC);
                StrokeBench(X,Y,X-SX*13,Y,RetCol,1.5f);
                StrokeBench(X,Y,X,Y-SY*13,RetCol,1.5f);
            }
            if (HandsOn)
                Attach=UseTool(bRiserSeated ? 6 : 5,P,bRiserSeated ? TEXT("Connect Power") : TEXT("Seat PCIe Riser"),0.f);
            else if (Hot && ControlClick) Attach=true;
        }
    }

    float BelowY=SumY+SumH+10.f;
    if (Tested && (!Pinned || (Runs37.Latest.Id && Runs37.Latest.Id!=Runs37.Pin.Id)))
    {
        SaveReference=BenchKey(1138,BelowY,414,EKeys::M,TEXT("Pin Comparison")) || Pressed(EKeys::M);
        BelowY+=54.f;
    }
    if (!Tested && !Testing && bRigConnected)
    {
        Recall=BenchKey(1138,BelowY,414,EKeys::T,TEXT("Open Relay")) || Pressed(EKeys::T);
        BelowY+=54.f;
    }
    if (Tested)
    {
        const bool VramMet=Lab.InstalledMemoryGB()>=Requested.MemoryGB;
        Recall=BenchKey(1138,BelowY,414,EKeys::T,TEXT("View Results")) || Pressed(EKeys::T);
        BelowY+=54.f;
        const auto ReviewTint50=Certified50 && !TurnMiss50 ? Signal : WarnAmber;
        const float ReviewH53=Eligible ? 85.f : 62.f;
        GlassPanel(1138,BelowY,414,ReviewH53,ReviewTint50,false,false,0.95f);
        Box(1138,BelowY+8,3,ReviewH53-16.f,ReviewTint50);
        FString Quote50=TEXT("Cannot ship yet");
        if(Eligible)
        {
            Quote50=FString::Printf(TEXT("%s %d/5 est.   /   %s"),UTF8_TO_TCHAR(Sim.BuyerName(Sim.JobIndex(),Sim.BuildSpec().Buyer)),
                Sale53.Stars,Certified50 ? TEXT("Certified") : TEXT("Score only"));
            if(Jae50) Quote50+=FString::Printf(TEXT("   /   %d/%d FPS"),Turn50,Sim.TurnGoal41(Sim.JobIndex()));
            Text(FString::Printf(TEXT("$%d pickup  -  $%d parts  =  $%d net"),Sale53.Pickup,Sale53.Parts,Sale53.Net()),
                1156,BelowY+34,17,ReadoutWhite,0,true,376);
        }
        Text(Quote50,1156,BelowY+10,17,ReviewTint50,0,true,376);
        Text(Eligible ? TEXT("Esc   Stand, then ")+BenchBindings.Label(EKeys::E)+TEXT(" at the mat to lift this result.") :
            !Secured ? FString(TEXT("Fasten all 4 screws first.")) : !VramMet ? FString(TEXT("Fit requested VRAM layout above.")) :
            BenchBindings.BenchLabel(EKeys::T)+TEXT("   Review the last run on Relay."),1156,BelowY+(Eligible ? 58.f : 34.f),15,GlassMicro,0,false,376);
    }
}

#include "BenchLift40.inl"
// The result screen identifies the fault. Keep the next physical
// operation visible on return, even after lifting the first layer.
if ((HandsOn || PowerFault41) && Fitted>=3 && !GuestMat() && !Testing && !InHand && !bToolHeld && !Securing)
{
    const auto& Fault39=AssemblyDefects[Design];
    const TCHAR* Reason39=PowerFault41 ? TEXT("Power stage damage") :
        Fault39.bLiquidMetalShort ? TEXT("Metal spill") :
        Fault39.bBoardScorch ? TEXT("Heat damage") :
        Fault39.bColdSolderJoint || Fault39.ColdMask ? TEXT("Cold solder") :
        !Fault39.bCoolerFilmRemoved ? TEXT("Cooler film still fitted") :
        Fault39.MissingVramPads ? TEXT("Missing memory pads") :
        Fault39.MisalignedVramPads ? TEXT("Pad overhang") :
        !Fault39.bThermalPasteApplied || Fault39.ThermalPasteCoverage<.80f ? TEXT("Thin die coverage") : nullptr;
    if(Reason39)
    {
        const TCHAR* Action39=bRigConnected || bRiserSeated ? TEXT("Unplug the rig") :
            HasScrews ? (bExploded ? TEXT("Close layers") : TEXT("Back out the screws")) :
            Complete ? TEXT("Lift the shroud") : TEXT("Lift the heatsink");
        GlassPanel(335,735,555,45,WarnAmber,false,false,.95f);
        Text(Reason39,351,748,16,WarnAmber,0,true,208);
        const float KW39=KeyPill(BenchBindings.BenchLabel(EKeys::U),572,745,24,false,false);
        Text(Action39,581+KW39,748,16,ReadoutWhite,0,true,298-KW39);
    }
}
GlassPanel(36,799,204,46,Signal,false,false,0.90f);
Text(BenchBindings.Label(EKeys::LeftMouseButton)+TEXT(" Orbit  /  ")+BenchBindings.Label(EKeys::RightMouseButton)+TEXT(" Zoom"),138,813,14.5f,GlassMicro,.5f,true,190);
if (BenchKey(249,799,170,EKeys::R,TEXT("Reset View"))) Turn=Tilt=0.f;
if(bToolHeld && !GuestMat() && Pressed(EKeys::U))
    ShowToast(CancelCaption+TEXT(" to put the tool down, then ")+BenchBindings.BenchLabel(EKeys::U)+TEXT(" to undo."),2.1f);
const bool Undo=!bToolHeld && !Service41.Confirming && Fitted>0 && !Testing && !Reflowing && DriverStart<0. &&
    (BenchKey(442,799,192,EKeys::U,(bRigConnected || bRiserSeated) ? TEXT("Unplug Rig") :
        HasScrews ? (GuestMat() ? TEXT("Back Out") : TEXT("Unscrew")) : Complete ? TEXT("Lift Shroud") :
        Fitted==3 ? TEXT("Lift Cooler") :
        HandsOn && Fitted==2 && Prep[Design]<=2 && PlacedPads[Design].Order ? TEXT("Lift Pad") :
        Fitted==2 && Prep[Design] ? (Prep[Design]==1 ? TEXT("Rework") : TEXT("Undo Prep")) :
        Fitted==1 && ChipCount>0 ? TEXT("Undo Chip") : TEXT("Undo Part")) || Pressed(EKeys::U) || PullUndo40);
const bool ToggleLayers=(!GuestMat() || (!bRigConnected && !bRiserSeated)) && !bToolHeld && Complete && !Testing && DriverStart<0. &&
    (BenchKey(657,799,223,EKeys::E,bExploded ? TEXT("Close Layers") : TEXT("Show Layers")) || Pressed(EKeys::E));
GlassPanel(1375,799,173,46,Signal,false,false,0.95f);
const float EscKW=KeyPill(TEXT("ESC"),1386,809,25.f,false,false);
Text(TEXT("Stand Up"),1396+EscKW,813,17,ReadoutWhite,0.f,true,100);

if (GuestMat())
{
    if (Chosen!=INDEX_NONE) {ReleasePart(); RequestMat(EMatOp::Select,Chosen);}
    else if (Undo)
    {
        ReleasePart();
        if (bExploded || Gap>.03f) bExploded=false;
        else RequestMat(EMatOp::Undo);
    }
    else if (!StencilNow && !Preparing && !Complete && (PlacePart || (QuickFit && Pressed(EKeys::F))))
    {
        ReleasePart();
        RequestMat(EMatOp::Part,Fitted);
        FitAt=bReducedMotion ? -10. : Clock-(PlacedByPointer ? LeadIn : 0.);
        if(!bMuted) Vectra::PlayAssembly(GetWorld(),Fitted+1,false);
    }
    else if (Attach) RequestMat(EMatOp::Lead,int32(bRiserSeated));
    else if (Run)
    {
        ShowBenchTool(0,{});
        if(Testing) ViewTest();
        else RequestMat(EMatOp::Test);
        return;
    }
    else if (Recall) {ShowBenchTool(0,{});ViewTest();return;}
    else if (SaveReference) RequestMat(EMatOp::Pin);
    else if (ToggleLayers && !bRigConnected && !bRiserSeated) bExploded=!bExploded;
}
else if (Chosen!=INDEX_NONE && Sim.Select(Chosen,Revision))
{
    Service41={};
    Gesture40.RepairFocus52=INDEX_NONE;
    bToolHeld=bDriverPicked=false; ToolCharge=0.f;
    Gesture40.Cool(); ReflowLiveTempC=25.f; bReflowHeatActive=false;
    Vectra::SetDriverAtRest(Office,true);
    ReleasePart();
    Gap=0.f; bExploded=false; FitAt=-10.; bRiserSeated=bRigConnected=false;
    Cue(Vectra::UiCompare);
}
else if (Undo && (bRigConnected || bRiserSeated))
{
    // Removing a lead cannot lift a fitted part, even on a cached result.
    UnplugAt37=bReducedMotion ? -10. : Clock;
    bUnplugPower37=bRigConnected && Sim.GetOrder().Lab.Board().PowerWatts>75;
    bRiserSeated=bRigConnected=false;
    UpdateHarness();
    if (!bMuted) Vectra::PlayAssembly(GetWorld(),5,true,0.f,&LabCenter);
}
else if (Undo && HasScrews)
{
    if (bExploded || Gap>.03f) bExploded=false;
    else if(ScrewOut40>=0)
    {
        const uint8 Before40=ScrewOrder[Design];
        ScrewOrder[Design]=uint8(Vectra::Bench39::BackOut(Before40,ScrewCount[Design],ScrewOut40));
        TurnDriver(false,true);
        if(DriverStart<0.) ScrewOrder[Design]=Before40;
    }
    else TurnDriver(true,true);
}
else if (Fitted==2 && Prep[Design]==3 && !GuestMat() && Pressed(EKeys::C))
{
    // Pressing [C] Clean Die after finishing paste returns cleanly to GPU TIM with the Alcohol Q-Tip active.
    Prep[Design]=2;
    bAlcoholEraser=true;
    bHadPrevPasteUV=false;
    Cue(Vectra::UiAdjust);
}
else if (Undo && Fitted==2 && Prep[Design]>0)
{
    if (Prep[Design]==3)
    {
        // Replace broken post-paste Undo lock-out by entering Alcohol Q-Tip eraser mode on the live paste canvas.
        Prep[Design]=2;
        bAlcoholEraser=true;
        bHadPrevPasteUV=false;
    }
    else if (HandsOn && Prep[Design]<=2 && PlacedPads[Design].Order)
    {
        const int32 LiftedPad=PlacedPads[Design].Last();
        PlacedPads[Design].Lift();
        if (LiftedPad>=0 && LiftedPad<8)
        {
            PlacedPadOffset[Design][LiftedPad]=FVector2D::ZeroVector;
            PlacedPadYaw[Design][LiftedPad]=0.f;
            PlacedPadCov[Design][LiftedPad]=0.f;
            PlacedPadOverhang[Design][LiftedPad]=false;
        }
        RecomputePadStats(Design,ChipCount);
        SetCraftStep(Vectra::Craft::Pads,false,TEXT("Pad lifted"),OnGlass(FVector::ZeroVector));
        Prep[Design]=1;
        PadAt=-10.;
    }
    else
    {
        if (Prep[Design]<=2)
        {
            PlacedPads[Design]={};
            for (int32 PIdx=0; PIdx<8; ++PIdx)
            {
                PlacedPadOffset[Design][PIdx]=FVector2D::ZeroVector;
                PlacedPadYaw[Design][PIdx]=0.f;
                PlacedPadCov[Design][PIdx]=0.f;
                PlacedPadOverhang[Design][PIdx]=false;
            }
            RecomputePadStats(Design,ChipCount);
            SetCraftStep(Vectra::Craft::Pads,false,TEXT("Pad lifted"),OnGlass(FVector::ZeroVector));
        }
        if(Prep[Design]==1)
        {
            // Undo must allow a fresh thermal cycle even for an over-limit
            // socket. The repair action can preserve successful neighbours.
            for(int32 Slot=0;Slot<=ChipCount;++Slot) ChipReflowTempC[Design][Slot]=25.f;
            ReflowLiveTempC=25.f;
            bReflowScorchTriggered=bReflowHeatActive=false;
            SetCraftStep(Vectra::Craft::Joints,false,TEXT("Reflow reset"),OnGlass(FVector::ZeroVector));
        }
        --Prep[Design];
    }
    Cue(Vectra::UiBack);
}
else if (Undo && !ScrewCount[Design] && Sim.UndoFit(Revision))
{
    ReleasePart();
    Gap=0.f; bExploded=false; FitAt=-10.; bRiserSeated=bRigConnected=false;
    if(Fitted==3 && PowerFault41)
        ShowToast(TEXT("Power stage exposed. Use the wand to free the damaged part."),3.f);
    if(!PowerFault41) ResetBenchFailure();
    if (Fitted==3)
    {
        ScrewCount[Design]=0;
        Prep[Design]=PlacedPads[Design].Count()==ChipCount ? 2 : 1; // Leave undisturbed memory pads in place.
        // The cooler takes the central film with it. Conductive residue on
        // the collar remains in place to be swabbed after lifting it.
        if(PasteKindMask[Design].Num()==PasteCanvasRes*PasteCanvasRes &&
            PasteMask[Design].Num()==PasteKindMask[Design].Num())
        {
            for(int32 Row=0;Row<PasteCanvasRes;++Row)
                for(int32 Col=0;Col<PasteCanvasRes;++Col)
                {
                    const int32 At=Row*PasteCanvasRes+Col;
                    if(PasteKindMask[Design][At]==2 && (Row<40 || Row>215 || Col<40 || Col>215)) continue;
                    PasteMask[Design][At]=PasteKindMask[Design][At]=0;
                }
            DiePaintMask[Design]=0;
            bPasteCanvasDirty=true;
        }
        else ClearPasteCanvas(Design);
        RecomputePasteStats(Design);
        bAlcoholEraser=false;
        RecomputePadStats(Design,ChipCount);
    }
    if (Fitted<=2)
    {
        PlacedPads[Design]={};
        for (int32 PIdx=0; PIdx<8; ++PIdx) { PlacedPadOffset[Design][PIdx]=FVector2D::ZeroVector; PlacedPadYaw[Design][PIdx]=0.f; }
    }
    if (Fitted<=2) Prep[Design]=0;
    if (Fitted<=1) ResetAssemblyDefects(Design,true);
    if (Fitted==1 && ChipCount==0) bStenciled[Design]=false;
    bDriverPicked=false;
    Vectra::SetDriverAtRest(Office,true);
    const int32 Removed=Fitted==1 && ChipCount>0 ? 2 : Fitted;
    if (!bMuted) Vectra::PlayAssembly(GetWorld(),Removed,true);
}
else if (!StencilNow && !Preparing && !Complete && !bPeeledFilmThisFrame && !CoolerFilmBlocksDrag() && (PlacePart || (QuickFit && Pressed(EKeys::F))) && Sim.FitNext(Revision))
{
    if (Fitted==0)
    {
        if(!bSiliconRolled[Design]) RollSiliconQuality(Design);
        ResetAssemblyDefects(Design,true);
        if(!PowerFault41) ResetBenchFailure();
    }
    ReleasePart();
    FitAt=bReducedMotion ? -10. : GetWorld()->GetTimeSeconds() - (PlacedByPointer ? LeadIn : 0.);
    if (!bMuted) Vectra::PlayAssembly(GetWorld(),Fitted+1,false,(!PlacedByPointer && !bReducedMotion) ? .14f : 0.f);
}
else if (Attach) ConnectRig();
else if (Run) { ShowBenchTool(0,{}); StartTest(); return; }
else if (Recall) { ShowBenchTool(0,{}); ViewTest(); return; }
else if (SaveReference && Sim.Mount(Revision,true)) { Pin37(); Cue(Vectra::UiPin); }
else if (ToggleLayers) { bExploded=!bExploded; bRiserSeated=bRigConnected=false; }
const float LayerTarget=bExploded ? 1.f : 0.f;
Gap=bReducedMotion ? LayerTarget : FMath::FInterpTo(Gap,LayerTarget,Dt,7.f);
UpdateCard();
if(PartLift40>0. && !Undo && !ToggleLayers && Chosen==INDEX_NONE && !PlacePart)
{
    auto* Moving40=Complete ? Shroud.Get() : Cooler.Get();
    Moving40->SetRelativeLocation(FVector(0.,0.,(Complete ? 1.7 : 0.)+PartLift40));
}
PresentPart();
ShowBenchTool(Chosen!=INDEX_NONE || Undo || ToggleLayers ? 0 : PickupKind,PickupPoint);
return;
