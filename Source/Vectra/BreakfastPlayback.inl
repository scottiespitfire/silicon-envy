// Optional, isolated kitchen route. The player's normal aim and interaction
// paths own the meal, including a failed first attempt and one paid serving.
if (FParse::Param(FCommandLine::Get(),TEXT("VectraBreakfast")))
{
    const FVector BrewerFront(6,170,116), CupTarget(5,169,99), Burner(-90,186,102);
    const auto Reach=[&Aim,&Key](float When,FVector Point){
        Aim(When-.26f,Point);
        Key(When,EKeys::E);
    };
    const auto PantryOK=[this](int CoffeeUsed){
        const auto& Sim=Mode->Simulation;
        return Sim.Stock(Vectra::GoodCoffee)==Vectra::Goods[Vectra::GoodCoffee].Starter-CoffeeUsed &&
            Sim.Stock(Vectra::GoodRamen)==Vectra::Goods[Vectra::GoodRamen].Starter;
    };
    const auto RestoreCounter=[this](){
        const uint16 State=Kitchen.Snapshot();
        const uint8 ToastState=Kitchen.BreakfastSnapshot(), Recipe=Kitchen.CoffeeProfile();
        if (!Vectra::FKitchen::ValidBreakfast(State,ToastState)) return false;
        Kitchen.Reset();
        Kitchen.Restore(State,false,false,ToastState,Recipe);
        return Kitchen.Snapshot()==State && Kitchen.BreakfastSnapshot()==ToastState && Kitchen.CoffeeProfile()==Recipe;
    };
    Stand(.60f,-95.,108.);
    Check(.85f,TEXT("breakfast starts with a clean kitchen"),[this,Walking,PantryOK](){
        return Walking() && Kitchen.Idle() && !Kitchen.CoffeeProfile() && !Kitchen.BreakfastSnapshot() && PantryOK(0);
    });
    Reach(1.20f,{-2.,181.,170.});
    Key(2.50f,EKeys::E);
    Reach(3.55f,{-2.,177.,193.});
    Reach(4.10f,BrewerFront);
    Reach(6.10f,{-11.,178.,101.});
    Reach(7.55f,{-38.,189.,102.});
    Reach(11.55f,BrewerFront);
    Check(12.60f,TEXT("breakfast hopper and reservoir"),[this,PantryOK](){
        return Kitchen.TankFull() && Kitchen.BeansLoaded() && !Kitchen.Carrying() && PantryOK(0);
    });
    Key(12.97f,EKeys::Hyphen);
    Key(13.42f,EKeys::LeftBracket);
    Check(13.86f,TEXT("coarse and mild"),[this](){return Kitchen.CoffeeProfile()==8;});
    Key(14.12f,EKeys::Equals);
    Key(14.55f,EKeys::RightBracket);
    Check(14.89f,TEXT("return to original recipe"),[this](){return Kitchen.CoffeeProfile()==0;});
    Key(15.12f,EKeys::Equals);
    Key(15.58f,EKeys::RightBracket);
    Check(16.05f,TEXT("fine and bold"),[this](){return Kitchen.CoffeeProfile()==4;});
    Shot(16.21f,TEXT("CoffeeDials.png"));
    Key(16.85f,EKeys::E);
    Key(17.55f,EKeys::Hyphen);
    Key(18.03f,EKeys::LeftBracket);
    Check(18.60f,TEXT("recipe locked during extraction"),[this,PantryOK](){
        return Kitchen.CoffeeProfile()==4 && !Kitchen.CoffeeReady() && PantryOK(0);
    });
    Aim(18.85f,CupTarget);
    Shot(19.48f,TEXT("CoffeePour.png"));
    Check(21.45f,TEXT("restore a full cup and one spent tank dose"),[this,PantryOK,RestoreCounter](){
        return Kitchen.CoffeeReady() && Kitchen.CoffeeProfile()==4 && !Kitchen.BeansLoaded() &&
            (Kitchen.Snapshot()&7)==3 && RestoreCounter() && Kitchen.CoffeeReady() && PantryOK(0);
    });
    Key(22.10f,EKeys::E);
    Check(22.79f,TEXT("lift before charging"),[this,PantryOK](){return Kitchen.HoldingMug() && PantryOK(0);});
    Face(22.95f,-90.f,-5.f);
    Key(23.35f,EKeys::E);
    Key(24.10f,EKeys::E);
    Check(24.65f,TEXT("charge exactly one coffee"),[this,PantryOK](){
        return Kitchen.HoldingMug() && !Kitchen.CoffeeReady() && PantryOK(1);
    });
    Reach(28.40f,CupTarget);
    Check(29.08f,TEXT("return the empty cup"),[this](){return Kitchen.Idle() && Kitchen.CoffeeProfile()==4;});

    // The low three bits identify the face. The upper bits hold its age.
    const auto ToastSide=[this](){return Kitchen.BreakfastSnapshot()&7;};
    Reach(29.66f,Vectra::FKitchen::EggSpot());
    Reach(30.56f,Burner);
    Check(31.05f,TEXT("early flip stays on first side"),[ToastSide](){return ToastSide()==1;});
    Check(36.25f,TEXT("unattended slice burns"),[this,PantryOK,RestoreCounter](){
        return Kitchen.BreakfastSnapshot()==4 && RestoreCounter() && PantryOK(1);
    });
    Shot(36.51f,TEXT("ToastBurn.png"));
    Key(37.08f,EKeys::E);
    Check(37.52f,TEXT("discard burnt slice"),[this](){return !Kitchen.BreakfastSnapshot() && Kitchen.Idle();});
    Reach(38.00f,Vectra::FKitchen::EggSpot());
    Reach(40.70f,Burner);
    Shot(40.94f,TEXT("ToastFlip.png"));
    Check(41.53f,TEXT("toast on its second side"),[ToastSide](){return ToastSide()==2;});
    Key(43.58f,EKeys::E);
    Check(44.03f,TEXT("restore plated egg toast"),[this,PantryOK,RestoreCounter](){
        return Kitchen.BreakfastSnapshot()==3 && !Kitchen.RamenReady() && !Kitchen.EggRamen() &&
            RestoreCounter() && Kitchen.CoffeeProfile()==4 && PantryOK(1);
    });
    Shot(44.32f,TEXT("ToastReady.png"));
    Reach(45.15f,Vectra::FKitchen::EggSpot());
    Check(45.83f,TEXT("lift breakfast plate"),[this](){return Kitchen.HoldingBowl() && !Kitchen.BitesTaken();});
    Face(46.00f,-90.f,-5.f);
    for (int32 Bite=1;Bite<=3;++Bite)
    {
        const float When=46.40f+(Bite-1)*2.72f;
        Key(When,EKeys::E);
        Key(When+.53f,EKeys::E);
        Check(When+1.02f,TEXT("one bite per animation without spending ramen"),[this,Bite,PantryOK](){
            return Kitchen.TakingBite() && Kitchen.BitesTaken()==Bite && Kitchen.HoldingBowl() && PantryOK(1);
        });
    }
    Reach(54.85f,Burner);
    Check(55.72f,TEXT("finished breakfast leaves the kitchen ready"),[this,Walking,PantryOK](){
        return Walking() && Kitchen.Idle() && !Kitchen.BreakfastSnapshot() && Kitchen.CoffeeProfile()==4 &&
            !Kitchen.BitesTaken() && !Kitchen.Carrying() && PantryOK(1);
    });
    At(56.25f,[Passed](){
        if (*Passed)
        {
            UE_LOG(LogTemp,Display,TEXT("VECTRA_BREAKFAST_PASS"));
            UE_LOG(LogTemp,Display,TEXT("VECTRA_LIFE_PASS"));
        }
        FPlatformMisc::RequestExit(false);
    });
    return;
}
