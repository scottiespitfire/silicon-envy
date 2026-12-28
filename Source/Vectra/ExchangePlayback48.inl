        const auto Arrive48=[this](FVector Point,double Heading,double Tilt)
        {
            Walker->SetActorLocation(Office->GetActorLocation()+Point+FVector(0.,0.,90.));
            Walker->SetLook(Heading,Tilt);
        };
        const int Before48=Mode->Simulation.Cash();
        At(.45f,[Arrive48](){Arrive48({-220.,-100.,0.},-90.,-10.);});
        Shot(1.15f,TEXT("Door48.png"));
        Key(1.51f,EKeys::V);
        Shot(2.04f,TEXT("Lens48.png"));
        Check(2.12f,TEXT("3B peephole"),[this](){return Block48.Peek && Block48.Hall.Active();});
        Key(2.35f,EKeys::Escape);
        Key(2.49f,EKeys::Tab);
        // Readback can stall input processing for a frame. Test focus before
        // taking the picture, with the cursor left on Phone (row 2).
        At(2.57f,[this](){bTestPointer=true; TestPointer={1290.,315.}; bTestPress=false;});
        Key(2.67f,EKeys::Down);
        Check(2.90f,TEXT("keyboard focus independent of hover"),[this](){return QuickOpen49 && QuickRow49==1;});
        Shot(2.93f,TEXT("Actions49.png"));
        Key(3.22f,EKeys::Enter);
        Check(3.48f,TEXT("local bench installed"),[this](){return !QuickOpen49 && Walker->bHasBench && Block48.Page==0;});
        At(3.50f,[this](){bTestPointer=false;});
        Shot(3.56f,TEXT("Local48.png"));
        PrepDelay+=.44f;
        Key(3.48f,EKeys::Four);
        Key(3.98f,EKeys::Escape);
        At(4.34f,[Arrive48](){Arrive48({-220.,-103.,0.},-90.,-32.);});
        Shot(4.90f,TEXT("Sleeve48.png"));
        Key(5.27f,EKeys::N);
        Check(5.50f,TEXT("clear door before pickup"),[this](){
            return Block48.Accessible() && Living48.Stage==Vectra::FLiving48::Landing;});
        Key(5.69f,EKeys::One);
        Key(6.09f,EKeys::Escape);
        Check(6.31f,TEXT("neighbor sleeve received"),[this](){return Living48.Stage==Vectra::FLiving48::Intake;});
        At(6.49f,[Arrive48](){Arrive48({-104.,442.,0.},5.,0.);});
        Shot(7.03f,TEXT("Exhibit48.png"));
        Key(7.44f,EKeys::N);
        Key(7.89f,EKeys::One);
        Key(8.28f,EKeys::One);
        Shot(8.69f,TEXT("Service48.png"));
        Key(9.11f,EKeys::One);
        Check(9.43f,TEXT("reject wrong part"),[this](){return Living48.Stage==Vectra::FLiving48::Tested;});
        // Miss a physical drop, then take the bank from the tray and seat it.
        // Click holds for .18s before release. Pointer coordinates match LocalBoard48.
        Click(9.60f,655.,495.);
        At(9.69f,[this](){ TestPointer=FVector2D(984.,486.); });
        Check(9.91f,TEXT("wrong socket costs nothing"),[this](){
            return Living48.Stage==Vectra::FLiving48::Tested && Block48.DragPart50<0 && Living48.Wallet()==60;
        });
        At(10.03f,[this](){
            bTestPointer=true; bTestPress=true; bTestHeld=true; TestPointer=FVector2D(655.,495.);
        });
        At(10.19f,[this](){TestPointer=FVector2D(1132.,486.);});
        Shot(10.33f,TEXT("Socket50.png"));
        Check(10.44f,TEXT("holding bank B"),[this](){
            return Block48.DragPart50==1 && Living48.Stage==Vectra::FLiving48::Tested;
        });
        At(10.54f,[this](){bTestHeld=false;});
        Check(10.69f,TEXT("part seated once"),[this](){
            bTestPointer=false;
            return Living48.Stage==Vectra::FLiving48::Fixed && !Living48.Invoice() && Living48.Wallet()==60;
        });
        PrepDelay+=.95f;
        Key(10.05f,EKeys::Two);
        Check(10.27f,TEXT("verify quiet fan profile"),[this](){
            return Living48.Stage==Vectra::FLiving48::Verified && Living48.Technique==1 &&
                Living48.Wallet()==54 && Living48.ReturnFee()==57;});
        Key(10.48f,EKeys::One);
        Key(10.92f,EKeys::Escape);
        At(11.29f,[Arrive48](){Arrive48({-220.,-100.,0.},-90.,-28.);});
        Key(11.75f,EKeys::N);
        Key(12.17f,EKeys::One);
        Check(12.49f,TEXT("neighbor pays exactly once"),[this,Before48](){
            return Living48.Stage==0 && Living48.Repairs==1 && Living48.Wallet()==111 &&
                Living48.Trust[0]==2 && Mode->Simulation.Cash()==Before48;});
        Key(12.72f,EKeys::Right);
        Key(13.11f,EKeys::Right);
        Key(13.48f,EKeys::One);
        Shot(13.91f,TEXT("Home48.png"));
        Key(14.25f,EKeys::Escape);
        Check(14.61f,TEXT("upgrade and regain control"),[this](){
            return Living48.Wallet()==41 && Living48.Style()==1 && Block48.Page<0 && Walker->IsActorTickEnabled();
        });
        // Only on this unsaved fixture, fast-forward the existing retail
        // simulation, then exercise the actual exhibit and showcase controls.
        Check(14.92f,TEXT("prepare one approved retail build"),[this](){
            using namespace Vectra;
            auto& Sim48=Mode->Simulation;
            if(ActiveSlot!=INDEX_NONE || Sim48.Kit()!=EKit::Empty) return false;
            for(int I=0;I<PartCount;++I)
                if(!Sim48.ChangeCart(I,Sim48.Required(I),Sim48.Revision())) return false;
            if(!Sim48.Checkout(Sim48.Revision())) return false;
            Sim48.Advance(FCompanySimulation::DeliverySeconds);
            for(int I=0;I<PartCount;++I) if(!Sim48.UnpackOne(Sim48.Revision())) return false;
            if(!Sim48.TakeKit(Sim48.Revision()) || !Sim48.SetDown(Sim48.Revision())) return false;
            for(int I=0;I<Sim48.ChipsRequired()+3;++I) if(!Sim48.FitNext(Sim48.Revision())) return false;
            if(!Sim48.StartBenchmark(Sim48.Revision())) return false;
            Sim48.Advance(FCompanySimulation::BenchmarkSeconds);
            if(!Sim48.LiftCard(Sim48.Revision()) || !Sim48.PackCard(Sim48.Revision()) ||
               !Sim48.PrintLabel(Sim48.Revision()) || !Sim48.TakeLabel(Sim48.Revision()) ||
               !Sim48.ApplyLabel(Sim48.Revision()) || !Sim48.TakeParcel(Sim48.Revision()) ||
               !Sim48.StageBox(Sim48.Revision()) || !Sim48.SchedulePickup(Sim48.Revision())) return false;
            Sim48.Advance(FCompanySimulation::PickupSeconds+FCompanySimulation::TransitDuration+1.f);
            return Sim48.ApprovedCount()==1;
        });
        At(15.24f,[Arrive48](){Arrive48({-100.,494.,0.},5.,-10.);});
        Key(15.71f,EKeys::N);
        Key(16.20f,EKeys::Left);
        Key(16.63f,EKeys::One);
        Key(17.06f,EKeys::Escape);
        Check(17.36f,TEXT("develop accepted edition only"),[this](){
            return Living48.Piece==1 && Block48.Photo.IsValid() && Living48.Wallet()==41;});
        Shot(17.58f,TEXT("Edition48.png"));
        Key(18.01f,EKeys::N);
        Key(18.37f,EKeys::Right);
        Key(18.79f,EKeys::Right);
        Key(19.18f,EKeys::One);
        Key(19.57f,EKeys::One);
        Key(20.03f,EKeys::Two);
        Check(20.39f,TEXT("one entry and review"),[this](){
            const auto& Sim=Mode->Simulation;
            const auto Card=Sim.ApprovalFor47(0);
            const int Target=Vectra::RequiredScoreFor(Sim.JobBoard(0));
            return Living48.Events==1 && Block48.ReviewAt>=0. && Sim.Cash()==898 &&
                Living48.LastScore==Card.Score && Living48.LastTarget==
                    Vectra::FLiving48::Rival(Target,Living48.LastEvent,Card.GB,Sim.Foundry().Fans(0)) &&
                Living48.Wallet()==41+Living48.LastPrize;});
        Shot(20.65f,TEXT("Review48.png"));
        if(FParse::Param(FCommandLine::Get(),TEXT("VectraListen49")))
        {
            Check(25.53f,TEXT("review load sound"),[this](){return Block48.ReviewChapter==1;});
            Check(30.53f,TEXT("review verdict sound"),[this](){return Block48.ReviewChapter==2;});
            PrepDelay+=10.5f;
        }
        Key(21.07f,EKeys::Escape);
        // Walk menu pointer input must not leak into the selected app.
        At(21.49f,[Arrive48](){Arrive48({-121.,482.,0.},0.,7.);});
        Shot(21.81f,TEXT("Memory49.png"));
        Key(22.14f,EKeys::Tab);
        Click(22.53f,1290.,317.);
        Check(23.08f,TEXT("phone menu click"),[this](){
            return !QuickOpen49 && bPhoneOpen && PhoneTab==0 && !CoopBot.bActive;
        });
        Key(23.16f,EKeys::Six);
        Check(23.61f,TEXT("goals in the phone"),[this](){return bPhoneOpen && PhoneTab==6 && !PhoneGoalsPage;});
        Shot(23.77f,TEXT("Goals50.png"));
        PrepDelay+=.85f;
        Key(23.40f,EKeys::Escape);
        Key(23.86f,EKeys::Tab);
        Click(24.23f,1290.,417.);
        Check(24.71f,TEXT("camera without companion"),[this](){
            return !QuickOpen49 && Entertainment.CameraActive && !CoopBot.bActive;
        });
        Key(25.04f,EKeys::Escape);
        Key(25.53f,EKeys::F7);
        Check(25.93f,TEXT("album without companion"),[this](){
            return Entertainment.CameraActive && !CoopBot.bActive;
        });
        Key(26.18f,EKeys::Escape);
        At(26.43f,[Arrive48](){Arrive48({421.,320.,-14.},-14.,6.);});
        Shot(26.64f,TEXT("Frontage50.png"));
        PrepDelay+=.30f;
        // Approach the same garage before the lease is signed.
        At(26.71f,[this,Arrive48](){Court.SetGate(true); Arrive48({1010.,Vectra::FGarageRoute49::CenterY,-14.},0.,-4.);});
        Key(27.17f,EKeys::W,2.29f);
        Shot(28.20f,TEXT("Locked49.png"));
        Check(29.74f,TEXT("garage stops at locked threshold"),[this](){
            const FVector P=Walker->GetActorLocation()-Office->GetActorLocation();
            return !Mode->Simulation.InGarage43() && !Walker->bGarageOpen49 && !bAtGarage44 &&
                P.X>1320. && P.X<1340. && PlayerOwner->GetViewTarget()==Walker.Get();
        });
        At(30.12f,[Passed](){
            if(*Passed) UE_LOG(LogTemp,Display,TEXT("VECTRA_LOCAL_BOARD_PASS"));
            FPlatformMisc::RequestExit(false);
        });
