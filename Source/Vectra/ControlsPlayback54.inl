// Opt-in Development-only playback included inside TestHome. The two processes
// share a fresh QA user directory, never a company slot or the player profile.
if(FParse::Param(FCommandLine::Get(),TEXT("VectraControls54")))
{
    const bool Reload54=FParse::Param(FCommandLine::Get(),TEXT("VectraControls54Reload"));
    FString User54;
    FParse::Value(FCommandLine::Get(),TEXT("-UserDir="),User54);
    FPaths::NormalizeDirectoryName(User54);
    const FString Root54=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("Saved/Studio/Controls54"));
    FString Saved54=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir());
    FPaths::RemoveDuplicateSlashes(Saved54);
    FPaths::NormalizeDirectoryName(Saved54);
    const FString Run54=FPaths::GetPath(User54);
    // UE 5.9 uses a logical config key (GameUserSettings) for standard branches.
    const FString Config54=FPaths::ConvertRelativePathToFull(GGameUserSettingsIni==TEXT("GameUserSettings") ?
        FPaths::GeneratedConfigDir()/TEXT("GameUserSettings.ini") : GGameUserSettingsIni);
    const bool Private54=FPaths::IsSamePath(FPaths::GetPath(Run54),Root54) &&
        FPaths::GetCleanFilename(Run54).StartsWith(TEXT("Run-")) &&
        FPaths::GetCleanFilename(User54)==TEXT("profile") && FPaths::IsSamePath(Saved54,User54/TEXT("Saved"));
    if(!GConfig || !Private54 || !FParse::Param(FCommandLine::Get(),TEXT("MultiprocessSaveConfig")) ||
        !FPaths::IsUnderDirectory(Config54,User54/TEXT("Saved/Config")))
    {
        UE_LOG(LogTemp,Error,TEXT("VECTRA_CONTROLS54_FAIL profile root=%s run=%s user=%s saved=%s config=%s"),
            *Root54,*Run54,*User54,*Saved54,*Config54);
        FPlatformMisc::RequestExit(false);
        return;
    }

    // The stock Home check rejects Settings by design. Retain its economy and
    // world invariants while permitting the modal states under test here.
    const auto Verify54=[this,&At,Passed](float T,const TCHAR* Name,TFunction<bool()> Expect)
    {
        At(T,[this,T,Name,Expect,Passed](){
            const auto& S=Mode->Simulation;
            if(Expect() && !bTitle && ActiveSlot==INDEX_NONE && S.Kit()==Vectra::EKit::Empty &&
                S.Cash()==750 && S.CartTotal()==0 && Vectra::FHomeControls::Valid(Home.Pack()))
            {
                UE_LOG(LogTemp,Display,TEXT("Controls54 t=%.2f OK %s"),T,Name);
                return;
            }
            *Passed=false;
            UE_LOG(LogTemp,Error,TEXT("VECTRA_CONTROLS54_FAIL t=%.2f %s view=%d pause=%d controls=%d capture=%d row=%d phone=%d build=%d sofa=%d cash=%d"),
                T,Name,int(View),int(bSettings),int(bSettingsKeys),int(Walker->Bindings.Waiting()),
                Walker->Bindings.Selected,int(bPhoneOpen),int(Home.Decorating()),int(bOnSofa),S.Cash());
        });
    };
    const auto Finish54=[&At,Passed,Reload54](float T){
        At(T,[Passed,Reload54](){
            if(*Passed)
            {
                if(Reload54) { UE_LOG(LogTemp,Display,TEXT("VECTRA_CONTROLS54_RELOAD_PASS")); }
                else { UE_LOG(LogTemp,Display,TEXT("VECTRA_CONTROLS54_WRITE_PASS")); }
            }
            FPlatformMisc::RequestExit(false);
        });
    };
    const auto Free54=[this,Walking](){
        return Walking() && !bSettings && !Mode->bCompanyPaused && !QuickOpen49 &&
            !bOnSofa && !bPhoneOpen && !Home.Decorating() && !Entertainment.Console.IsOpen();
    };
    const auto Menu54=[this](){
        return bSettings && Mode->bCompanyPaused && bSettingsKeys && !bSettingsGraphics &&
            !bSettingsAudio && View==EView::Walk && !bPhoneOpen && !Home.Decorating() && !QuickOpen49;
    };
    const auto Changed54=[this](){
        const auto& Keys54=Walker->Bindings;
        return Keys54.Key(EKeys::E)==EKeys::ThumbMouseButton && Keys54.Key(EKeys::Q)==EKeys::Y &&
            Keys54.Label(EKeys::E)==Keys54.Display(9) && Keys54.Label(EKeys::Q)==TEXT("Y") &&
            Keys54.Relay(EKeys::SpaceBar)==EKeys::K && Keys54.Relay(EKeys::M)==EKeys::O &&
            Keys54.RelayLabel(EKeys::SpaceBar)==TEXT("K") && Keys54.RelayLabel(EKeys::M)==TEXT("O") &&
            Keys54.bToggleSprint && !Keys54.Waiting();
    };
    if(!Reload54)
    {
        const auto Still54=MakeShared<FVector>(FVector::ZeroVector);
        Look(.55f,-165.,-32.,FVector(20.,-14.,111.));
        Verify54(.86f,TEXT("fresh default map"),[this,Free54](){
            return Free54() && Walker->Bindings.Key(EKeys::E)==EKeys::E &&
                Walker->Bindings.Key(EKeys::Q)==EKeys::Q && !Walker->Bindings.bToggleSprint;
        });
        Key(1.00f,EKeys::Q);
        Key(1.36f,EKeys::E);
        Key(1.62f,EKeys::B);
        Verify54(1.90f,TEXT("phone owns interact and build"),[this](){
            return bPhoneOpen && View==EView::Walk && !bSettings && !Home.Decorating();
        });
        Key(2.00f,EKeys::Escape);
        Verify54(2.28f,TEXT("Escape lowers phone only"),Free54);
        Key(2.45f,EKeys::Escape);
        At(2.77f,[this,Still54](){*Still54=Walker->GetActorLocation();});
        Key(2.87f,EKeys::K);
        Key(3.21f,EKeys::W,.36f);
        Key(3.32f,EKeys::Q);
        Key(3.67f,EKeys::E);
        Key(3.97f,EKeys::B);
        Verify54(4.20f,TEXT("settings consume movement, interact, phone and build"),[this,Menu54,Still54](){
            return Menu54() && Walker->GetActorLocation().Equals(*Still54,.01);
        });
        Key(4.34f,EKeys::Right);
        Key(4.62f,EKeys::Enter);
        Key(4.90f,EKeys::W);
        Verify54(5.14f,TEXT("duplicate movement key rejected"),[this,Menu54](){
            return Menu54() && Walker->Bindings.bCapture && Walker->Bindings.Selected==9 &&
                !Walker->Bindings.Notice.IsEmpty() && Walker->Bindings.Key(EKeys::E)==EKeys::E;
        });
        Key(5.29f,EKeys::Escape);
        Verify54(5.52f,TEXT("Escape cancels capture only"),[this,Menu54](){
            return Menu54() && !Walker->Bindings.Waiting() && Walker->Bindings.Key(EKeys::E)==EKeys::E;
        });
        Key(5.65f,EKeys::Enter);
        Key(5.95f,EKeys::ThumbMouseButton);
        Verify54(6.17f,TEXT("side button captured as Interact"),[this,Menu54](){
            return Menu54() && !Walker->Bindings.Waiting() && Walker->Bindings.Key(EKeys::E)==EKeys::ThumbMouseButton;
        });
        Key(6.34f,EKeys::Right);
        for(int32 I=0;I<6;++I) Key(6.65f+.26f*I,EKeys::Down);
        Key(8.26f,EKeys::Enter);
        Key(8.56f,EKeys::D);
        Key(8.86f,EKeys::H);
        Key(9.16f,EKeys::B);
        Verify54(9.40f,TEXT("Relay rejects probes, history and bench collisions"),[this,Menu54](){
            return Menu54() && Walker->Bindings.bCapture && !Walker->Bindings.Notice.IsEmpty() &&
                Walker->Bindings.Bench(EKeys::SpaceBar)==EKeys::SpaceBar;
        });
        Key(9.57f,EKeys::K);
        Key(9.87f,EKeys::Down);
        Key(10.17f,EKeys::Enter);
        Key(10.47f,EKeys::O);
        Key(10.77f,EKeys::PageDown);
        Key(11.07f,EKeys::Enter);
        Key(11.37f,EKeys::Y);
        Verify54(11.60f,TEXT("phone captured on extended page"),[this,Menu54](){
            return Menu54() && Walker->Bindings.Key(EKeys::Q)==EKeys::Y && !Walker->Bindings.Waiting();
        });
        Shot(11.68f,TEXT("Controls54Phone.png"));
        Key(11.89f,EKeys::PageUp);
        Key(12.15f,EKeys::PageUp);
        Key(12.44f,EKeys::Enter);
        Verify54(12.67f,TEXT("keyboard-only toggle and actual key labels"),[Menu54,Changed54](){return Menu54() && Changed54();});
        Shot(12.80f,TEXT("Controls54Access.png"));
        Key(13.25f,EKeys::Escape);
        Verify54(13.53f,TEXT("return to walking"),Free54);
        Shot(13.66f,TEXT("Controls54Prompt.png"));
        Key(14.04f,EKeys::E);
        Key(14.34f,EKeys::Q);
        Verify54(14.58f,TEXT("old Interact and Phone keys inactive"),Free54);
        Key(14.73f,EKeys::Y);
        Key(15.09f,EKeys::ThumbMouseButton);
        Verify54(15.37f,TEXT("remapped Interact cannot seat through phone"),[this](){
            return bPhoneOpen && View==EView::Walk && !Home.Decorating() && !bSettings;
        });
        Key(15.56f,EKeys::Escape);
        Verify54(15.90f,TEXT("close remapped phone"),Free54);
        Key(16.12f,EKeys::X);
        Verify54(16.46f,TEXT("open quick menu without Tab"),[this](){
            return QuickOpen49 && !bSettings && !bPhoneOpen && !Home.Decorating();
        });
        Key(16.67f,EKeys::Escape);
        Verify54(17.04f,TEXT("Escape dismisses quick menu once"),Free54);
        Key(17.26f,EKeys::Escape);
        Key(17.58f,EKeys::K);
        Key(17.90f,EKeys::PageUp);
        Key(18.22f,EKeys::Up);
        Key(18.54f,EKeys::Enter);
        Verify54(18.81f,TEXT("keyboard-only navigation enables pointer preference"),[this,Menu54](){
            return Menu54() && Walker->Bindings.bKeyboardMouse && !bAssistPointer54;
        });
        Key(19.06f,EKeys::Escape);
        Verify54(19.39f,TEXT("settings exit restores walk after accessibility change"),Free54);
        Finish54(19.72f);
        return;
    }

    Verify54(.52f,TEXT("bindings, sprint and pointer loaded before any input"),[this,Free54,Changed54](){
        return Free54() && Changed54() && Walker->Bindings.bKeyboardMouse;
    });
    Look(.70f,-165.,-32.,FVector(20.,-14.,111.));
    Key(1.05f,EKeys::ThumbMouseButton);
    Verify54(2.10f,TEXT("mouse remap seats at PC after restart"),[this](){
        return View==EView::Desk && bDesktop && !bSettings && !bPhoneOpen;
    });
    Key(2.42f,EKeys::S);
    Verify54(2.86f,TEXT("keyboard opens Second Spin"),[this](){return View==EView::Desk && bSpinApp && !bSettings;});
    Key(3.07f,EKeys::Escape);
    Verify54(3.53f,TEXT("close app, remain at desktop"),[this](){
        return !bSpinApp && bDesktop && View==EView::Desk && !bSettings;
    });
    Key(3.75f,EKeys::Escape);
    Verify54(4.75f,TEXT("stand from desk"),Free54);
    Look(4.94f,-288.,30.,FVector(-381.5,29.8,44.));
    Key(5.34f,EKeys::ThumbMouseButton);
    Verify54(6.20f,TEXT("remapped Interact seats on sofa"),[this](){return bOnSofa && !bSettings;});
    Key(6.46f,EKeys::Escape);
    Verify54(7.29f,TEXT("stand from sofa without pause"),Free54);
    Look(7.50f,-190.,-95.,FVector(-92.,-190.,54.));
    Key(7.87f,EKeys::B);
    Verify54(8.37f,TEXT("cabinet selected in Build"),[this](){
        return bRugMove && bMoveConsole && Home.Decorating() && !bPhoneOpen;
    });
    At(8.46f,[this](){bTestPointer=true; TestPointer=FVector2D(150.,135.);});
    At(8.85f,[this](){RugPreview=FVector(-45.,-180.,0.);});
    Key(9.08f,EKeys::MouseScrollUp);
    const auto Preview54=[this](){
        return bMoveConsole && bRugMove && !SeatBlock && RugPreview.Z==15. &&
            Home.Seats.ConsoleYaw==0. && !bPhoneOpen && !bSettings;
    };
    Verify54(9.44f,TEXT("wheel rotates preview once"),Preview54);
    Key(9.67f,EKeys::Q);
    Verify54(9.95f,TEXT("Q rotates back without a phone"),[this](){
        return bMoveConsole && RugPreview.Z==0. && !bPhoneOpen;
    });
    Key(10.15f,EKeys::E);
    Verify54(10.45f,TEXT("E rotates forward without interacting"),Preview54);
    Shot(10.56f,TEXT("Controls54Rotate.png"));
    Key(11.02f,EKeys::F10);
    Verify54(11.36f,TEXT("settings suspend a live preview"),[this](){
        return bSettings && Mode->bCompanyPaused && Home.Decorating() && bMoveConsole && bRugMove;
    });
    Key(11.54f,EKeys::Q);
    Key(11.83f,EKeys::MouseScrollUp);
    Key(12.10f,EKeys::Enter);
    Verify54(12.42f,TEXT("settings do not rotate or commit suspended preview"),[this](){
        return bSettings && bRugMove && bMoveConsole && RugPreview.Z==15. && Home.Seats.ConsoleYaw==0.;
    });
    Key(12.64f,EKeys::Escape);
    Verify54(13.01f,TEXT("Escape resumes preview with pose intact"),Preview54);
    Click(13.32f,1139.,818.);
    Verify54(14.06f,TEXT("one Place click commits and synchronizes collision"),[this,Free54](){
        return Free54() && Home.Seats.ConsoleYaw==15. && Home.Seats==Walker->Seats;
    });
    Key(14.35f,EKeys::LeftControl,.55f);
    Key(14.53f,EKeys::Z);
    Verify54(15.12f,TEXT("Ctrl+Z restores the prior cabinet pose"),[this,Free54](){
        return Free54() && Home.Seats.ConsoleYaw==0. && Home.Seats==Walker->Seats;
    });
    Key(15.39f,EKeys::Y);
    Verify54(15.81f,TEXT("phone key still active after restart and undo"),[this](){
        return bPhoneOpen && !bSettings && !Home.Decorating();
    });
    Key(16.02f,EKeys::Escape);
    Verify54(16.39f,TEXT("walk restored after all contexts"),Free54);
    Look(16.59f,-165.,-32.,FVector(20.,-14.,111.));
    Key(16.98f,EKeys::ThumbMouseButton);
    Key(18.24f,EKeys::F6);
    const auto InitialX54=MakeShared<double>(-1.);
    At(18.48f,[this,InitialX54](){*InitialX54=AssistCoords54.X;});
    Key(18.55f,EKeys::Right,.30f);
    Verify54(18.97f,TEXT("F6 enables pointer on desktop without opening an app"),[this,InitialX54](){
        return AssistCoords54.X>*InitialX54 && bAssistPointer54 && View==EView::Desk && bDesktop && !bSettings && !bPhoneOpen;
    });
    Key(19.15f,EKeys::F6);
    Verify54(19.47f,TEXT("F6 releases pointer back to desktop"),[this](){
        return !bAssistPointer54 && View==EView::Desk && bDesktop && !bSettings;
    });
    Key(19.69f,EKeys::Escape);
    Verify54(20.66f,TEXT("stand after keyboard pointer"),Free54);
    Key(21.00f,EKeys::Escape);
    Key(21.30f,EKeys::K);
    Key(21.60f,EKeys::PageDown);
    Key(21.90f,EKeys::Down);
    Key(22.20f,EKeys::Enter);
    Key(22.50f,EKeys::RightMouseButton);
    Verify54(22.76f,TEXT("left-handed pointer swap keeps both actions reachable"),[this,Menu54](){
        return Menu54() && Walker->Bindings.Pointer(EKeys::LeftMouseButton)==EKeys::RightMouseButton &&
            Walker->Bindings.Pointer(EKeys::RightMouseButton)==EKeys::LeftMouseButton && !Walker->Bindings.bCapture;
    });
    Key(22.92f,EKeys::Enter);
    Key(23.20f,EKeys::LeftMouseButton);
    Verify54(23.48f,TEXT("restore both mouse buttons in capture"),[this,Menu54](){
        return Menu54() && Walker->Bindings.Pointer(EKeys::LeftMouseButton)==EKeys::LeftMouseButton &&
            Walker->Bindings.Pointer(EKeys::RightMouseButton)==EKeys::RightMouseButton && !Walker->Bindings.bCapture;
    });
    Key(23.68f,EKeys::PageDown);
    Key(23.94f,EKeys::PageDown);
    Key(24.21f,EKeys::Enter);
    Key(24.50f,EKeys::Y);
    Verify54(24.78f,TEXT("arcade can reuse a world key and update cartridge instructions"),[this,Menu54](){
        return Menu54() && Walker->Bindings.ArcadeKey(EKeys::W)==EKeys::Y &&
            Walker->Bindings.ArcadeHint(TEXT("W / S    Gas")).StartsWith(TEXT("Y / S")) && !bPhoneOpen;
    });
    Shot(24.86f,TEXT("Controls54Activities.png"));
    Key(25.06f,EKeys::BackSpace);
    Verify54(25.33f,TEXT("single reset preserves other pages"),[this,Menu54,Changed54](){
        return Menu54() && Walker->Bindings.ArcadeKey(EKeys::W)==EKeys::W && Changed54();
    });
    Key(25.51f,EKeys::Escape);
    Verify54(25.87f,TEXT("normal walking restored after mouse swap"),Free54);
    // Exercise the real settings loader on this disposable profile only. Restore
    // the captured map before the separately launched Relay check reads it.
    Verify54(26.12f,TEXT("legacy Q and N assignments survive and newer actions find alternatives"),[this](){
        const TCHAR* Group54=TEXT("Workshop.Bindings");
        GConfig->SetString(Group54,TEXT("Interact"),TEXT("Q"),GGameUserSettingsIni);
        GConfig->SetString(Group54,TEXT("Forward"),TEXT("N"),GGameUserSettingsIni);
        GConfig->RemoveKey(Group54,TEXT("WorldQ"),GGameUserSettingsIni);
        GConfig->RemoveKey(Group54,TEXT("WorldN"),GGameUserSettingsIni);
        Vectra::FWorkshopBindings Legacy54;
        Legacy54.Load();
        const bool Valid54=Legacy54.Key(EKeys::E)==EKeys::Q && Legacy54.Key(EKeys::W)==EKeys::N &&
            Legacy54.Key(EKeys::Q)==EKeys::Delete && Legacy54.Key(EKeys::N)==EKeys::Insert &&
            Legacy54.Bench(EKeys::SpaceBar)==EKeys::K;
        Walker->Bindings.Save();
        return Valid54;
    });
    Finish54(26.50f);
    return;
}
