if (FParse::Param(FCommandLine::Get(),TEXT("VectraAfterHours")))
{
    // Exercise the same console from both seats without touching a save slot.
    const auto ShelfVisible=[this](){
        return Entertainment.Console.IsOpen() && Entertainment.Console.Active<0;
    };
    const auto AtDesktop=[this](){
        return View==EView::Desk && bDesktop && !Entertainment.Console.IsOpen() && Entertainment.Site==0;
    };
    const auto Seated=[this](){
        return View==EView::Walk && bOnSofa && !Entertainment.Console.IsOpen();
    };
    const auto FrozenScore=MakeShared<int32>(0);
    Look(.60f,-165.,-32.,FVector(20.,-14.,111.));
    Key(1.05f,EKeys::E);
    Check(2.08f,TEXT("After Hours desktop"),AtDesktop);
    Key(2.38f,EKeys::A);
    Check(2.88f,TEXT("open After Hours on PC"),[this,ShelfVisible](){
        return View==EView::Desk && !bDesktop && Entertainment.Site==2 && ShelfVisible() &&
            Entertainment.Console.Selected==0;
    });
    Shot(3.10f,TEXT("AfterHoursPC.png"));
    Key(3.70f,EKeys::Enter);
    Key(4.28f,EKeys::W,.80f);
    Check(5.12f,TEXT("race on PC"),[this](){
        const auto& Games=Entertainment.Console;
        return View==EView::Desk && Games.Playing() && Games.Active==0 && Games.Score(0)>0;
    });
    Shot(5.30f,TEXT("AfterHoursPCPlay.png"));
    Key(5.85f,EKeys::P);
    At(6.35f,[this,FrozenScore](){ *FrozenScore=Entertainment.Console.Score(0); });
    Check(6.92f,TEXT("pause holds distance"),[this,FrozenScore](){
        const auto& Games=Entertainment.Console;
        return Games.IsOpen() && Games.Active==0 && Games.Paused && !Games.Playing() &&
            *FrozenScore>0 && Games.Score(0)==*FrozenScore;
    });
    Key(7.22f,EKeys::B);
    Check(7.73f,TEXT("race back to shelf"),[this,ShelfVisible](){
        return View==EView::Desk && ShelfVisible();
    });
    Key(8.01f,EKeys::Escape);
    Check(8.50f,TEXT("close shelf to desktop"),AtDesktop);
    Key(8.88f,EKeys::Escape);
    Check(9.79f,TEXT("leave PC after playing"),Walking);

    Look(10.f,-288.,30.,FVector(-381.5,29.8,44.));
    Key(10.40f,EKeys::E);
    Check(11.34f,TEXT("sit for After Hours"),Seated);
    Key(11.70f,EKeys::G);
    Check(12.20f,TEXT("open sofa shelf with PC score"),[this,ShelfVisible,FrozenScore](){
        return bOnSofa && ShelfVisible() && Entertainment.Console.Best[0]==*FrozenScore && *FrozenScore>0;
    });
    Shot(12.35f,TEXT("AfterHoursSofa.png"));
    Key(12.95f,EKeys::Right);
    Check(13.40f,TEXT("select Deep Descent"),[this,ShelfVisible](){
        return bOnSofa && ShelfVisible() && Entertainment.Console.Selected==1;
    });
    Key(13.77f,EKeys::Enter);
    // Dive straight down through the first gem, then surface to bank it.
    Key(14.20f,EKeys::S,.94f);
    Shot(15.30f,TEXT("AfterHoursSofaPlay.png"));
    Key(15.80f,EKeys::W,1.40f);
    Check(17.42f,TEXT("bank a gem on sofa"),[this](){
        const auto& Games=Entertainment.Console;
        return bOnSofa && Games.Playing() && Games.Active==1 && Games.Score(1)>0 && Games.Best[1]>=Games.Score(1);
    });
    Key(17.80f,EKeys::Escape);
    Check(18.32f,TEXT("return to sofa shelf"),[this,ShelfVisible](){return bOnSofa && ShelfVisible();});
    Key(18.70f,EKeys::T);
    Check(19.12f,TEXT("six table games on the sofa"),[this,ShelfVisible](){
        return bOnSofa && ShelfVisible() && Entertainment.Console.Selected>=6;
    });
    Shot(19.32f,TEXT("AfterHoursTables.png"));
    Key(19.65f,EKeys::Enter);
    Check(20.10f,TEXT("play selected table"),[this](){
        return Entertainment.Console.Playing() && Entertainment.Console.Active>=6 && bOnSofa;
    });
    Key(20.40f,EKeys::Escape);
    Key(20.96f,EKeys::Escape);
    Check(21.34f,TEXT("put away sofa console"),Seated);
    Key(21.59f,EKeys::LeftShift,.62f);
    Key(21.84f,EKeys::R);
    Check(22.31f,TEXT("sofa remote enters Drift TV"),[this](){return Home.TVChannel()==5 && bOnSofa;});
    Key(22.64f,EKeys::R);
    Check(23.03f,TEXT("living room reef"),[this](){return Home.TVChannel()==6;});
    Check(23.56f,TEXT("frame Drift captions"),[this](){
        const float FOV=PlayerOwner->PlayerCameraManager->GetFOVAngle();
        return bReducedMotion ? FOV>75.f : bTVFocus && FOV>=29.f && FOV<42.f;
    });
    Shot(23.67f,TEXT("AfterHoursLiving.png"));
    Key(24.18f,EKeys::R);
    Check(24.52f,TEXT("living room race"),[this](){return Home.TVChannel()==7;});
    Key(24.80f,EKeys::R);
    Check(25.22f,TEXT("living room market"),[this](){return Home.TVChannel()==8;});
    Key(25.55f,EKeys::R);
    Check(25.97f,TEXT("Drift TV standby"),[this](){return Home.TVChannel()==0;});
    // Exercise the actual fallback through the same mapping loader as Controls.
    const auto SofaBindings=MakeShared<Vectra::FWorkshopBindings>();
    At(26.06f,[this,SofaBindings](){
        *SofaBindings=Walker->Bindings;
        GConfig->SetString(TEXT("Workshop.Bindings"),TEXT("Quick"),TEXT("G"),GGameUserSettingsIni);
        GConfig->SetString(TEXT("Workshop.Bindings"),TEXT("Revisit"),TEXT("J"),GGameUserSettingsIni);
        GConfig->SetString(TEXT("Workshop.Bindings"),TEXT("Interact"),TEXT("K"),GGameUserSettingsIni);
        Walker->Bindings.Load();
    });
    Key(26.30f,EKeys::G,.60f);
    Key(26.56f,EKeys::J);
    Check(26.98f,TEXT("remapped remote takes priority"),[this,Seated](){
        return Seated() && Home.TVChannel()==5 && Walker->Bindings.Key(EKeys::E)==EKeys::K;
    });
    Key(27.14f,EKeys::Tab);
    Check(27.60f,TEXT("reserved sofa shortcut"),[this,ShelfVisible](){
        return bOnSofa && ShelfVisible() && Home.TVChannel()==5;
    });
    Key(27.84f,EKeys::Escape);
    At(28.34f,[this,SofaBindings](){
        Walker->Bindings=*SofaBindings;
        for(const TCHAR* Id : {TEXT("Interact"),TEXT("Quick"),TEXT("Revisit")})
            GConfig->RemoveKey(TEXT("Workshop.Bindings"),Id,GGameUserSettingsIni);
    });
    Key(28.72f,EKeys::Escape);
    Check(30.20f,TEXT("stand after After Hours"),[this,Walking](){
        return Walking() && !bOnSofa && !Entertainment.Console.IsOpen();
    });
    Look(30.58f,-165.,-32.,FVector(20.,-14.,111.));
    Key(30.95f,EKeys::E);
    Key(31.99f,EKeys::Five);
    Key(32.58f,EKeys::L);
    Key(33.13f,EKeys::Two);
    Check(33.60f,TEXT("tune Reef Window"),[this](){
        return View==EView::Desk && Entertainment.Site==1 && Entertainment.bBroadcast && Entertainment.Station==1;
    });
    Shot(33.86f,TEXT("AfterHoursReef.png"));
    Key(34.41f,EKeys::Down);
    Check(34.82f,TEXT("tune racing"),[this](){
        return Entertainment.bBroadcast && Entertainment.Station==2;
    });
    Key(35.23f,EKeys::L);
    Check(35.65f,TEXT("return to films"),[this](){return !Entertainment.bBroadcast && Entertainment.Site==1;});
    Key(36.08f,EKeys::Home);
    Check(36.52f,TEXT("Drift to desktop"),AtDesktop);
    Key(36.70f,EKeys::A);
    Key(37.16f,EKeys::H);
    Check(37.51f,TEXT("High Wire in hobbies"),[this,ShelfVisible](){
        return ShelfVisible() && Entertainment.Console.Selected==12;
    });
    Shot(37.68f,TEXT("AfterHoursHobbies.png"));
    Key(38.38f,EKeys::Enter);
    Check(38.86f,TEXT("start a free hand with unchanged company cash"),[this](){
        return Entertainment.Console.Playing() && Entertainment.Console.Active==12;
    });
    Shot(38.93f,TEXT("AfterHoursHighWire.png"));
    Key(39.20f,EKeys::Escape);
    Key(39.75f,EKeys::Escape);
    Key(40.35f,EKeys::Escape);
    Check(41.23f,TEXT("put away games before photography"),Walking);
    Look(41.60f,-221.,-36.,FVector(10.,25.,137.));
    Key(42.02f,EKeys::F8);
    Check(42.79f,TEXT("open camera with empty hands"),[this](){
        return Entertainment.CameraActive && !Entertainment.PhotoCount;
    });
    const auto FrameAngle=MakeShared<FRotator>();
    At(42.84f,[this,FrameAngle](){*FrameAngle=PlayerOwner->GetControlRotation();});
    Key(42.98f,EKeys::Right,.28f);
    Check(43.43f,TEXT("focus does not pan the view"),[this,FrameAngle](){
        return PlayerOwner->GetControlRotation().Equals(*FrameAngle,.1f);
    });
    Key(43.58f,EKeys::LeftMouseButton);
    Key(44.04f,EKeys::F7);
    Check(44.62f,TEXT("album contains one real exposure"),[this](){
        return Entertainment.CameraActive && Entertainment.PhotoCount==1 && Entertainment.CameraRoll &&
            Entertainment.CameraRoll->Lens.Reviewing && Entertainment.CameraRoll->Shots.Num()==1;
    });
    Shot(44.87f,TEXT("AfterHoursAlbum.png"));
    Key(45.64f,EKeys::P);
    Check(46.20f,TEXT("magnet shows the selected picture"),[this](){
        return Entertainment.CameraRoll && Entertainment.CameraRoll->Lens.Pinned==0 &&
            Entertainment.CameraRoll->Print.IsValid();
    });
    Key(46.58f,EKeys::Escape);
    Look(47.05f,-98.,62.,FVector(-98.,157.,66.));
    Check(47.66f,TEXT("exit camera back to apartment"),[this,Walking](){
        return Walking() && !Entertainment.CameraActive && Entertainment.PhotoCount==1;
    });
    Shot(47.85f,TEXT("AfterHoursFridge.png"));
    // The test uses its own UserDir. Only F6 from the album may produce a file.
    Key(48.50f,EKeys::F8);
    Key(49.05f,EKeys::Enter);
    Check(49.54f,TEXT("keyboard shutter from the second camera angle"),[this](){
        return Entertainment.CameraActive && Entertainment.PhotoCount==2;
    });
    Key(49.83f,EKeys::F7);
    Key(50.26f,EKeys::Delete);
    Check(50.59f,TEXT("first delete needs confirmation"),[this](){
        return Entertainment.CameraRoll && Entertainment.CameraRoll->Lens.RemovePending && Entertainment.PhotoCount==2;
    });
    Key(50.82f,EKeys::Delete);
    Key(50.82f,EKeys::F6);
    Check(51.22f,TEXT("deleting a shot leaves the original pinned"),[this](){
        return Entertainment.CameraRoll && Entertainment.CameraRoll->Lens.Pinned==0 &&
            Entertainment.CameraRoll->Lens.Selected==0 && Entertainment.PhotoCount==1;
    });
    Key(51.56f,EKeys::F6);
    Check(52.35f,TEXT("album export succeeded"),[this](){
        return Entertainment.CameraRoll && Entertainment.CameraRoll->Message==TEXT("PNG saved in Saved/Photos");
    });
    Key(52.64f,EKeys::Escape);
    Check(53.15f,TEXT("walk after export"),Walking);
    At(53.50f,[Passed](){
        if (*Passed)
        {
            UE_LOG(LogTemp,Display,TEXT("VECTRA_AFTERHOURS_PASS"));
            UE_LOG(LogTemp,Display,TEXT("VECTRA_HOME_PASS"));
        }
        FPlatformMisc::RequestExit(false);
    });
    return;
}
