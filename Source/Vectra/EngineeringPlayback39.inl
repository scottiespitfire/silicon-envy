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
        Key(4.34f,EKeys::P);
        Check39(4.83f,TEXT("installation"),[this](){return bAlbum39 && AlbumJob39==0;});
        Shot(4.95f,TEXT("EliSetup39.png"));
        At(5.30f,[this](){
            // The short route does not require moving the optional art carton.
            MoveInBits|=32; Home.SetMoveIn(MoveInBits); MoveInProps.Sync(MoveInBits);
        });
        Key(5.65f,EKeys::W);
        Key(6.12f,EKeys::R);
        Check39(6.60f,TEXT("frame_study"),[this,&Sim](){
            if(!Entertainment.CameraRoll || Entertainment.CameraRoll->Award39!=1 ||
               !Entertainment.CameraRoll->Wall.Panels.IsValid() || Sim.Cash()!=648 ||
               Sim.Credits()!=1 || !(Sim.Foundry().Research&8)) return false;
            ActiveSlot=1;
            const bool Written=SaveProgress(true);
            ActiveSlot=INDEX_NONE;
            FCompanySave Disk;
            return Written && LoadCompany(1,Disk)==ESaveStatus::Valid && Disk.Work.Award39==1;
        });
        At(7.12f,[this](){
            OpenTitle(); SelectedSlot=1; StartSlot(false); ActiveSlot=INDEX_NONE;
        });
        Look(7.72f,-209,0,180.f,-1.f);
        Check39(8.45f,TEXT("award_reloaded"),[this,&Sim](){
            return !bTitle && View==EView::Walk && Entertainment.CameraRoll &&
                Entertainment.CameraRoll->Award39==1 && Entertainment.CameraRoll->Wall.Panels.IsValid() &&
                Sim.Cash()==648 && Sim.Credits()==1 && Runs37.Shipped[0].Id==3;
        });
        Shot(8.66f,TEXT("EliWall39.png"));
        Look(9.1f,-165,-32,5.55f,-16.f);
        Key(9.52f,EKeys::E);
        Key(10.64f,EKeys::F);
        Key(11.12f,EKeys::Four);
        Key(11.64f,EKeys::B);
        Check39(12.15f,TEXT("collection"),[this](){return VenturePage==3 && bAlbum39;});
        Exit39=14.2f;
    }
    else if(Stage38==TEXT("fault"))
    {
        At(1.26f,[this](){SetView(EView::Test);});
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
        Exit39=56.75f;
    }
}
