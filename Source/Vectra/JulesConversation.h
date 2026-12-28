#pragma once

#include "CoreMinimal.h"
#include "LateShift47.h"
#include "WorldClock.h"

namespace Vectra::Jules
{
    inline bool IsRecording(int Clip) { return Clip>=91 && Clip<=94; }

    // Archive playback is historical. Questions are answered as of *now*,
    // even when the player was listening to an earlier request or refusal.
    enum class EChapter : uint8 { Request, Miss, Delivery, OnAir };
    struct FConversation
    {
        EChapter Chapter=EChapter::Request;
        int Job=-1;
        double Air=-1.;
        uint8 Bit(int Question) const
        {
            return Question==0 || Question==1 ? uint8(1u<<(int(Chapter)*2+Question)) : 0;
        }
        const TCHAR* Ask(int Question) const
        {
            switch(Chapter)
            {
            case EChapter::Miss: return Question ? TEXT("Can we try again?") : TEXT("What came through?");
            case EChapter::Delivery: return Question ? TEXT("When can I tune in?") : TEXT("How did it sound?");
            case EChapter::OnAir: return Question ? TEXT("Who got in touch?") : TEXT("How was the show?");
            default: return Question ? TEXT("Why the open mic?") : TEXT("How quiet is quiet?");
            }
        }
    };

    inline FConversation Recall(const FCompanySimulation& Sim)
    {
        const double Air=LateShift47::FirstAir(Sim.JulesApprovedAt47(),StartMinute,SecondsPerMinute);
        for(int I=Sim.ApprovedCount()-1;I>0;--I)
            if(Sim.Foundry().Cards[I].Buyer==FEdition::Jules47)
            {
                if(!Sim.JulesHit47(I)) return {EChapter::Miss,I};
                return {Air>=0. && Sim.ElapsedSeconds()>=Air+9.35 ? EChapter::OnAir : EChapter::Delivery,I,Air};
            }
        return {};
    }

    // Match the same signed order and topic state as the full text below.
    // Keep variable facts (day, buyer and exact RPM) out of fixed audio.
    inline const TCHAR* VoiceKey54(const FCompanySimulation& Sim,const FConversation& Talk,
                                    int Q,uint8 Topics,bool Again,bool Direct=false)
    {
        if(!Talk.Bit(Q)) return nullptr;
        if(Talk.Chapter==EChapter::Request)
        {
            if(Q) return Again ? TEXT("JClock") : TEXT("JMic");
            const int Draft=Sim.JulesJob47(),Target=Draft>0 ? Draft : Sim.MailOfferJob47();
            if(Target<=0 || Target>=Sim.JobCount() || (Draft<0 && !Sim.JulesAvailable47())) return TEXT("JFree");
            return Again ? TEXT("JAgain") : TEXT("JLimits");
        }
        const int I=Talk.Job;
        if(I<0 || I>=Sim.ApprovedCount()) return nullptr;
        if(Talk.Chapter==EChapter::Miss)
        {
            if(Q) return Sim.JulesJob47()>I ? TEXT("JNew") : Sim.JulesAvailable47() ? TEXT("JTry") : TEXT("JLater");
            const int Speed=Sim.Foundry().Cards[I].RPM;
            return Speed<=0 ? TEXT("JMissing") : Speed<Sim.JulesLimit47(I) ? TEXT("JWarm") : TEXT("JWhine");
        }
        if(Talk.Chapter==EChapter::Delivery)
            return Q ? TEXT("JShow") : Again || Direct ? TEXT("JStill") : (Topics&2) ? TEXT("JRemember") : TEXT("JTick");
        if(!Q) return Again || Direct ? TEXT("JArchive") : (Topics&2) ? TEXT("JStory") : TEXT("JOn");
        if(Sim.ApprovedCount()>I+1 && Sim.RadioReferral47(I+1,Sim.Foundry().Cards[I+1].Buyer)) return TEXT("JSmall");
        return Sim.JulesLead47(2) ? (Sim.JulesLead47(3) ? TEXT("JLead") : TEXT("JEditor")) :
            Sim.JulesLead47(3) ? TEXT("JCinema") : TEXT("JHistory");
    }

    // A lab style can change wording only. All figures and relationship
    // branches come from the signed order and the saved conversation bits.
    inline FString Answer(const FCompanySimulation& Sim,const FConversation& Talk,
                          int Q,uint8 Topics,bool Again,bool Direct=false)
    {
        if(!Talk.Bit(Q)) return {};
        const bool MicStory=(Topics&2)!=0;
        if(Talk.Chapter==EChapter::Request)
        {
            if(Q) return Again ? TEXT("The clock's still there. I want the room on tape, just without that little fan.")
                : TEXT("I leave the mic open between songs. You used to hear the clock. Now all I hear is the fan.");
            const int Draft=Sim.JulesJob47();
            const int Target=Draft>0 ? Draft : Sim.MailOfferJob47();
            if(Target<=0 || Target>=Sim.JobCount() || (Draft<0 && !Sim.JulesAvailable47()))
                return TEXT("Check my brief in Mail when you've got an open order. The fan limit depends on the card.");
            if(Again) return FString::Printf(TEXT("Same test. Stable and Quiet, then finish below %d RPM. The last reading counts too."),Sim.JulesLimit47(Target));
            return FString::Printf(TEXT("Open my brief in PC Mail. I need Stable, Quiet and a finish below %d RPM in Relay."),Sim.JulesLimit47(Target));
        }
        const int I=Talk.Job;
        const int RPM=Sim.Foundry().Cards[I].RPM;
        if(Talk.Chapter==EChapter::Miss)
        {
            if(Q)
            {
                if(Sim.JulesJob47()>I) return TEXT("I've got your new order here. Let's check the full run before we try the mic again.");
                if(Sim.JulesAvailable47()) return TEXT("Yes. Open my note in PC Mail. Try a better cooler, then check Quiet and the finish speed.");
                return TEXT("No new order right now. Keep an eye on Mail. I'll manage with the mic in the next room.");
            }
            if(RPM<=0) return TEXT("There's no final fan reading on the slip. I can't clear the studio mic without one.");
            if(RPM<Sim.JulesLimit47(I))
                return FString::Printf(TEXT("%d RPM at the end was low enough. I need Stable and Quiet across the test too."),RPM);
            return FString::Printf(TEXT("%s %d RPM. The mic needs less than %d."),Again || Direct ?
                TEXT("I checked the slip again.") : TEXT("A whine under my voice."),RPM,Sim.JulesLimit47(I));
        }
        if(Talk.Chapter==EChapter::Delivery)
        {
            if(Q) return FString::Printf(TEXT("Preset 2, day %d. First break at 18:00, then 20:00 and 22:00. I'll give you a shout."),WorldTime(Talk.Air).Day);
            return FString::Printf(TEXT("%s %d RPM on the slip. I can leave the mic open again."),
                Again || Direct ? TEXT("Still quiet.") : MicStory ? TEXT("Remember that clock?") :
                (Topics&12) ? TEXT("You fixed it.") : TEXT("I heard the clock tick!"),RPM);
        }
        if(!Q) return Again || Direct ? TEXT("Your spot is in the call archive. Play the Night Drive clip whenever you want.")
            : MicStory ? TEXT("That clock we talked about made it on air. I let it tick twice before I thanked you.")
            : TEXT("I let the room go quiet. Then I thanked you on air. You can replay the spot here.");
        if(Sim.ApprovedCount()>I+1 && Sim.RadioReferral47(I+1,Sim.Foundry().Cards[I+1].Buyer))
            return FString::Printf(TEXT("%s got a card from you after my introduction. Small world, isn't it?"),
                UTF8_TO_TCHAR(FEdition::Contact(Sim.Foundry().Cards[I+1].Buyer)));
        if(Sim.JulesLead47(2) && Sim.JulesLead47(3)) return TEXT("Sam edits for us. Hana wants quiet movie nights. Both sent you a note in PC Mail.");
        if(Sim.JulesLead47(2)) return TEXT("Sam's editing rig needs more memory. There's still a note in Mail.");
        if(Sim.JulesLead47(3)) return TEXT("Hana's looking for a quiet movie PC. Her note is still in Mail.");
        return TEXT("Sam and Hana asked about your work. Check your order history for what happened next.");
    }
}
