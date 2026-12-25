// Included in TestHome, using the fresh unsaved company and its input timers.
if(FParse::Param(FCommandLine::Get(),TEXT("VectraPlants")))
{
    // Check the physical pot roots and watering targets against the draft, not
    // just the selection highlight. Both roots are local to the apartment.
    const auto Planted=[this](bool Basil,bool Succulent){
        const auto& S=Home.Seating();
        if(S.OnDesk[0]!=Basil || S.OnDesk[1]!=Succulent) return false;
        for(int32 I=0; I<2; ++I)
        {
            auto* Root=Office->FindComponentByTag<USceneComponent>(I ? TEXT("HomeDeskPlant") : TEXT("HomePlant"));
            const FVector Rest=I ? FVector(39.,-121.,79.5) : FVector(-417.,493.,152.);
            const FVector Base=S.OnDesk[I] ? Home.DeskPose().TransformPosition({S.PotX[I],S.PotY[I],75.}) : Rest;
            const FVector Soil=I ? Home.DeskSoil() : Home.PlantSoil();
            if(!Root || !Root->GetRelativeLocation().Equals(Base,.1) ||
               !Soil.Equals(Base+FVector(0.,0.,I ? 10.95 : 9.6),.1)) return false;
            if(!S.OnDesk[I] && (S.PotX[I]!=0. || S.PotY[I]!=0.)) return false;
        }
        return true;
    };
    const auto PreviewOnDesk=[this](int32 Index){
        auto* Root=Office->FindComponentByTag<USceneComponent>(Index ? TEXT("HomeDeskPlant") : TEXT("HomePlant"));
        return PotItem==Index && !SeatBlock && Root && PotPreview.Z==75. &&
            Root->GetRelativeLocation().Equals(Home.DeskPose().TransformPosition(PotPreview),.1);
    };
    // Keep the cursor over the control panel during keyboard placement.
    const auto BuildAtWall=[this,&Look,&Key,&At](float T){
        Look(T,-157.,-52.,FVector(-30.,0.,180.));
        Key(T+.35f,EKeys::B);
        At(T+.6f,[this](){ bTestPointer=true; TestPointer={90.,72.}; });
    };
    Check(.50f,TEXT("start on foot"),Walking);
    Check(.52f,TEXT("original supports"),[Planted](){return Planted(false,false);});
    Check(.54f,TEXT("empty layout shelf"),[this](){return !Presets.Slots[0].Used;});
    BuildAtWall(.65f);
    Key(1.80f,EKeys::N);
    Check(2.33f,TEXT("basil preview only"),[this,PreviewOnDesk](){
        return Home.Decorating() && PreviewOnDesk(0) && !Home.SeatsChanged();
    });
    Shot(2.56f,TEXT("PlantPreview.png"));
    // The initial basil spot touches the reserved printer clearance. Moving
    // five cm towards the printer must block even an explicit Enter.
    Key(3.35f,EKeys::Right);
    Key(3.82f,EKeys::Enter);
    Check(4.10f,TEXT("reserve future label printer"),[this](){
        return PotItem==0 && SeatBlock && !Home.SeatsChanged();
    });
    Key(4.32f,EKeys::Left);
    Key(4.88f,EKeys::Enter);
    Check(5.22f,TEXT("basil staged on wood"),[this,Planted](){
        return PotItem==INDEX_NONE && !Home.Seats.OnDesk[0] && Planted(true,false);
    });
    Key(5.58f,EKeys::N);
    Key(6.10f,EKeys::Tab);
    Check(6.56f,TEXT("switch to succulent without committing"),[this,PreviewOnDesk](){
        return PreviewOnDesk(1) && !Home.Seating().OnDesk[1];
    });
    Shot(6.76f,TEXT("PlantPair.png"));
    Key(7.55f,EKeys::Enter);
    Check(7.92f,TEXT("both pots staged"),[this,Planted](){
        return Planted(true,true) && !Home.Seats.OnDesk[0] && !Home.Seats.OnDesk[1];
    });
    Key(8.34f,EKeys::Z);
    Check(8.71f,TEXT("undo leaves basil on desk"),[Planted](){return Planted(true,false);});
    Key(9.f,EKeys::N);
    Key(9.55f,EKeys::Tab);
    Key(10.06f,EKeys::Enter);
    Key(10.66f,EKeys::Enter);
    At(11.f,[this](){bTestPointer=false;});
    Check(11.42f,TEXT("apply both pots to the room"),[this,Walking,Planted](){
        return Walking() && !Home.Decorating() && Home.Seats==Walker->Seats && Planted(true,true);
    });
    Look(11.61f,-145.,0.,FVector(-24.,-6.,94.));
    Shot(12.21f,TEXT("PlantDesk.png"));

    BuildAtWall(12.95f);
    Key(14.f,EKeys::L);
    Key(14.61f,EKeys::S);
    const auto Stored=[this](){
        const auto& A=Presets.Slots[0];
        return A.Used && A.Seats==Home.Seats && A.Seats.OnDesk[0] && A.Seats.OnDesk[1] &&
            !Presets.Slots[1].Used && !Presets.Slots[2].Used;
    };
    Check(15.01f,TEXT("store layout A"),[this,Stored](){return bLayoutShelf && LayoutSlot==0 && Stored();});
    Shot(15.33f,TEXT("PlantShelf.png"));
    Key(16.14f,EKeys::Z);
    Check(16.48f,TEXT("leave shelf without undo"),[this,Planted](){
        return Home.Decorating() && !bLayoutShelf && Planted(true,true);
    });
    Check(16.60f,TEXT("free rug move alone flags a change until undo"),[this](){
        const FVector Before=Home.CurrentRug();
        Home.StageRug(Before-FVector(5.,0.,0.));
        const bool Changed=Home.DecorChanged(Home.RugRow);
        Home.UndoDecor();
        return Changed && !Home.DecorChanged(Home.RugRow) && Home.CurrentRug().Equals(Before,.001);
    });
    Key(16.78f,EKeys::B);
    At(17.05f,[this](){bTestPointer=false;});
    Check(17.45f,TEXT("stored layout survives closing Build"),[this,Walking,Stored](){
        return Walking() && !Home.Decorating() && Stored();
    });
    BuildAtWall(17.60f);
    Key(18.67f,EKeys::N);
    Key(19.22f,EKeys::R);
    const auto Returned=[this,Stored,Planted](){
        return Home.Decorating() && !bLayoutShelf && PotItem==INDEX_NONE && Planted(false,true) && Stored();
    };
    Check(19.58f,TEXT("return only basil to its shelf"),Returned);
    Key(19.93f,EKeys::L);
    Key(20.52f,EKeys::Enter);
    Check(20.93f,TEXT("recall both in one draft"),[this,Planted](){
        return Home.Decorating() && !bLayoutShelf && Planted(true,true);
    });
    Check(21.08f,TEXT("repeat preview without consuming undo"),[this](){return RecallLayout(0);});
    Key(21.32f,EKeys::Z);
    Check(21.73f,TEXT("undo recall restores one pot"),Returned);
    Key(22.08f,EKeys::Escape);
    At(22.38f,[this](){bTestPointer=false;});
    Check(22.93f,TEXT("discard returns to applied desk"),[this,Walking,Stored,Planted](){
        return Walking() && !Home.Decorating() && Stored() && Planted(true,true);
    });

    // Seed a full can and skip three idle days. Picking up and using the can
    // still goes through the ordinary standing interactions.
    At(23.10f,[this](){
        Mode->Simulation.Advance(float(3.*Vectra::HouseholdDay));
        Kitchen.Restore(0x100);
    });
    Look(23.27f,-95.,108.,Vectra::FKitchen::CanHome()+FVector(0.,0.,5.));
    Key(23.72f,EKeys::E);
    Check(24.44f,TEXT("both thirsty and full can in hand"),[this](){
        const auto& S=Mode->Simulation;
        return Kitchen.CarryingCan() && Kitchen.CarryingWater() &&
            S.PlantState()==Vectra::EPlant::Wilting && S.PlantState(true)==Vectra::EPlant::Wilting;
    });
    At(24.64f,[this](){
        const auto& S=Home.Seats;
        const auto Frame=Home.DeskPose()*Office->GetActorTransform();
        Walker->SetActorLocation(Frame.TransformPosition({-133.,S.PotY[0],90.}));
        const auto Aim=(Frame.TransformPosition({S.PotX[0],S.PotY[0],88.6})-Walker->EyeLocation()).Rotation();
        Walker->SetLook(Aim.Yaw,Aim.Pitch);
    });
    Check(25.f,TEXT("moved basil aim"),[this](){
        return Home.AimPlant(Walker->EyeLocation()-Office->GetActorLocation(),
            PlayerOwner->PlayerCameraManager->GetCameraRotation().Vector())==0;
    });
    Key(25.29f,EKeys::E);
    Check(25.79f,TEXT("pour at local soil"),[this](){return Kitchen.Watering() && Kitchen.CarryingCan();});
    Shot(25.98f,TEXT("PlantPour.png"));
    Check(27.54f,TEXT("only basil watered"),[this,Walking,Stored,Planted](){
        const auto& S=Mode->Simulation;
        return Walking() && Stored() && Planted(true,true) && !Kitchen.Watering() &&
            Kitchen.CarryingCan() && !Kitchen.CarryingWater() && S.PlantAgeDays()<.001 &&
            S.PlantState()==Vectra::EPlant::Healthy && S.PlantState(true)==Vectra::EPlant::Wilting;
    });
    // Use a prepared serving to isolate the topping from the stove route.
    At(28.02f,[this](){Kitchen.Restore(0x80);});
    Look(28.20f,-94.,104.,FVector(-84.,170.,94.84));
    Key(28.67f,EKeys::E);
    Check(29.45f,TEXT("carry an untouched bowl"),[this](){return Kitchen.CanGarnish();});
    At(29.73f,[this](){
        const FVector Point=Home.PlantSoil();
        Walker->SetActorLocation(Office->GetActorLocation()+FVector(-133.,Point.Y,90.));
        const auto Aim=(Office->GetActorLocation()+Point+FVector(0.,0.,4.)-Walker->EyeLocation()).Rotation();
        Walker->SetLook(Aim.Yaw,Aim.Pitch);
    });
    Key(30.31f,EKeys::E);
    Check(30.98f,TEXT("one harvest for this bowl"),[this](){
        return Kitchen.HoldingBowl() && Kitchen.BasilRamen() && !Kitchen.CanGarnish() &&
            Home.Harvested(Mode->Simulation.ElapsedSeconds()) && Kitchen.BitesTaken()==0;
    });
    Shot(31.22f,TEXT("PlantGarnish.png"));
    At(31.80f,[this](){
        Kitchen.Restore(Kitchen.Snapshot(),Kitchen.EggRamen(),Kitchen.BasilRamen());
        Mode->Simulation.Advance(float(Vectra::HouseholdDay));
    });
    Check(32.22f,TEXT("basil regrows independently of the served meal"),[this,Stored](){
        return Stored() && Kitchen.RamenReady() && Kitchen.BasilRamen() &&
            !Home.Harvested(Mode->Simulation.ElapsedSeconds()) && Mode->Simulation.PlantState(true)==Vectra::EPlant::Wilting;
    });
    At(32.76f,[Passed](){
        if(*Passed)
        {
            UE_LOG(LogTemp,Display,TEXT("VECTRA_PLANTS_PASS"));
            UE_LOG(LogTemp,Display,TEXT("VECTRA_HOME_PASS"));
        }
        FPlatformMisc::RequestExit(false);
    });
    return;
}
