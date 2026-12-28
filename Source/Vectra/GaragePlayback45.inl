// Continue with the company that has just settled the first delegated sale.
// Only the disposable second QA slot is writable.
At(54.20f,[this](){ActiveSlot=1;});
Key(54.50f,EKeys::Escape);
Key(55.12f,EKeys::Four);
Check39(55.56f,TEXT("market"),[this](){return bMarketTab && !bDesktop && View==EView::Desk;});
Shot(55.76f,TEXT("Valuation45.png"));
Key(55.96f,EKeys::Escape);
Key(56.27f,EKeys::P);
Check39(56.57f,TEXT("pair_terms"),[this,&Sim](){
    const auto Cash45=Sim.Quote44(Vectra::PairCedar);
    const auto Fund45=Sim.Quote44(Vectra::PairJon);
    return bMarketTab && VisualStudy==4 && !bDesktop && Cash45.Upfront==926 &&
        Cash45.Profit==264 && Fund45.Profit==214 && Fund45.Fee==50;
});
Shot(56.76f,TEXT("Path45.png"));
Key(57.03f,EKeys::Y);
Check39(57.35f,TEXT("path_link"),[this,&Sim](){
    return CompanyPage42==1 && Asset43==0 && Sim.Cash()==997 && Quote43==INDEX_NONE;
});
Click(57.75f,889,88);
ReadbackDelay+=1.34f;
At(57.02f,[this](){SetView(EView::Walk);});
const auto Walk45=[this,&At](float Time,double X,double Y,float Yaw,float Pitch)
{
    At(Time,[this,X,Y,Yaw,Pitch](){
        Walker->SetActorLocation(AWorkshopPawn::GarageOrigin44()+FVector(X,Y,84.));
        Walker->SetLook(Yaw,Pitch);
    });
};
Walk45(57.60f,280,285,90,-19);
Key(57.98f,EKeys::Tab);
Key(58.34f,EKeys::Six);
Key(58.70f,EKeys::Enter);
Check39(59.f,TEXT("cart_blocked"),[this](){
    return bAtGarage44 && !GarageStyle45 && GaragePreview45==16 && !Walker->GarageCart45;
});
Key(59.28f,EKeys::Escape);
Walk45(59.76f,280,185,90,-25);
Key(60.12f,EKeys::B);
Key(60.53f,EKeys::Two); Key(60.91f,EKeys::Four); Key(61.30f,EKeys::Six);
Shot(61.64f,TEXT("Setup45.png"));
Key(61.94f,EKeys::Enter);
Check39(62.46f,TEXT("style_saved"),[this](){
    if(!GarageSpace44 || GaragePreview45!=INDEX_NONE || GarageStyle45!=21 || Walker->GarageCart45!=1) return false;
    FCompanySave Disk45;
    const auto Trolleys=GarageSpace44->GetComponentsByTag(USceneComponent::StaticClass(),TEXT("GarageStock45"));
    return LoadCompany(1,Disk45)==ESaveStatus::Valid && Disk45.Work.GarageStyle45==21 &&
        Trolleys.Num()==1 && CastChecked<USceneComponent>(Trolleys[0])->GetRelativeLocation().Equals({280.,306.,0.},.01);
});
Key(62.75f,EKeys::E);
Check39(63.6f,TEXT("cart_open"),[this](){return bAtGarage44 && View==EView::Desk && CompanyPage42==3;});
// Force only the pending-save UI state. No write failure on real storage.
At(63.90f,[this](){bSaveFailed=true; NextSaveAt=GetWorld()->GetTimeSeconds()+4.;});
Key(64.15f,EKeys::B);
Key(64.55f,EKeys::Escape);
Check39(65.22f,TEXT("save_escape"),[this,&Sim](){
    const bool Recovered=bSaveFailed && bAtGarage44 && View==EView::Walk && !bSettings &&
        Sim.Cash()==997 && Action45==INDEX_NONE && PlayerOwner->GetViewTarget()==Walker.Get();
    bSaveFailed=false;
    return Recovered && SaveProgress(true);
});
Key(65.52f,EKeys::E);
Click(66.43f,693,88);
Key(66.9f,EKeys::One);
Key(67.34f,EKeys::Enter); Key(67.94f,EKeys::Enter);
Key(68.45f,EKeys::Escape);
Check39(69.16f,TEXT("refit"),[this,&Sim](){
    return GarageSpace44 && Sim.Expansion43().Mask==3 && Sim.Cash()==832 && View==EView::Walk &&
        GarageSpace44->GetRootComponent()->ComponentHasTag(FName(TEXT("GarageLayout44"),12));
});
Key(69.40f,EKeys::E);
Key(70.36f,EKeys::Two);
Key(70.75f,EKeys::B); Key(71.26f,EKeys::B); Key(71.76f,EKeys::Escape);
const auto Visible45=[this](const FName Tag45){
    if(!GarageSpace44) return false;
    for(auto* Piece:GarageSpace44->GetComponentsByTag(USceneComponent::StaticClass(),Tag45))
        if(CastChecked<USceneComponent>(Piece)->IsVisible()) return true;
    return false;
};
Check39(72.40f,TEXT("stock_visible"),[&Sim,Visible45](){
    return Sim.Line45().Stock==2 && Sim.Cash()==622 && Visible45(TEXT("KitBox45"));
});
Shot(72.54f,TEXT("Inventory45.png"));
Key(72.85f,EKeys::E);
Key(73.76f,EKeys::Enter);
Key(74.43f,EKeys::D);
Shot(74.65f,TEXT("Wages45.png"));
Check39(74.78f,TEXT("wage_quote"),[this,&Sim](){
    UE_LOG(LogTemp,Display,TEXT("QA45 wage page=%d active=%d order=%d quote=%d can=%d failed=%d note=%s"),
        CompanyPage42,Sim.Line45().Active,Order45,Action45,int(Sim.Line45().Can(FLine45::Delegate,0,Sim.Context45())),int(bSaveFailed),*LineNote45);
    return CompanyPage42==3 && Action45==FLine45::Delegate && Sim.Line45().Active==1 && Sim.Cash()==622;
});
Key(75.17f,EKeys::D); Key(75.63f,EKeys::Escape);
Walk45(75.86f,244,-217,-146,-16);
Check39(76.14f,TEXT("assembly_live"),[&Sim,Visible45](){
    return Sim.Line45().Auto && Sim.Line45().Stage(Sim.ElapsedSeconds())==FLine45::Assembling &&
        Sim.Cash()==598 && !Visible45(TEXT("KitBox45")) && Visible45(TEXT("SamDriver45")) && Visible45(TEXT("GarageLot45"));
});
Shot(76.33f,TEXT("Kit48.png"));
// Catch the work itself after Sam has brought the kit to the jig.
ReadbackDelay+=2.5f;
Shot(76.18f,TEXT("Work45.png"));
Key(76.26f,EKeys::E);
Check39(76.49f,TEXT("ask_sam"),[this,&Sim](){
    const auto& Active53=Sim.Line45();
    return bAtGarage44 && View==EView::Walk && GarageReply48.Contains(TEXT("Cecil Tutors")) &&
           GarageReply48.Contains(TEXT("2 cards")) &&
           GarageReply48.Contains(FString::Printf(TEXT("%d seconds"),Active53.TestSeconds())) &&
           GarageTalkUntil48>GetWorld()->GetTimeSeconds();
});
Shot(76.58f,TEXT("AskSam48.png"));
// In a dedicated non-realtime run move the listener beside the two stations.
const bool Hear45=FParse::Param(FCommandLine::Get(),TEXT("VectraFloorMix45"));
if(Hear45)
{
    using Mix45=UAudioMixerBlueprintLibrary;
    At(76.70f,[this,Passed](){
        if(Mix45::GetAudioDeviceRenderMode(this)!=EAudioDeviceRenderMode::NonRealtime){*Passed=false;return;}
        bRouteAudio=true;
        Walker->SetActorLocation(AWorkshopPawn::GarageOrigin44()+FVector(310.,-165.,84.));
        Walker->SetLook(0.f,0.f);
        Mix45::StartRecordingOutput(this,11.f);
    });
    At(80.70f,[this,&Sim](){
        Walker->SetActorLocation(AWorkshopPawn::GarageOrigin44()+FVector(310.,165.,84.));
        Walker->SetLook(0.f,0.f);
        Sim.Advance(float(Sim.Line45().Left(Sim.ElapsedSeconds()))+.3f);
    });
    At(83.70f,[this,Passed](){
        if(!IsValid(FloorMotor45.Get())) *Passed=false;
        bMuted=true;
    });
    At(84.80f,[this,Passed](){
        if(FloorMotor45) *Passed=false;
        bMuted=false;
    });
    At(86.60f,[this,Passed](){
        if(!IsValid(FloorMotor45.Get())) *Passed=false;
        Mix45::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("GarageMix45"),FString());
        bRouteAudio=false;
        UE_LOG(LogTemp,Display,TEXT("VECTRA_GARAGE_MIX45 recorded=%d"),int(*Passed));
    });
    ReadbackDelay+=10.5f;
}
else At(76.70f,[&Sim](){Sim.Advance(float(Sim.Line45().Left(Sim.ElapsedSeconds()))+.3f);});
Walk45(77.10f,268,32,54,-20);
Check39(77.26f,TEXT("test_live"),[&Sim,Visible45](){
    return Sim.Line45().Stage(Sim.ElapsedSeconds())==FLine45::Testing && Visible45(TEXT("SamProbe45")) &&
        !Visible45(TEXT("SamDriver45"));
});
Shot(77.44f,TEXT("Probe45.png"));
At(77.72f,[this](){OpenTitle(); SelectedSlot=1; StartSlot(false);});
Check39(78.66f,TEXT("style_reload"),[this,&Sim](){
    const bool OK45=!bTitle && !bAtGarage44 && ActiveSlot==1 && View==EView::Walk && GarageStyle45==21 &&
        Sim.Line45().Auto && Sim.Cash()==598;
    ActiveSlot=INDEX_NONE;
    return OK45;
});
// The earlier setup fixture starts outside. On this restored lease start from
// the real apartment spawn. Only steer the view and send controller input.
const auto WalkPoint54=[this,&Sim](double X,double Y,double Z,bool Slider,bool Gate,double Tolerance){
    const FVector Eye=Walker->EyeLocation()-Office->GetActorLocation();
    UE_LOG(LogTemp,Display,TEXT("GARAGE54 eye=%s slider=%d gate=%d"),*Eye.ToString(),int(bPatioOpen),int(Court.GateOpen()));
    return !bTitle && !bSettings && !bAtGarage44 && !Walker->bGarage44 && View==EView::Walk &&
        PlayerOwner->GetViewTarget()==Walker.Get() && PlayerOwner->GetPawn()==Walker.Get() &&
        Walker->IsActorTickEnabled() && Sim.Cash()==598 && bPatioOpen==Slider &&
        Walker->bBalconyAccess==Slider && Court.GateOpen()==Gate && Walker->bCourtAccess==Gate &&
        FMath::Abs(Eye.X-X)<=Tolerance && FMath::Abs(Eye.Y-Y)<18. && FMath::Abs(Eye.Z-Z)<1.;
};
const auto Aim54=[this,&At](float Time,FVector Target){
    At(Time,[this,Target](){
        const FRotator To=(Office->GetActorLocation()+Target-Walker->EyeLocation()).Rotation();
        Walker->SetLook(To.Yaw,To.Pitch);
    });
};
Check39(78.78f,TEXT("lease_spawn"),[WalkPoint54](){return WalkPoint54(-295,-32,165,false,false,2.);});
At(78.88f,[this](){Walker->SetLook(90.f,0.f);});
Key(79.02f,EKeys::W,3.75f);
Check39(83.02f,TEXT("lease_bedroom"),[WalkPoint54](){return WalkPoint54(-295,647,165,false,false,2.);});
At(83.13f,[this](){Walker->SetLook(-17.5f,0.f);});
Key(83.28f,EKeys::W,.56f);
At(84.08f,[this](){Walker->SetLook(0.f,0.f);});
Key(84.23f,EKeys::W,1.27f);
Check39(85.78f,TEXT("lease_slider_blocked"),[WalkPoint54](){return WalkPoint54(7,614,165,false,false,2.);});
Aim54(85.91f,{65.,623.,108.});
Key(86.08f,EKeys::E);
At(86.93f,[this](){Walker->SetLook(0.f,-5.f);});
Key(87.06f,EKeys::W,2.1f);
Check39(89.39f,TEXT("lease_gate_blocked"),[WalkPoint54](){return WalkPoint54(292,614,165,true,false,2.);});
Aim54(89.51f,{333.,616.,96.});
Key(89.71f,EKeys::E);
Check39(90.56f,TEXT("lease_gate_open"),[WalkPoint54](){return WalkPoint54(292,614,165,true,true,2.);});
At(90.69f,[this](){Walker->SetLook(0.f,-5.f);});
Key(90.83f,EKeys::W,3.08f);
Check39(94.12f,TEXT("lease_cross_court"),[WalkPoint54](){return WalkPoint54(920,614,151,true,true,14.);});
Key(94.23f,EKeys::A,5.06f);
Check39(99.62f,TEXT("lease_approach"),[WalkPoint54](){
    return WalkPoint54(920,Vectra::FGarageRoute49::CenterY,151,true,true,14.);
});
// Preserve the same audio window from the last straight to the return.
ReadbackDelay+=21.f;
const bool Listen49=FParse::Param(FCommandLine::Get(),TEXT("VectraListen49"));
if(Listen49) At(78.81f,[this](){ UAudioMixerBlueprintLibrary::StartRecordingOutput(this,20.f); });
Key(79.29f,EKeys::W,2.95f);
ReadbackDelay+=6.26f;
Check39(76.5f,TEXT("front_door_to_garage"),[this,&Sim](){
    const FVector P=Walker->GetActorLocation()-Office->GetActorLocation();
    return bAtGarage44 && GarageSpace44 && Walker->bGarage44 && Sim.Cash()==598 &&
        P.X>1480. && P.X<1560. && FMath::Abs(P.Y-Vectra::FGarageRoute49::CenterY)<20. && PlayerOwner->GetViewTarget()==Walker.Get();
});
Key(76.92f,EKeys::S,2.95f);
Key(80.21f,EKeys::D,5.06f);
ReadbackDelay+=2.82f;
Key(82.83f,EKeys::S,3.6f);
ReadbackDelay+=8.75f;
Check39(78.18f,TEXT("return_to_front_door"),[this,&Sim](){
    const FVector P=Walker->GetActorLocation()-Office->GetActorLocation();
    return !bAtGarage44 && !Walker->bGarage44 && GarageSpace44 && Sim.Cash()==598 &&
           View==EView::Walk && PlayerOwner->GetViewTarget()==Walker.Get() && Court.GateOpen() && bPatioOpen &&
           P.X>120. && P.X<245. && P.Y>590. && P.Y<646. && FMath::Abs(PlayerOwner->GetControlRotation().Yaw)<1.;
});
if(Listen49) At(78.29f,[this](){
    UAudioMixerBlueprintLibrary::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("Listen49"),FString());
});
// Optional isolated audio pass on an approved, expanded editing card.
// Replace only the in-memory fixture after the normal walk, when no QA
// slot is selected. The original courier/return route resumes afterwards.
if(FParse::Param(FCommandLine::Get(),TEXT("VectraSam54")))
{
    using FMix54=UAudioMixerBlueprintLibrary;
    Check39(78.62f,TEXT("sam_customer"),[this,&Sim](){
        if(ActiveSlot!=INDEX_NONE || FMix54::GetAudioDeviceRenderMode(this)!=EAudioDeviceRenderMode::NonRealtime)
            return false;
        auto Employee54=FCompanySimulation::NewCompany(true);
        auto& S54=Employee54;
        if(!S54.Offer(2,0,false,S54.Revision()) || !S54.SetCapacity(true,S54.Revision())) return false;
        for(int Index54=0;Index54<S54.JobCount();++Index54)
        {
            if(Index54 && !S54.BeginNextOrder(S54.Revision())) return false;
            if(!S54.BuyKit(S54.Revision())) return false;
            S54.Advance(16.f);
            if(!S54.Unpack(S54.Revision()) || !S54.TakeKit(S54.Revision()) || !S54.SetDown(S54.Revision())) return false;
            for(int Part54=0;Part54<S54.Required(MemoryItem)+3;++Part54)
                if(!S54.FitNext(S54.Revision())) return false;
            if(!S54.StartBenchmark(S54.Revision())) return false;
            S54.Advance(13.f);
            if(!S54.SetCraft(Craft::All,S54.Revision()) || !S54.LiftCard(S54.Revision()) ||
               !S54.PackCard(S54.Revision()) || !S54.PrintLabel(S54.Revision()) || !S54.TakeLabel(S54.Revision()) ||
               !S54.ApplyLabel(S54.Revision()) || !S54.TakeParcel(S54.Revision()) ||
               !S54.StageBox(S54.Revision()) || !S54.SchedulePickup(S54.Revision())) return false;
            S54.Advance(131.f);
        }
        if(!S54.Buy43(1,S54.Revision()) || !S54.Lease44(S54.Revision()) || !S54.Hire44(S54.Revision())) return false;
        S54.Advance(float(90.-std::fmod(S54.ElapsedSeconds(),90.)));
        if(!Sim.Restore(S54.Snapshot()) || !Sim.Team44().Hired || FSamHistory54(Sim).First!=0 ||
            !Sim.PriorityMet(0) || Sim.ApprovalFor47(0).GB!=8) return false;
        GarageAudio49.Reset();
        GarageAudio49.Shift.JustHired=true;
        bRouteAudio=true;
        FMix54::StartRecordingOutput(this,8.f);
        Walker->SetActorLocation(AWorkshopPawn::GarageOrigin44()+FVector(244.,-217.,84.));
        Walker->SetLook(-146.,-16.);
        return true;
    });
    const auto Jaw54=MakeShared<double>(0.);
    for(int I54=0;I54<22;++I54)
        At(79.05f+.09f*I54,[this,Jaw54](){
            if(!GarageSpace44) return;
            for(auto* Piece54:GarageSpace44->GetComponentsByTag(USceneComponent::StaticClass(),TEXT("SamMouth54")))
                *Jaw54=FMath::Max(*Jaw54,double(CastChecked<USceneComponent>(Piece54)->GetRelativeScale3D().Z));
        });
    Shot(80.02f,TEXT("RememberSam54.png"));
    Check39(81.34f,TEXT("sam_voice"),[this,Jaw54](){
        UE_LOG(LogTemp,Display,TEXT("SAM54 jawPeak=%.3f"),*Jaw54);
        return bAtGarage44 && GarageReply48.Contains(TEXT("8 GB")) && Speaking54() &&
           LineKey54==TEXT("SamHire") && (bReducedMotion || *Jaw54>1.02);
    });
    Key(83.35f,EKeys::E);
    Check39(83.85f,TEXT("sam_reply"),[this](){
        return Speaking54() && LineKey54==TEXT("SamEmpty") && GarageReply48.Contains(TEXT("kits"));
    });
    Key(84.79f,EKeys::Tab);
    Check39(85.14f,TEXT("sam_interrupt"),[this](){
        return GaragePreview45!=INDEX_NONE && !Speaking54() && LineKey54.IsEmpty();
    });
    Key(85.24f,EKeys::Escape);
    At(85.52f,[this](){
        FMix54::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("Sam54"),FString());
        bRouteAudio=false;
    });
    Look(85.62f,190.,610.,0.f,-5.f);
    ReadbackDelay+=7.52f;
}
#include "ReturnsPlayback45.inl"
