#pragma once
#include <cstdint>
namespace Vectra
{
    // Zero is the original stock build and referral, including for pre-V33 companies.
    struct FEdition
    {
        int Board=0, Silicon=0, Ram=0, Cooler=0, Interface=0, Power=0;
        int Buyer=0, Bid=0, Declined=0, Tech=0, Look=0;
        int Score=0, Watts=0, Temp=0, RPM=0, Extra=0;
        bool operator==(const FEdition&) const = default;
        int& Choice(int Row)
        {
            switch(Row){ case 0:return Board; case 1:return Silicon; case 2:return Ram;
                case 3:return Cooler; case 4:return Interface; default:return Power; }
        }
        int Pick(int Row) const { auto E=*this; return E.Choice(Row); }
        static constexpr int Delta(int Option,int Cheap,int Best){return Option==1 ? Cheap : Option==2 ? Best : 0;}
        int UnitExtra(int Item) const
        {
            switch(Item) {
                case 0:return Delta(Board,-3,7)+Delta(Power,-2,6);
                case 1:return Delta(Silicon,-5,12)-((Tech&8)?2:0);
                case 2:return Delta(Ram,-1,2)-((Tech&128)?1:0);
                case 3:return Delta(Interface,4,7)-((Tech&4)?2:0);
                default:return Delta(Cooler,-3,9);
            }
        }
        int Cost(int Chips) const {return UnitExtra(0)+UnitExtra(1)+UnitExtra(2)*Chips+UnitExtra(3)+UnitExtra(4);}
        bool PremiumBuyer() const { return Buyer!=0; }
        int QuoteDelta() const {return (Buyer==1?9:Buyer==2?14:0)+Bid;}
        int LookId() const {return Look;}
        int CoolingC() const {return Delta(Cooler,4,-4)-((Tech&2)?2:0);}
        int GainPct() const {return Delta(Silicon,-2,4)+Delta(Ram,-1,2)+((Tech&16)?2:0);}
        int WattsPct() const {return Delta(Power,4,-5)+Delta(Ram,-2,2)+Delta(Board,2,-2)-((Tech&1)?2:0);}
        int Headroom() const {return Delta(Board,-25,25)+Delta(Power,-15,15)+Delta(Silicon,-15,25)+((Tech&32)?15:0);}
        bool Valid() const
        {
            for(int I=0;I<6;++I) if(Pick(I)<0 || Pick(I)>2) return false;
            return (Extra==0 || Extra==1) && Buyer>=0 && Buyer<=2 && Bid>=0 && Bid<=30 && (Bid%5)==0 &&
                Declined>=0 && Declined<=7 && !(Declined&(1<<Buyer)) && Tech>=0 && Tech<1024 &&
                Look>=0 && Look<=26 && Score>=0 && Score<=50000 && Watts>=0 && Watts<=1200 &&
                Temp>=0 && Temp<=125 && RPM>=0 && RPM<=5000;
        }
        template<class Archive> void Fields(Archive& Ar)
        {
            Ar<<Extra<<Board<<Silicon<<Ram<<Cooler<<Interface<<Power<<Buyer<<Bid<<Declined<<Tech<<Look
              <<Score<<Watts<<Temp<<RPM;
        }
    };
    struct FFoundry
    {
        FEdition Cards[5]{};
        int Logo=0, CaseFinish=0, BoxStyle=0, PendingLook=-1, Generation=1, Research=0;
        static constexpr int Bytes=(5*16+6)*4;
        bool operator==(const FFoundry&) const = default;
        int CurrentLook() const {return Logo+3*CaseFinish+9*BoxStyle;}
        void Apply(int Look) {Logo=Look%3; CaseFinish=(Look/3)%3; BoxStyle=Look/9;}
        int Fans(int Job) const {return Job>=0 && Job<5 ? 2+FEdition::Delta(Cards[Job].Cooler,-1,1):2;}
        int Studied() const
        {
            int N=0; for(int I=0;I<10;++I) if(Research&(1<<I)) ++N;
            return N;
        }
        static int Stars(int Job,int Buyer,int Marks)
        {
            const int Good=((Marks&1)!=0)+((Marks&2)!=0)+((Marks&4)!=0)+((Marks&8)!=0);
            const int Focus=Buyer==1 ? 32 : Buyer==2 ? 128 : Job==0 ? 16 : 64;
            return 3+int(Good>=3)+int((Marks&Focus)!=0);
        }
        static int Ceiling(int Buyer,int Reputation,int Tech)
        {
            return 5+5*(Buyer==1?2:Buyer==2?1:0)+5*(Reputation>=4)+5*((Tech&256)!=0);
        }
        bool Valid(int Job,int Approved) const
        {
            if(Logo<0 || Logo>2 || CaseFinish<0 || CaseFinish>2 || BoxStyle<0 || BoxStyle>2 ||
               PendingLook< -1 || PendingLook>26 || Generation<1 || Generation>5 || Research<0 || Research>1023 ||
               Studied()>2*Approved || (((Research>>5)&31)&~Research)) return false;
            for(int I=0;I<5;++I) {
                const auto& E=Cards[I];
                if(!E.Valid() || (E.Tech&~Research) || (I>Job && !(E==FEdition{}))) return false;
            }
            return true;
        }
        template<class Archive> void Fields(Archive& Ar)
        {
            for(auto& Card:Cards) Card.Fields(Ar);
            Ar<<Logo<<CaseFinish<<BoxStyle<<PendingLook<<Generation<<Research;
        }
    };
}
