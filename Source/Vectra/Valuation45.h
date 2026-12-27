#pragma once
#include "ArrivalLedger.h"

namespace Vectra
{
    // The saved chart tracks contract milestones, household purchases and
    // operating cash movements. It does not date every fee, grant or asset.
    // Keep those samples intact. Only the live quote uses today's balance sheet.
    struct FValuation45
    {
        int Equipment=0, Inventory=0, Forecast=0, Live=0;
        int First=0, Opening=0, High=0, Low=0, Recorded=0;
        int Floor=0, Ceiling=0, Step=10;
        double Begin=0., Now=0.;

        static int At(const FCompanySimulation& S,double When)
        {
            int I=S.ValueCount()-1;
            while(I>0 && S.ValueTimeAt(I)>When) --I;
            return I;
        }

        explicit FValuation45(const FCompanySimulation& S,double Window)
        {
            const auto Books=S.Statement();
            Equipment=Books.Equipment;
            Inventory=Books.InProgress;
            const bool OwnsKit=S.Kit()!=EKit::Empty && S.Dispatch()!=EDispatch::Collected;
            Forecast=S.CompanyValue()-S.Cash()-S.Equipment().Spent()-(OwnsKit ? S.PartsCost() : 0);
            Live=S.Cash()+Equipment+Inventory+Forecast;

            Now=S.ElapsedSeconds();
            Begin=Window>0. ? std::max(S.ValueTimeAt(0),Now-Window) : S.ValueTimeAt(0);
            First=At(S,Begin);
            Low=High=Opening=S.CompanyValueAt(First);
            for(int I=First+1; I<S.ValueCount(); ++I)
            {
                Low=std::min(Low,S.CompanyValueAt(I));
                High=std::max(High,S.CompanyValueAt(I));
            }
            Recorded=S.CompanyValueAt(S.ValueCount()-1);
            // Distinguish the actual range of saved points from the plot bounds.
            // A quiet hour may have just one sample and a very different live quote.
            const int Bottom=std::min(Low,Live), Top=std::max(High,Live);
            const int Spread=Top-Bottom;
            while(Spread>5*Step) Step*=10;
            if(Step>10) Step=Spread<=Step ? Step/5 : Spread<=Step*2 ? Step/2 : Step;
            Floor=Spread ? Bottom/Step*Step : std::max(0,Bottom-2*Step);
            Ceiling=Spread ? (Top+Step-1)/Step*Step : Top+2*Step;
        }

        int QuoteAt(const FCompanySimulation& S,double When) const
        {
            return When>=Now ? Live : S.CompanyValueAt(At(S,When));
        }

        // PairNet includes the factory and the older two-card contracts. Join
        // newest first to the phone's itemized account. If a row was compacted
        // or the statement no longer reaches it, show only its net movement.
        static const char* Activity(const FCompanySimulation& S,const FLedger36& Account,int I,int Day)
        {
            if(I<=0 || I>=S.ValueCount()) return nullptr;
            const int Delta=S.PairNetAt(I)-S.PairNetAt(I-1);
            if(!Delta) return nullptr;
            const char* Fallback=Delta>0 ? "Order credit" : "Production cost";
            if(!Account.Count || Account.Rows[0].Balance!=S.Cash()) return Fallback;
            int Event=S.ValueCount()-1;
            for(int Row=0; Row<Account.Count; ++Row)
            {
                const auto& Entry=Account.Rows[Row];
                if(Entry.Kind!=5 && Entry.Kind!=8 && Entry.Kind<22) continue;
                while(Event>I && S.PairNetAt(Event)==S.PairNetAt(Event-1)) --Event;
                if(S.PairNetAt(Event)-S.PairNetAt(Event-1)!=Entry.Delta) return Fallback;
                if(Event==I)
                {
                    if(Entry.Day!=Day || Entry.Kind<22 || Entry.Delta!=S.CompanyValueAt(I)-S.CompanyValueAt(I-1))
                        return Fallback;
                    return Entry.Label();
                }
                --Event;
            }
            return Fallback;
        }
    };
}
