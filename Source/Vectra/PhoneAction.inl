// New pages consume input only after opening. A number and Enter on one
// frame cannot send a reply, place an order or confirm a payment.
if (StartTab!=PhoneTab) Trigger=false;
else
{
    const int32 Scroll=PhoneStep ? PhoneStep : Step ? Step :
        int32(HitPhoneKey(EKeys::Right) || HitPhoneKey(EKeys::D)) -
        int32(HitPhoneKey(EKeys::Left) || HitPhoneKey(EKeys::A));
    if(PhoneTab==1 && Inbox47.Count && SwitchCalls47)
    {
        Phone3D.Calls=!Phone3D.Calls;
        Phone3D.CallPlaying=0;
        PhoneFeedbackUntil=-1.;
        if(!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiPhoneTab);
    }
    else if(PhoneTab==1 && Phone3D.Calls && Inbox47.Count)
    {
        // Keep left/right and wheel browsing. Both questions are also
        // reachable by clicking their rows on the physical phone.
        const int Related54=Vectra::LateShift47::Related54(Inbox47,Phone3D.SelectedCall);
        const bool PlayRelated54=Related54 && (Follow54 || HitPhoneKey(EKeys::Down));
        if(PlayRelated54)
        {
            Phone3D.SelectedCall=Related54;
            Phone3D.CallPlaying=0;
            Trigger=true;
        }
        if(Phone3D.JulesPage && Phone3D.JulesPage==Phone3D.SelectedCall)
        {
            if(HitPhoneKey(EKeys::Up)) AskJules=0;
            else if(HitPhoneKey(EKeys::Down)) AskJules=1;
        }
        if(AskJules!=INDEX_NONE && Phone3D.JulesPage && Phone3D.JulesPage==Phone3D.SelectedCall)
        {
            const auto Talk=Vectra::Jules::Recall(Sim);
            const uint8 Topic=Talk.Bit(AskJules);
            const uint8 Before=JulesTopics;
            Phone3D.CallPlaying=0;
            if(Phone3D.Incoming==Phone3D.SelectedCall) Phone3D.Incoming=0;
            Phone3D.JulesAnswer=AskJules;
            Phone3D.JulesRepeat=(Before&Topic)!=0;
            // Keep a response stable if a broadcast starts while it's being
            // read. Only a new question can change the selected reply.
            bool Direct=false;
#if !UE_BUILD_SHIPPING
            Direct=bAutomated && FParse::Param(FCommandLine::Get(),TEXT("JulesDirect52"));
#endif
            Phone3D.JulesTopic=Topic;
            Phone3D.JulesLine=Vectra::Jules::Answer(Sim,Talk,AskJules,Before,Phone3D.JulesRepeat,Direct);
            PhoneFeedbackUntil=-1.;
            JulesTopics|=Topic;
            Hush54();
            if(Before!=JulesTopics && !SaveProgress(true)) JulesTopics=Before;
            else if(!bMuted && JulesBehavior.HasMic())
            {
                const TCHAR* Take54=Vectra::Jules::VoiceKey54(Sim,Talk,AskJules,Before,Phone3D.JulesRepeat,Direct);
                if(!Speak54(Take54)) Vectra::PlayStudioCue(GetWorld(),Vectra::UiConfirm);
            }
        }
        else if(Scroll && !PlayRelated54)
        {
            // A broadcast can arrive while the player is reading a reply.
            // Preserve its notification, but do not let the deferred alert
            // replace the page selected by this keypress on the next frame.
            if(Phone3D.JulesAnswer>=0 && NewCalls47)
            {
                for(int32 I=0;I<Inbox47.Count;++I)
                {
                    const int32 Clip=Inbox47.Items[I];
                    if(NewCalls47 & (1u << (Clip-91)))
                    {
                        Phone3D.Incoming=Clip;
                        break;
                    }
                }
                Phone3D.HeardOffers|=Inbox47.Mask;
            }
            int32 CurrentIndex=0;
            for(int32 I=0;I<Inbox47.Count;++I) if(Inbox47.Items[I]==Phone3D.SelectedCall) CurrentIndex=I;
            Phone3D.SelectedCall=Inbox47.Items[(CurrentIndex+Scroll+Inbox47.Count)%Inbox47.Count];
            Phone3D.CallPlaying=0;
            PhoneFeedbackUntil=-1.;
        }
        else if(Trigger)
        {
            Hush54();
            Phone3D.JulesAnswer=-1;
            Phone3D.JulesLine.Reset();
            const int32 Clip=Phone3D.SelectedCall;
            if(Phone3D.Incoming==Clip) Phone3D.Incoming=0;
            const auto* Take=Vectra::StudioMaster(*FString::Printf(TEXT("Report%d"),Clip));
            if(Phone3D.CallPlaying) Phone3D.CallPlaying=0;
            else if(!Take) Feedback(TEXT("Transcript only"));
            else if(bMuted || Vectra::DialogueGain54(GetWorld())<=0.f) Feedback(TEXT("Phone audio muted"));
            else
            {
                Phone3D.CallPlaying=Clip;
                Phone3D.CallLength=double(Take->Num())/48000.;
                Phone3D.CallStarted=WorldNow;
                MixRadio();
            }
        }
    }
    else if (PhoneTab==1 && EliActive && !EliReply36)
    {
        if (Scroll) Phone3D.ReplyPick=1-Phone3D.ReplyPick;
        if (Trigger)
        {
            EliReply36=uint8(Phone3D.ReplyPick+1);
            if (SaveProgress(true) && !bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiConfirm);
        }
    }
    else if (PhoneTab==6 && (ToggleGuidance || HitPhoneKey(EKeys::T)))
    {
        bGuided36=!bGuided36;
        if (SaveProgress(true) && !bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiConfirm);
    }
    else if (PhoneTab==7)
    {
        Phone3D.CalendarOffset=Trigger ? 0 : FMath::Clamp(Phone3D.CalendarOffset+Scroll,0,6);
    }
    else if (PhoneTab==8)
    {
        const int32 Last=FMath::Max(0,Ledger36.Count-Vectra::PhoneLayout::VisibleEntries);
        Phone3D.LedgerOffset=Trigger ? 0 : FMath::Clamp(Phone3D.LedgerOffset+Scroll,0,Last);
    }
    else if (PhoneTab==9)
    {
        if (HitPhoneKey(EKeys::R)) Phone3D.BillPick=0;
        else if (HitPhoneKey(EKeys::U)) Phone3D.BillPick=1;
        else if (Scroll) Phone3D.BillPick=Phone3D.BillPick<0 ? int32(Scroll<0) : 1-Phone3D.BillPick;
        else if (Trigger && Phone3D.BillPick>=0)
        {
            const bool IsRent=Phone3D.BillPick==0;
            const int32 Due=IsRent ? Ledger36.Rent(WalkTime.Day) : Ledger36.Utilities(WalkTime.Day);
            if (Due<=0) Feedback(TEXT("Already covered"));
            else if (Due>Sim.GroceryBudget()) Feedback(TEXT("Insufficient funds"));
            else if (PayHome36(IsRent))
            {
                Feedback(IsRent ? TEXT("Rent paid") : TEXT("Utilities paid"));
                if (!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiPaid);
            }
            else Feedback(TEXT("Payment unavailable"));
            Phone3D.BillPick=-1;
        }
    }
}
