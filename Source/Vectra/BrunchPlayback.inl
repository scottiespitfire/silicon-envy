// Isolated route through the recipe selector, skillet and plate interactions.
if (FParse::Param(FCommandLine::Get(),TEXT("VectraBrunch")))
{
    const FVector Ingredients=Vectra::FKitchen::EggSpot(), Burner(-90,186,102);
    const auto Reach=[&Aim,&Key](float Time,FVector Target)
    {
        Aim(Time-.26f,Target);
        Key(Time,EKeys::E);
    };
    const auto& BeforeBrunch=Mode->Simulation;
    const int32 CashBefore=BeforeBrunch.Cash();
    TArray<int32> PantryBefore;
    for (int32 Good=0;Good<Vectra::GoodCount;++Good) PantryBefore.Add(BeforeBrunch.Stock(Good));
    const auto PantryIntact=[this,CashBefore,PantryBefore]()
    {
        const auto& Sim=Mode->Simulation;
        if (Sim.Cash()!=CashBefore) return false;
        for (int32 Good=0;Good<PantryBefore.Num();++Good)
            if (Sim.Stock(Good)!=PantryBefore[Good]) return false;
        return true;
    };
    // The low three bits are the cooking state. The remainder stores its age.
    constexpr uint8 Off=0, First=1, Second=2, Plated=3, Burnt=4;
    const auto Dish=[this,PantryIntact](uint8 Recipe,uint8 Face)
    {
        return Kitchen.Recipe()==Recipe && (Kitchen.BreakfastSnapshot()&7)==Face && PantryIntact();
    };
    const auto RestoreDish=[this]()
    {
        const uint16 State=Kitchen.Snapshot();
        const uint8 Breakfast=Kitchen.BreakfastSnapshot(), Coffee=Kitchen.CoffeeProfile(), Recipe=Kitchen.Recipe();
        Kitchen.Reset();
        Kitchen.Restore(State,false,false,Breakfast,Coffee,Recipe);
        return Kitchen.Snapshot()==State && Kitchen.BreakfastSnapshot()==Breakfast &&
            Kitchen.CoffeeProfile()==Coffee && Kitchen.Recipe()==Recipe;
    };

    Stand(.60f,-95,108);
    Aim(.88f,Ingredients);
    Check(1.06f,TEXT("brunch starts with a free stove and egg toast selected"),[this,Walking,Dish](){
        return Walking() && Kitchen.Idle() && Dish(0,Off);
    });
    Key(1.26f,EKeys::Hyphen);
    Check(1.50f,TEXT("previous wraps from egg toast to bacon and eggs"),[Dish](){return Dish(3,Off);});
    Key(1.66f,EKeys::Equals);
    Check(1.90f,TEXT("next wraps from bacon and eggs to egg toast"),[Dish](){return Dish(0,Off);});
    Key(2.06f,EKeys::Equals);
    Check(2.30f,TEXT("select grilled cheese"),[Dish](){return Dish(1,Off);});
    Key(2.48f,EKeys::E);
    Reach(3.34f,Burner);
    Check(3.67f,TEXT("early flip leaves grilled cheese on the first side"),[Dish](){return Dish(1,First);});
    Check(8.86f,TEXT("unattended grilled cheese burns"),[Dish](){return Dish(1,Burnt);});
    Shot(9.03f,TEXT("BrunchBurntCheese.png"));
    Key(9.38f,EKeys::E);
    Check(9.76f,TEXT("clearing the burnt pan resets to egg toast"),[this,Dish](){
        return Kitchen.Idle() && Dish(0,Off);
    });

    Aim(10.06f,Ingredients);
    Key(10.35f,EKeys::Equals);
    Key(10.79f,EKeys::E);
    Reach(14.22f,Burner);
    Check(14.60f,TEXT("restore flipped grilled cheese with cooking age intact"),[Dish,RestoreDish](){
        return Dish(1,Second) && RestoreDish() && Dish(1,Second);
    });
    Key(16.86f,EKeys::E);
    Check(17.20f,TEXT("plate the retried grilled cheese"),[Dish](){return Dish(1,Plated);});
    Shot(17.35f,TEXT("BrunchGrilledCheese.png"));
    Reach(17.88f,Ingredients);
    Check(18.52f,TEXT("pick up grilled cheese before the first bite"),[this,Dish](){
        return Kitchen.HoldingBowl() && !Kitchen.BitesTaken() && Dish(1,Plated);
    });
    Face(18.67f,-90.f,-5.f);
    Key(18.94f,EKeys::E);
    Key(19.40f,EKeys::E);
    Check(19.81f,TEXT("one manual bite despite an extra press during the bite"),[this,Dish](){
        return Kitchen.HoldingBowl() && Kitchen.TakingBite() && Kitchen.BitesTaken()==1 && Dish(1,Plated);
    });
    Check(21.47f,TEXT("restore the partially eaten plate to the stove"),[this,Dish,RestoreDish](){
        return Kitchen.HoldingBowl() && !Kitchen.TakingBite() && Kitchen.BitesTaken()==1 &&
            RestoreDish() && !Kitchen.HoldingBowl() && !Kitchen.TakingBite() &&
            Kitchen.BitesTaken()==1 && Dish(1,Plated);
    });
    Reach(21.96f,Burner);
    Check(27.35f,TEXT("finish the remaining grilled cheese at the stove"),[this,Dish](){
        return Kitchen.Idle() && !Kitchen.Carrying() && !Kitchen.BitesTaken() && Dish(0,Off);
    });

    Aim(27.67f,Ingredients);
    Key(27.98f,EKeys::Equals);
    Key(28.35f,EKeys::Equals);
    Check(28.62f,TEXT("select butter pancakes"),[Dish](){return Dish(2,Off);});
    Key(28.86f,EKeys::E);
    Reach(31.78f,Burner);
    Check(32.10f,TEXT("pancakes flip on their shorter first-side timer"),[Dish](){return Dish(2,Second);});
    Key(33.72f,EKeys::E);
    Check(34.05f,TEXT("plate pancakes after the shorter second-side timer"),[Dish](){return Dish(2,Plated);});
    Shot(34.23f,TEXT("BrunchPancakes.png"));
    Key(34.62f,EKeys::E);
    Check(42.50f,TEXT("finished pancakes leave the stove free"),[this,Dish](){
        return Kitchen.Idle() && !Kitchen.BitesTaken() && Dish(0,Off);
    });

    At(42.71f,[this](){bReducedMotion=true;});
    Aim(42.91f,Ingredients);
    Key(43.17f,EKeys::Hyphen);
    Check(43.43f,TEXT("select bacon and eggs with reduced motion"),[this,Dish](){
        return bReducedMotion && Dish(3,Off);
    });
    Key(43.71f,EKeys::E);
    Reach(48.12f,Burner);
    Check(48.47f,TEXT("flip bacon and eggs with reduced motion"),[Dish](){return Dish(3,Second);});
    Key(51.05f,EKeys::E);
    Check(51.42f,TEXT("plate bacon and eggs with reduced motion"),[Dish](){return Dish(3,Plated);});
    Shot(51.61f,TEXT("BrunchBaconAndEggs.png"));
    Key(52.00f,EKeys::E);
    Check(59.90f,TEXT("brunch leaves cash, pantry and stove ready"),[this,Walking,Dish](){
        return bReducedMotion && Walking() && Kitchen.Idle() && !Kitchen.Carrying() &&
            !Kitchen.BitesTaken() && Dish(0,Off);
    });
    At(60.30f,[Passed](){
        if (*Passed)
        {
            UE_LOG(LogTemp,Display,TEXT("VECTRA_BRUNCH_PASS"));
            UE_LOG(LogTemp,Display,TEXT("VECTRA_LIFE_PASS"));
        }
        FPlatformMisc::RequestExit(false);
    });
    return;
}
