// Exercise the new screens in independent copies of the real two-order route.
// Temporary slot 2 may be written. Slot 1 stays byte-for-byte unchanged.
if(Stage38==TEXT("fault") || Stage38==TEXT("offers") || Stage38==TEXT("approval") || Stage38==TEXT("tuned"))
{
    const auto Check39=[&At,this,&Sim,Passed](float Time,const TCHAR* Name,TFunction<bool()> Condition){
        At(Time,[this,&Sim,Name,Condition,Passed](){
            const bool Good=Condition() && !bSaveFailed;
            UE_LOG(LogTemp,Display,TEXT("QA39 %s ok=%d view=%d job=%d cash=%d tab=%d ticks=%d faults=%d under=%d fan=%d page=%d row=%d mail=%d album=%d"),
                Name,int(Good),int(View),Sim.JobIndex(),Sim.Cash(),RelayPanel39.Page,RelayPanel39.Data.Ticks,
                RelayPanel39.Data.Errors,int(ActiveTuning.UnderSteps),int(ActiveTuning.Fan40),VenturePage,VentureRow,int(bMailOpen),int(bAlbum39));
            if(!Good) *Passed=false;
        });
    };
    if(Stage38==TEXT("approval"))
    {
        Look(1.20f,-165,-32,5.55f,-16.f);
        Key(1.58f,EKeys::E);
        Key(2.70f,EKeys::One);
        Click(3.16f,275,246);
        Check39(3.62f,TEXT("reply"),[this](){return View==EView::Desk && bMailOpen && InboxRow==0;});
        Shot(3.79f,TEXT("EliReply39.png"));
        Key(4.08f,EKeys::H);
        Check39(4.32f,TEXT("history"),[this,&Sim](){
            return InboxRow==4 && bMailOpen && Sim.Cash()==648 && Sim.ApprovedCount()==1;
        });
        Shot(4.48f,TEXT("HistoryMail40.png"));
        Key(4.65f,EKeys::P);
        Check39(4.93f,TEXT("installation"),[this](){return bAlbum39 && AlbumJob39==0;});
        Shot(5.10f,TEXT("EliSetup39.png"));
        At(5.30f,[this](){
            // The short route does not require moving the optional art carton.
            MoveInBits|=32; Home.SetMoveIn(MoveInBits); MoveInProps.Sync(MoveInBits);
        });
        Key(5.65f,EKeys::W);
        Check39(5.91f,TEXT("photo_only"),[this](){
            return Entertainment.CameraRoll && Entertainment.CameraRoll->Award39==1 && Entertainment.CameraRoll->AwardExtras46==0;
        });
        Shot(6.02f,TEXT("PhotoOnly46.png"));
        Key(6.27f,EKeys::A);
        Key(6.65f,EKeys::S);
        Check39(6.91f,TEXT("both_extras"),[this](){return Entertainment.CameraRoll && Entertainment.CameraRoll->AwardExtras46==3;});
        Key(7.06f,EKeys::A);
        ReadbackDelay+=1.42f;
        Key(6.12f,EKeys::R);
        Check39(6.60f,TEXT("frame_study"),[this,&Sim](){
            if(!Entertainment.CameraRoll || Entertainment.CameraRoll->Award39!=1 ||
               !Entertainment.CameraRoll->Wall.Panels.IsValid() || Sim.Cash()!=648 ||
               Sim.Credits()!=1 || !(Sim.Foundry().Research&8)) return false;
            ActiveSlot=1;
            const bool Written=SaveProgress(true);
            ActiveSlot=INDEX_NONE;
            FCompanySave Disk;
            if(!Written || LoadCompany(1,Disk)!=ESaveStatus::Valid || Disk.Work.Award39!=1 || Disk.Work.AwardExtras46!=2) return false;
            // Test all combinations against the real serializer and exercise
            // pre-choice awards using only the isolated temporary slot.
            for(uint8 Choice46=0;Choice46<4;++Choice46)
            {
                FCompanySave Copy46;
                TArray<uint8> Wire46;
                Disk.Work.AwardExtras46=Choice46;
                if(!EncodeVisit(Disk,Wire46) || !DecodeVisit(Wire46,Copy46) || Copy46.Work.Award39!=1 ||
                    Copy46.Work.AwardExtras46!=Choice46) return false;
            }
            for(int Bad46=0; Bad46<2; ++Bad46)
            {
                FCompanySave Copy46;
                TArray<uint8> Wire46;
                Disk.Work.AwardExtras46=Bad46 ? 1 : 4;
                Disk.Work.Award39=Bad46 ? 0 : 1;
                if(EncodeVisit(Disk,Wire46) && DecodeVisit(Wire46,Copy46)) return false;
            }
            const FString Path46=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("SaveGamesQA/Company2.sav"));
            TArray<uint8> Original46;
            constexpr int LedgerBytes=Vectra::FLiving48::Bytes+Vectra::FLiving48::ExtraBytes+FWorkshopProgress::V48Bytes;
            if(!FFileHelper::LoadFileToArray(Original46,*Path46) || Original46.Num()<16+LedgerBytes ||
               Original46[4]!=FCompanySave::FileVersion || Original46[Original46.Num()-5-LedgerBytes]!=2) return false;
            auto Old46=Original46;
            // v44 predates both the neighborhood ledger and the print options.
            Old46.SetNum(Old46.Num()-1-LedgerBytes);
            Old46[4]=44;
            const uint32 Checksum46=FCrc::MemCrc32(Old46.GetData(),Old46.Num()-4);
            for(int N46=0;N46<4;++N46) Old46[Old46.Num()-4+N46]=uint8(Checksum46>>(8*N46));
            const bool Historic46=FFileHelper::SaveArrayToFile(Old46,*Path46) &&
                LoadCompany(1,Disk)==ESaveStatus::Valid && Disk.Work.Award39==1 && Disk.Work.AwardExtras46==3;
            return FFileHelper::SaveArrayToFile(Original46,*Path46) && Historic46;
        });
        At(7.12f,[this](){
            OpenTitle(); SelectedSlot=1; StartSlot(false); ActiveSlot=INDEX_NONE;
        });
        Look(7.72f,-209,0,180.f,-1.f);
        Check39(8.45f,TEXT("award_reloaded"),[this,&Sim](){
            return !bTitle && View==EView::Walk && Entertainment.CameraRoll &&
                Entertainment.CameraRoll->Award39==1 && Entertainment.CameraRoll->AwardExtras46==2 && Entertainment.CameraRoll->Wall.Panels.IsValid() &&
                Sim.Cash()==648 && Sim.Credits()==1 && Runs37.Shipped[0].Id==3;
        });
        Shot(8.66f,TEXT("EliWall39.png"));
        Look(9.1f,-165,-32,5.55f,-16.f);
        Key(9.52f,EKeys::E);
        Key(10.64f,EKeys::F);
        Key(11.12f,EKeys::Four);
        Key(11.64f,EKeys::B);
        Check39(12.15f,TEXT("collection"),[this](){return VenturePage==3 && bAlbum39;});
        Key(12.47f,EKeys::Escape);
        Key(12.91f,EKeys::Escape);
        Key(13.38f,EKeys::R);
        Check39(13.91f,TEXT("service"),[this,&Sim](){
            return View==EView::Desk && bServiceDesk41 && ServiceJob41==0 && Sim.ApprovedCount()==1;
        });
        Shot(14.08f,TEXT("Service41.png"));
        Key(14.44f,EKeys::Escape);
        Key(14.93f,EKeys::P);
        Check39(15.31f,TEXT("first_path"),[this](){return bMarketTab && VisualStudy==4;});
        Shot(15.56f,TEXT("FirstPath45.png"));
        Key(15.85f,EKeys::Y);
        Check39(16.2f,TEXT("design_link"),[this,&Sim](){
            return CompanyPage42==0 && !Sim.Research42().Released && !Sim.Research42().Draft;
        });
        ReadbackDelay+=1.45f;
        Key(15.55f,EKeys::Enter);
        Key(16.28f,EKeys::Enter);
        Key(17.01f,EKeys::Enter);
        Shot(17.48f,TEXT("Research42.png"));
        Key(17.80f,EKeys::Enter);
        Check39(18.39f,TEXT("patent"),[this,&Sim](){
            if(CompanyPage42!=0 || Sim.Research42().Released!=1 || Sim.BuildSpec().Tech>=1024) return false;
            ActiveSlot=1;
            const bool Saved42=SaveProgress(true);
            ActiveSlot=INDEX_NONE;
            FCompanySave Disk42;
            return Saved42 && LoadCompany(1,Disk42)==ESaveStatus::Valid && Disk42.State.Research42==Sim.Research42();
        });
        Click(18.93f,708,86);
        Key(19.45f,EKeys::Enter); Key(20.18f,EKeys::Enter);
        Check39(20.8f,TEXT("capital_locked"),[this,&Sim](){
            return CompanyPage42==1 && !Sim.Expansion43().Mask && Sim.Cash()==648 && !Sim.CanBuy43(0);
        });
        Shot(21.02f,TEXT("Expansion43.png"));
        // After the real Eli replay, advance an isolated company through normal
        // single-player commands. Slot 1 and its sealed approval remain intact.
        Check39(21.47f,TEXT("graduate"),[this,&Sim](){
            auto Business43=Vectra::FCompanySimulation::NewCompany(true);
            for(int J43=0; J43<5;++J43)
            {
                if(J43 && !Business43.BeginNextOrder(Business43.Revision())) return false;
                if(!Business43.BuyKit(Business43.Revision())) return false;
                Business43.Advance(16.f);
                if(!Business43.Unpack(Business43.Revision()) || !Business43.TakeKit(Business43.Revision()) ||
                    !Business43.SetDown(Business43.Revision())) return false;
                for(int Part43=0;Part43<Business43.Required(2)+3;++Part43)
                    if(!Business43.FitNext(Business43.Revision())) return false;
                if(!Business43.StartBenchmark(Business43.Revision())) return false;
                Business43.Advance(13.f);
                if(!Business43.LiftCard(Business43.Revision()) || !Business43.PackCard(Business43.Revision()) ||
                    !Business43.PrintLabel(Business43.Revision()) || !Business43.TakeLabel(Business43.Revision()) ||
                    !Business43.ApplyLabel(Business43.Revision()) || !Business43.TakeParcel(Business43.Revision()) ||
                    !Business43.StageBox(Business43.Revision()) || !Business43.SchedulePickup(Business43.Revision())) return false;
                Business43.Advance(131.f);
                if(Business43.ApprovedCount()!=J43+1) return false;
            }
            if(!Sim.Restore(Business43.Snapshot())) return false;
            Quote43=INDEX_NONE; AssetNote43.Reset(); Runs37={}; ActiveSlot=1;
            return Sim.PairUnlocked() && Sim.CanBuy43(1);
        });
        Key(21.94f,EKeys::Two); Key(22.43f,EKeys::Enter);
        Shot(22.80f,TEXT("Fixture43.png"));
        Key(23.26f,EKeys::Enter);
        Check39(23.93f,TEXT("qualifier"),[this,&Sim](){
            FCompanySave Disk43;
            const bool OK43=SaveProgress(true) && LoadCompany(1,Disk43)==ESaveStatus::Valid;
            ActiveSlot=INDEX_NONE;
            return OK43 && Sim.Expansion43().Mask==2 && Sim.Statement().Balance==Sim.Cash() &&
                Disk43.State.Expansion43==Sim.Expansion43() && Disk43.State.Cash==Sim.Cash();
        });
        Click(24.22f,889,88);
        Key(24.76f,EKeys::Enter); Key(25.48f,EKeys::Enter);
        Key(26.15f,EKeys::H); Key(26.85f,EKeys::H);
        Check39(27.36f,TEXT("hire"),[this,&Sim](){
            if(!Sim.InGarage43() || !Sim.Team44().Hired || Sim.Cash()!=965) return false;
            ActiveSlot=1; const bool Saved44=SaveProgress(true); ActiveSlot=INDEX_NONE;
            FCompanySave Disk44;
            return Saved44 && LoadCompany(1,Disk44)==ESaveStatus::Valid &&
                Disk44.State.Team44==Sim.Team44() && Disk44.State.Cash==965;
        });
        Shot(27.53f,TEXT("Lease44.png"));
        // Stage the QA pawn on the patio, then walk the whole route using
        // actual bound movement inputs. No positioning between gate and jig.
        At(28.05f,[this](){SetView(EView::Walk); Court.SetGate(true);});
        Look(28.23f,175.,617.,0.f,-5.f);
        Shot(28.8f,TEXT("Patio50.png"));
        Key(28.98f,EKeys::W,3.53f);
        Check39(32.78f,TEXT("court_approach"),[this](){
            const auto P=Walker->GetActorLocation()-Office->GetActorLocation();
            return P.X>860. && P.X<940. && P.Y>595. && P.Y<640. && !bAtGarage44;
        });
        // The new bay is beyond both apartments. Walk at 205 cm/s.
        Shot(32.82f,TEXT("Court50.png"));
        Key(32.92f,EKeys::A,5.06f);
        Shot(35.98f,TEXT("Street50.png"));
        ReadbackDelay+=2.82f;
        Shot(35.48f,TEXT("Approach49.png"));
        Key(35.84f,EKeys::W,3.f);
        ReadbackDelay+=10.42f;
        Check39(29.f,TEXT("garage"),[this](){
            return bAtGarage44 && Walker->bGarage44 && View==EView::Walk && PlayerOwner->GetViewTarget()==Walker.Get() && GarageSpace44;
        });
        Shot(29.42f,TEXT("Garage44.png"));
        Key(29.95f,EKeys::W,.86f);
        Check39(31.09f,TEXT("aisle"),[this](){
            const auto Local44=Walker->GetActorLocation()-AWorkshopPawn::GarageOrigin44();
            return Local44.X> -315 && Local44.X< -100 && FMath::Abs(Local44.Y)<35.;
        });
        At(31.33f,[this](){
            Walker->SetActorLocation(AWorkshopPawn::GarageOrigin44()+FVector(145,-165,84));
            Walker->SetLook(-90.f,-38.f);
        });
        Shot(32.24f,TEXT("Team44.png"));
        Key(32.66f,EKeys::E);
        Check39(33.67f,TEXT("staff_desk"),[this](){return View==EView::Desk && bAtGarage44 && CompanyPage42==3;});
        Key(34.f,EKeys::Escape);
        At(34.65f,[this](){
            Walker->SetActorLocation(AWorkshopPawn::GarageOrigin44()+FVector(-365,0,84));
            Walker->SetLook(180.f,0.f);
        });
        Key(35.36f,EKeys::W,2.72f);
        ReadbackDelay+=2.34f;
        Check39(36.23f,TEXT("home"),[this,&Sim](){
            const auto P=Walker->GetActorLocation()-Office->GetActorLocation();
            return !bAtGarage44 && !Walker->bGarage44 && GarageSpace44 && View==EView::Walk &&
                Sim.Cash()==965 && Sim.InGarage43() && Sim.Team44().Hired && P.X<1010. && P.X>890.;
        });
        // Visit the production bench and take one one-card order through Sam.
        // Only isolated temporary slot two is writable.
        At(37.f,[this](){ActiveSlot=1; SetView(EView::Desk);});
        Key(38.12f,EKeys::Y);
        Click(38.75f,1078,86);
        Key(39.28f,EKeys::B);
        Check39(39.64f,TEXT("stock_quote"),[this,&Sim](){
            return CompanyPage42==3 && Action45==Vectra::FLine45::Buy && Sim.Cash()==965 && !Sim.Line45().Stock;
        });
        Key(40.04f,EKeys::B); Key(40.72f,EKeys::Enter); Key(41.38f,EKeys::D); Key(42.04f,EKeys::D);
        Check39(42.54f,TEXT("delegated"),[this,&Sim](){
            const auto& L45=Sim.Line45();
            FCompanySave Disk45;
            return L45.Active==0 && L45.Auto && Sim.Cash()==848 && L45.Wages()==12 && Sim.Statement().Balance==848 &&
                SaveProgress(true) && LoadCompany(1,Disk45)==ESaveStatus::Valid && Disk45.State.Line45==L45;
        });
        Shot(42.84f,TEXT("Factory45.png"));
        At(43.2f,[this](){OpenTitle(); SelectedSlot=1; StartSlot(false);});
        Check39(44.02f,TEXT("line_reload"),[this,&Sim](){
            return View==EView::Walk && ActiveSlot==1 && !bTitle && Sim.Line45().Auto && Sim.Cash()==848 && Sim.Team44().Hired;
        });
        At(44.48f,[this](){SetView(EView::Desk);});
        Key(45.59f,EKeys::Y); Click(46.22f,1078,86);
        At(46.82f,[&Sim](){Sim.Advance(20.f);});
        Check39(47.26f,TEXT("owner_release"),[this,&Sim](){
            return CompanyPage42==3 && Sim.Cash()==848 && Sim.Line45().Stage(Sim.ElapsedSeconds())==Vectra::FLine45::Tested;
        });
        Key(47.68f,EKeys::Enter);
        Check39(48.33f,TEXT("dispatch"),[&Sim](){
            return Sim.Line45().Stage(Sim.ElapsedSeconds())==Vectra::FLine45::Shipping && Sim.Cash()==848;
        });
        Key(52.38f,EKeys::Enter); Key(53.01f,EKeys::Enter);
        Check39(53.56f,TEXT("paid_once"),[this,&Sim](){
            const bool Paid45=Sim.Cash()==997 && Sim.Statement().Balance==997 && Sim.Line45().Orders()==1 &&
                Sim.Line45().Wages()==12 && Sim.Line45().Net()==32 && !Sim.Line45().Stock &&
                !Sim.Act45(Vectra::FLine45::Collect,0,Sim.Revision());
            FCompanySave After45;
            const bool Written45=SaveProgress(true) && LoadCompany(1,After45)==ESaveStatus::Valid &&
                After45.State.Cash==997 && Sim.Line45()==After45.State.Line45;
            ActiveSlot=INDEX_NONE;
            return Paid45 && Written45;
        });
        Shot(53.88f,TEXT("Revenue45.png"));
#include "GaragePlayback45.inl"
        Exit39=87.6f;
    }
    else if(Stage38==TEXT("fault"))
    {
        At(1.26f,[this](){SetView(EView::Test);});
        Check39(2.28f,TEXT("sensor_only"),[this](){
            return !bRelayGuide46 && BenchFailDetail.Contains(TEXT("offline")) && !BenchFailDetail.Contains(TEXT("Inspect"));
        });
        Shot(2.36f,TEXT("Symptom46.png"));
        Key(2.64f,EKeys::L);
        Check39(2.90f,TEXT("relay_help"),[this](){return bRelayGuide46 && BenchAdvice46.Contains(TEXT("Inspect"));});
        Shot(3.05f,TEXT("Advice46.png"));
        Key(3.29f,EKeys::L);
        ReadbackDelay+=1.16f;
        Key(2.52f,EKeys::D); Key(3.02f,EKeys::Two); Key(3.52f,EKeys::SpaceBar);
        Key(4.68f,EKeys::F10);
        Check39(6.30f,TEXT("hold_probe"),[this](){
            return bSettings && RelayPanel39.Running && RelayPanel39.Data.Ticks>0 && RelayPanel39.Data.Ticks<39;
        });
        Key(7.00f,EKeys::F10);
        Check39(7.49f,TEXT("resume_probe"),[this](){
            return !bSettings && RelayPanel39.Running && RelayPanel39.Data.Ticks<53;
        });
        Check39(12.65f,TEXT("bad_bank"),[this,&Sim](){
            const auto& Scan=RelayPanel39.Data;
            return !RelayPanel39.Running && Scan.Bad[1]>0 && !Scan.Bad[0] && Scan.Errors && Runs37.Serial==2 &&
                Runs37.Latest.FaultTick==154 && Sim.Cash()==461;
        });
        Shot(12.85f,TEXT("BadBank39.png"));
        Exit39=15.2f;
    }
    else if(Stage38==TEXT("offers"))
    {
        Look(1.20f,-165,-32,5.55f,-16.f);
        Key(1.58f,EKeys::E);
        Key(2.70f,EKeys::F);
        Key(3.25f,EKeys::One);
        Key(3.84f,EKeys::Tab);
        Check39(4.40f,TEXT("new_bids"),[this](){return View==EView::Desk && VenturePage==0 && VentureRow==3;});
        Shot(4.64f,TEXT("Buyers39.png"));
        Key(5.12f,EKeys::Down);
        Key(5.64f,EKeys::Enter);
        Check39(6.28f,TEXT("enthusiast"),[this,&Sim](){return VentureRow==4 && Sim.BuildSpec().Buyer==4 && Sim.Cash()==648;});
        Key(6.54f,EKeys::X);
        Check39(6.99f,TEXT("declined"),[&Sim](){
            return Sim.BuildSpec().Buyer==0 && (Sim.BuildSpec().Declined&16) && Sim.Cash()==648;
        });
        Key(7.32f,EKeys::Two);
        Click(7.98f,916,504);
        Check39(8.40f,TEXT("contact"),[this,&Sim](){
            return VenturePage==1 && Sim.BuildSpec().Interface==2 && Sim.Cash()==648 && Sim.Kit()==EKit::Empty;
        });
        Shot(8.72f,TEXT("Contact40.png"));
        Exit39=10.9f;
    }
    else
    {
        At(1.26f,[this](){SetView(EView::Test);});
        Key(2.52f,EKeys::D);
        Key(2.99f,EKeys::SpaceBar);
        Shot(5.71f,TEXT("Thermal39.png"));
        Check39(9.68f,TEXT("thermal"),[this](){
            return RelayPanel39.Page==1 && RelayPanel39.Data.Ticks==120 && !RelayPanel39.Running;
        });
        Key(10.03f,EKeys::Two); Key(10.44f,EKeys::SpaceBar);
        Check39(17.05f,TEXT("memory"),[this](){
            return RelayPanel39.Page==2 && RelayPanel39.Data.Ticks==120 && !RelayPanel39.Running && !RelayPanel39.Data.Errors;
        });
        Shot(17.25f,TEXT("Memory39.png"));
        Key(17.87f,EKeys::Four); Key(18.34f,EKeys::Right);
        Key(18.81f,EKeys::Tab); Key(19.32f,EKeys::Right);
        Check39(19.86f,TEXT("fan_uv"),[this](){
            if(RelayPanel39.Page!=4 || ActiveTuning.UnderSteps!=1 || !ActiveTuning.Fan40) return false;
            ActiveSlot=1;
            const bool Written=SaveProgress(true);
            ActiveSlot=INDEX_NONE;
            FCompanySave Disk;
            return Written && LoadCompany(1,Disk)==ESaveStatus::Valid && Disk.Work.ActiveTuning==ActiveTuning &&
                Disk.Work.Runs37==Runs37 && Disk.Work.LastPassingTuning==LastPassingTuning;
        });
        Shot(20.f,TEXT("FanCurve39.png"));
        Key(20.48f,EKeys::Three); Key(20.94f,EKeys::SpaceBar);
        Shot(47.f,TEXT("Stress39.png"));
        Check39(51.65f,TEXT("stress"),[this,&Sim](){
            return RelayPanel39.Page==3 && !RelayPanel39.Running && RelayPanel39.Data.Ticks==600 &&
                Runs37.Serial==6 && Sim.Cash()==538 && Sim.TuningBonusSpent()==25;
        });
        Key(52.04f,EKeys::D); Key(52.48f,EKeys::H); Key(52.94f,EKeys::Three);
        Key(53.40f,EKeys::C); Key(53.96f,EKeys::P);
        Check39(54.8f,TEXT("comparison"),[this](){
            return bTestLog && RelayPanel39.Channel==1 && (bReducedMotion || RelayPanel39.Playing);
        });
        Shot(55.24f,TEXT("History40.png"));
        Key(55.78f,EKeys::V);
        Check39(56.38f,TEXT("restore_profile"),[this,&Sim](){
            return !bTestLog && Runs37.Best40.Id && Runs37.Best40.Job==Sim.JobIndex() &&
                ActiveTuning==Runs37.Best40.Tune && !Sim.IsRunning() && Runs37.Serial==6 &&
                Sim.Cash()==538 && Sim.TuningBonusSpent()==25;
        });
        Exit39=58.5f;
    }
}
