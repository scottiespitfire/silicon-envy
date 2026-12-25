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
const bool Eligible=Sim.MeetsSpec() && Secured;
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
    const bool Hover = Over(X,Y,W,50);
    if (!Primary) Round(X-1,Y-1,W+2,52,6.5f,Hover ? Signal.CopyWithNewOpacity(.72f) : Hairline.CopyWithNewOpacity(.95f));
    Round(X,Y,W,50,6,Primary ? (Hover ? White : Signal) : (Hover ? BenchHover : SurfaceUI));
    const float KeyW = FMath::Clamp(Shortcut.Len()*11.f+12.f,30.f,FMath::Min(112.f,W*.43f));
    Round(X+10,Y+10,KeyW,30,4,Primary ? Graphite : Hairline);
    Text(Shortcut,X+10+KeyW*.5f,Y+15,19,Primary ? Signal : White,.5f,true,KeyW-6);
    Text(Label,X+KeyW+23,Y+14,21,Primary ? Graphite : White,0,true,W-KeyW-35);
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
        HandsOn ? TEXT("Drag the driver to any screw. Click the others. Right-click to put it back.") : TEXT("Tighten the four captive screws. Start at any corner."),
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

// Keep the right-hand console narrow and leave the PCB unobstructed.
// Every slot is a separate build. A check mark indicates a saved test.
const bool Compact=Sim.Starter() && Sim.Tier()==0 && !Complete;
if (!Compact)
{
Box(1138,45,414,255,Graphite);
Box(1138,45,414,2,Hairline);
Box(1138,45,62,2,Signal);
Text(TEXT("Video memory"),1160,63,24,White,0,true);
Readout(SampleSpec.MemoryGB==Requested.MemoryGB ?
        FString::Printf(TEXT("%d / %d GB"),ChipCount*SampleSpec.PackageGB,SampleSpec.MemoryGB) :
        FString::Printf(TEXT("PREVIEW %d GB (same kit)"),SampleSpec.MemoryGB),
        1530,64,SampleSpec.MemoryGB==Requested.MemoryGB ? 22 : 16,
        SampleSpec.MemoryGB!=Requested.MemoryGB ? Swatch(0xF5BE56) : (ChipCount==ChipTotal ? Signal : White),1);
const float ChipPitch=374.f/ChipTotal;
for (int32 I=0; I<ChipTotal; ++I)
{
    const float X=1160.f+ChipPitch*I;
    Box(X,104,ChipPitch-4,8,I<ChipCount ? Signal : Hairline);
    if (NeedsChip && I==ChipCount)
    {
        Box(X,104,ChipPitch-4,8,InHand && Aligned ? White : SocketTint);
        Box(X+2,106,ChipPitch-8,4,Graphite);
    }
}
}
else
{
    Round(1137,44,416,80,6.5f,Hairline.CopyWithNewOpacity(.95f));
    Round(1138,45,414,78,6,Graphite);
    Box(1138,45,62,2,Signal);
    Readout(FString::Printf(TEXT("VRAM   %d / %d GB"),ChipCount*SampleSpec.PackageGB,SampleSpec.MemoryGB),1160,60,19,White);
    Readout(Digits(SampleSpec.PowerWatts)+TEXT(" W"),1530,60,19,MutedUI,1);
    for(int I=0; I<ChipTotal; ++I)
        Box(1160+I*(374.f/ChipTotal),96,374.f/ChipTotal-4,6,I<ChipCount ? Signal : Hairline);
}
const FKey MemoryKeys[] = { EKeys::One, EKeys::Two, EKeys::Three };
int32 Chosen = INDEX_NONE;
for (int32 I=0; !Compact && I<3; ++I)
{
    const float X=1156.f+I*129.f;
    const bool Active=Design==I;
    const bool Hot=Over(X,139,120,49);
    if (I>Sim.Tier())
    {
        Round(X,139,120,49,4,SurfaceUI);
        Box(X+12,160,14,12,MutedUI);
        Round(X+14,151,10,14,5,MutedUI);
        Round(X+16,154,6,6,3,SurfaceUI);
        Text(GB(Sim.BoardAt(I).MemoryGB),X+69,153,20,MutedUI,.5f);
        continue;
    }
    Box(X,139,120,49,Active ? Signal : (Hot ? BenchHover : SurfaceUI));
    Readout(FString::FromInt(I+1),X+10,154,17,Active ? Graphite : MutedUI);
    Text(GB(Sim.BoardAt(I).MemoryGB),X+61,152,22,Active ? Graphite : White,.5f,true);
    if (Sim.WasTested(I))
    {
        const FLinearColor TickColor=Active ? Graphite : Signal;
        StrokeBench(X+98,164,X+102,168,TickColor,2);
        StrokeBench(X+102,168,X+110,158,TickColor,2);
    }
    if (!Reflowing && !Securing && !Active && ((Hot && ControlClick) || Pressed(MemoryKeys[I]))) Chosen=I;
}
if (Compact) Box(1138,258,414,3,Graphite);
else if (Testing)
{
    Text(TEXT("Switching designs stops this test."),1160,207,21,Signal);
}
else
{
    Readout(TEXT("POWER"),1160,202,16,MutedUI);
    Readout(TEXT("BOOST"),1314,202,16,MutedUI,.5f);
    Readout(TEXT("IN TRAY"),1530,202,16,MutedUI,1);
    Readout(Digits(SampleSpec.PowerWatts)+TEXT(" W"),1160,224,22,White);
    Readout(Digits(SampleSpec.BoostMHz)+TEXT(" MHz"),1314,224,22,White,.5f);
    Readout(Digits(Sim.CartCount(2)-ChipCount),1530,224,22,White,1);
}
if (!Compact) Box(1160,257,370,1,Hairline);

bool Attach=false, Run=false, SaveReference=false, Recall=false;
#include "BenchTools.inl"
if (StencilNow)
{
    Round(1094,738,454,51,5,Graphite);
    Text(TEXT("Apply solder paste before placing chips"),1110,752,20,White,0,true,417);
}
else if (Preparing)
{
    const int Step=Prep[Design];
    bool TouchBoard=false;
    const TCHAR* Names[]={TEXT("Solder reflow"),TEXT("Memory pads"),TEXT("GPU thermal paste")};
    const TCHAR* Actions[]={TEXT("Run reflow cycle"),TEXT("Apply memory pads"),TEXT("Spread thermal paste")};
    const TCHAR* Why[]={HandsOn ? TEXT("Heat the stenciled joints under the fixture.") : TEXT("Solder paste is already on the PCB."),TEXT("Bridge the gap to the cold plate."),TEXT("Cover the exposed silicon evenly.")};
    Box(1138,267,414,390,Graphite);
    Text(Names[Step],1160,276,25,White,0,true);
    Readout(FString::Printf(TEXT("%d / 3"),Step+1),1529,279,18,MutedUI,1);
    Text(Why[Step],1160,322,20,MutedUI,0,false,364);
    const float Phase=Reflowing ? FMath::Clamp(1.f-float((ReflowUntil-Sim.ElapsedSeconds())/ReflowSeconds),0.f,1.f) : Step>0 ? 1.f : 0.f;
    if (Step==0)
    {
        const FVector2D Curve[]={{1166,477},{1260,422},{1350,407},{1405,369},{1433,369},{1521,477}};
        for (int I=0;I<5;++I)
        {
            const auto A=Curve[I], B=Curve[I+1];
            const auto End=FMath::Lerp(A,B,FMath::Clamp((1166.+355.*Phase-A.X)/(B.X-A.X),0.,1.));
            StrokeBench(A.X,A.Y,B.X,B.Y,Hairline,3);
            if (End.X>A.X) StrokeBench(A.X,A.Y,End.X,End.Y,Signal,3);
        }
        Readout(TEXT("PREHEAT     SOAK    REFLOW    COOL"),1160,490,17,MutedUI);
    }
    else
    {
        // Mark the physical contact faces, following tilt and rotation.
        for (int I=0; I<(Step==1 ? ChipCount : 1); ++I)
        {
            const auto P=OnGlass((Step==1 ? MemoryPad(I) : FVector::ZeroVector)+FVector(0.,0.,-1.4));
            const float Half=Step==1 ? 13.f : 22.f;
            if (HandsOn && Step==1 && PlacedPads[Design].Has(I)) continue;
            if (!HandsOn && ControlClick && Over(P.X-28,P.Y-28,56,56)) TouchBoard=true;
            StrokeBench(P.X-Half,P.Y,P.X+Half,P.Y,Signal,2);
            StrokeBench(P.X,P.Y-Half,P.X,P.Y+Half,Signal,2);
        }
        Readout(Step==1 ? FString::Printf(TEXT("%d / %d PADS   /   VRAM"),PlacedPads[Design].Count(),ChipCount) : FString(TEXT("1 THIN LAYER   /   DIE")),1160,391,22,Signal);
        Text(Step==1 ? (HandsOn ? TEXT("Cover each marked chip in any order.") : TEXT("Only populated chips need pads.")) : TEXT("Paste fills tiny surface gaps."),
             1160,438,21,White,0,false,370);
    }
    if (Reflowing)
    {
        const TCHAR* PhaseText=Phase<.26f ? TEXT("Preheating") : Phase<.52f ? TEXT("Soaking") :
            Phase<.75f ? TEXT("Reflowing solder") : TEXT("Cooling");
        Text(PhaseText,1160,541,22,Signal,0,true);
        Readout(FString::Printf(TEXT("%d%%"),int32(Phase*100.f)),1528,541,21,White,1);
    }
    else if (HandsOn)
    {
        const int32 PadNumber=FMath::Max(0,PlacedPads[Design].Next(ChipCount));
        const auto TargetPoint=OnGlass((Step==1 ? MemoryPad(PadNumber) : FVector::ZeroVector)+FVector(0.,0.,-1.37));
        const FString Label=Step==0 ? FString(TEXT("Drag heat gun over die")) :
            Step==1 ? FString(TEXT("Drag pad onto a chip")) :
            FString(TEXT("Drag syringe over die"));
        if (UseTool(Step+1,TargetPoint,Label,Step==0 ? 1.35f : Step==1 ? 0.f : .68f))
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
                if (!PlacedPads[Design].Place(PadTarget,ChipCount)) { ShowBenchTool(0,{}); return; }
                PadAt=Clock;
                if (PlacedPads[Design].Count()==ChipCount) Prep[Design]=2;
                if (!bMuted) Vectra::PlayThermalPrep(GetWorld(),false,1,bReducedMotion);
            }
            else
            {
                PasteAt=Clock-.65;
                Prep[Design]=3;
                if (!bMuted) Vectra::PlayThermalPrep(GetWorld(),true,1,bReducedMotion);
            }
            UpdateCard();
            ShowBenchTool(0,{});
            return;
        }
    }
    else if (BenchKey(1138,530,414,EKeys::F,Actions[Step],true) || Pressed(EKeys::F) || TouchBoard)
    {
        if (Step==0)
        {
            ReflowDesign=Design;
            ReflowUntil=Sim.ElapsedSeconds()+ReflowSeconds;
            if(!bMuted) Vectra::PlayReflow(GetWorld(),LabCenter,Home.Contacts);
        }
        else
        {
            ++Prep[Design];
            if (Step==1) PadAt=GetWorld()->GetTimeSeconds();
            else PasteAt=GetWorld()->GetTimeSeconds();
            if (!bMuted) Vectra::PlayThermalPrep(GetWorld(),Prep[Design]==3,ChipCount,bReducedMotion);
        }
        UpdateCard();
        PresentPart();
        ShowBenchTool(0,{});
        return;
    }
    Text(Step==0 ? TEXT("Heat bonds GPU and memory to the PCB.") : TEXT("Cooler installation follows preparation."),
        1160,610,20,MutedUI,0,false,370);
}
else if (!Complete)
{
    const TCHAR* Parts[]={TEXT("GPU package"),Sim.Starter() ? TEXT("2 GB memory module") : TEXT("4 GB memory module"),TEXT("Heatsink"),TEXT("Fan assembly")};
    const bool Hot=Mouse && OverTray(FVector2D(MX,MY));
    const bool Match=InHand && Aligned;
    const int32 StepNumber=Fitted==0 ? 1 : Fitted==1 ? ChipCount+2 : ChipTotal+Fitted;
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
        Round(1093,731,456,62,6.5f,Hairline.CopyWithNewOpacity(.95f));
        Round(1094,732,454,60,6,Graphite);
        Box(1094,741,3,42,Signal);
        Readout(FString::Printf(TEXT("%02d/%02d"),StepNumber,ChipTotal+3),1110,753,18,Signal);
        const FString Action=bBenchKeyPart ? ToolCaption+TEXT(" to fit   /   ")+CancelCaption+TEXT(" to cancel") :
            InHand ? (Match ? TEXT("Fit to board") : TEXT("Align with socket")) : FString(TEXT("Drag "))+Parts[Fitted];
        if (!InHand)
        {
            Text(Action,1178,738,19,White,0,true,QuickFit ? 245 : 349);
            Readout(ToolCaption+TEXT(" to align"),1178,765,16,Signal);
        }
        else Text(Action,1178,751,20,White,0,true,349);
        if (QuickFit && !InHand)
        {
            const bool FitHot=Over(1431,743,110,39);
            Round(1431,743,110,39,4,FitHot ? BenchHover : SurfaceUI);
            Text(BenchBindings.BenchLabel(EKeys::F)+TEXT("   Fit"),1486,751,20,Signal,.5f,true,104);
            if (ControlClick && FitHot) PlacePart=true;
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
    Box(1138,300,414,213,Graphite);
    Text(!Secured ? TEXT("Fasten cooler") : Tested ? (Eligible ? TEXT("Card ready") : TEXT("Below spec")) : TEXT("Benchmark"),1160,272,24,White,0,true);
    // ConnectRig accepts the input immediately. Match the display to the
    // end of the physical travel in BenchHarness, before the glove withdraws.
    const bool LegacyPair=SampleSpec.PowerWatts>75 && !Sim.Starter() && Sim.Equipment().Mask==Vectra::EquipmentLegacy;
    const bool SeatingLead=(bRigConnected || bRiserSeated) && !bReducedMotion &&
        GetWorld()->GetTimeSeconds()-ConnectAt < (LegacyPair ? .38 : .24);
    Readout(Testing ? TEXT("RUNNING") : bExploded ? TEXT("LAYERS OPEN") :
        SeatingLead ? TEXT("CONNECTING") : bRigConnected ? TEXT("CONNECTED") :
        bRiserSeated ? TEXT("RISER SEATED") : TEXT("DISCONNECTED"),1530,277,17,
        bRigConnected && !bExploded && !SeatingLead ? Signal : MutedUI,1);
    Readout(Tested ? Digits(Lab.LastScore())+TEXT(" pts") :
        Testing ? FString::Printf(TEXT("%d%%"),FMath::FloorToInt(Sim.Progress()*100.f)) : TEXT("Untested"),
        1160,309,30,Tested || Testing ? Signal : White);
    Text(Eligible ? Money(Sim.ProjectedProfit(Design))+TEXT(" net profit") :
        GB(Requested.MemoryGB)+TEXT(" requested"),
        1530,315,21,White,1,true,192);

    const int32 ScoreFloor=Sim.Starter() ? 8000 : 18000;
    // The active family's scale puts its pass thresholds
    // at their actual positions. Never show a prediction as a measurement.
    Box(1160,364,370,6,Hairline);
    if (Tested)
    {
        const float Rate=FMath::Clamp((Lab.LastScore()-ScoreFloor)/4000.f,0.f,1.f);
        Box(1160,364,370*Rate,6,Signal);
        Box(1158+370*Rate,353,4,24,White);
    }
    for (int32 I=0; I<=40; ++I)
    {
        const bool Major=I%10==0;
        const float X=1160.f+I*9.25f;
        const bool Threshold=ScoreFloor+I*100==Sim.RequiredScore();
        Box(X,373,Major ? 2 : 1,Major ? 10 : 5,Threshold ? Signal : BenchDim);
        if (Major)
            Readout(FString::FromInt(ScoreFloor/1000+I/10)+TEXT("k"),X,387,17,
                Threshold ? Signal : MutedUI,I==0 ? 0.f : I==40 ? 1.f : .5f);
    }
    Box(1160,416,370,1,Hairline);
    if (!Secured)
    {
        const int32 Corner=ScrewCount[Design];
        Readout(FString::Printf(TEXT("PH1   /   %d OF 4 FASTENED"),Corner),1160,429,19,Signal);
        Text(HandsOn && !bDriverPicked ? TEXT("Drag the driver from the left to any screw.") : TEXT("Choose a loose screw or press ")+ToolCaption+TEXT("."),1160,459,20,White,0,false,370);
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
                        // Swap only the chosen loose corner into this stroke.
                        // The prefix remains the exact order for reversing.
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
        Text(Eligible ? Vectra::ResultReason(SampleSpec) : TEXT("Order requires ")+GB(Requested.MemoryGB)+TEXT("."),1160,431,20,White,0,false,370);
        if (Order.HasReference() && !Pinned)
        {
            const int32 PowerDelta=SampleSpec.PowerWatts-Baseline.PowerWatts;
            const FLinearColor Loss(1.f,.55f,.13f);
            const int32 ScoreDelta=Lab.LastScore()-Baseline.Score;
            Readout(TEXT("vs ")+GB(Baseline.MemoryGB),1160,469,18,MutedUI);
            Readout(Signed(ScoreDelta)+TEXT(" pts"),1268,469,18,ScoreDelta<0 ? Loss : Signal);
            Readout(Signed(PowerDelta)+TEXT(" W"),1530,469,18,PowerDelta>0 ? Loss : Signal,1);
        }
        else
        {
            Text(Pinned ? FString(TEXT("Saved as your comparison.")) : Money(Sim.CartTotal())+TEXT(" already paid for parts."),
                1160,467,20,MutedUI,0,false,370);
        }
    }
    else
    {
        Text(TEXT("Buyer needs ")+GB(Requested.MemoryGB)+TEXT(" and ")+Digits(Sim.RequiredScore())+TEXT(" pts."),1160,431,20,White,0,false,370);
        Readout(TEXT("PAYMENT     ")+Money(FTerms::UnitPrice(Requested.Score)),
            1160,469,19,Signal);
    }

    if (Testing || bRigConnected)
        Run=BenchKey(1138,530,414,EKeys::SpaceBar,Testing ? TEXT("View live test") :
            Tested ? TEXT("Test again") : TEXT("Run benchmark"),!Tested) || Pressed(EKeys::SpaceBar);
    else if (bExploded)
        Text(TEXT("Close the layers to connect the rig."),1160,542,22,White,0,false,370);
    else if (!Secured)
    {
        if (DriverStart>=0.)
        {
            const bool Zipping=Sim.Equipment().Has(Vectra::EquipDriver) && PlayerOwner && PlayerOwner->IsInputKeyDown(BenchBindings.Bench(EKeys::F)) && !Reversing;
            Text(Reversing ? TEXT("Releasing captive screws") : Zipping ? TEXT("Zipping screws (E-Driver)") : TEXT("Tightening captive screws"),1160,542,21,Signal,0,true);
        }
        else if (HandsOn)
        {
            const bool DriverHot=PickupBay(4,bDriverPicked ? TEXT("PH1 driver in hand") : TEXT("Pick up PH1 driver"),ToolCaption);
            if (!bDriverPicked && ((DriverHot && ControlClick) || BenchEnter))
            {
                bDriverPicked=true;
                bToolHeld=DriverHot && ControlClick && ToolDown;
                bDragging=false;
                Vectra::SetDriverAtRest(Office,false);
                Cue(Vectra::UiInstrument);
            }
            if (bDriverPicked)
                PickupPoint=Mouse ? FVector2D(MX,MY) : OnGlass(ScrewPosition((ScrewOrder[Design]>>(2*ScrewCount[Design]))&3));
        }
        else if (QuickFit && (BenchKey(1138,530,414,EKeys::F,Sim.Equipment().Has(Vectra::EquipDriver) ? TEXT("Hold F to zip (E-Driver)") : TEXT("Fasten remaining screws"),true) || Pressed(EKeys::F)))
            TurnDriver(true);
        else if (!QuickFit) Text(TEXT("Choose any loose screw."),1160,541,20,StudioLime,0,true,370);
    }
    else
    {
        const bool Separate=Sim.Starter() || HandsOn;
        const TCHAR* Action=!Separate ? TEXT("Connect test rig") : bRiserSeated ? TEXT("Connect power lead") : TEXT("Seat PCIe riser");
        if (!HandsOn) Attach=BenchKey(1138,530,414,EKeys::F,Action,!Tested) || Pressed(EKeys::F);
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
            {
                Attach=UseTool(bRiserSeated ? 6 : 5,P,bRiserSeated ? TEXT("Drag power to socket") : TEXT("Drag PCIe riser to edge"),0.f);
                if (!Tested) Text(SampleSpec.PowerWatts<=75 ? TEXT("60 W    /    Powered by the slot") :
                    TEXT("Requires both the riser and a power lead"),1160,598,20,MutedUI,0,false,370);
            }
            else if (Hot && ControlClick) Attach=true;
        }
    }
    if (Tested && !Pinned)
        SaveReference=BenchKey(1138,598,414,EKeys::M,TEXT("Compare later   (optional)")) || Pressed(EKeys::M);
    if (Tested)
    {
        Recall=BenchKey(1138,Pinned ? 598 : 666,414,EKeys::T,TEXT("View results")) || Pressed(EKeys::T);
        Box(1138,727,414,72,Graphite);
        Box(1138,727,4,72,Signal);
        Text(Eligible ? TEXT("Esc to stand, then ")+BenchBindings.Label(EKeys::E)+TEXT(" to lock and lift") : TEXT("This sample cannot ship yet"),1159,737,21,Signal,0,true,368);
        Text(Eligible ? TEXT("Pack the card beside your home PC.") : !Secured ? TEXT("Fasten all four screws first.") : TEXT("Finish the requested layout above."),1159,767,20,White,0,false,368);
    }
}

Round(35,798,200,52,6.5f,Hairline.CopyWithNewOpacity(.85f));
Round(36,799,198,50,6,Graphite.CopyWithNewOpacity(.88f));
Text(TEXT("Drag to turn and tilt"),135,813,18,MutedUI,.5f,false,182);
if (BenchKey(249,799,170,EKeys::R,TEXT("Reset view"))) Turn=Tilt=0.f;
const bool Undo=!bToolHeld && Fitted>0 && !Testing && !Reflowing && DriverStart<0. &&
    (BenchKey(442,799,192,EKeys::U,(bRigConnected || bRiserSeated) ? TEXT("Unplug rig") :
        HasScrews ? (GuestMat() ? TEXT("Back out one") : TEXT("Unscrew")) : Complete ? TEXT("Lift shroud") :
        HandsOn && Fitted==2 && Prep[Design]<=2 && PlacedPads[Design].Order ? TEXT("Lift pad") :
        Fitted==2 && Prep[Design] ? (Prep[Design]==1 ? TEXT("Rework") : TEXT("Undo prep")) :
        Fitted==1 && ChipCount>0 ? TEXT("Undo module") : TEXT("Undo part")) || Pressed(EKeys::U));
const bool ToggleLayers=(!GuestMat() || (!bRigConnected && !bRiserSeated)) && !bToolHeld && Complete && !Testing && DriverStart<0. &&
    (BenchKey(657,799,223,EKeys::E,bExploded ? TEXT("Close layers") : TEXT("Show layers")) || Pressed(EKeys::E));
Round(1375,799,173,50,6,Hairline.CopyWithNewOpacity(.95f));
Round(1376,800,171,48,5.5f,SurfaceUI);
Round(1386,810,48,28,4,Hairline);
Readout(TEXT("ESC"),1410,815,17,Signal,.5f);
Text(TEXT("Stand up"),1492,813,19,White,.5f,true);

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
else if (Undo && Fitted==2 && Prep[Design]>0)
{
    if (HandsOn && Prep[Design]<=2 && PlacedPads[Design].Order)
    {
        PlacedPads[Design].Lift();
        Prep[Design]=1;
        PadAt=-10.;
    }
    else
    {
        if (Prep[Design]<=2) PlacedPads[Design]={};
        --Prep[Design];
    }
    Cue(Vectra::UiBack);
}
else if (Undo && !ScrewCount[Design] && Sim.UndoFit(Revision))
{
    ReleasePart();
    Gap=0.f; bExploded=false; FitAt=-10.; bRiserSeated=bRigConnected=false;
    if (Fitted==3)
    {
        ScrewCount[Design]=0;
        Prep[Design]=1; // Replace thermal material after removing the cooler.
    }
    if (Fitted<=3) PlacedPads[Design]={};
    if (Fitted<=2) Prep[Design]=0;
    if (Fitted==1 && ChipCount==0) bStenciled[Design]=false;
    bDriverPicked=false;
    Vectra::SetDriverAtRest(Office,true);
    const int32 Removed=Fitted==1 && ChipCount>0 ? 2 : Fitted;
    if (!bMuted) Vectra::PlayAssembly(GetWorld(),Removed,true);
}
else if (!StencilNow && !Preparing && !Complete && (PlacePart || (QuickFit && Pressed(EKeys::F))) && Sim.FitNext(Revision))
{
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
