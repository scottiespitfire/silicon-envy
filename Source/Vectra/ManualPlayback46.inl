// Isolated QA38 "mat" restore only. All pointer actions go through Slate's
// offscreen cursor, the viewport and the normal game input handlers. Never
// set the pointer overrides, part state, temperatures or camera pose here.
Exit39=33.8f;
enum class EPointer46 { Move, Down, Up, Zoom, Wide };
using P46=EPointer46;
const auto Verify46=[this,&At,Passed](float Time,const TCHAR* Step46,TFunction<bool()> Test46)
{
    At(Time,[this,Passed,Step46,Test46](){
        const bool Good46=!bTestPointer && !bTestHeld && !bBenchKeyTool && View==EView::Lab &&
            !bSettings && !bSaveFailed && ActiveSlot==INDEX_NONE && Test46();
        UE_LOG(LogTemp,Display,TEXT("QA38 manual46 %s ok=%d fit=%d chips=%d prep=%d held=%d firing=%d site=%d charge=%.3f zoom=%.3f turn=%.1f tilt=%.1f peak=%.2f/%.2f/%.2f live=%.2f"),
            Step46,int(Good46),Mode->Simulation.Fitted(),Mode->Simulation.ChipsFitted(),int(Prep[0]),
            int(bToolHeld),int(bReflowHeatActive),Gesture40.LastJoint,ToolCharge,BenchZoomAlpha,Turn,Tilt,
            ChipReflowTempC[0][0],ChipReflowTempC[0][1],ChipReflowTempC[0][2],ReflowLiveTempC);
        if(!Good46) *Passed=false;
    });
};
// A screen point is expressed in HUD units. Board points are projected by
// the actual viewport, independently of BenchMotion's hit-test projection.
const auto Aim46=[this,&At,Passed](float Time,P46 Act,FVector2D Offset,FVector Local46=FVector::ZeroVector)
{
    At(Time,[this,Act,Offset,Local46,Passed,Time](){
        auto* Client46=GetWorld()->GetGameViewport();
        if(!Client46 || !Client46->GetWindow() || !Client46->GetGameViewportWidget() ||
            bTestPointer || !FSlateApplication::IsInitialized()) { *Passed=false; return; }
        auto& App46=FSlateApplication::Get();
        App46.UsePlatformCursorForCursorUser(false);
        if(App46.IsUsingPlatformCursorForCursorUser()) { *Passed=false; return; }
        const auto& Geo46=Client46->GetGameViewportWidget()->GetCachedGeometry();
        const FVector2D Size46=Geo46.GetLocalSize();
        int32 W46=0,H46=0;
        PlayerOwner->GetViewportSize(W46,H46);
        if(W46<=0 || H46<=0 || Size46.X<=0. || Size46.Y<=0.) { *Passed=false; return; }
        const double Scale46=FMath::Min(W46/1600.,H46/900.);
        FVector2D Pixel46(W46*.5,H46*.5);
        if(Local46.Z!=0.)
        {
            const auto Pose46=BenchPose();
            const FVector World46=Pose46.TransformPosition(Local46);
            FVector Origin46,Dir46;
            if(!PlayerOwner->ProjectWorldLocationToScreen(World46,Pixel46) ||
               !PlayerOwner->DeprojectScreenPositionToWorld(Pixel46.X,Pixel46.Y,Origin46,Dir46) ||
               FVector::CrossProduct(World46-Origin46,Dir46).Size()>.06)
            {
                *Passed=false;
                UE_LOG(LogTemp,Error,TEXT("QA38 manual46 viewport ray failed at %.2f"),Time);
                return;
            }
            Pixel46+=Offset*Scale46;
        }
        else Pixel46+=(Offset-FVector2D(800.,450.))*Scale46;
        if(Pixel46.X<0. || Pixel46.X>=W46 || Pixel46.Y<0. || Pixel46.Y>=H46)
        {
            *Passed=false;
            UE_LOG(LogTemp,Error,TEXT("QA38 manual46 target offscreen at %.2f"),Time);
            return;
        }
        const FVector2D Pos46=Geo46.LocalToAbsolute(FVector2D(Pixel46.X*Size46.X/W46,Pixel46.Y*Size46.Y/H46));
        const auto Prev46=App46.GetCursorPos();
        App46.SetCursorPos(Pos46);
        App46.ProcessMouseMoveEvent(FPointerEvent(0,Pos46,Prev46,App46.GetPressedMouseButtons(),EKeys::Invalid,0.f,FModifierKeysState()));
        const auto Button46=(Act==P46::Zoom || Act==P46::Wide) ? EMouseButtons::Right : EMouseButtons::Left;
        if(Act==P46::Down || Act==P46::Zoom) App46.OnMouseDown(Client46->GetWindow()->GetNativeWindow(),Button46,Pos46);
        if(Act==P46::Up || Act==P46::Wide) App46.OnMouseUp(Button46,Pos46);
        const bool Down46=App46.GetPressedMouseButtons().Contains(EKeys::LeftMouseButton);
        if((Act==P46::Down && !Down46) || (Act==P46::Up && Down46)) *Passed=false;
        UE_LOG(LogTemp,Display,TEXT("QA38 manual46 input t=%.2f action=%d x=%.1f y=%.1f down=%d"),Time,int(Act),Pixel46.X,Pixel46.Y,int(Down46));
    });
};
const FVector Rail46(0.,0.,-1.67);
Aim46(2.75f,P46::Move,{124.,53.},Rail46);
Aim46(2.97f,P46::Down,{124.,53.},Rail46);
Verify46(3.90f,TEXT("stationary"),[this](){return bToolHeld && NeedsStencil() && ToolCharge<.01f;});
Aim46(4.04f,P46::Up,{124.,53.},Rail46);
Verify46(4.28f,TEXT("cancelled"),[this](){return !bToolHeld && NeedsStencil() && ToolCharge==0.f;});
Aim46(4.58f,P46::Down,{124.,53.},Rail46);
for(int I46=1;I46<=8;++I46) Aim46(4.58f+.12f*I46,P46::Move,{124.-31.*I46,53.},Rail46);
Verify46(5.12f,TEXT("half_sweep"),[this](){return NeedsStencil() && bToolHeld && ToolCharge>.40f && ToolCharge<.60f;});
Aim46(5.69f,P46::Up,{-124.,53.},Rail46);
Verify46(5.95f,TEXT("reverse_sweep"),[this](){return bStenciled[0] && !NeedsStencil() && !bToolHeld;});
const auto Fit46=[&Aim46,&Verify46,&Sim,this](float T46,int I46,double TrayX46)
{
    const FVector Seat46=I46 ? MemoryPad(I46-1)+FVector(0.,0.,-1.73) : FVector(0.,0.,-1.74);
    Aim46(T46,P46::Down,{TrayX46,322.});
    Aim46(T46+.22f,P46::Move,{},Seat46);
    Aim46(T46+.49f,P46::Up,{},Seat46);
    Verify46(T46+.75f,TEXT("tray_to_board"),[this,&Sim,I46](){
        return Sim.Fitted()==(I46==2 ? 2 : 1) && Sim.ChipsFitted()==I46 && !bHoldingPart && !bPartLatched;
    });
};
Fit46(6.10f,0,1197.);
Fit46(7.06f,1,1330.);
Fit46(8.02f,2,1425.);
const auto Wand46=[&Aim46](float T46){
    Aim46(T46,P46::Down,{82.,222.});
    Aim46(T46+.16f,P46::Up,{82.,222.});
};
Wand46(9.12f);
Key(9.50f,EKeys::U);
Verify46(9.83f,TEXT("undo_protected"),[this,&Sim](){return bToolHeld && Sim.ChipsFitted()==2;});
Key(10.03f,EKeys::BackSpace);
Verify46(10.35f,TEXT("wand_parked"),[this](){return !bToolHeld && !bReflowHeatActive;});
Key(10.52f,EKeys::U);
Verify46(10.86f,TEXT("undo_one_chip"),[&Sim](){return Sim.Fitted()==1 && Sim.ChipsFitted()==1;});
Fit46(11.05f,2,1425.);
Key(12.02f,EKeys::Right);
Key(12.34f,EKeys::Up);
Wand46(12.74f);
const FVector Die46(0.,0.,-1.385);
const FVector M0146=MemoryPad(0)+FVector(0.,0.,-1.474);
const FVector M0246=MemoryPad(1)+FVector(0.,0.,-1.474);
const FVector Gap46(-3.65,2.8,-1.474);
Aim46(13.20f,P46::Zoom,{},Die46);
Verify46(13.85f,TEXT("zoom_rotate"),[this](){
    return bToolHeld && Turn==30.f && Tilt==6.f && BenchZoomAlpha>.98f && !Prep[0];
});
// The tip and target should coincide in the render even on a tilted board.
const auto Heating46=[this](int Site46,FVector Local46){
    FVector2D Hit46,Tip46;
    return bToolHeld && bReflowHeatActive && !Prep[0] && Gesture40.LastJoint==Site46 &&
        Gesture40.Live[Site46]==ReflowLiveTempC && BenchPickups.IsValidIndex(1) &&
        BenchPickups[1] && BenchPickups[1]->IsVisible() &&
        PlayerOwner->ProjectWorldLocationToScreen(BenchPose().TransformPosition(Local46),Hit46) &&
        PlayerOwner->ProjectWorldLocationToScreen(BenchPickups[1]->GetComponentLocation(),Tip46) &&
        (Hit46-Tip46).Size()<5.;
};
Aim46(14.f,P46::Down,{},Gap46);
Verify46(14.52f,TEXT("miss"),[this](){
    return bToolHeld && !bReflowHeatActive && !Prep[0] && ChipReflowTempC[0][0]<=25.f &&
        ChipReflowTempC[0][1]<=25.f && ChipReflowTempC[0][2]<=25.f;
});
Aim46(14.70f,P46::Move,{},Die46);
Verify46(16.84f,TEXT("first_manual"),[this,Heating46,Die46](){
    return Heating46(0,Die46) && ChipReflowTempC[0][1]<=25.f && ChipReflowTempC[0][2]<=25.f;
});
Aim46(17.15f,P46::Up,{},Die46);
Verify46(17.42f,TEXT("first_released"),[this](){
    return !bReflowHeatActive && bToolHeld && Bench39::Joint(ChipReflowTempC[0][0])==Bench39::EHeat::Target;
});
Aim46(17.66f,P46::Down,{},M0146);
Verify46(19.47f,TEXT("middle_manual"),[Heating46,M0146](){return Heating46(1,M0146);});
Aim46(20.12f,P46::Up,{},M0146);
Verify46(20.40f,TEXT("middle_released"),[this](){
    return !bReflowHeatActive && bToolHeld && Bench39::Joint(ChipReflowTempC[0][1])==Bench39::EHeat::Target &&
        ChipReflowTempC[0][2]<=25.f;
});
Aim46(20.65f,P46::Down,{},M0246);
Verify46(23.10f,TEXT("last_green_held"),[this,Heating46,M0246](){
    return Heating46(2,M0246) && Bench39::Joint(ChipReflowTempC[0][2])==Bench39::EHeat::Target;
});
Aim46(23.22f,P46::Move,{},Gap46);
Verify46(23.52f,TEXT("held_over_empty"),[this](){
    return bToolHeld && !Prep[0] && !bReflowHeatActive && ReflowLiveTempC<ChipReflowTempC[0][2] &&
        FSlateApplication::Get().GetPressedMouseButtons().Contains(EKeys::LeftMouseButton);
});
Aim46(23.72f,P46::Move,{},M0246);
Verify46(26.10f,TEXT("last_burn_held"),[this,Heating46,M0246](){
    return Heating46(2,M0246) && ChipReflowTempC[0][2]>250.f && AssemblyDefects[0].bBoardScorch &&
        Bench39::Joint(ChipReflowTempC[0][0])==Bench39::EHeat::Target &&
        Bench39::Joint(ChipReflowTempC[0][1])==Bench39::EHeat::Target;
});
Aim46(26.42f,P46::Up,{},M0246);
Verify46(26.72f,TEXT("released_damage"),[this,&Sim](){
    return Prep[0]==1 && !bToolHeld && !bReflowHeatActive && AssemblyDefects[0].bBoardScorch &&
        !(Sim.CraftMarksForJob(0)&Craft::Joints);
});
Aim46(26.94f,P46::Wide,{},M0246);
Key(27.65f,EKeys::J);
Verify46(27.98f,TEXT("isolate_last"),[this](){
    return !Prep[0] && BenchRepairSlot[0]==3 && ChipReflowTempC[0][2]==25.f;
});
Wand46(28.18f);
Aim46(28.68f,P46::Down,{},M0246);
Verify46(30.61f,TEXT("rework_manual"),[Heating46,M0246](){return Heating46(2,M0246);});
Aim46(31.14f,P46::Up,{},M0246);
Verify46(31.88f,TEXT("clean_rework"),[this](){
    return Prep[0]==1 && !BenchRepairSlot[0] && !bToolHeld && BenchZoomAlpha<.01f &&
        !AssemblyDefects[0].bBoardScorch && !AssemblyDefects[0].bColdSolderJoint &&
        Bench39::Joint(ChipReflowTempC[0][2])==Bench39::EHeat::Target;
});
At(32.08f,[Passed](){if(*Passed) {UE_LOG(LogTemp,Display,TEXT("VECTRA_MANUAL46_PASS"));}});
