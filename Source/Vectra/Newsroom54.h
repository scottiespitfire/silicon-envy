#pragma once
#include <cmath>

// Company facts come from signed work only. No persistent queue, random
// decisions per frame, or catch-up burst when returning from a long absence.
namespace Vectra::Newsroom54
{
    enum ESpot : int { First=107, Review, Garage, Recall, Memory, Interview, Jules, Pizza, Parts, End };
    inline constexpr int Pause=8640; // 180 ms at 48 kHz between interviewer and guest.
    inline bool IsCast(int Id) {return Id>=First && Id<End;}

    struct FHistory
    {
        double FirstApproval=-1., ReviewApproval=-1., LotPaid=-1., TributeEnd=-1.;
        bool Customer=false, Hired=false, Tested=false;
    };

    // Exact same edge as the broadcast scheduler. The first and repeat
    // airings follow the qualifying lot, including across midnight.
    inline double NextInterview(const FHistory& H,double Now,double SecondsPerSlot)
    {
        if(H.LotPaid<0. || !H.Customer || !H.Hired || !H.Tested) return -1.;
        const double Edition=SecondsPerSlot*6.;
        const double FirstTime=SecondsPerSlot*2.+Edition*(1.+std::ceil((H.LotPaid-SecondsPerSlot*2.)/Edition));
        const double Repeat=FirstTime+Edition*5.;
        return Now<FirstTime+SecondsPerSlot ? FirstTime : Now<Repeat+SecondsPerSlot ? Repeat : -1.;
    }

    // Anchor to a whole story. A new approval after the camera cut must
    // never start a report in the middle of a sentence.
    inline int Story(double Start,double Edition,int Slot,int BaseVoice,bool MemoryShort,const FHistory& H)
    {
        const auto Since=[&](double At){return At<0. || At>Start ? -1. : std::floor((Start-At)/Edition);};
        const int Cycle=int(std::fmod(std::floor(Start/Edition),60.));
        if(Slot==2)
        {
            const double Lot=Since(H.LotPaid), Air=Since(H.TributeEnd);
            if((Lot==1. || Lot==6.) && H.Customer && H.Hired && H.Tested) return Interview;
            if(Air==0. || Air==5.) return Jules;
            if(Lot==0.) return Garage;
            if(Since(H.FirstApproval)==0.) return First;
            if(Since(H.ReviewApproval)==1.) return Review;
        }
        if(Slot==1 && BaseVoice!=89 && BaseVoice!=90)
        {
            // Slot 3 introduces Kestrel. Slot 8 covers the dispute.
            // The later bulletin deals only with fictional demo stock.
            if(Cycle==10 || Cycle==46) return Recall;
            if(MemoryShort && (Cycle%12==5 || Cycle%12==11)) return Memory;
        }
        // Keep every original sponsor and both new spots on one rotation.
        if(Slot==5 && BaseVoice>=75 && BaseVoice<=82)
        {
            const int Spot=int(std::fmod(std::floor(Start/Edition/2.),10.));
            if(Spot==8) return Pizza;
            if(Spot==9) return Parts;
        }
        return 0;
    }
}
