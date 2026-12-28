// Only reachable from the isolated, initially empty save writer.
if(Write && FParse::Param(FCommandLine::Get(),TEXT("VectraArrival")))
{
    const bool Direct=FParse::Param(FCommandLine::Get(),TEXT("VectraWorkFirst"));
    auto LookAt=[this,&At](float T,int32 I){
        At(T,[this,I](){
            const auto& B=MovingCartons::Boxes[I];
            const FVector To(B.X,B.Y,MovingCartons::BaseZ(I,MoveInBits)+.65*B.Height);
            const auto R=(Office->GetActorLocation()+To-Walker->EyeLocation()).Rotation();
            Walker->SetLook(R.Yaw,R.Pitch);
        });
    };
    auto Saved=[this](int32 Mask){
        FCompanySave Company;
        return LoadCompany(0,Company)==ESaveStatus::Valid && Company.Work.MoveInBits==Mask &&
            MoveInBits==Mask && !bSaveFailed && Walker->MoveInBits==Mask &&
            Company.Work.Founder==FounderProfile && Company.State.Brand==Mode->Simulation.Brand();
    };
    Shot(.50f,TEXT("Welcome.png"));
    Key(.80f,EKeys::N);
    Check(1.16f,TEXT("moving day slot"),[Picking](){return Picking(true,0);});
    Shot(1.22f,TEXT("NewSlot.png"));
    Key(1.56f,EKeys::Enter);
    Check(1.95f,TEXT("creator before a save"),[this](){
        return bTitle && bMakingFounder && ActiveSlot==INDEX_NONE && SlotStatus[0]==ESaveStatus::Empty;
    });
    Shot(2.02f,TEXT("Founder.png"));
    if(Direct)
    {
        Hit(2.38f,965,756);
        PhaseOffset+=.82f;
    }
    else
    {
        Escape(2.29f);
        Check(2.56f,TEXT("cancel founder leaves slot empty"),[this](){
            FCompanySave Empty;
            return !bMakingFounder && ActiveSlot==INDEX_NONE && LoadCompany(0,Empty)==ESaveStatus::Empty;
        });
        Key(2.82f,EKeys::Enter);
        Hit(3.20f,730,245);
        Key(3.46f,EKeys::S);
        Key(3.66f,EKeys::A);
        Key(3.86f,EKeys::M);
        Key(4.11f,EKeys::Tab);
        Key(4.34f,EKeys::F);
        Key(4.55f,EKeys::O);
        Key(4.76f,EKeys::X);
        Hit(5.02f,950,330);
        Hit(5.24f,1002,330);
        Hit(5.46f,1330,410);
        Hit(5.69f,1330,410);
        Shot(5.88f,TEXT("FounderBeard.png"));
        Hit(6.08f,1002,330);
        Hit(6.30f,1330,498);
        Hit(6.53f,945,412);
        Hit(6.75f,945,498);
        Hit(6.97f,1208,614);
        Shot(7.16f,TEXT("FounderWaves.png"));
        Hit(7.34f,1330,330);
        Hit(7.56f,1330,330);
        Hit(7.78f,1330,330);
        Hit(8.00f,1330,498);
        Shot(8.22f,TEXT("FounderChosen.png"));
        Hit(8.47f,1200,758);
        PhaseOffset+=6.91f;
    }
    const auto Chosen=[this,Direct](){
        const auto& Person=FounderProfile;
        if(Direct) return Person==FFounderProfile{} && !FCStringAnsi::Strcmp(Mode->Simulation.Brand().Company,"Cherry Hill Graphics");
        return !FCStringAnsi::Strcmp(Person.Name,"Sam") && !FCStringAnsi::Strcmp(Mode->Simulation.Brand().Company,"Fox") &&
            Person.Skin==3 && Person.Hair==2 && Person.HairColor==1 && Person.FacialHair==2 &&
            Person.Shirt==1 && Person.Glasses==2 && Person.Story==2;
    };
    Check(2.48f,TEXT("move-in or furnished quick start"),[this,Saved,Chosen,Direct](){
        if(!Chosen() || bool(FounderProfile.Keys)!=Direct || bEntry36==Direct || ArrivalKeys.Root->IsVisible()) return false;
        if(bTitle || bSettings || View!=EView::Walk || !Saved(Direct?127:0) || !Mode->Simulation.Starter() ||
           Mode->Simulation.Cash()!=750 || bDeskVisited || ReadMail || !bGuided36 || Ledger36.Count!=1 ||
           !Shipping.Carton.IsValid() || !Shipping.Carton->IsHidden()) return false;
        for(auto* Part:MoveInProps.Roots) if(!Part || Part->IsVisible()==Direct) return false;
        return Direct ? PlayerOwner->GetViewTarget()==Walker.Get() : Entry36.Active();
    });
    Shot(2.64f,TEXT("Arrival.png"));
    if(!Direct)
    {
        At(2.86f,[this](){FinishSession(false);});
        Shot(3.16f,TEXT("FounderResume.png"));
        Key(3.40f,EKeys::Enter);
        Check(4.14f,TEXT("back at apartment 3B"),[this,Saved,Chosen](){
            return Chosen() && Saved(0) && bEntry36 && Entry36.Active() && !FounderProfile.Keys;
        });
        Key(4.38f,EKeys::E);
        Shot(5.33f,TEXT("Keys.png"));
        Shot(5.98f,TEXT("Lever.png"));
        Shot(6.81f,TEXT("OpenDoor.png"));
        Check(9.20f,TEXT("unlock once and walk inside"),[this,Saved](){
            return Saved(0) && !bEntry36 && FounderProfile.Keys && !Entry36.Active() &&
                !Slots[0].Work.Landing && PlayerOwner->GetViewTarget()==Walker.Get() &&
                OpenMovingBox==INDEX_NONE && Mode->Simulation.Cash()==750;
        });
        Shot(9.31f,TEXT("Inside.png"));
        Key(9.53f,EKeys::Q);
        Key(9.99f,EKeys::One);
        Shot(10.32f,TEXT("EliText.png"));
        Key(10.60f,EKeys::Right);
        Key(10.90f,EKeys::Enter);
        Check(11.20f,TEXT("reply without accepting or spending"),[this](){
            return bPhoneOpen && PhoneTab==1 && EliReply36==2 && Slots[0].Work.Reply==2 && !ReadMail;
        });
        Key(11.34f,EKeys::Six);
        Key(11.65f,EKeys::T);
        Check(11.91f,TEXT("guidance toggle"),[this](){return !bGuided36 && !Slots[0].Work.Guided;});
        Key(12.05f,EKeys::Seven);
        Key(12.34f,EKeys::Right);
        Check(12.56f,TEXT("calendar tomorrow"),[this](){return PhoneTab==7 && Phone3D.CalendarOffset==1;});
        Shot(12.60f,TEXT("Calendar.png"));
        Key(12.77f,EKeys::Eight);
        Shot(13.11f,TEXT("Wallet.png"));
        Key(13.36f,EKeys::Nine);
        Shot(13.68f,TEXT("Lease.png"));
        Check(13.86f,TEXT("welcome week"),[this](){return PhoneTab==9 && !Ledger36.Rent(1) && !Ledger36.Utilities(1);});
        Escape(14.03f);
        PhaseOffset+=11.48f;
        LookAt(3.02f,6);
        // Open the plant lid from the same sightline.
        Key(3.32f,EKeys::E);
        Check(3.88f,TEXT("open plant lid"),[this,Saved](){return OpenMovingBox==6 && Saved(0);});
        Shot(3.95f,TEXT("PlantsOpen.png"));
        Escape(4.25f);
        Check(4.50f,TEXT("fold, no settings"),[this,Saved](){return OpenMovingBox==-1 && !bSettings && Saved(0);});
        Key(4.70f,EKeys::E);
        Key(5.24f,EKeys::B);
        Check(5.79f,TEXT("desk preview unsaved"),[this](){
            return Home.Decorating() && PendingCarton==6 && PotItem==0 && !MoveInBits && !Slots[0].Work.MoveInBits;
        });
        Shot(5.89f,TEXT("PlantPreview.png"));
        Escape(6.18f);
        Check(6.65f,TEXT("restore sealed stack"),[this,Saved](){
            return !Home.Decorating() && !bSettings && Saved(0) && MoveInProps.Roots[6]->IsVisible();
        });
        Key(6.87f,EKeys::E);
        Key(7.41f,EKeys::E);
        Check(7.80f,TEXT("plants in room"),[this,Saved](){
            return Saved(64) && !MoveInProps.Roots[6]->IsVisible() && MoveInProps.Roots[3]->IsVisible();
        });
        LookAt(7.95f,3);
        Key(8.20f,EKeys::E);
        Key(8.72f,EKeys::B);
        Check(9.20f,TEXT("custom chair"),[this](){return PendingCarton==3 && bMoveChair && bRugMove;});
        Shot(9.33f,TEXT("ChairPreview.png"));
        Key(9.47f,EKeys::T,.09f);
        Key(9.78f,EKeys::Enter);
        Check(10.16f,TEXT("commit chair and walk"),[this,Saved](){
            return !Home.Decorating() && Home.Seats.CustomChair && Saved(72) && !MoveInProps.Roots[3]->IsVisible();
        });
        At(10.36f,[this](){FinishSession(false);});
        Check(10.78f,TEXT("exit to menu"),HomeMenu);
        Key(11.f,EKeys::Enter);
        Check(11.73f,TEXT("continue partial apartment"),[this,Saved](){
            return !bTitle && ActiveSlot==0 && Home.Seats.CustomChair && Saved(72) && !bDeskVisited && !ReadMail && !bEntry36 && !bGuided36 && EliReply36==2;
        });
        LookAt(11.85f,2);
        Key(12.10f,EKeys::E);
        Check(12.63f,TEXT("rug lid"),[this](){return OpenMovingBox==2;});
        Shot(12.72f,TEXT("RugOpen.png"));
        Key(13.05f,EKeys::B);
        Check(13.62f,TEXT("rug preview"),[this](){return PendingCarton==2 && bRugMove && Home.Decorating();});
        Key(13.84f,EKeys::Z);
        Check(14.36f,TEXT("repack rug"),[this,Saved](){return !Home.Decorating() && Saved(72);});
        PhaseOffset+=2.76f;
        Key(11.97f,EKeys::Q);
        Key(12.36f,EKeys::Four);
        Shot(12.92f,TEXT("MoveInPhone.png"));
        Check(13.f,TEXT("moving checklist"),[this](){return bPhoneOpen && PhoneTab==4;});
        Key(13.22f,EKeys::LeftShift,.42f);
        Key(13.35f,EKeys::U);
        Check(13.89f,TEXT("arrange remaining"),[this,Saved](){
            return Saved(127) && Home.Seats.CustomChair && Mode->Simulation.Cash()==750;
        });
        Escape(14.08f);
        Check(14.51f,TEXT("phone escape"),[this](){return !bPhoneOpen && !bSettings && !PlayerOwner->bShowMouseCursor;});
        PhaseOffset+=11.70f;
    }
    // Turn toward the monitor, walk the actual aisle and use the PC.
    At(2.93f,[this](){Walker->SetLook(0.f,-16.2f);});
    Key(3.01f,EKeys::W,.64f);
    Check(3.89f,TEXT("walked from entry to desk"),[this](){
        return (Walker->GetActorLocation()-Office->GetActorLocation()).X> -190.;
    });
    PhaseOffset+=.73f;
    Key(3.50f,EKeys::E);
    Check(4.36f,TEXT("office from first day"),[this](){return View==EView::Desk && bDesktop && !ReadMail;});
    Shot(4.46f,TEXT("FirstApps50.png"));
    Hit(4.69f,256,625);
    Check(5.04f,TEXT("all apps retains the unopened order"),[this](){return bDesktop && bAllApps50 && !ReadMail;});
    Shot(5.14f,TEXT("AllApps50.png"));
    Hit(5.42f,1016,625);
    Check(5.79f,TEXT("first order shortcuts restored"),[this](){return bDesktop && !bAllApps50 && !ReadMail;});
    PhaseOffset+=1.6f;
    Hit(4.56f,193,165);
    Key(5.07f,EKeys::Enter);
    Check(5.48f,TEXT("first mail from Eli"),[this](){return bMailOpen && (ReadMail&1);});
    Shot(5.60f,TEXT("MovingMail.png"));
    Key(5.99f,EKeys::Enter);
    Check(6.42f,TEXT("mail opens workshop without spending"),[this](){
        return bWorkshopApp && Mode->Simulation.Cash()==750 && !WaitingEquipment.Mask;
    });
    // A simultaneous group change and Enter must never order the printer.
    Key(6.59f,EKeys::Three);
    Key(6.59f,EKeys::Enter);
    Check(6.91f,TEXT("group and Enter only preview the printer"),[this](){
        return bWorkshopApp && GearRow==EquipPrinter && Mode->Simulation.Cash()==750 && !WaitingEquipment.Mask;
    });
    Hit(7.04f,930,263); // Select the bench by its description, outside its Order button.
    At(7.40f,[this](){ bTestPointer=true; bTestPress=false; TestPointer={1403.,655.}; });
    PhaseOffset+=1.15f;
    Check(6.45f,TEXT("printer hover keeps bench keyboard focus"),[this](){
        return bWorkshopApp && GearRow==EquipBench && Mode->Simulation.Cash()==750 && !WaitingEquipment.Mask;
    });
    Shot(6.59f,TEXT("FirstPurchase.png"));
    Key(6.85f,EKeys::Enter);
    At(7.15f,[this](){ bTestPointer=false; });
    Check(7.38f,TEXT("only first bench charged"),[this,Saved,Direct](){
        return WaitingEquipment.Due-Mode->Simulation.ElapsedSeconds()<(Direct?15.1:10.1) && WaitingEquipment.Due-Mode->Simulation.ElapsedSeconds()>(Direct?13.:8.) && bWorkshopApp && Mode->Simulation.Cash()==725 && WaitingEquipment.Count()==1 &&
            WaitingEquipment.Has(EquipBench) && SaveProgress(true) && Saved(127);
    });
    At(7.66f,[this](){FinishSession(false);});
    Key(8.23f,EKeys::Enter);
    Check(9.12f,TEXT("restart holds furniture and paid order"),[this,Saved,Chosen](){
        if(!Chosen() || !FounderProfile.Keys || ArrivalKeys.Root->IsVisible()) return false;
        return !bTitle && View==EView::Walk && bDeskVisited && (ReadMail&1) && Mode->Simulation.Cash()==725 &&
            WaitingEquipment.Count()==1 && Saved(127) && Ledger36.Count==2 && Ledger36.Rows[0].Delta==-25 && Ledger36.Rows[0].Balance==725;
    });
    // Skip courier travel only. Walk to the door and collect the delivered
    // bench from the furnished room.
    At(9.38f,[this](){
        Mode->Simulation.Advance(16.);
        Walker->SetLook(-90.f,-30.f);
    });
    Key(9.63f,EKeys::W,.40f);
    At(10.38f,[this](){
        const auto ToBox=(Office->GetActorLocation()+FVector(-164.,-189.,29.)-Walker->EyeLocation()).Rotation();
        Walker->SetLook(ToBox.Yaw,ToBox.Pitch);
    });
    Shot(10.77f,TEXT("BenchReceived.png"));
    Key(11.05f,EKeys::E);
    Check(11.48f,TEXT("receive workbench among cartons"),[this,Saved](){
        return WaitingEquipment.Next()==EquipBench && OpenMovingBox==INDEX_NONE && Saved(127);
    });
    Key(11.70f,EKeys::R);
    Check(12.06f,TEXT("return the equipment carton safely"),[this](){
        return !WaitingEquipment.Held && WaitingEquipment.Count()==1 && !Walker->bHasBench;
    });
    At(12.35f,[this](){ Mode->Simulation.Advance(7.*4320.); });
    Key(12.68f,EKeys::Q);
    Key(13.f,EKeys::Nine);
    Key(13.32f,EKeys::R);
    Key(13.62f,EKeys::Enter);
    Key(13.94f,EKeys::U);
    Key(14.24f,EKeys::Enter);
    Check(14.54f,TEXT("week two bills, no duplicate or loss of reserve"),[this](){
        return !bSaveFailed && !PayHome36(true) && !PayHome36(false) && Mode->Simulation.Cash()==700 &&
            Ledger36.Count==4 && Slots[0].State.LeasePaid==25 && Ledger36.Rows[0].Delta==-5 && Ledger36.Rows[1].Delta==-20;
    });
    Key(14.74f,EKeys::Eight);
    Shot(15.12f,TEXT("Statement.png"));
    Escape(15.36f);
    At(15.72f,[this](){FinishSession(false);});
    Key(16.31f,EKeys::Enter);
    Check(17.11f,TEXT("resume with paid ledger"),[this,Saved](){
        return !bEntry36 && Saved(127) && Mode->Simulation.Cash()==700 && Ledger36.Count==4 && Ledger36.RentPaid==20 && Ledger36.UtilityPaid==5;
    });
    At(17.35f,[Direct](){
        UE_LOG(LogTemp,Display,TEXT("VECTRA_FOUNDER_ROUTE_PASS quick=%d"),int(Direct));
        UE_LOG(LogTemp,Display,TEXT("VECTRA_ARRIVAL_PASS workFirst=%d"),int(Direct));
        FPlatformMisc::RequestExit(false);
    });
    return;
}
