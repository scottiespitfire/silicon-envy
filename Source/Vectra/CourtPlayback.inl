// Isolated challenge tour through the same gate, stance and shot controls as free play.
if (FParse::Param(FCommandLine::Get(),TEXT("VectraCourtTour")))
{
    const FVector Rim(1030.,580.,291.);
    Stand(.60f,-100,614);
    Aim(.82f,{65,623,108});
    Key(1.06f,EKeys::E);
    Stand(2.00f,230,614);
    Aim(2.22f,{333,616,96});
    Key(2.48f,EKeys::E);
    Stand(3.70f,466,614);
    Aim(3.92f,{510,615,-1});
    Key(4.17f,EKeys::E);
    Check(4.49f,TEXT("court tour starts in free play"),[this,Walking](){
        return Walking() && Court.GateOpen() && Court.Held() && Court.ModeIndex()==0 &&
            Court.SkinIndex()==0 && Court.Score()==0 && Court.Attempts()==0 && Court.BestStreak()==0;
    });

    for (int32 Press=1;Press<=3;++Press)
    {
        const float Time=4.56f+.44f*(Press-1);
        Key(Time,EKeys::PageDown);
        Check(Time+.28f,TEXT("ball finishes cycle while held"),[this,Press](){
            return Court.Held() && Court.ModeIndex()==0 && Court.SkinIndex()==Press%3 && Court.Attempts()==0;
        });
    }
    Key(5.74f,EKeys::PageDown,.10f);
    Key(5.98f,EKeys::R);
    Check(6.16f,TEXT("R starts the stripe round"),[this](){
        return Court.Held() && Court.ModeIndex()==1 && Court.RoundAttempts()==0;
    });
    Key(6.32f,EKeys::R);
    Check(6.60f,TEXT("R cancels without dropping the ball"),[this](){
        return Court.Held() && Court.ModeIndex()==0 && Court.Attempts()==0;
    });
    Key(6.79f,EKeys::PageUp);
    Check(7.07f,TEXT("Page Up steps from free play to stripe"),[this](){return Court.ModeIndex()==1;});
    Key(7.23f,EKeys::PageUp);
    Stand(7.51f,657,580);
    Aim(7.78f,Rim);
    Key(8.04f,EKeys::LeftMouseButton);
    Check(8.37f,TEXT("inside the three-point arc keeps the ball and the attempt"),[this](){
        return Court.Held() && Court.ModeIndex()==2 && Court.RoundAttempts()==0 && Court.Attempts()==0;
    });

    Stand(8.61f,486,580);
    Aim(8.85f,Rim);
    Key(9.10f,EKeys::SpaceBar);
    Check(9.42f,TEXT("outside the arc releases exactly one three-point attempt"),[this](){
        return !Court.Held() && Court.ModeIndex()==2 && Court.RoundAttempts()==1 && Court.Attempts()==1;
    });
    Check(13.20f,TEXT("the legal three counts once"),[this](){
        return Court.ModeIndex()==2 && Court.RoundAttempts()==1 && Court.RoundMakes()==1 &&
            !Court.RoundComplete() && Court.Score()==1;
    });
    Key(13.40f,EKeys::E);
    Check(13.75f,TEXT("gather the returned three-point ball"),[this](){return Court.Held();});
    Key(13.91f,EKeys::PageUp);
    Aim(14.21f,{847,374,0});
    Check(14.45f,TEXT("Around the World begins with a fresh round"),[this](){
        return Court.Held() && Court.ModeIndex()==3 && Court.RoundMakes()==0 && Court.RoundAttempts()==0;
    });
    Shot(14.62f,TEXT("CourtWorldMarker.png"));

    const FVector2D WorldMarks[]={{847,374},{708,457},{657,580},{708,694},{847,735}};
    for (int32 Mark=0;Mark<UE_ARRAY_COUNT(WorldMarks);++Mark)
    {
        const float Time=16.15f+5.20f*Mark;
        Stand(Time-.78f,WorldMarks[Mark].X,WorldMarks[Mark].Y);
        Aim(Time-.51f,Rim);
        Check(Time-.22f,TEXT("next World marker with ball in hand"),[this,Mark](){
            return Court.Held() && Court.ModeIndex()==3 && Court.RoundAttempts()==Mark &&
                Court.RoundMakes()==Mark && !Court.RoundComplete();
        });
        Key(Time,Mark%2 ? EKeys::SpaceBar : EKeys::LeftMouseButton);
        Check(Time+.32f,TEXT("World marker accepts exactly one attempt"),[this,Mark](){
            return !Court.Held() && Court.RoundAttempts()==Mark+1 && Court.Attempts()==Mark+2;
        });
        Check(Time+4.00f,TEXT("World basket advances one marker"),[this,Mark](){
            return Court.ModeIndex()==3 && Court.RoundAttempts()==Mark+1 &&
                Court.RoundMakes()==Mark+1 && Court.Score()==Mark+2 && Court.RoundComplete()==(Mark==4);
        });
        Key(Time+4.14f,EKeys::E);
    }
    Check(41.45f,TEXT("completed World round retains five made and returns its ball"),[this](){
        return Court.Held() && Court.ModeIndex()==3 && Court.RoundComplete() && Court.RoundMakes()==5;
    });
    Shot(41.61f,TEXT("CourtWorldResult.png"));

    // Advance only this isolated company to late evening, as in the life route.
    At(41.92f,[this](){
        bReducedMotion=true;
        auto& Sim=Mode->Simulation;
        constexpr double Night=(22.*60.-Vectra::StartMinute)*Vectra::SecondsPerMinute;
        if (Sim.ElapsedSeconds()<Night) Sim.Advance(float(Night-Sim.ElapsedSeconds()));
    });
    Key(42.16f,EKeys::PageUp);
    Stand(42.46f,657,580);
    Aim(42.68f,{1030,580,154});
    Check(43.06f,TEXT("night trick round begins at the bank step"),[this](){
        return Court.Held() && Court.ModeIndex()==4 && Court.RoundAttempts()==0 &&
            Court.RoundMakes()==0 && Vectra::WorldTime(Mode->Simulation.ElapsedSeconds()).Hour>=22.;
    });
    Shot(43.21f,TEXT("CourtNight.png"));
    Aim(43.50f,Rim);
    Key(43.76f,EKeys::LeftMouseButton);
    Check(47.81f,TEXT("a swish scores in free totals but does not clear the bank step"),[this](){
        return Court.ModeIndex()==4 && Court.Attempts()==7 && Court.Score()==7 &&
            Court.RoundAttempts()==1 && Court.RoundMakes()==0 && !Court.LastBasketBanked() && !Court.RoundComplete();
    });
    Key(47.98f,EKeys::E);
    Aim(48.32f,{1068,580,322});
    Key(48.56f,EKeys::SpaceBar);
    Check(52.58f,TEXT("backboard contact clears only the bank step"),[this](){
        return Court.RoundAttempts()==2 && Court.RoundMakes()==1 && Court.LastBasketBanked() && Court.Score()==8;
    });
    Key(52.75f,EKeys::E);
    Stand(53.05f,847,374);
    Aim(53.35f,Rim);
    Key(53.62f,EKeys::LeftMouseButton);
    Check(57.68f,TEXT("wing finish without glass"),[this](){
        return Court.RoundAttempts()==3 && Court.RoundMakes()==2 && !Court.LastBasketBanked() && Court.Score()==9;
    });
    Key(57.83f,EKeys::E);
    Stand(58.14f,486,580);
    Aim(58.4f,Rim);
    Key(58.7f,EKeys::SpaceBar);
    Check(62.73f,TEXT("deep finish clears tricks with reduced motion"),[this](){
        return bReducedMotion && Court.RoundAttempts()==4 && Court.RoundMakes()==3 && Court.RoundComplete() &&
            Court.Score()==10 && Court.Attempts()==10 && Court.BestStreak()==10 && !Court.LastBasketBanked();
    });
    Key(62.9f,EKeys::E);
    Key(63.34f,EKeys::R);
    Check(63.66f,TEXT("return to free play with ten baskets retained"),[this,Walking](){
        return Walking() && Court.Held() && Court.ModeIndex()==0 && Court.RoundAttempts()==0 &&
            Court.RoundMakes()==0 && Court.Score()==10 && Court.Attempts()==10 && Court.BestStreak()==10;
    });
    Stand(63.91f,790,605);
    Aim(64.18f,{1165,726,184});
    Shot(64.55f,TEXT("CourtStreakBoard.png"));
    At(65.15f,[Passed](){
        if (*Passed)
        {
            UE_LOG(LogTemp,Display,TEXT("VECTRA_COURT_TOUR_PASS"));
            UE_LOG(LogTemp,Display,TEXT("VECTRA_LIFE_PASS"));
        }
        FPlatformMisc::RequestExit(false);
    });
    return;
}
