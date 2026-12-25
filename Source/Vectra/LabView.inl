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
const bool Eligible=Sim.MeetsSpec() && Secured && BenchFailState==Vectra::EBenchFailReason::None && !bVrmScorched[Design];
const auto& Baseline = Order.Reference();
const bool Pinned = Order.HasReference() && Baseline.MemoryGB==SampleSpec.MemoryGB;
// A layout and its thermal preparation travel together across views.
constexpr double ReflowSeconds=3.2;
const bool Reflowing=ReflowDesign==Design;
const bool Preparing=PreparingBoard();
const bool HandsOn=Sim.Equipment().Mask!=Vectra::EquipmentLegacy;
const bool QuickFit=!Sim.Starter() || Sim.Tier()>0;
const bool HasScrews=Complete && ScrewCount[Design]>0;
const bool Reversing=Securing && TurnLast<TurnFirst;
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
    bBenchGuide=!bBenchGuide;
    ShowBenchTool(0,{});
    bToolHeld=false; ToolCharge=0.f;
    bDragging=false;
    return;
}
if (bBenchGuide)
{
    const bool PowerLead=SampleSpec.PowerWatts>75;
    const int Row=Fitted==0 ? 0 : Fitted==1 ? 1 : Preparing ? 2+Prep[Design] :
        !Complete ? 5 : !Secured ? 6 : !bRigConnected ? 7 : 8;
    const FString Steps[]={
        NeedsStencil() ? TEXT("Draw solder paste across the stencil before placing the packages.") : TEXT("Drag the processor onto the square footprint. Follow the corner marks."),
        FString::Printf(TEXT("Fit %d memory packages, %d GB each. Start at M01."),ChipTotal,SampleSpec.PackageGB),
        HandsOn ? TEXT("Take the heat gun from the left. Hold it over the die to reflow the solder.") : TEXT("Run the reflow head. Heat melts solder under the chips. Let it cool."),
        TEXT("Set heat pads on populated memory. They bridge the cooler gap."),
        TEXT("Dispense paste on the GPU die for even contact with the heatsink."),
        TEXT("Seat the heatsink first. Lower the fan shroud over the fins."),
        HandsOn ? TEXT("Drag the driver to any screw. Click the others. Right-click or Backspace to drop.") : TEXT("Tighten the four captive screws. Start at any corner."),
        PowerLead ? TEXT("Seat the PCIe riser and connect the auxiliary power lead.") :
                    TEXT("Seat the PCIe riser. This board gets all its power from the slot."),
        FString::Printf(TEXT("Press %s to test. Your customer needs %d GB and %s points."),*BenchBindings.BenchLabel(EKeys::SpaceBar),Requested.MemoryGB,*Digits(Sim.RequiredScore()))};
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
    Text(BenchBindings.BenchLabel(EKeys::U)+TEXT("  /  Disconnect first. Back out each screw before lifting the shroud."),288,668,20,White);
    Text(QuickFit ? BenchBindings.BenchLabel(EKeys::F)+TEXT("  /  Quick fit available") : TEXT("Deliver your first card to unlock quick fit."),288,704,19,Signal);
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

// Dynamic inspection zoom & subtle background DOF during precision prep steps
// (Hot-Air Reflow, Memory pads, Liquid Metal), pulling back for cooler mounting.
if (!bAutomated && ViewCamera)
{
    auto* LensComp=ViewCamera->GetCameraComponent();
    const float TargetFOV=Preparing ? 37.5f : 44.0f;
    const float CurFOV=LensComp->FieldOfView;
    if (!FMath::IsNearlyEqual(CurFOV,TargetFOV,0.05f))
        LensComp->SetFieldOfView(bReducedMotion ? TargetFOV : FMath::FInterpTo(CurFOV,TargetFOV,Dt,5.5f));
    LensComp->PostProcessSettings.bOverride_DepthOfFieldFocalDistance=true;
    LensComp->PostProcessSettings.DepthOfFieldFocalDistance=88.f;
    LensComp->PostProcessSettings.bOverride_DepthOfFieldFstop=true;
    LensComp->PostProcessSettings.DepthOfFieldFstop=Preparing ? 2.8f : 4.2f;
}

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
    static const TCHAR* Stages[5]={TEXT("PASTE"),TEXT("CHIPS"),TEXT("REFLOW"),TEXT("TIM/PADS"),TEXT("COOLER")};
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
if (StencilNow)
{
    Round(1094,738,454,51,5,Graphite);
    Text(TEXT("Apply solder paste before placing chips"),1110,752,20,White,0,true,417);
}
else if (Preparing)
{
    CurrentAssemblyDefects(Design);
    const int Step=Prep[Design];
    bool TouchBoard=false;
    const TCHAR* Names[]={TEXT("Hot-Air Reflow"),TEXT("Memory Pads"),TEXT("GPU TIM")};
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
    if (Step==0)
    {
        // Per-chip Hot-Air Reflow across GPU die (0) AND each installed VRAM chip (1..ChipCount).
        const int32 TotalChips=1+ChipCount;
        int32 ReflowedChips=0;
        float PeakChipTemp=25.f;
        for (int32 J=0; J<TotalChips; ++J)
        {
            const float CT=Reflowing ? (25.f+202.f*FMath::Sin(FMath::Clamp(Phase*1.25f,0.f,1.f)*PI*.5f)) : FMath::Max(25.f,ChipReflowTempC[Design][J]);
            PeakChipTemp=FMath::Max(PeakChipTemp,CT);
            const bool ChipDone=CT>=215.f && CT<=250.f;
            const bool ChipScorch=CT>250.f;
            if (ChipDone) ++ReflowedChips;
            const float Sheen=FMath::Clamp((CT-165.f)/55.f,0.f,1.f);
            const FLinearColor JointCol=ChipScorch ? FaultRed : FMath::Lerp(Swatch(0x525A61),Swatch(0xF0F8FF),Sheen);
            const auto JP=OnGlass((J==0 ? FVector::ZeroVector : MemoryPad(J-1))+FVector(0.,0.,-1.45));
            const float Half=J==0 ? 24.f : 13.f;
            for (int32 S=-1; S<=1; S+=2)
            {
                Box(JP.X+S*Half-2.f,JP.Y-Half*.6f,4.f,Half*1.2f,JointCol);
                Box(JP.X-Half*.6f,JP.Y+S*Half-2.f,Half*1.2f,4.f,JointCol);
            }
            if (ChipDone)
            {
                Box(JP.X-Half+3.f,JP.Y-Half+3.f,5.f,2.f,White);
                Box(JP.X+Half-8.f,JP.Y+Half-5.f,5.f,2.f,White);
                StrokeBench(JP.X-Half-3,JP.Y-Half-3,JP.X+Half+3,JP.Y-Half-3,Signal,1.8f);
                StrokeBench(JP.X-Half-3,JP.Y+Half+3,JP.X+Half+3,JP.Y+Half+3,Signal,1.8f);
            }
            else if (CT>50.f)
            {
                Readout(FString::Printf(TEXT("%.0f\u00B0"),CT),JP.X,JP.Y-Half-15.f,11.f,ChipScorch ? FaultRed : WarnAmber,.5f);
            }
        }
        const float DispTemp=Reflowing ? PeakChipTemp : (ReflowLiveTempC>30.f ? ReflowLiveTempC : PeakChipTemp);
        const bool InBand=DispTemp>=215.f && DispTemp<=235.f;
        const bool ScorchedNow=DispTemp>250.f;
        const FLinearColor TempCol=ScorchedNow ? FaultRed : InBand ? Signal : (DispTemp>235.f ? WarnAmber : ReadoutWhite);
        const float WY=CardY+58.f;
        MetricWell(1154,WY,382,126,6.f);
        MicroLabel(TEXT("REFLOW TARGET  215-235 \u00B0C"),1168,WY+12,GlassMicro,0.f,11.f);
        MicroLabel(FString::Printf(TEXT("%d / %d CHIPS"),ReflowedChips,TotalChips),1522,WY+12,ReflowedChips==TotalChips ? Signal : TempCol,1.f,11.5f);
        HeroNum(FString::Printf(TEXT("%.0f \u00B0C"),DispTemp),1168,WY+30,40.f,TempCol);
        const float GX=1168.f, GY=WY+84.f, GW=354.f, GH=12.f;
        const auto TempX=[&](float C){ return GX+GW*FMath::Clamp((C-25.f)/250.f,0.f,1.f); };
        Round(GX,GY,GW,GH,3.f,GlassBase);
        Box(TempX(215.f),GY-2.f,TempX(235.f)-TempX(215.f),GH+4.f,Signal.CopyWithNewOpacity(.32f));
        Box(TempX(215.f),GY-3.f,2.f,GH+6.f,Signal);
        Box(TempX(235.f),GY-3.f,2.f,GH+6.f,Signal);
        Box(TempX(250.f),GY,GX+GW-TempX(250.f),GH,FaultRed.CopyWithNewOpacity(.35f));
        Box(TempX(250.f),GY-3.f,2.f,GH+6.f,FaultRed);
        Round(GX,GY+2.f,FMath::Max(0.f,TempX(DispTemp)-GX),GH-4.f,2.f,TempCol);
        MicroLabel(TEXT("25\u00B0"),GX,GY+18.f,GlassMicro,0.f,10.5f);
        MicroLabel(TEXT("215\u00B0"),TempX(215.f),GY+18.f,Signal,.5f,10.5f);
        MicroLabel(TEXT("250\u00B0"),TempX(250.f),GY+18.f,FaultRed,.5f,10.5f);
        MicroLabel(TEXT("275\u00B0"),GX+GW,GY+18.f,GlassMicro,1.f,10.5f);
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
        const bool LmBtnHot=!GuestMat() && Over(1348,SelY,188,32);
        Round(1154,SelY,186,32,5,PasteSel ? Signal : (PasteBtnHot ? BenchHover : GlassWell));
        MicroLabel(TEXT("STD PASTE"),1247,SelY+10,PasteSel ? GlassBase : ReadoutWhite,.5f,12.f);
        Round(1348,SelY,188,32,5,LmSel ? FLinearColor(.68f,.84f,.96f,1.f) : (LmBtnHot ? BenchHover : GlassWell));
        MicroLabel(TEXT("LIQUID METAL -8\u00B0"),1442,SelY+10,LmSel ? GlassBase : ReadoutWhite,.5f,11.5f);
        if (ControlClick && PasteBtnHot && Def.bUseLiquidMetal)
        {
            Def.bUseLiquidMetal=false;
            Def.bLiquidMetalShort=false;
            Cue(Vectra::UiAdjust);
        }
        if (ControlClick && LmBtnHot && !Def.bUseLiquidMetal)
        {
            Def.bUseLiquidMetal=true;
            Cue(Vectra::UiAdjust);
        }
        const float TapeY=SelY+38.f;
        const bool TapeHot=!GuestMat() && Over(1154,TapeY,186,32);
        const bool CleanHot=!GuestMat() && Over(1348,TapeY,188,32);
        Round(1154,TapeY,186,32,5,Def.bBarrierTapeApplied ? FLinearColor(.22f,.18f,.06f,1.f) : (TapeHot ? BenchHover : GlassWell));
        const float TapeKW=KeyPill(TEXT("B"),1162,TapeY+5,21.f,false,TapeHot);
        Text(Def.bBarrierTapeApplied ? TEXT("Tape: ON") : TEXT("Barrier Tape"),
             1168+TapeKW,TapeY+7,14.f,Def.bBarrierTapeApplied ? WarnAmber : GlassMicro,0.f,Def.bBarrierTapeApplied,136.f);
        Round(1348,TapeY,188,32,5,bAlcoholEraser ? FLinearColor(.10f,.28f,.36f,1.f) : (CleanHot ? BenchHover : GlassWell));
        const float CleanKW=KeyPill(TEXT("C"),1356,TapeY+5,21.f,false,CleanHot);
        Text(bAlcoholEraser ? TEXT("Alcohol Swab ON") : TEXT("Clean Die"),
             1362+CleanKW,TapeY+7,14.f,bAlcoholEraser ? FLinearColor(.52f,.94f,1.f) : GlassMicro,0.f,bAlcoholEraser,138.f);
        if (!GuestMat() && ((ControlClick && TapeHot) || Pressed(EKeys::B)))
        {
            Def.bBarrierTapeApplied=!Def.bBarrierTapeApplied;
            if (Def.bBarrierTapeApplied) Def.bLiquidMetalShort=false;
            Cue(Vectra::UiAdjust);
        }
        if (!GuestMat() && ((ControlClick && CleanHot) || Pressed(EKeys::C)))
        {
            bAlcoholEraser=!bAlcoholEraser;
            bHadPrevPasteUV=false;
            Cue(Vectra::UiAdjust);
        }
        const int32 DieCovPct=FMath::RoundToInt(FMath::Clamp(Def.ThermalPasteCoverage,0.f,1.f)*100.f);
        const float WY=TapeY+40.f;
        MetricWell(1154,WY,382,102,6.f);
        MicroLabel(bAlcoholEraser ? TEXT("ALCOHOL Q-TIP ERASER") : TEXT("DIE COVERAGE"),1168,WY+12,
            bAlcoholEraser ? FLinearColor(.52f,.94f,1.f) : GlassMicro,0.f,11.5f);
        if (Def.bLiquidMetalShort) MicroLabel(TEXT("SMD SPILL!"),1522,WY+12,FaultRed,1.f,11.5f);
        HeroNum(FString::Printf(TEXT("%d%%"),DieCovPct),1168,WY+28,40.f,Def.bLiquidMetalShort ? FaultRed : (DieCovPct>=75 ? Signal : ReadoutWhite));
        SegBar(1168,WY+80,354,8,8,DieCovPct/100.f,Def.bLiquidMetalShort ? FaultRed : (Def.bUseLiquidMetal ? FLinearColor(.78f,.90f,1.f) : Signal));

        // Die perimeter guide + Kapton barrier tape (the real 3D glossy paste bead / mirror-chrome
        // Liquid Metal puddle expands organically on the silicon die itself).
        const auto DieP=OnGlass(FVector(0.,0.,-1.37));
        const float Cell=14.f, HalfGrid=2.f*Cell;
        if (Def.bBarrierTapeApplied)
        {
            const FLinearColor Kapton(.92f,.68f,.12f,.72f);
            Box(DieP.X-HalfGrid-14.f,DieP.Y-HalfGrid-14.f,2.f*HalfGrid+28.f,10.f,Kapton);
            Box(DieP.X-HalfGrid-14.f,DieP.Y+HalfGrid+4.f,2.f*HalfGrid+28.f,10.f,Kapton);
            Box(DieP.X-HalfGrid-14.f,DieP.Y-HalfGrid-4.f,10.f,2.f*HalfGrid+8.f,Kapton);
            Box(DieP.X+HalfGrid+4.f,DieP.Y-HalfGrid-4.f,10.f,2.f*HalfGrid+8.f,Kapton);
        }
        for (int32 S : {-1,1})
        {
            StrokeBench(DieP.X-HalfGrid,DieP.Y+S*HalfGrid,DieP.X+HalfGrid,DieP.Y+S*HalfGrid,Signal.CopyWithNewOpacity(.35f),1.2f);
            StrokeBench(DieP.X+S*HalfGrid,DieP.Y-HalfGrid,DieP.X+S*HalfGrid,DieP.Y+HalfGrid,Signal.CopyWithNewOpacity(.35f),1.2f);
        }
        if (Def.bLiquidMetalShort)
        {
            Round(DieP.X+HalfGrid+9.f,DieP.Y-8.f,9.f,7.f,3.5f,FLinearColor(.92f,.96f,1.f,.96f));
            Round(DieP.X+HalfGrid+15.f,DieP.Y+4.f,7.f,6.f,3.f,FaultRed.CopyWithNewOpacity(.85f));
        }
    }

    // Helper to finalize per-chip Hot-Air Reflow across GPU die + all installed VRAM chips.
    const auto CommitSkillReflow=[&]()
    {
        auto& Def=AssemblyDefects[Design];
        const int32 TotalChips=1+ChipCount;
        float MinChipT=999.f, MaxChipT=25.f;
        int32 ColdCount=0;
        for (int32 J=0; J<TotalChips; ++J)
        {
            const float CT=FMath::Max(25.f,ChipReflowTempC[Design][J]);
            MinChipT=FMath::Min(MinChipT,CT);
            MaxChipT=FMath::Max(MaxChipT,CT);
            if (CT<215.f) ++ColdCount;
        }
        Def.PeakReflowTempC=MaxChipT;
        Def.TotalVramChips=uint8_t(ChipCount);
        if (MaxChipT>250.f)
        {
            Def.bColdSolderJoint=(ColdCount>0);
            Def.bBoardScorch=true;
            if (!bReflowScorchTriggered)
            {
                SiliconQuality[Design]=FMath::Max(0.74f,CurrentSiliconQuality(Design)-0.10f);
                bReflowScorchTriggered=true;
            }
            Cue(Vectra::UiMiss);
            ShowToast(FString::Printf(TEXT("Board Scorch (%.0f \u00B0C > 250 \u00B0C) — PCB heat damage & degraded silicon!"),MaxChipT),4.4f);
        }
        else if (ColdCount>0)
        {
            Def.bColdSolderJoint=true;
            Def.bBoardScorch=false;
            Cue(Vectra::UiMiss);
            ShowToast(FString::Printf(TEXT("Cold Solder Joint: %d chip(s) below 215 \u00B0C — risk of VRAM/artifact errors in Relay!"),ColdCount),4.4f);
        }
        else
        {
            Def.bColdSolderJoint=false;
            Def.bBoardScorch=false;
            OptimalStepPulseAt=Clock;
            Cue(Vectra::UiConfirm);
            ShowToast(FString::Printf(TEXT("All %d chips cleanly reflowed (215-235 \u00B0C)!"),TotalChips),2.6f);
        }
        Prep[Design]=1;
        bReflowHeatActive=false;
        bReflowScorchTriggered=false;
        ReflowLiveTempC=25.f;
        bToolHeld=false;
        ToolCharge=0.f;
        UpdateCard();
        ShowBenchTool(0,{});
    };

    if (Reflowing)
    {
        const TCHAR* PhaseText=Phase<.26f ? TEXT("Preheating") : Phase<.52f ? TEXT("Soaking") :
            Phase<.75f ? TEXT("Reflowing solder") : TEXT("Cooling");
        Text(PhaseText,1158,ToolBarY+10.f,20,Signal,0,true);
        Readout(FString::Printf(TEXT("%d%%"),int32(Phase*100.f)),1530,ToolBarY+10.f,20,ReadoutWhite,1);
    }
    else if (Step==0 && !bAutomated && !GuestMat())
    {
        // Per-chip Hot-Air Reflow wand following cursor over GPU die AND each VRAM module.
        const auto TargetPoint=OnGlass(FVector(0.,0.,-1.37));
        const int32 TotalChips=1+ChipCount;
        bool HeatingNow=false;
        int32 AimedChip=INDEX_NONE;
        if (HandsOn)
        {
            const bool Hot=PickupBay(1,bToolHeld ? TEXT("Sweep Chips  \u2022  Drop") : TEXT("Sweep Wand"),
                bToolHeld ? TEXT("R-CLICK") : TEXT("HOLD ")+ToolCaption);
            BeginStroke(Hot && ControlClick);
            if (bBenchKeyTool)
            {
                AimedChip=INDEX_NONE;
                for (int32 J=0; J<TotalChips; ++J) if (ChipReflowTempC[Design][J]<224.f) { AimedChip=J; break; }
            }
            else if (Over(TargetPoint.X-46,TargetPoint.Y-46,92,92)) AimedChip=0;
            else
            {
                for (int32 CI=0; CI<ChipCount; ++CI)
                {
                    const auto CP=OnGlass(MemoryPad(CI)+FVector(0.,0.,-1.37));
                    if (Over(CP.X-34,CP.Y-34,68,68)) { AimedChip=1+CI; break; }
                }
            }
            const auto AimPt=AimedChip>0 ? OnGlass(MemoryPad(AimedChip-1)+FVector(0.,0.,-1.37)) : TargetPoint;
            const auto Tint=bToolHeld && AimedChip!=INDEX_NONE ? White : StudioLime;
            for(int A : {-1,1}) for(int B : {-1,1})
            {
                const float X=AimPt.X+A*22, Y=AimPt.Y+B*22;
                StrokeBench(X,Y,X-A*9,Y,Tint,2);
                StrokeBench(X,Y,X,Y-B*9,Tint,2);
            }
            if (bToolHeld)
            {
                // Keep the hot-air rework wand equipped across all chips (GPU + VRAM) until 3/3 are
                // reflowed or cancelled via Right-click / Backspace.
                PickupPoint=bBenchKeyTool ? AimPt : FVector2D(MX,MY);
                HeatingNow=(bBenchKeyTool || ToolDown) && AimedChip!=INDEX_NONE;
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
                for (int32 J=0; J<TotalChips; ++J) if (ChipReflowTempC[Design][J]<224.f) { AimedChip=J; break; }
            }
        }

        if (HeatingNow && AimedChip!=INDEX_NONE)
        {
            if (!bReflowHeatActive && !bMuted) Vectra::PlayReflow(GetWorld(),LabCenter,Home.Contacts);
            bReflowHeatActive=true;
            float& CT=ChipReflowTempC[Design][AimedChip];
            if (CT<25.f) CT=25.f;
            const float Rate=CT<195.f ? 95.f : 42.f;
            CT=FMath::Min(272.f,CT+Rate*FMath::Min(Dt,.08f));
            ReflowLiveTempC=CT;
            ToolCharge=FMath::Clamp((CT-25.f)/210.f,0.f,1.f);
            // Warm orange-red heat shimmer & faint rising flux-smoke wisps while heating!
            const auto ChipPt=AimedChip>0 ? OnGlass(MemoryPad(AimedChip-1)+FVector(0.,0.,-1.37)) : TargetPoint;
            const FVector2D BadgeAt=(bBenchKeyTool || !HandsOn) ? ChipPt : FVector2D(MX,MY);
            if (!bReducedMotion && CT>110.f)
            {
                const float HeatVis=FMath::Clamp((CT-110.f)/125.f,0.f,1.f);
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
            const bool InBand=CT>=215.f && CT<=235.f;
            const bool Scorched=CT>250.f;
            const FLinearColor BadgeCol=Scorched ? FaultRed : InBand ? Signal : (CT>235.f ? WarnAmber : ReadoutWhite);
            Round(BadgeAt.X-46,BadgeAt.Y+36,92,26,4,Graphite);
            Readout(FString::Printf(TEXT("%.0f \u00B0C"),CT),BadgeAt.X,BadgeAt.Y+42,16,BadgeCol,.5f);
            if (Scorched && !bReflowScorchTriggered)
            {
                bReflowScorchTriggered=true;
                AssemblyDefects[Design].bBoardScorch=true;
                SiliconQuality[Design]=FMath::Max(0.74f,CurrentSiliconQuality(Design)-0.10f);
                Cue(Vectra::UiMiss);
                ShowToast(TEXT("WARNING: >250 \u00B0C BOARD SCORCH! Move wand off chip immediately!"),3.4f);
            }
            if (CT>=268.f) { CommitSkillReflow(); return; }
        }
        else
        {
            bReflowHeatActive=false;
            ReflowLiveTempC=FMath::Max(25.f,ReflowLiveTempC-90.f*Dt);
        }

        // Count reflowed chips; auto-advance cleanly once ALL chips (GPU + VRAM) hit 215-235 C,
        // or allow manual early finish (leaving cold VRAM chips triggers Cold Solder Joint).
        int32 DoneChips=0, HeatedAny=0;
        for (int32 J=0; J<TotalChips; ++J)
        {
            if (ChipReflowTempC[Design][J]>=215.f) ++DoneChips;
            if (ChipReflowTempC[Design][J]>=70.f) ++HeatedAny;
        }
        if (DoneChips==TotalChips && !HeatingNow) { CommitSkillReflow(); return; }
        if (HeatedAny>0)
        {
            const float EarlyY=ToolBarY+52.f;
            const bool DoneHot=Over(1154,EarlyY,382,34);
            Round(1154,EarlyY,382,34,5,DoneHot ? BenchHover : GlassWell);
            Text(DoneChips==TotalChips ? TEXT("Continue") :
                 FString::Printf(TEXT("Finish Early (%d / %d)"),DoneChips,TotalChips),
                 1345,EarlyY+8,14,DoneHot ? (DoneChips==TotalChips ? Signal : WarnAmber) : GlassMicro,.5f,true,360);
            if (ControlClick && DoneHot) { CommitSkillReflow(); return; }
        }
    }
    else if (Step==2 && !bAutomated && !GuestMat())
    {
        // True MS-Paint 256x256 canvas for thermal paste / liquid metal + Isopropyl Alcohol Q-Tip eraser.
        const auto DieP=OnGlass(FVector(0.,0.,-1.37));
        auto& Def=AssemblyDefects[Design];
        bool PaintingNow=false;
        if (HandsOn)
        {
            const FString ToolLabel=bAlcoholEraser ? TEXT("Scrub Die  \u2022  Drop") :
                (Def.bUseLiquidMetal ? TEXT("Paint Liquid Metal") : TEXT("Paint Die"));
            const bool Hot=PickupBay(3,ToolLabel,bToolHeld ? TEXT("R-CLICK") : TEXT("HOLD ")+ToolCaption);
            BeginStroke(Hot && ControlClick);
            if (!bToolHeld && ControlClick && Over(DieP.X-95,DieP.Y-95,190,190))
            {
                bToolHeld=true;
                bBenchKeyTool=false;
                ToolCharge=0.f;
                bDragging=false;
            }
            if (bToolHeld)
            {
                PickupPoint=bBenchKeyTool ? DieP : FVector2D(MX,MY);
                PaintingNow=bBenchKeyTool || ToolDown;
                if (!PaintingNow) bHadPrevPasteUV=false;
            }
            else bHadPrevPasteUV=false;
        }
        else
        {
            const bool BtnHot=Over(1154,ToolBarY,382,44);
            const bool HoldKey=PlayerOwner && PlayerOwner->IsInputKeyDown(BenchBindings.Bench(EKeys::F));
            const bool HoldBtn=BtnHot && ToolDown;
            const bool PaintMouse=ToolDown && Over(DieP.X-100,DieP.Y-100,200,200);
            Round(1154,ToolBarY,382,44,6,(HoldKey || HoldBtn) ? HoverLime : (BtnHot ? HoverLime : Signal));
            const float KW=KeyPill(BenchBindings.BenchLabel(EKeys::F),1164,ToolBarY+10,24.f,true,HoldKey || HoldBtn);
            Text(bAlcoholEraser ? TEXT("Drag to Scrub Die") : TEXT("Hold to Paint Die"),1174+KW,ToolBarY+13,17,GlassBase,0,true,260);
            PaintingNow=HoldKey || HoldBtn || PaintMouse;
            if (!PaintingNow) bHadPrevPasteUV=false;
        }
        if (PaintingNow)
        {
            if (bBenchKeyTool || (!HandsOn && !Over(DieP.X-100,DieP.Y-100,200,200)))
            {
                // Smooth spiral fill when using keyboard hold
                ToolCharge=FMath::Min(1.f,ToolCharge+FMath::Min(Dt,.08f)*1.35f);
                const float Ang=ToolCharge*6.28318f*2.5f;
                const float Rad=0.28f*ToolCharge;
                const FVector2D CurUV(0.5+Rad*FMath::Cos(Ang),0.5+Rad*FMath::Sin(Ang));
                StampPasteCanvas(Design,bHadPrevPasteUV ? PrevPasteUV : CurUV,CurUV,Def.bUseLiquidMetal,bAlcoholEraser);
                PrevPasteUV=CurUV;
                bHadPrevPasteUV=true;
                if (ToolCharge>=0.98f && !bAlcoholEraser)
                {
                    FillPasteCanvas(Design,Def.bUseLiquidMetal);
                    Prep[Design]=3;
                    bToolHeld=false; ToolCharge=0.f; bHadPrevPasteUV=false;
                    Cue(Vectra::UiConfirm);
                    UpdateCard(); PresentPart(); ShowBenchTool(0,{}); return;
                }
            }
            else
            {
                // Direct 3D board-plane raycast into the 256x256 canvas UV space ([-2.80, +2.80] cm)
                const FVector LocalRay=Inspection.InverseTransformVector(ViewRay(FVector2D(MX,MY)));
                if (LocalRay.Z<-.001 && LocalEye.Z>-1.37)
                {
                    const FVector Hit=LocalEye+LocalRay*((-1.37-LocalEye.Z)/LocalRay.Z);
                    constexpr double HalfCM=2.80;
                    if (FMath::Abs(Hit.X)<=HalfCM && FMath::Abs(Hit.Y)<=HalfCM)
                    {
                        const FVector2D CurUV((Hit.X+HalfCM)/(2.*HalfCM),(Hit.Y+HalfCM)/(2.*HalfCM));
                        const bool HadSpill=Def.bLiquidMetalShort;
                        StampPasteCanvas(Design,bHadPrevPasteUV ? PrevPasteUV : CurUV,CurUV,Def.bUseLiquidMetal,bAlcoholEraser);
                        PrevPasteUV=CurUV;
                        bHadPrevPasteUV=true;
                        PasteAt=Clock-.65;
                        if (!bMuted && Clock-LastPasteSoundAt>=0.14)
                        {
                            LastPasteSoundAt=Clock;
                            Vectra::PlayThermalPrep(GetWorld(),true,1,bReducedMotion);
                        }
                        if (!HadSpill && Def.bLiquidMetalShort)
                        {
                            Cue(Vectra::UiMiss);
                            ShowToast(TEXT("CONDUCTIVE SPILL! Liquid metal reached SMD collar — scrub with [C] Alcohol Swab or apply [B] Tape!"),4.2f);
                        }
                        else if (HadSpill && !Def.bLiquidMetalShort && bAlcoholEraser)
                        {
                            Cue(Vectra::UiConfirm);
                            ShowToast(TEXT("SMD spill cleaned with Isopropyl Alcohol swab!"),2.6f);
                        }
                    }
                    else bHadPrevPasteUV=false;
                }
            }
            UpdateCard();
            if (Def.ThermalPasteCoverage>=0.85f && !Def.bLiquidMetalShort && Clock-OptimalStepPulseAt>1.4)
                OptimalStepPulseAt=Clock;
        }
    }
    else if (HandsOn)
    {
        // Direct click on any already-placed blue thermal pad picks it back up with tweezers for free readjustment.
        if (Step==1 && !bToolHeld && ControlClick && !GuestMat())
        {
            for (int32 I=0; I<ChipCount; ++I)
            {
                if (!PlacedPads[Design].Has(I)) continue;
                const FVector PlacedContact=MemoryPad(I)+FVector(PlacedPadOffset[Design][I].X,PlacedPadOffset[Design][I].Y,-1.37);
                if (OnContact(FVector2D(MX,MY),PlacedContact,1,I))
                {
                    PlacedPads[Design].Remove(I);
                    PlacedPadOffset[Design][I]=FVector2D::ZeroVector;
                    PlacedPadYaw[Design][I]=0.f;
                    PlacedPadCov[Design][I]=0.f;
                    PlacedPadOverhang[Design][I]=false;
                    RecomputePadStats(Design,ChipCount);
                    bToolHeld=true;
                    bBenchKeyTool=false;
                    ToolCharge=0.f;
                    bDragging=false;
                    Cue(Vectra::UiInstrument);
                    UpdateCard();
                    break;
                }
            }
        }
        const int32 PadNumber=FMath::Max(0,PlacedPads[Design].Next(ChipCount));
        const auto TargetPoint=OnGlass((Step==1 ? MemoryPad(PadNumber) : FVector::ZeroVector)+FVector(0.,0.,-1.37));
        const FString Label=Step==0 ? FString(TEXT("Sweep Wand")) :
            Step==1 ? FString(TEXT("Seat Pad")) :
            FString(TEXT("Paint Die"));
        const bool CompletedTool=UseTool(Step+1,TargetPoint,Label,Step==0 ? 1.35f : Step==1 ? 0.f : .68f);
        // Compute actual board-space XY offset where the player holds/releases the tweezers over PadTarget.
        const auto MeasurePadPlacement=[&](int32 TargetSocket, FVector2D& OutOffsetXY, float& OutAlignPct, bool& OutOverhang)
        {
            OutOffsetXY=FVector2D::ZeroVector;
            if (!bAutomated && !bBenchKeyTool && TargetSocket>=0 && TargetSocket<8)
            {
                const FVector Contact=MemoryPad(TargetSocket)+FVector(0.,0.,-1.37);
                const FVector LocalRay=Inspection.InverseTransformVector(ViewRay(FVector2D(MX,MY)));
                if (LocalRay.Z<-.001 && LocalEye.Z>Contact.Z)
                {
                    const FVector Delta=LocalEye+LocalRay*((Contact.Z-LocalEye.Z)/LocalRay.Z)-Contact;
                    OutOffsetXY=FVector2D(FMath::Clamp(Delta.X,-1.08,1.08), FMath::Clamp(Delta.Y,-1.25,1.25));
                }
            }
            const double ChipW=TargetSocket<4 ? 1.65 : 2.09;
            const double ChipH=TargetSocket<4 ? 2.09 : 1.65;
            const double OverlapX=FMath::Max(0.,ChipW-FMath::Abs(OutOffsetXY.X));
            const double OverlapY=FMath::Max(0.,ChipH-FMath::Abs(OutOffsetXY.Y));
            OutAlignPct=FMath::Clamp(float((OverlapX*OverlapY)/(ChipW*ChipH)*100.),0.f,100.f);
            OutOverhang=(FMath::Abs(OutOffsetXY.X)>0.28 || FMath::Abs(OutOffsetXY.Y)>0.30);
        };
        // Live alignment feedback while holding tweezers + pad over a VRAM bank
        if (Step==1 && bToolHeld && PadTarget!=INDEX_NONE)
        {
            const auto PadP=OnGlass(MemoryPad(PadTarget)+FVector(0.,0.,-1.37));
            FVector2D LiveOffsetXY; float AlignPct=100.f; bool Overhang=false;
            MeasurePadPlacement(PadTarget,LiveOffsetXY,AlignPct,Overhang);
            Round(PadP.X-52,PadP.Y+28,104,24,4,Graphite);
            Readout(Overhang ? FString::Printf(TEXT("OVERHANG %.0f%%"),AlignPct) : FString::Printf(TEXT("ALIGN %.0f%%"),AlignPct),
                    PadP.X,PadP.Y+33,13,Overhang ? WarnAmber : Signal,.5f);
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
                if (Overhang) ShowToast(TEXT("Pad overhanging onto nearby SMDs — click pad directly to readjust!"),3.0f);
                if (PlacedPads[Design].Count()==ChipCount)
                {
                    if (AssemblyDefects[Design].PadCoveragePct>=90.f && AssemblyDefects[Design].MisalignedVramPads==0)
                        OptimalStepPulseAt=Clock;
                    Prep[Design]=2;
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

    // Compact non-blocking skip pills tucked cleanly under the action bar (no duplicate footer sentences).
    if (!Reflowing && !GuestMat() && Step>=1)
    {
        const float SkipY=ToolBarY+52.f;
        if (Step==1)
        {
            const bool NextPasteHot=Over(1154,SkipY,186,34);
            Round(1154,SkipY,186,34,5,NextPasteHot ? BenchHover : GlassWell);
            Text(TEXT("Skip to Paste"),1247,SkipY+8,14,NextPasteHot ? Signal : GlassMicro,.5f,true,172);
            if (ControlClick && NextPasteHot)
            {
                AssemblyDefects[Design].TotalVramChips=uint8_t(ChipCount);
                AssemblyDefects[Design].MissingVramPads=uint8_t(FMath::Max(0,ChipCount-PlacedPads[Design].Count()));
                Prep[Design]=2;
                Cue(Vectra::UiAdjust);
                UpdateCard(); ShowBenchTool(0,{}); return;
            }
            const bool MountNowHot=Over(1350,SkipY,186,34);
            Round(1350,SkipY,186,34,5,MountNowHot ? BenchHover : GlassWell);
            Text(TEXT("Mount Cooler"),1443,SkipY+8,14,MountNowHot ? WarnAmber : GlassMicro,.5f,true,172);
            if (ControlClick && MountNowHot)
            {
                AssemblyDefects[Design].TotalVramChips=uint8_t(ChipCount);
                AssemblyDefects[Design].MissingVramPads=uint8_t(FMath::Max(0,ChipCount-PlacedPads[Design].Count()));
                AssemblyDefects[Design].bThermalPasteApplied=false;
                AssemblyDefects[Design].ThermalPasteCoverage=0.f;
                Prep[Design]=3;
                Cue(Vectra::UiAdjust);
                UpdateCard(); PresentPart(); ShowBenchTool(0,{}); return;
            }
        }
        else if (Step==2)
        {
            const bool HasAnyPaint=AssemblyDefects[Design].bThermalPasteApplied && AssemblyDefects[Design].ThermalPasteCoverage>0.02f;
            const bool GoodCov=AssemblyDefects[Design].ThermalPasteCoverage>=0.75f && !AssemblyDefects[Design].bLiquidMetalShort;
            const bool SkipPasteHot=Over(1154,SkipY,382,34);
            Round(1154,SkipY,382,34,5,GoodCov ? (SkipPasteHot ? HoverLime : Signal) : (SkipPasteHot ? BenchHover : GlassWell));
            Text(HasAnyPaint ? TEXT("Finish & Mount Cooler") : TEXT("Skip TIM & Mount Cooler"),
                 1345,SkipY+8,14,GoodCov ? GlassBase : (SkipPasteHot ? (HasAnyPaint ? Signal : WarnAmber) : GlassMicro),.5f,true,360);
            if (ControlClick && SkipPasteHot)
            {
                if (!HasAnyPaint)
                {
                    AssemblyDefects[Design].bThermalPasteApplied=false;
                    AssemblyDefects[Design].ThermalPasteCoverage=0.f;
                }
                bAlcoholEraser=false;
                bToolHeld=false; ToolCharge=0.f; bHadPrevPasteUV=false;
                Prep[Design]=3;
                Cue(Vectra::UiConfirm);
                UpdateCard(); PresentPart(); ShowBenchTool(0,{}); return;
            }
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
        const float OverlayW=LooseParts ? 220.f : 196.f;
        const float OverlayH=86.f;
        const float TabX=FilmCenter.X+OverlayW*.5f-52.f;
        const float TabY=FilmCenter.Y-OverlayH*.5f-10.f;
        TabHot=FilmOn && !InHand && Over(TabX-8.f,TabY-8.f,76.f,36.f);
        const double PeelElapsed2D=Clock-FilmPeelAt;
        const bool PeelAnim2D=!FilmOn && !bReducedMotion && PeelElapsed2D>=0. && PeelElapsed2D<0.40;
        if ((FilmOn || PeelAnim2D) && !InHand)
        {
            // Distinct glossy translucent-blue protective plastic sheet + corner PEEL pull-tab,
            // visibly peeling and curling diagonally off the heatsink over 0.4s.
            const float PT=PeelAnim2D ? FMath::Clamp(float(PeelElapsed2D/0.40),0.f,1.f) : 0.f;
            const float Ease=PT*PT*(3.f-2.f*PT);
            const float Fade=1.f-Ease;
            const float ShiftX=Ease*78.f, ShiftY=-Ease*62.f;
            const float CurW=OverlayW*(1.f-Ease*0.46f), CurH=OverlayH*(1.f-Ease*0.36f);
            const float SX=FilmCenter.X-CurW*.5f+ShiftX;
            const float SY=FilmCenter.Y-CurH*.5f+ShiftY;
            Round(SX,SY,CurW,CurH,6,FLinearColor(.14f,.68f,.98f,.34f*Fade));
            // Diagonal glossy plastic specular sheen bands across the translucent sheet
            StrokeBench(SX+CurW*.16f,SY+CurH-.08f*CurH,SX+CurW*.44f,SY+.08f*CurH,FLinearColor(.80f,.96f,1.f,.44f*Fade),5.f);
            StrokeBench(SX+CurW*.52f,SY+CurH-.08f*CurH,SX+CurW*.76f,SY+.08f*CurH,FLinearColor(.85f,.98f,1.f,.30f*Fade),3.f);
            // Crisp cyan-blue film edge border
            StrokeBench(SX,SY,SX+CurW,SY,FLinearColor(.52f,.92f,1.f,.88f*Fade),1.8f);
            StrokeBench(SX,SY+CurH,SX+CurW,SY+CurH,FLinearColor(.52f,.92f,1.f,.68f*Fade),1.5f);
            StrokeBench(SX,SY,SX,SY+CurH,FLinearColor(.52f,.92f,1.f,.68f*Fade),1.5f);
            StrokeBench(SX+CurW,SY,SX+CurW,SY+CurH,FLinearColor(.52f,.92f,1.f,.82f*Fade),1.5f);
            // Curled diagonal peel crease line while actively peeling off
            if (PeelAnim2D)
                StrokeBench(SX,SY+CurH*(1.f-Ease*.55f),SX+CurW*(1.f-Ease*.35f),SY,FLinearColor(.92f,.99f,1.f,.88f*Fade),3.5f);
            const float TX=TabX+ShiftX*1.18f, TY=TabY+ShiftY*1.18f;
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
            Readout(TEXT("F"),1156,681,17,FilmOn ? FLinearColor(.45f,.92f,1.f) : Signal);
            Text(FilmOn ? TEXT("Peel protective film  (click tab / R-click)") : TEXT("Protective film peeled \u2014 drag heatsink"),
                 1182,680,16,FilmOn ? White : Signal,0,FilmOn,358);
        }
        const bool PeelTrigger=FilmOn && !InHand && (
            (ControlClick && (TabHot || TrayFilmHot)) ||
            (!bAutomated && Pressed(EKeys::F)) ||
            Pressed(EKeys::P) ||
            (Hot && Pressed(EKeys::RightMouseButton)));
        if (PeelTrigger)
        {
            AssemblyDefects[Design].bCoolerFilmRemoved=true;
            FilmPeelAt=GetWorld()->GetTimeSeconds();
            bPeeledFilmThisFrame=true;
            if (!bMuted) Vectra::PlayPlasticPeel(GetWorld());
            Cue(Vectra::UiConfirm);
            ShowToast(TEXT("Protective film peeled off heatsink coldplate."),2.4f);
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
        const FString Action=bBenchKeyPart ? ToolCaption+TEXT(" to fit   /   ")+CancelCaption+TEXT(" to cancel") :
            InHand ? (Match ? TEXT("Fit to board") : TEXT("Align with socket")) :
            FilmOn ? FString(TEXT("F: Peel protective film")) :
            Fitted==2 ? FString(TEXT("Drag Heatsink to board")) : FString(TEXT("Drag "))+Parts[Fitted];
        if (!InHand)
        {
            Text(Action,1178,CardY+8.f,19,White,0,true,QuickFit ? 245 : 356);
            Readout(FilmOn ? FString(TEXT("Click PEEL tab or R-click heatsink")) : ToolCaption+TEXT(" to align"),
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
            Readout(FilmOn ? TEXT("F  /  PEEL COLDPLATE PROTECTIVE FILM") : TEXT("COLDPLATE FILM PEELED  \u2713  READY TO MOUNT"),
                    1321,CardY+74.f,13,FilmOn ? FLinearColor(.52f,.93f,1.f) : Signal,.5f);
            if (FilmOn && !InHand && ControlClick && CardPeelHot)
            {
                AssemblyDefects[Design].bCoolerFilmRemoved=true;
                FilmPeelAt=GetWorld()->GetTimeSeconds();
                bPeeledFilmThisFrame=true;
                if (!bMuted) Vectra::PlayPlasticPeel(GetWorld());
                Cue(Vectra::UiConfirm);
                ShowToast(TEXT("Protective film peeled off heatsink coldplate."),2.4f);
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
        Text(bBenchKeyPart ? CancelCaption+TEXT(" to cancel") : TEXT("Right-click to cancel"),1345,419,20,White,.5f);
    }
    const FString Prompt=bBenchKeyPart ? ToolCaption+TEXT(" to fit") : Match ? (bPartLatched ? TEXT("Click to fit") : TEXT("Release to fit")) :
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
        Sim.WasTested(Design) ? FString(TEXT("Refit to recall the saved test.")) : Vectra::BuildReason(Fitted);
    Text(InHand && !ClearTray ? FString(TEXT("Right-click to cancel")) : Effect,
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
    GlassPanel(1138,SumY,414,SumH,Tested ? (Eligible ? Signal : WarnAmber) : Signal,true,true,0.95f);

    const TCHAR* CardTitle=!Secured ? TEXT("Fasten Cooler") :
        (!bRigConnected && !Testing) ? (bRiserSeated ? TEXT("Connect Power Lead") : TEXT("Connect PCIe Riser")) :
        Tested ? (Eligible ? TEXT("Card Ready") : TEXT("Below Spec")) :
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
                    TurnDriver(false);
                    if (DriverStart>=0.)
                    {
                        const int32 Delta=I^((Packed>>(2*Corner))&3);
                        ScrewOrder[Design]=uint8(Packed^(Delta<<(2*Slot))^(Delta<<(2*Corner)));
                        bToolHeld=false;
                    }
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

        const uint8 FinOrder=ScrewOrder[Design];
        const bool CrossTorque=(((FinOrder&3)^((FinOrder>>2)&3))==3);
        const int32 InstalledVRAM=Lab.InstalledMemoryGB();
        const bool VramMet=InstalledVRAM>=Requested.MemoryGB;
        const bool ScoreMet=Lab.LastScore()>=Sim.RequiredScore();
        const FString StatusLine=Eligible
            ? (CrossTorque ? FString(TEXT("\u2605 Cross-torque build")) : Money(Sim.CartTotal())+TEXT(" parts cost"))
            : !VramMet ? FString::Printf(TEXT("Requires %d GB (%d GB fitted)"),Requested.MemoryGB,InstalledVRAM)
            : !ScoreMet ? FString::Printf(TEXT("Need %s PTS — tune in Relay"),*Digits(Sim.RequiredScore()))
            : TEXT("Unstable — tune & re-test in Relay");
        Text(StatusLine,1158,WY+146.f,15.f,Eligible ? (CrossTorque ? Signal : GlassMicro) : WarnAmber,0,Eligible && CrossTorque,372);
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
                (bRiserSeated && !bRigConnected ? TEXT("\u26A0 12VHPWR UNSEATED") : TEXT("RISER + 12VHPWR REQUIRED")),
                1168,WY+76,SampleSpec.PowerWatts>75 && bRiserSeated && !bRigConnected ? WarnAmber : GlassMicro,0.f,11.f);
    }

    const float ActY=SumY+SumH-58.f;
    ToolBarY=ActY;
    bToolBarShowGuide=false;
    if (Testing || bRigConnected)
        Run=BenchKey(1154,ActY,382,EKeys::SpaceBar,Testing ? TEXT("View Live Test") :
            Tested ? TEXT("Open Relay") : TEXT("Run Relay"),!Tested) || Pressed(EKeys::SpaceBar);
    else if (bExploded)
        Text(TEXT("Close layers [E] to connect rig"),1158,ActY+13,16,GlassMicro,0,true,370);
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
                bToolHeld=DriverHot && ControlClick && ToolDown;
                bDragging=false;
                Vectra::SetDriverAtRest(Office,false);
                Cue(Vectra::UiInstrument);
            }
        }
        else if (HandsOn)
        {
            const bool DriverHot=PickupBay(4,TEXT("Fasten Screw  \u2022  Drop"),TEXT("R-CLICK"));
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
            const auto P=OnGlass(bRiserSeated ? FVector(5.74,5.78,-.89) : FVector(-5.95,-3.7,-1.47));
            const bool Hot=Over(P.X-32,P.Y-32,64,64);
            for (int SX : {-1,1}) for (int SY : {-1,1})
            {
                const float X=P.X+SX*26, Y=P.Y+SY*26;
                StrokeBench(X,Y,X-SX*13,Y,Hot ? White : Signal,3);
                StrokeBench(X,Y,X,Y-SY*13,Hot ? White : Signal,3);
            }
            if (HandsOn)
                Attach=UseTool(bRiserSeated ? 6 : 5,P,bRiserSeated ? TEXT("Connect Power") : TEXT("Seat PCIe Riser"),0.f);
            else if (Hot && ControlClick) Attach=true;
        }
    }

    float BelowY=SumY+SumH+10.f;
    if (Tested && !Pinned)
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
        GlassPanel(1138,BelowY,414,62,Eligible ? Signal : WarnAmber,false,false,0.95f);
        Box(1138,BelowY+8,3,46,Eligible ? Signal : WarnAmber);
        Text(Eligible ? TEXT("Ready to Pack  (")+BenchBindings.Label(EKeys::E)+TEXT(" at mat)") : TEXT("Cannot Ship Yet"),1156,BelowY+10,17,Eligible ? Signal : WarnAmber,0,true,376);
        Text(Eligible ? TEXT("Stand up [ESC] to pack beside home PC.") : !Secured ? TEXT("Fasten all 4 screws first.") : !VramMet ? TEXT("Fit requested VRAM layout above.") : TEXT("Tune clocks in Relay [SPACE] and re-test."),1156,BelowY+34,15,GlassMicro,0,false,376);
    }
}

GlassPanel(36,799,198,46,Signal,false,false,0.90f);
Text(TEXT("Drag to Orbit"),135,813,16,GlassMicro,.5f,true,182);
if (BenchKey(249,799,170,EKeys::R,TEXT("Reset View"))) Turn=Tilt=0.f;
const bool Undo=!bToolHeld && Fitted>0 && !Testing && !Reflowing && DriverStart<0. &&
    (BenchKey(442,799,192,EKeys::U,(bRigConnected || bRiserSeated) ? TEXT("Unplug Rig") :
        HasScrews ? (GuestMat() ? TEXT("Back Out") : TEXT("Unscrew")) : Complete ? TEXT("Lift Shroud") :
        HandsOn && Fitted==2 && Prep[Design]<=2 && PlacedPads[Design].Order ? TEXT("Lift Pad") :
        Fitted==2 && Prep[Design] ? (Prep[Design]==1 ? TEXT("Rework") : TEXT("Undo Prep")) :
        Fitted==1 && ChipCount>0 ? TEXT("Undo Chip") : TEXT("Undo Part")) || Pressed(EKeys::U));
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
    bToolHeld=bDriverPicked=false; ToolCharge=0.f;
    Vectra::SetDriverAtRest(Office,true);
    ReleasePart();
    Gap=0.f; bExploded=false; FitAt=-10.; bRiserSeated=bRigConnected=false;
    Cue(Vectra::UiCompare);
}
else if (Undo && (bRigConnected || bRiserSeated))
{
    // Removing a lead cannot lift a fitted part, even on a cached result.
    bRiserSeated=bRigConnected=false;
    UpdateHarness();
    if (!bMuted) Vectra::PlayAssembly(GetWorld(),5,true);
}
else if (Undo && HasScrews)
{
    if (bExploded || Gap>.03f) bExploded=false;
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
        }
        --Prep[Design];
    }
    Cue(Vectra::UiBack);
}
else if (Undo && !ScrewCount[Design] && Sim.UndoFit(Revision))
{
    ReleasePart();
    Gap=0.f; bExploded=false; FitAt=-10.; bRiserSeated=bRigConnected=false;
    bVrmScorched[Design]=false;
    ResetBenchFailure();
    if (Fitted==3)
    {
        ScrewCount[Design]=0;
        Prep[Design]=1; // Replace thermal material after removing the cooler.
        ClearPasteCanvas(Design);
        bAlcoholEraser=false;
        PadAlignSum[Design]=0.f;
        PadAlignCount[Design]=0;
        AssemblyDefects[Design].bThermalPasteApplied=false;
        AssemblyDefects[Design].ThermalPasteCoverage=0.f;
        AssemblyDefects[Design].bLiquidMetalShort=false;
        AssemblyDefects[Design].MisalignedVramPads=0;
        AssemblyDefects[Design].PadCoveragePct=100.f;
    }
    if (Fitted<=3)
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
        RollSiliconQuality(Design);
        ResetAssemblyDefects(Design,true);
        ResetBenchFailure();
    }
    ReleasePart();
    FitAt=bReducedMotion ? -10. : GetWorld()->GetTimeSeconds() - (PlacedByPointer ? LeadIn : 0.);
    if (!bMuted) Vectra::PlayAssembly(GetWorld(),Fitted+1,false,(!PlacedByPointer && !bReducedMotion) ? .14f : 0.f);
}
else if (Attach) ConnectRig();
else if (Run) { ShowBenchTool(0,{}); StartTest(); return; }
else if (Recall) { ShowBenchTool(0,{}); ViewTest(); return; }
else if (SaveReference && Sim.Mount(Revision)) Cue(Vectra::UiPin);
else if (ToggleLayers) { bExploded=!bExploded; bRiserSeated=bRigConnected=false; }
const float LayerTarget=bExploded ? 1.f : 0.f;
Gap=bReducedMotion ? LayerTarget : FMath::FInterpTo(Gap,LayerTarget,Dt,7.f);
UpdateCard();
PresentPart();
ShowBenchTool(Chosen!=INDEX_NONE || Undo || ToggleLayers ? 0 : PickupKind,PickupPoint);
return;
