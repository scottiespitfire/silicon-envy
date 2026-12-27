#pragma once
#include "CompanySimulation.h"

namespace Vectra
{
    // The simulation owns cash. This is a rolling statement of the actual
    // cash changes at commit, independent of the market valuation graph.
    struct FAccountLine36
    {
        int Delta=0, Balance=0, Day=0;
        std::uint8_t Kind=0;
        const char* Label() const
        {
            static constexpr const char* Names[]={"Opening balance","Parts order","Customer paid","Groceries","Home purchase","Company activity","Rent","Utilities","Contract credit","Test bench","Test PC","ESD mat","Driver set","Compound","Soldering kit","Hot air tool","Label printer",
                "Power stage","Warranty service","Line equipment","Garage setup","Onboarding","Material kits","Kits returned","Line wages","Shipment paid"};
            return Kind<26 ? Names[Kind] : "Activity";
        }
        bool operator==(const FAccountLine36&) const = default;
    };
    struct FLedger36
    {
        static constexpr int Capacity=16;
        static constexpr int FieldBytes=1+8+13*Capacity;
        int RentPaid=0, UtilityPaid=0;
        std::uint8_t Count=0;
        FAccountLine36 Rows[Capacity]{};
        bool operator==(const FLedger36&) const = default;
        static int Weeks(int Day) { return Day>1 ? (Day-1)/7 : 0; }
        int Rent(int Day) const { return Weeks(Day)*20-RentPaid; }
        int Utilities(int Day) const { return Weeks(Day)*5-UtilityPaid; }
        void Push(int Kind,int Amount,int Balance,int Day)
        {
            if(Count<Capacity) ++Count;
            for(int I=Count-1;I>0;--I) Rows[I]=Rows[I-1];
            Rows[0]={Amount,Balance,Day,static_cast<std::uint8_t>(Kind)};
        }
        void Capture(const FCompanySnapshot& Before,const FCompanySnapshot& After,int Day)
        {
            if(!Count) Push(0,0,Before.Cash,Day);
            int Running=Rows[0].Balance;
            if(Running==After.Cash) return;
            if(Running==Before.Cash && Before.Equipment.Mask>=0 && After.Equipment.Mask>=0)
            {
                for(int I=0;I<EquipmentCount;++I)
                    if(!Before.Equipment.Has(I) && After.Equipment.Has(I))
                    {
                        const int Cost=EquipmentCatalog[I].Price;
                        Running-=Cost;
                        Push(9+I,-Cost,Running,Day);
                    }
            }
            if(Running==After.Cash) return;
            int Kind=5;
            if(After.Kit==EKit::Ordered && Before.Kit==EKit::Empty) Kind=1;
            else if(After.Dispatch==EDispatch::Collected && Before.Dispatch!=After.Dispatch) Kind=2;
            else if(After.RailPaid!=Before.RailPaid || After.SecondSpin!=Before.SecondSpin) Kind=4;
            else if(After.Household!=Before.Household) Kind=3;
            else if(After.Service.RepairCost!=Before.Service.RepairCost) Kind=17;
            else if(After.Service.Spent()!=Before.Service.Spent()) Kind=18;
            else if(After.Expansion43.Mask!=Before.Expansion43.Mask) Kind=19;
            else if(After.Team44.Leased!=Before.Team44.Leased) Kind=20;
            else if(After.Team44.Hired!=Before.Team44.Hired) Kind=21;
            else if(After.Line45.Orders()!=Before.Line45.Orders()) Kind=25;
            else if(After.Line45.Wages()!=Before.Line45.Wages()) Kind=24;
            else if(After.Line45.InProgress()!=Before.Line45.InProgress()) Kind=After.Cash>Running?23:22;
            else if(After.Cash>Running) Kind=8;
            Push(Kind,After.Cash-Running,After.Cash,Day);
        }
        bool Valid(const FCompanySnapshot& State,int Day) const
        {
            if(Count>Capacity || RentPaid<0 || RentPaid%20 || UtilityPaid<0 || UtilityPaid%5 ||
                Rent(Day)<0 || Utilities(Day)<0 || RentPaid+UtilityPaid!=State.LeasePaid ||
                (Count && Rows[0].Balance!=State.Cash)) return false;
            for(int I=0;I<Capacity;++I)
            {
                const auto& R=Rows[I];
                if(I>=Count) { if(R!=FAccountLine36{}) return false; continue; }
                if(R.Kind>=26 || R.Day<1 || R.Day>Day || R.Balance<0 || R.Balance>20000000 ||
                    R.Delta < -20000000 || R.Delta>20000000 || (R.Kind==0 && (R.Delta || I!=Count-1)) ||
                    (I && (Rows[I-1].Day<R.Day || Rows[I-1].Balance-Rows[I-1].Delta!=R.Balance))) return false;
            }
            return true;
        }
        template<class Archive> void Fields(Archive& Ar)
        {
            Ar << Count << RentPaid << UtilityPaid;
            for(auto& R:Rows) Ar << R.Delta << R.Balance << R.Day << R.Kind;
        }
    };
}
