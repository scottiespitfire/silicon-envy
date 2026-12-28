// Isolated TestStarter path after Eli's delivery, using the same archive,
// inputs and voice as the regular Night Drive route. No personal slots.
const bool VoiceOnly=FParse::Param(FCommandLine::Get(),TEXT("JulesVoiceOnly52"));
const bool Measure=FParse::Param(FCommandLine::Get(),TEXT("StudioWindow51"));
const bool Receipt53=!Measure && !VoiceOnly && FParse::Param(FCommandLine::Get(),TEXT("JulesReceipt53"));
const auto Before52=MakeShared<int32>(0);
const bool CastCheck54=FParse::Param(FCommandLine::Get(),TEXT("CastCheck54"));
if(CastCheck54)
{
    At(10.52f,[this](){UAudioMixerBlueprintLibrary::StartRecordingOutput(this,20.f);});
    At(14.98f,[this,Passed](){
        if(bDialogue54 || !LineKey54.IsEmpty()) {UE_LOG(LogTemp,Error,TEXT("CAST54 stale phone audio"));*Passed=false;}
    });
    At(19.35f,[this,Passed,Receipt53](){
        if(!bDialogue54 || !JulesBehavior.IsSpeaking() || LineKey54!=TEXT("JLead"))
        { UE_LOG(LogTemp,Error,TEXT("CAST54 live lead failed"));*Passed=false; }
        if(!Receipt53) UAudioMixerBlueprintLibrary::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("Jules54"),FString());
    });
    if(Receipt53)
    {
        // Check the Down key against Eli's actual earned pair. A scroll
        // must never win over the explicit play-related action.
        At(25.8f,[this](){
            Phone3D.CallPlaying=0;
            Phone3D.SelectedCall=95;
        });
        Key(26.1f,EKeys::Down);
        At(26.65f,[this,Passed](){
            const int Heard=Phone3D.CallPlaying;
            if((Heard!=96 && Heard!=106) || Heard!=Phone3D.SelectedCall || JulesBehavior.HasMic()) *Passed=false;
            UE_LOG(LogTemp,Display,TEXT("CAST54 follow=%d selected=%d"),Heard,Phone3D.SelectedCall);
            UAudioMixerBlueprintLibrary::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("Jules54"),FString());
        });
    }
    At(15.04f,[this,Passed](){
        if(Phone3D.CallPlaying) *Passed=false;
    });
}
At(2.72f,[this,&Sim,Before52,Passed,VoiceOnly](){
    *Before52=Sim.Cash();
    FJulesBehavior Second;
    if(!VoiceOnly) Second.Update(*this,true,true,GetWorld()->GetTimeSeconds());
    const bool Blocked=!Second.HasMic();
    Second.Reset();
    if(!Blocked || JulesTopics || !Phone3D.Calls || Phone3D.SelectedCall!=92 ||
        JulesBehavior.HasMic()==VoiceOnly || (!VoiceOnly && (!JulesBehavior.IsTreeActive() || JulesBehavior.IsSpeaking())))
    {
        UE_LOG(LogTemp,Error,TEXT("JULES52 reservation failed open=%d page=%d mic=%d tree=%d exclusive=%d"),
            Phone3D.Calls,Phone3D.SelectedCall,JulesBehavior.HasMic(),JulesBehavior.IsTreeActive(),Blocked);
        *Passed=false;
    }
});
Key(3.1f,EKeys::Enter);
At(5.1f,[this,Passed,VoiceOnly](){
    const bool Audible=IsValid(RadioChannel.Get()) && RadioChannel->IsPlaying();
    const bool Ok=Phone3D.CallPlaying==92 && Audible &&
        (VoiceOnly ? !JulesBehavior.HasMic() : JulesBehavior.IsTreeActive() && JulesBehavior.IsSpeaking());
    UE_LOG(LogTemp,Display,TEXT("JULES52 speech ok=%d voiceOnly=%d clip=%d playing=%d"),Ok,VoiceOnly,Phone3D.CallPlaying,Audible);
    if(!Ok) *Passed=false;
});
Shot(5.4f,TEXT("Jules52Speaking.png"));
At(9.52f,[this,Passed,VoiceOnly](){
    if(Phone3D.CallPlaying!=92 || (!VoiceOnly && !JulesBehavior.IsSpeaking())) *Passed=false;
});
if(!VoiceOnly && !Measure)
{
    Key(10.8f,EKeys::Down);
    At(11.24f,[this,Passed,&Sim,Before52](){
        if(JulesTopics!=2 || Phone3D.JulesAnswer!=1 || Phone3D.JulesRepeat || !JulesBehavior.IsTreeActive() ||
            (JulesBehavior.IsSpeaking()!=Vectra::Cast54::Available(TEXT("JMic"))) ||
            (bDialogue54 && LineKey54!=TEXT("JMic")) || Phone3D.CallPlaying || Sim.Cash()!=*Before52 || !JulesPortrait::Check())
        {
            UE_LOG(LogTemp,Error,TEXT("JULES52 first response failed topics=%d"),JulesTopics);
            *Passed=false;
        }
    });
    Shot(11.5f,TEXT("Jules52Story.png"));
    Key(12.9f,EKeys::Down);
    At(13.23f,[this,Passed](){if(!Phone3D.JulesRepeat || JulesTopics!=2) *Passed=false;});
    Key(13.6f,EKeys::Up);
    At(14.05f,[this,Passed,&Sim](){
        FCompanySave Record,Loaded;
        Record.State=Sim.Snapshot();
        Record.Work.JulesTopics=JulesTopics;
        if(Phone3D.JulesRepeat || JulesTopics!=3 ||
            LoadCompany(2,Loaded)!=ESaveStatus::Empty || !SaveCompany(2,Record) ||
            LoadCompany(2,Loaded)!=ESaveStatus::Valid || Loaded.State!=Record.State || Loaded.Work.JulesTopics!=3)
        {
            UE_LOG(LogTemp,Error,TEXT("JULES52 dialogue round trip failed"));
            *Passed=false;
        }
        else JulesTopics=Loaded.Work.JulesTopics;
    });
    Key(14.44f,EKeys::Right);
    At(14.85f,[this,Passed](){if(JulesBehavior.HasMic() || Phone3D.JulesPage || Phone3D.JulesAnswer>=0) *Passed=false;});
    Key(15.16f,EKeys::Left);
    At(15.55f,[this,&Sim,Passed,Before52,Deliver47](){
        if(!JulesBehavior.HasMic() || !JulesBehavior.IsTreeActive() || Sim.Cash()!=*Before52 || Sim.ApprovedCount()!=1 ||
            !Sim.DraftMail47(FEdition::Jules47,Sim.Revision()))
        {
            UE_LOG(LogTemp,Error,TEXT("JULES52 return from archive failed cash=%d approved=%d"),Sim.Cash(),Sim.ApprovedCount());
            *Passed=false;
            return;
        }
        const auto Pending=Sim;
        if(!Deliver47(false) || Jules::Recall(Sim).Chapter!=Jules::EChapter::Miss || Sim.JulesApprovedAt47()>=0. ||
            !Jules::Answer(Sim,Jules::Recall(Sim),0,JulesTopics,false).Contains(FString::FromInt(Sim.Foundry().Cards[1].RPM)) ||
            Sim.JulesLead47(2) || Sim.JulesLead47(3))
        {
            UE_LOG(LogTemp,Error,TEXT("JULES52 failed negative delivery"));
            *Passed=false;
        }
        Sim=Pending;
        if(!Deliver47(true)) { UE_LOG(LogTemp,Error,TEXT("JULES52 quiet sale failed")); *Passed=false; return; }
        const auto Reply=Jules::Recall(Sim);
        const auto Slip=Jules::Answer(Sim,Reply,0,JulesTopics,false);
        if(Reply.Chapter!=Jules::EChapter::Delivery || !Slip.Contains(TEXT("clock")) ||
            !Slip.Contains(FString::FromInt(Sim.Foundry().Cards[1].RPM)) || !Sim.JulesLead47(2) || !Sim.JulesLead47(3))
            *Passed=false;
        UE_LOG(LogTemp,Display,TEXT("JULES52 delivery rpm=%d chapter=%d"),Sim.Foundry().Cards[1].RPM,int(Reply.Chapter));
    });
    Key(16.06f,EKeys::Up);
    Shot(16.58f,TEXT("Jules52Receipt.png"));
    At(18.05f,[this,&Sim,Passed](){
        const auto Talk=Jules::Recall(Sim);
        if(JulesTopics!=19 || Talk.Air<0. || !Phone3D.JulesLine.Contains(FString::FromInt(Sim.Foundry().Cards[1].RPM)))
        { *Passed=false; return; }
        Sim.Advance(float(Talk.Air-Sim.ElapsedSeconds()+10.));
        const auto Recap=Jules::Recall(Sim);
        if(Recap.Chapter!=Jules::EChapter::OnAir || !Jules::Answer(Sim,Recap,1,JulesTopics,false).Contains(TEXT("Hana")))
            *Passed=false;
        bReducedMotion=true;
    });
    At(18.34f,[this,Passed](){if(!Phone3D.JulesLine.Contains(TEXT("RPM"))) *Passed=false;});
    Key(18.5f,EKeys::Down);
    Shot(19.1f,TEXT("Jules52Listeners.png"));
    At(20.4f,[this,Passed](){
        if(JulesTopics!=147 || !bPhoneOpen || !JulesBehavior.HasMic() || !Phone3D.JulesLine.Contains(TEXT("Hana"))) *Passed=false;
    });
    // The delivery selected clip 93. Visit the next listener while an on-air
    // alert is pending, then return to the receipt and listen to the clock.
    if(Receipt53)
    {
        Key(20.70f,EKeys::Right);
        At(21.16f,[this,Passed](){
            UE_LOG(LogTemp,Display,TEXT("JULES53 listener=%d alert=%d"),Phone3D.SelectedCall,Phone3D.Incoming);
            if(Phone3D.SelectedCall!=99 || Phone3D.Incoming!=91) *Passed=false;
        });
        Key(21.62f,EKeys::Left);
    }
    const float Play53=Receipt53 ? 22.1f : 20.72f;
    Key(Play53,EKeys::Enter);
    At(Play53+.41f,[this,Passed,Receipt53](){
        if(Receipt53) UE_LOG(LogTemp,Display,TEXT("JULES53 receipt playing=%d"),Phone3D.CallPlaying);
        if(!Phone3D.CallPlaying || (Receipt53 && Phone3D.CallPlaying!=93) || !JulesBehavior.IsSpeaking() || !IsValid(RadioChannel.Get()) || !RadioChannel->IsPlaying())
        {
            UE_LOG(LogTemp,Error,TEXT("JULES52 missing recording before interrupt"));
            *Passed=false;
        }
    });
}
const bool Interrupt52=!Measure && !VoiceOnly;
const float End52=Receipt53 ? 27.4f : Interrupt52 ? 21.43f : 11.1f;
Key(End52,Interrupt52 ? EKeys::F10 : EKeys::Q);
At(End52+.51f,[this,Passed,Interrupt52](){
    if(Interrupt52)
    {
        const bool Cleared=bSettings && !bDialogue54 && !Phone3D.JulesPage && Phone3D.JulesLine.IsEmpty() &&
            !Phone3D.Calls && !Phone3D.CallPlaying && !JulesBehavior.HasMic() && JulesTopics==147;
        UE_LOG(LogTemp,Display,TEXT("JULES52 settings interrupted=%d"),Cleared);
        if(!Cleared) *Passed=false;
    }
    if(*Passed && !bPhoneOpen && !JulesBehavior.HasMic() && !Phone3D.CallPlaying)
    {
        UE_LOG(LogTemp,Display,TEXT("VECTRA_JULES52_PASS topics=%d"),JulesTopics);
    }
    else { UE_LOG(LogTemp,Error,TEXT("JULES52 failed topics=%d open=%d"),JulesTopics,bPhoneOpen); }
    FPlatformMisc::RequestExit(false);
});
