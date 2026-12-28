#pragma once
#include "CompanySimulation.h"

namespace Vectra
{
    // A referral or pending shipment isn't a sale. Use the same approved
    // edition as the display wall, even if the current company was renamed.
    struct FSamHistory54
    {
        static constexpr int Buyer=2;
        int First=-1,Last=-1,Orders=0;
        bool Referred=false;
        explicit FSamHistory54(const FCompanySimulation& Company)
        {
            for(int I=0;I<Company.ApprovedCount();++I)
            {
                if(Company.JulesHit47(I)) Referred=true;
                if(Company.Foundry().Cards[I].Buyer!=Buyer) continue;
                if(First<0) First=I;
                Last=I;
                ++Orders;
            }
        }
        bool Customer() const {return First>=0;}
    };

    // Reactions are local to this HUD. No save fields, payment actions,
    // delayed timers or backfill of announcements when a company loads.
    struct FSamShift54
    {
        bool JustHired=false,AfterHours=false,Remembered=false;
        int Previous=-1;
        double LastSeen=-1.,Earliest=0.;
        enum class ERemark { None, Introduction, Pass, Late };

        ERemark Observe(double Now,int Stage,bool Present,bool Available,bool Late)
        {
            const bool Witnessed=Previous==FLine45::Testing && Stage==FLine45::Tested &&
                LastSeen>=0. && Now>=LastSeen && Now-LastSeen<.3;
            Previous=Present ? Stage : -1;
            LastSeen=Present ? Now : -1.;
            if(!Present || !Available || Now<Earliest) return ERemark::None;
            if(JustHired && Stage==FLine45::Idle) return ERemark::Introduction;
            if(Witnessed) return ERemark::Pass;
            if(!AfterHours && Late && Stage==FLine45::Idle) return ERemark::Late;
            return ERemark::None;
        }
        void Replied(double Now,ERemark What=ERemark::None)
        {
            JustHired=false;
            AfterHours|=What==ERemark::Late;
            Remembered|=What==ERemark::Introduction;
            Earliest=Now+(What==ERemark::None ? 12. : 45.);
        }
    };
}
