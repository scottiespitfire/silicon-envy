#pragma once
#include <cmath>
#include <cstdint>
#include <climits>

namespace Vectra
{
    // One garage line. The company checks its revision and applies the change
    // in Net() atomically. Elapsed time alone never moves money or signs a sale.
    struct FLine45
    {
        struct FContext
        {
            bool Leased=false;
            int Cap=1, Research=0;
            bool Sam=false;
            int Equipment=0;
            double Now=0.;
            int Budget=0;
        };
        enum EAction { Buy, Sell, Start, Assemble, Test, Delegate, Ship, Collect };
        enum EStage { Idle, Ready, Assembling, Built, Testing, Tested, Shipping, Delivered };
        static constexpr int Material=105, Wage=12, MaxRounds=10000, BuyerCount=4;
        static constexpr int Bytes=4+8+12+16;

        std::int32_t Active=-1;
        std::uint8_t Stock=0, Done=0, Phase=Idle, Auto=0, Design=0, Tools=0;
        // One released revision per company. Preserve exactly where its first
        // allocation fell, including a release halfway through a round.
        std::uint8_t Proven=0, PriorDone=0;
        std::uint16_t Rounds=0, PriorRounds=0, Assisted[BuyerCount]{};
        double Started=-1., PaidAt=-1.;
        bool operator==(const FLine45&) const = default;

        static constexpr int Qty(int I) {return I>=0 && I<BuyerCount ? 1<<I : 0;}
        static constexpr const char* Buyer(int I)
        {
            constexpr const char* Names[]={"Pine Repair","Cecil Tutors","Canal Arcade","Meadow Film"};
            return Qty(I) ? Names[I] : "";
        }
        static constexpr int UnitPrice(int I,int Research)
        {
            if(!Qty(I) || Research<0 || Research>3) return 0;
            constexpr int Prices[]={149,157,152,146};
            // Every proof adds $4 per card. The matching workload pays another
            // $16 per lot for power savings, cool cabinets or render throughput.
            return Prices[I]+(Research ? 4+(Research==I ? 16/Qty(I) : 0) : 0);
        }
        static constexpr int AssemblySeconds(int I,int Equipment)
        {
            return Qty(I) ? 6+Qty(I)*(6-2*int((Equipment&1)!=0)-2*int((Equipment&4)!=0)) : 0;
        }
        static constexpr int TestSeconds(int I,int Equipment)
        {
            return Qty(I) ? 5+Qty(I)*((Equipment&2) ? 2 : 4) : 0;
        }
        static constexpr int ShipSeconds(int I) {return Qty(I) ? 3+Qty(I) : 0;}
        int AssemblySeconds() const {return AssemblySeconds(Active,Tools);}
        int TestSeconds() const {return TestSeconds(Active,Tools);}
        int ShipSeconds() const {return ShipSeconds(Active);}
        int Sale() const {return Qty(Active)*UnitPrice(Active,Design);}
        int Stage(double Now) const
        {
            if(Phase==Assembling)
            {
                if(Now<Started+AssemblySeconds()) return Assembling;
                if(!Auto) return Built;
                return Now<Started+AssemblySeconds()+TestSeconds() ? Testing : Tested;
            }
            if(Phase==Testing) return Now<Started+TestSeconds() ? Testing : Tested;
            if(Phase==Shipping) return Now<Started+ShipSeconds() ? Shipping : Delivered;
            return Phase;
        }
        double Left(double Now) const
        {
            switch(Stage(Now))
            {
            case Assembling: return Started+AssemblySeconds()-Now;
            case Testing: return Started+(Auto ? AssemblySeconds() : 0)+TestSeconds()-Now;
            case Shipping: return Started+ShipSeconds()-Now;
            default: return 0.;
            }
        }

        // Qty(I) also happens to be the buyer's single bit in the round.
        // Derive every dollar from bounded unit counts, never a mutable cash total.
        int Sold(int I) const {return Qty(I) ? Rounds+int((Done&Qty(I))!=0) : 0;}
        int Orders() const
        {
            int Total=0;
            for(int I=0;I<BuyerCount;++I) Total+=Sold(I);
            return Total;
        }
        int Units() const {return 15*Rounds+Done;}
        int ReceiptsFor(int I) const
        {
            const int Earlier=PriorRounds+int((PriorDone&Qty(I))!=0);
            return Qty(I)*(Earlier*UnitPrice(I,0)+(Sold(I)-Earlier)*UnitPrice(I,Proven));
        }
        int WagesFor(int I) const {return Qty(I) ? Assisted[I]*Qty(I)*Wage : 0;}
        int ProfitFor(int I) const {return ReceiptsFor(I)-Sold(I)*Qty(I)*Material-WagesFor(I);}
        int Revenue() const
        {
            int Total=0;
            for(int I=0;I<BuyerCount;++I) Total+=ReceiptsFor(I);
            return Total;
        }
        int Costs() const {return Units()*Material;}
        int InProgress() const {return (Stock+Qty(Active))*Material;}
        int Wages() const
        {
            int Total=Auto ? Qty(Active)*Wage : 0;
            for(int I=0;I<BuyerCount;++I) Total+=WagesFor(I);
            return Total;
        }
        int Net() const {return Revenue()-Costs()-InProgress()-Wages();}

        bool Valid(const FContext& C) const
        {
            if(!std::isfinite(C.Now) || C.Now<0. || C.Research<0 || C.Research>3 ||
               C.Equipment<0 || C.Equipment>7 || (C.Cap!=1 && C.Cap!=2 && C.Cap!=4 && C.Cap!=8) ||
               Stock>C.Cap || Qty(Active)>C.Cap || (Tools&~C.Equipment) ||
               (Proven && Proven!=C.Research) || (!C.Sam && Wages()) ||
               (!C.Leased && !(*this==FLine45{}))) return false;
            for(int I=0;I<BuyerCount;++I) if(Sold(I) && Qty(I)>C.Cap) return false;
            return Canonical() && PaidAt<=C.Now && Started<=C.Now;
        }
        // A service deadline or a thirsty plant can change the company revision
        // between two clicks. Keep the quote only if the entire line and all
        // commercial terms still match. Elapsed time may not cross a phase.
        bool SameOffer45(const FLine45& Quoted,const FContext& Then,const FContext& Now,
                         int BuyerAtQuote,int Selected,int UnitsAtQuote,int Units) const
        {
            return *this==Quoted && BuyerAtQuote==Selected && UnitsAtQuote==Units &&
                Then.Leased==Now.Leased && Then.Cap==Now.Cap && Then.Research==Now.Research &&
                Then.Sam==Now.Sam && Then.Equipment==Now.Equipment && Then.Budget==Now.Budget &&
                Stage(Then.Now)==Stage(Now.Now);
        }
        bool Can(int Action,int Arg,const FContext& C) const
        {
            auto Copy=*this;
            return Copy.Act(Action,Arg,C);
        }
        bool Act(int Action,int Arg,const FContext& C)
        {
            if(!C.Leased || C.Budget<0 || !Valid(C) || (Action>Start && Arg!=0)) return false;
            auto Next=*this;
            if(!Next.Apply(Action,Arg,C) || !Next.Valid(C)) return false;
            const int Delta=Next.Net()-Net();
            if(Delta < -C.Budget || Delta>INT_MAX-C.Budget) return false;
            *this=Next;
            return true;
        }
        template<class A> bool Fields(A& Ar)
        {
            auto L=*this;
            Ar<<L.Active<<L.Stock<<L.Done<<L.Phase<<L.Auto<<L.Design<<L.Tools<<L.Proven<<L.PriorDone;
            Ar<<L.Rounds<<L.PriorRounds;
            for(auto& QtyPaid:L.Assisted) Ar<<QtyPaid;
            Ar<<L.Started<<L.PaidAt;
            if(Ar.IsError() || !L.Canonical()) return false;
            *this=L;
            return true;
        }

    private:
        bool Canonical() const
        {
            if(Active< -1 || Active>=BuyerCount || Stock>8 || Done>=15 || (Done&Qty(Active)) ||
               Auto>1 || Design>3 || Proven>3 || Tools>7 || Rounds>MaxRounds ||
               (Rounds==MaxRounds && (Done || Active!=-1)) ||
               !std::isfinite(Started) || !std::isfinite(PaidAt)) return false;
            if(!Proven && (PriorRounds || PriorDone)) return false;
            if(PriorRounds>Rounds || PriorDone>=15 ||
               (PriorRounds==Rounds && (PriorDone&~Done)) ||
               (Proven && Active==-1 && PriorRounds==Rounds && PriorDone==Done)) return false;
            double Minimum=0.;
            for(int I=0;I<BuyerCount;++I)
            {
                if(Assisted[I]>Sold(I)) return false;
                Minimum+=Sold(I)*(AssemblySeconds(I,7)+TestSeconds(I,7)+ShipSeconds(I));
            }
            if(Orders() ? PaidAt<Minimum : PaidAt!=-1.) return false;
            if(Active<0) return Phase==Idle && !Auto && !Design && !Tools && Started==-1.;
            if(Design!=Proven || Started<0. || Started+1.<=Started) return false;
            double Earliest=PaidAt<0. ? 0. : PaidAt;
            switch(Phase)
            {
            case Ready: if(Auto) return false; break;
            case Assembling: break;
            case Testing: if(Auto) return false; Earliest+=AssemblySeconds(); break;
            case Shipping: Earliest+=AssemblySeconds()+TestSeconds(); break;
            default: return false;
            }
            return Started>=Earliest;
        }

        bool Apply(int Action,int Arg,const FContext& C)
        {
            const int At=Stage(C.Now);
            switch(Action)
            {
            case Buy:
                if(Arg<1 || Arg>C.Cap-Stock || Rounds>=MaxRounds) return false;
                Stock=std::uint8_t(Stock+Arg);
                return true;
            case Sell:
                if(Arg<1 || Arg>Stock) return false;
                Stock=std::uint8_t(Stock-Arg);
                return true;
            case Start:
                if(At!=Idle || !Qty(Arg) || (Done&Qty(Arg)) || Stock<Qty(Arg) || Rounds>=MaxRounds) return false;
                Active=Arg;
                Stock=std::uint8_t(Stock-Qty(Arg));
                if(!Proven && C.Research)
                {
                    Proven=std::uint8_t(C.Research);
                    PriorRounds=Rounds;
                    PriorDone=Done;
                }
                Design=Proven;
                Tools=std::uint8_t(C.Equipment);
                Phase=Ready;
                break;
            case Delegate:
            case Assemble:
                if(At!=Ready || (Action==Delegate && !C.Sam)) return false;
                Auto=std::uint8_t(Action==Delegate);
                Phase=Assembling;
                break;
            case Test:
                if(At!=Built) return false;
                Phase=Testing;
                break;
            case Ship:
                if(At!=Tested) return false;
                Phase=Shipping;
                break;
            case Collect:
                if(At!=Delivered) return false;
                if(Auto) ++Assisted[Active];
                Done=std::uint8_t(Done|Qty(Active));
                if(Done==15) { ++Rounds; Done=0; }
                Active=-1;
                Auto=Design=Tools=0;
                Phase=Idle;
                PaidAt=C.Now;
                Started=-1.;
                return true;
            default: return false;
            }
            Started=C.Now;
            return true;
        }
    };
}
