// Non-shipping. Called only by TestWorkshopMix with the offline game device.
// Tests/Listen49.py supplies an isolated save directory and a 30 Hz clock.
using namespace Vectra;
const TCHAR* Args49=FCommandLine::Get();
if(!PlayerOwner || !Walker || !Office || ActiveSlot!=INDEX_NONE) { FPlatformMisc::RequestExit(false); return; }
SetFxGain(GetWorld(),.5f);
SetAmbienceGain(GetWorld(),.5f);
SetNoticeGain(GetWorld(),.5f);
SetMachineGain54(GetWorld(),.5f);
SetDialogueGain54(GetWorld(),.5f);
MusicLevel=5;
RadioStation=0;
auto Capture=[this,&At](float Duration){
    At(.25f,[this,Duration](){ Mixer::StartRecordingOutput(this,Duration+1.f); });
    At(.25f+Duration,[this](){
        Mixer::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("Listen49"),FString());
    });
};
const bool BoardRoute49=FParse::Param(Args49,TEXT("VectraLocalBoardTest"));
const bool Drop=FParse::Param(Args49,TEXT("VectraDrop"));
const bool Outdoor=FParse::Param(Args49,TEXT("VectraOutdoor"));
if(BoardRoute49 || Drop || Outdoor || FParse::Param(Args49,TEXT("VectraCraftRoute")))
{
    // These routes already have their own real camera, interaction and exit checks.
    bRouteAudio=true;
    if(BoardRoute49 || Drop || Outdoor) Capture(BoardRoute49 ? 39.5f : Drop ? 32.f : 56.f);
    return;
}
auto Finish=[&At](float Duration){
    At(Duration+1.7f,[](){
        UE_LOG(LogTemp,Display,TEXT("VECTRA_LISTEN49_PASS"));
        FPlatformMisc::RequestExit(false);
    });
};
if(FParse::Param(Args49,TEXT("ListenAir54")))
{
    Capture(34.f);
    At(.39f,[this](){
        RadioChannel=StartRadio(GetWorld(),0);
        for(const TCHAR* Program:{TEXT("Song1P03"),TEXT("Song2P03"),TEXT("Song3P03")})
            if(StudioProgram(Program).IsEmpty()) UE_LOG(LogTemp,Error,TEXT("CAST54 missing %s"),Program);
    });
    for(int Frame=0;Frame<1005;++Frame)
        At(.5f+Frame/30.f,[this,Frame](){
            const double T=Frame/30.;
            const FVector Seat(-365.,110.,112.);
            const bool News=T<11.;
            const int Station=News ? 4 : T<18.5 ? 1 : T<26. ? 2 : 3;
            UpdateRoomRadio(RadioChannel,Station,.66f,Seat,FRotator(0.,-90.,0.),0.f,
                4320.+T,FTransform::Identity,News ? 112 : 0,News ? 1 : 0,Seat+FVector(0.,-360.,0.),News ? .72f : 0.f);
        });
    At(34.04f,[this](){StopRadio(RadioChannel);RadioChannel=nullptr;});
    Finish(34.f);return;
}
if(FParse::Param(Args49,TEXT("ListenHouse54")))
{
    // Advance the actual clock and room mixer through quiet gaps in a new
    // company's day. No player saves, actor teleport or external audio.
    Capture(39.f);
    constexpr double Scenes54[]={8.,102.,288.,1803.,1884.,2079.};
    for(int I=0;I<6;++I)
    {
        const double Begin=Scenes54[I];
        const float Start=.35f+6.4f*I;
        At(Start,[this](){Environment.Stop();});
        for(int N=0;N<185;++N)
            At(Start+.06f+N/30.f,[this,I,N,Begin](){
                FVector Camera; FRotator View54;
                PlayerOwner->GetPlayerViewPoint(Camera,View54);
                const FVector Ear=I==0 ? FVector(322.,278.,150.) : I==5 ? FVector(-219.,-150.,150.) : FVector(-334.,110.,150.);
                Environment.Landing54(I==5 ? .9f : 0.f,-20.);
                Environment.Update(GetWorld(),Camera-Ear,Ear,{-100.,25.,85.},WorldTime(Begin+N/30.),
                                   I==0 ? 1.f : 0.f,0.f,0.f,false,false,false,true);
            });
    }
    Finish(39.f); return;
}
if(FParse::Param(Args49,TEXT("ListenCast54")))
{
    Capture(25.f);
    const TCHAR* Lines54[]={TEXT("SamHire"),TEXT("JMic"),TEXT("DrewAsk"),TEXT("LuisPaid"),TEXT("JuneBack")};
    for(int I=0;I<5;++I)
    {
        const float Starts[]={.6f,5.f,11.6f,16.5f,19.8f};
        const TCHAR* Name=Lines54[I];
        At(Starts[I],[this,Name](){
            if(!Cast54::Play(GetWorld(),Name,.21f*DialogueGain54(GetWorld())))
                UE_LOG(LogTemp,Error,TEXT("CAST54 missing %s"),Name);
        });
    }
    At(4.72f,[this](){
        SetMachineGain54(GetWorld(),.23f);
        SetMediaGain54(GetWorld(),.71f);
        SetDialogueGain54(GetWorld(),0.f);
        ReadStudioMix(GetWorld());
        if(Cast54::Play(GetWorld(),TEXT("SamHire"),DialogueGain54(GetWorld())) ||
            !FMath::IsNearlyEqual(MachineGain54(GetWorld()),.23f) ||
            !FMath::IsNearlyEqual(MediaGain54(GetWorld()),.71f) || NoticeGain(GetWorld())!=.5f)
            UE_LOG(LogTemp,Error,TEXT("CAST54 persisted bus settings failed"));
        SetDialogueGain54(GetWorld(),.5f);
    });
    Finish(25.f); return;
}
if(FParse::Param(Args49,TEXT("ListenPickup")))
{
    // The ordinary transaction path creates a real paid handoff. Pause at
    // the mat, resume, then deliver another box as the courier walks away.
    bRouteAudio=true;
    Capture(12.f);
    const auto Remaining=MakeShared<double>(0.);
    const auto Balance=MakeShared<int32>(0);
    At(.55f,[this](){
        auto& Sim=Mode->Simulation;
        Sim=FCompanySimulation::NewCompany();
        const auto Fill=[&Sim](){
            for(int I=0; I<EquipmentCount; ++I)
                if(!Sim.PurchaseEquipment(I,Sim.Revision())) return false;
            if(!Sim.Offer(1,0,false,Sim.Revision()) || !Sim.BuyKit(Sim.Revision())) return false;
            Sim.Advance(FCompanySimulation::DeliverySeconds);
            if(!Sim.Unpack(Sim.Revision()) || !Sim.TakeKit(Sim.Revision()) || !Sim.SetDown(Sim.Revision())) return false;
            for(int I=0; I<Sim.Required(MemoryItem)+3; ++I)
                if(!Sim.FitNext(Sim.Revision())) return false;
            if(!Sim.StartBenchmark(Sim.Revision())) return false;
            Sim.Advance(FCompanySimulation::BenchmarkSeconds);
            if(!Sim.SetCraft(Craft::All,Sim.Revision())) return false;
            Sim.RecordPeak(60,90,1450);
            if(!Sim.LiftCard(Sim.Revision())) return false;
            Sim.RecordTurn41(35);
            return Sim.PackCard(Sim.Revision()) && Sim.PrintLabel(Sim.Revision()) &&
                   Sim.TakeLabel(Sim.Revision()) && Sim.ApplyLabel(Sim.Revision()) &&
                   Sim.TakeParcel(Sim.Revision()) && Sim.StageBox(Sim.Revision()) &&
                   Sim.SchedulePickup(Sim.Revision());
        };
        if(!Fill()) { UE_LOG(LogTemp,Error,TEXT("LISTEN49 could not book pickup")); return; }
        Sim.Advance(5.f);
        Walker->SetActorLocation(Office->GetActorLocation()+FVector(-220.,-117.,90.));
        Walker->SetLook(-90.f,-14.f);
        SyncWorkshop();
    });
    At(5.28f,[this,Remaining](){
        ToggleSettings();
        *Remaining=Mode->Simulation.PickupSecondsLeft();
    });
    At(6.57f,[this,Remaining](){
        if(!bSettings || *Remaining<=0. || FMath::Abs(Mode->Simulation.PickupSecondsLeft()-*Remaining)>.04)
        { UE_LOG(LogTemp,Error,TEXT("LISTEN49 pickup advanced while paused")); }
        ToggleSettings();
    });
    At(7.12f,[this,Balance](){
        *Balance=Mode->Simulation.Cash();
        if(!Block48.Outbound || !Block48.Collected) { UE_LOG(LogTemp,Error,TEXT("LISTEN49 missed scan")); }
        PizzaState=1; PizzaSlices=6; PizzaDue=Mode->Simulation.ElapsedSeconds()+.42;
    });
    At(8.61f,[this,Balance](){
        if(PizzaState!=2 || !Block48.Outbound || Mode->Simulation.Cash()!=*Balance)
        { UE_LOG(LogTemp,Error,TEXT("LISTEN49 interrupted pickup")); }
    });
    At(11.3f,[this,Balance](){
        if(Block48.Outbound || Mode->Simulation.Dispatch()!=EDispatch::Collected || Mode->Simulation.Cash()!=*Balance)
        { UE_LOG(LogTemp,Error,TEXT("LISTEN49 duplicate payment or stuck courier")); }
    });
    Finish(12.f);
    return;
}
if(FParse::Param(Args49,TEXT("ListenCourier")))
{
    // Let an actual order finish the last four seconds in real simulation time.
    bRouteAudio=true;
    Capture(24.f);
    At(.55f,[this](){
        auto& Sim=Mode->Simulation;
        Sim=FCompanySimulation::NewCompany(true);
        Walker->SetActorLocation(Office->GetActorLocation()+FVector(-224.,-105.,90.));
        Walker->SetLook(-90.f,-6.f);
        if(!Sim.BuyKit(Sim.Revision())) { UE_LOG(LogTemp,Error,TEXT("LISTEN49 order failed")); return; }
        Sim.Advance(11.f);
        SyncWorkshop();
    });
    At(4.77f,[this](){ PizzaState=1; PizzaSlices=6; PizzaDue=Mode->Simulation.ElapsedSeconds(); });
    At(9.f,[this](){
        auto& Sim=Mode->Simulation;
        if(Sim.Kit()!=EKit::Delivered || PizzaState!=2)
        { UE_LOG(LogTemp,Error,TEXT("LISTEN49 missing drop")); }
        Walker->SetActorLocation(Office->GetActorLocation()+FVector(-101.,305.,90.));
        Sim.Advance(float(990.-Sim.ElapsedSeconds()));
    });
    At(13.8f,[this](){
        if(!Block48.Brownout) { UE_LOG(LogTemp,Error,TEXT("LISTEN49 missing brownout")); }
    });
    At(18.f,[this](){
        if(Block48.Brownout) { UE_LOG(LogTemp,Error,TEXT("LISTEN49 missing recovery")); }
    });
    Finish(24.f);
    return;
}
if(FParse::Param(Args49,TEXT("ListenStreet")))
{
    // Start from reproducible saved clocks, using the real scheduler, random
    // sequence and weather. Skip only the lead-in to each listening window.
    struct FVisit49 { int32 Clock; double Delay; bool Yard; };
    constexpr FVisit49 Visits[]={
        {120964,11.424,false}, {120962,13.750,false}, {120968,20.773,false},
        {120966,23.099,true}, {120964,11.424,true}, {120992,20.867,true},
        {120963,19.587,true}, {120960,16.075,true}, {139989,17.139,true},
        {916,3.7,false}, {123180,0.,true}
    };
    constexpr float Span=13.f;
    constexpr float Duration=Span*UE_ARRAY_COUNT(Visits);
    Capture(Duration);
    for(int32 I=0; I<int32(UE_ARRAY_COUNT(Visits)); ++I)
    {
        const auto Visit=Visits[I];
        const float Start=.25f+Span*I;
        At(Start+.10f,[this,I,Visit](){
            Environment.Stop();
            UE_LOG(LogTemp,Display,TEXT("LISTEN49 street %d clock=%d"),I,Visit.Clock);
        });
        for(int32 Frame=0;Frame<372;++Frame)
            At(Start+.16f+Frame/30.f,[this,Frame,Visit](){
                FVector Camera; FRotator Rotation;
                PlayerOwner->GetPlayerViewPoint(Camera,Rotation);
                const FVector Ear=Visit.Yard ? FVector(608.,541.,151.) : FVector(-186.,381.,165.);
                const auto Aim=[this,Camera,Ear,Visit](double Time){
                    Environment.Update(GetWorld(),Camera-Ear,Ear,{-100.,25.,85.},WorldTime(Time),
                                       Visit.Yard ? 1.f : 0.f,0.f,0.f,false,false,false,true);
                };
                const double Before=FMath::Max(0.,Visit.Delay-.75);
                if(Frame==0)
                    for(double Lead=0.;Lead<Before;Lead+=1.5) Aim(Visit.Clock+Lead);
                Aim(Visit.Clock+Before+Frame/30.);
            });
        At(Start+12.65f,[this](){Environment.Stop();});
    }
    Finish(Duration);
    return;
}
// Cooler sweep, reversible hardware, TV interrupting a real radio break,
// and the idle technician's complete journey to the coffee shelf and back.
Capture(72.f);
auto Motor=MakeShared<TWeakObjectPtr<UAudioComponent>>();
for(int32 CoolerIndex49=0; CoolerIndex49<3; ++CoolerIndex49)
{
    auto Set=[this,Motor,CoolerIndex49](float RPM,float Load){
        FVector Ear; FRotator Look;
        PlayerOwner->GetPlayerViewPoint(Ear,Look);
        auto* Voice=Motor->Get();
        UpdateBenchFan(GetWorld(),Voice,Ear+Look.Vector()*55.,RPM,Load,CoolerIndex49);
        *Motor=Voice;
    };
    At(.55f+CoolerIndex49*8.f,[Set](){Set(660.f,4.f);});
    At(2.55f+CoolerIndex49*8.f,[Set](){Set(2180.f,100.f);});
    At(7.40f+CoolerIndex49*8.f,[Set](){Set(0.f,0.f);});
}
auto Point=[this](){
    FVector Ear; FRotator Look;
    PlayerOwner->GetPlayerViewPoint(Ear,Look);
    return Ear+Look.Vector()*85.;
};
At(24.65f,[this,Point](){PlayPatioSlider(GetWorld(),Point(),true);});
At(24.92f,[this,Point](){PlayPatioSlider(GetWorld(),Point(),false);});
At(26.10f,[this](){PlayGate(GetWorld(),Walker->GetRootComponent(),true,.52f);});
At(26.34f,[this](){PlayGate(GetWorld(),Walker->GetRootComponent(),false,.24f);});
At(27.50f,[this](){PlayKitchenCue(GetWorld(),EKitchenCue::Egg,1.f,Office.Get());});
At(28.25f,[this](){PlayKitchenCue(GetWorld(),EKitchenCue::SetDown,1.f,Office.Get(),0,nullptr,true);});
At(29.25f,[this](){RadioChannel=StartRadio(GetWorld(),0);});
for(int32 Frame=0; Frame<750; ++Frame)
    At(29.35f+Frame/30.f,[this,Frame](){
        const double T=Frame/30.;
        const FVector Seat(-365.,110.,112.),Patio(174.,623.,161.);
        const bool News=(T>=10.5 && T<12.4) || T>=14.;
        const bool Beyond=T>=18.;
        UpdateRoomRadio(RadioChannel,T<14. ? 2 : 0,T<14. ? .5f : 0.f,
            Beyond ? Patio : Seat,FRotator(0.,-90.,0.),T>=21. ? 1.f : 0.f,
            T<10.5 ? T : T<14. ? T-10.5 : T-14.,FTransform::Identity,1,
            News ? 1 : 0,Seat+FVector(0.,-360.,0.),News ? .5f : 0.f);
    });
At(54.4f,[this](){ StopRadio(RadioChannel); RadioChannel=nullptr; });
const auto Sam=MakeShared<FGarageAudio49>();
for(int32 Frame=0;Frame<450;++Frame)
    At(55.25f+Frame/30.f,[this,Sam,Frame,Point](){
        const double T=21.75+Frame/30.;
        const auto Pose=FGarageLife48::Sample(FLine45{},T,false);
        Sam->Technician(GetWorld(),Point()-FVector(-108.,-177.,150.),Pose,T,true);
    });
Finish(72.f);
