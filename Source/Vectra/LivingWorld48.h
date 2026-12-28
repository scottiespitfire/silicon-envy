#pragma once
#include <initializer_list>

// The side account never authorizes a company purchase or a customer sale.
// Version 46 fields keep their offsets and their original accounting basis.
namespace Vectra
{
    struct FLiving48
    {
        enum EStage : int { Free, Landing, Intake, Open, Tested, Fixed, Verified, Return, Salvage };
        enum EStyle : int { Battery=1, Lamp=2, Coffee=4, Textile=8 };
        int Stage=Free, Lot=0, Sold=0, Stripped=0, Repairs=0, Events=0, Wins=0, Owned=0;
        int Exhibit=1, Piece=0, Display=0, LastEvent=0;
        static constexpr int Bytes=12*4;
        static_assert(sizeof(int)==4);
        bool operator==(const FLiving48&) const =default;
        template<class T> void Fields(T& Stream)
        {
            Stream<<Stage<<Lot<<Sold<<Stripped<<Repairs<<Events<<Wins<<Owned<<Exhibit<<Piece<<Display<<LastEvent;
        }

        // Post the difference from the old tariff only when money changes
        // hands. A saved order keeps its original buy price and fault.
        int MarketDelta=0, DealDay=0, Technique=0, Trust[3]{};
        int Trophies=0, SeasonWins=0, LastRival=0, LastScore=0, LastTarget=0, LastPrize=0;
        int Parts49=0;
        static constexpr int ExtraBytes=13*4;
        template<class T> void Extras(T& Stream)
        {
            Stream<<MarketDelta<<DealDay<<Technique<<Trust[0]<<Trust[1]<<Trust[2]
                <<Trophies<<SeasonWins<<LastRival<<LastScore<<LastTarget<<LastPrize<<Parts49;
        }
        int Visits(int I) const {return Repairs/3+int(Repairs%3>I);}
        void Migrate48()
        {
            DealDay=Technique=Trophies=SeasonWins=LastRival=LastScore=LastTarget=LastPrize=Parts49=0;
            MarketDelta=OldPriceCredit();
            for(int I=0;I<3;++I) Trust[I]=Visits(I);
        }
        static int Cost(int Bit)
        {
            return Bit==Battery ? 70 : Bit==Lamp ? 45 : Bit==Coffee ? 425 : Bit==Textile ? 265 : 0;
        }
        int OldPriceCredit() const
        {
            return ((Owned&Coffee) ? Cost(Coffee)-110 : 0)+((Owned&Textile) ? Cost(Textile)-85 : 0);
        }
        static int RequiredTrust(int Bit) {return Bit==Coffee ? 7 : Bit==Textile ? 4 : 0;}
        int Reputation() const {return Trust[0]+Trust[1]+Trust[2];}
        int Ask() const {return Repairs>=3 ? 25 : 35;}
        int Earnings() const {return Sold*74 + Stripped*18 + Repairs*42 + Wins*50;}
        int Wallet() const
        {
            int Value=60+Earnings()-35*(Sold+Stripped+int(Lot>0 && Lot<=3))+MarketDelta;
            Value+=10*Discounted();
            for(int Bit=1;Bit<=Textile;Bit*=2) if(Owned&Bit) Value-=Cost(Bit);
            return Value;
        }
        int Discounted() const {return Display>>4;}
        int Style() const {return Display&15;}
        int Client() const {return Repairs%3;}
        static int Season(int Day) {return ((Day-1)/28)%4;}
        static int Wave(int Day,int Pick,int Cycle)
        {
            const int D=Day%100003;
            return (D*17+(D/3)*29+Pick*23+Pick*(D%31)*7)%Cycle;
        }
        int BuyPrice(int Pick,int Day) const
        {
            if(Pick<1 || Pick>3) return 0;
            return Day<=0 ? Ask() : 16+Pick*8+Wave(Day,Pick,5+Pick*3)-(Repairs>=3 ? 10 : 0);
        }
        static int Offer(int Pick,int Day)
        {
            if(Pick<1 || Pick>3) return 0;
            return Day<=0 ? 74 : 40+Pick*10+Wave(Day+2,Pick+2,6+Pick*9);
        }
        int Fault() const
        {
            return (Lot*7+Sold+Stripped*2+Repairs*5+
                (DealDay ? Repairs/3+Wave(DealDay-1,Lot,3)-Wave(0,Lot,3) : 0))%3;
        }
        // Three buyers have different priorities. Refit for a particular use
        // or run a free stock load test. A neighbor's card is never for sale.
        int Preference() const
        {
            if(Lot==4) return Client()+1;
            // Existing verified profiles keep their old premium on migration.
            if(DealDay && (Parts49>=1000 || (Stage!=Fixed && Stage!=Verified)) &&
                Wave(DealDay,Lot+1,4)==0) return 0;
            return 1+Wave(DealDay,Lot+1,3);
        }
        static int ProfileCost(int Mode) {return Mode ? 6 : 0;}
        int Premium(int Mode) const {return Mode==0 ? 0 : Mode==Preference() ? 15 : 3;}
        int ServiceQuote() const
        {
            const int Standing=Trust[Client()];
            return 42+Client()*4+2*(Standing>5 ? 5 : Standing);
        }
        int ReturnFee() const {return (DealDay ? ServiceQuote() : 42)+Premium(Technique);}
        int Bid(int Day) const {return DealDay ? Offer(Lot,Day) : 74;}
        int Resale(int Day) const
        {
            // In the salvage picker Technique names the part under inspection.
            return Bid(Day)+(Stage==Verified ? Premium(Technique) : 0)-Invoice();
        }
        // Preserve the three low decimal tray digits and the fixed v47 wire size.
        // Above them, 0 is an old job, 1 a fitted spare, 1+fee a supplier part.
        // The supplier settles out of the sale, never out of a neighbor's card.
        static int Tray(int Part) {return Part==0 ? 1 : Part==1 ? 10 : 100;}
        int Spares(int Part) const {return Part>=0 && Part<3 ? Parts49/Tray(Part)%10 : 0;}
        int Invoice() const {return Parts49>=1000 ? Parts49/1000-1 : 0;}
        static int Shortage(int Day) {return Wave(Day,7,3);}
        static int Credit(int Part) {return 30+6*Part;}
        // Put the purchase-day supplier price on hold until diagnosis. A loose
        // part, unlike that reservation, sells at today's local demand.
        static int Supplier(int Part,int Day)
        {
            if(Part<0 || Part>2 || Day<1) return 0;
            const int High=Shortage(Day);
            return Part==High ? Credit(Part) : Part==(High+1)%3 ? 7+3*Part : 15+4*Part;
        }
        int RepairCost(int Part) const
        {
            return Lot==4 || Spares(Part) ? 0 : Supplier(Part,DealDay);
        }
        int SalvageValue(int Part,int Day) const
        {
            if(Part<0 || Part>2 || Lot<1 || Lot>3) return 0;
            // A failed component has scrap value only. The quoted bids on the
            // two tested parts change independently with local demand.
            if(Part==Fault()) return 3;
            return 9+Lot*5+Part*2+Wave(Day,Part+Lot,15)+(Shortage(Day)==Part ? 22 : 0);
        }
        bool Start(int Pick,int Day=1,bool Installed=true)
        {
            if(!Installed || Stage!=Free || Pick<1 || Pick>4 || Sold>=100000 || Stripped>=100000 ||
                Repairs>=100000 || Day<1 || Day>1000000000) return false;
            if(Pick<4)
            {
                const int Price=BuyPrice(Pick,Day);
                if(Wallet()<Price) return false;
                MarketDelta+=Ask()-Price;
                if(Repairs>=3) Display+=16;
            }
            Lot=Pick; DealDay=Day; Stage=Landing;
            return true;
        }
        void Clear(){Lot=DealDay=Technique=0; Parts49%=1000; Stage=Free;}
        bool Cancel()
        {
            if(Stage!=Landing && Stage!=Intake) return false;
            if(Lot!=4)
            {
                MarketDelta+=BuyPrice(Lot,DealDay)-Ask();
                if(Repairs>=3 && Discounted()) Display-=16;
            }
            Clear();
            return true;
        }
        bool HandleDoor()
        {
            if(Stage==Landing) {Stage=Intake; return true;}
            if(Stage!=Return || Repairs>=100000) return false;
            MarketDelta+=ReturnFee()-42;
            Trust[Client()]+=1+int(Technique==Preference());
            ++Repairs; Clear(); return true;
        }
        bool Bench(int Action,int Day=1)
        {
            if(Action<0 || Action>3 || Day<DealDay || Day<1 || Day>1000000000) return false;
            if(Stage==Salvage)
            {
                if(!Technique)
                {
                    if(Action==3) {Stage=Tested; return true;}
                    if(Action==Fault()) return false;
                    Technique=1+Action;
                    return true;
                }
                if(Action==2) {Technique=0; return true;}
                const int Part=Technique-1;
                if(Action>1 || Stripped>=100000 || (Action && Spares(Part)>=9)) return false;
                if(Action) Parts49+=Tray(Part);
                MarketDelta+=(Action ? 0 : SalvageValue(Part,Day))-18;
                ++Stripped; Clear(); return true;
            }
            if(Stage==Tested)
            {
                if(Action==3 && Lot<4) {Stage=Salvage; return true;}
                if(Action!=Fault()) return false;
                const bool HaveSpare=Spares(Action)>0;
                if(Lot!=4 && DealDay) Parts49+=1000*(1+RepairCost(Action));
                if(HaveSpare)
                {
                    Parts49-=Tray(Action);
                    // A customer supplies the replacement budget. Fitting
                    // our own spare earns that credit instead of a waiver.
                    if(Lot==4) MarketDelta+=Credit(Action);
                }
                Stage=Fixed;
                return true;
            }
            if(Stage==Fixed)
            {
                if(Wallet()<ProfileCost(Action)) return false;
                MarketDelta-=ProfileCost(Action);
                Technique=Action;
                Stage=Verified;
                return true;
            }
            if(Action!=0) return false;
            switch(Stage)
            {
                case Intake: Stage=Open; break;
                case Open: Stage=Tested; break;
                case Verified:
                    if(Lot==4) Stage=Return;
                    else
                    {
                        if(Sold>=100000) return false;
                        MarketDelta+=Resale(Day)-74;
                        ++Sold; Clear();
                    }
                    break;
                default: return false;
            }
            return true;
        }
        bool Furnish(int Bit)
        {
            if(!Cost(Bit)) return false;
            if(!(Owned&Bit))
            {
                if(Cost(Bit)>Wallet() || Reputation()<RequiredTrust(Bit)) return false;
                Owned|=Bit;
            }
            Display^=Bit;
            return true;
        }

        // Compare each accepted card to its own required score. The company
        // running the heat also tests cooling, capacity or compact layouts.
        static int Sponsor(int Day){return ((Day-1)+((Day-1)/7))%4;}
        static int Advantage(int Day,int GB,int Fans)
        {
            switch(Sponsor(Day))
            {
                case 1: return Fans>=2 ? 4 : 0;
                case 2: return GB>=8 ? 4 : 0;
                case 3: return Fans==1 ? 5 : 0;
                default: return 0;
            }
        }
        static int Rival(int Target,int Day,int GB=0,int Fans=0)
        {
            if(Day<1 || Day>1000000000 || Target<1 || Target>10000000) return 0;
            const int Percent=95+Season(Day)+Wave(Day,Sponsor(Day),17)-Advantage(Day,GB,Fans);
            return int((Target*1LL*Percent+99)/100);
        }
        int Prize(int Day) const
        {
            return 36+Season(Day)*7+Sponsor(Day)*3+((Trophies&(1<<Season(Day))) ? 0 : 20);
        }
        bool Enter(int Score,int Target,int Day,int GB=0,int Fans=0)
        {
            if(Score<=0 || Score>10000000 || Day<=LastEvent || Events>=100000) return false;
            const int Threshold=Rival(Target,Day,GB,Fans);
            if(!Threshold) return false;
            if(LastEvent==0 || (Day-1)/28!=(LastEvent-1)/28) SeasonWins=0;
            LastEvent=Day; LastRival=Sponsor(Day)+1; LastScore=Score; LastTarget=Threshold;
            LastPrize=Score>=Threshold ? Prize(Day) : 0;
            ++Events;
            if(LastPrize)
            {
                MarketDelta+=LastPrize-50;
                Trophies|=1<<Season(Day);
                ++Wins; ++SeasonWins;
            }
            return true;
        }

        bool Valid(int Approved,int Day) const
        {
            if(Stage<Free || Stage>Salvage || Lot<0 || Lot>4 || (Stage==Free)!=(Lot==0) ||
                (Stage==Return && Lot!=4) || (Stage==Salvage && Lot==4) || Owned<0 || Owned>15 ||
                Display<0 || (Style()&~Owned) || Exhibit<0 || Exhibit>2 || Piece<0 || Piece>Approved || Piece>64) return false;
            for(int N : {Sold,Stripped,Repairs,Events,Wins}) if(N<0 || N>100000) return false;
            const int Stock=Sold+Stripped+int(Lot>0 && Lot<=3);
            if(Discounted()>Stock || (Discounted() && Repairs<3)) return false;
            if(LastEvent<0 || LastEvent>Day || LastEvent>1000000000 || Events>LastEvent ||
                (Events==0)!=(LastEvent==0) || Wins>Events || (Events && !Approved)) return false;
            if(DealDay<0 || DealDay>Day || DealDay>1000000000 || (Stage==Free && DealDay) ||
                Technique<0 || Technique>3 || (Technique && Stage!=Verified && Stage!=Return && Stage!=Salvage) ||
                (Stage==Salvage && Technique && Technique-1==Fault()) ||
                Parts49<0 || Parts49>43999 || Spares(0)+Spares(1)+Spares(2)>Stripped) return false;
            if(Parts49>=1000)
            {
                if((Stage!=Fixed && Stage!=Verified) || Lot==4 || !DealDay) return false;
                if(Invoice() ? (Invoice()!=Supplier(Fault(),DealDay) || Spares(Fault())) :
                    Spares(0)+Spares(1)+Spares(2)>=Stripped) return false;
            }
            for(int I=0;I<3;++I)
                if(Trust[I]<Visits(I) || Trust[I]>2*Visits(I)) return false;
            if(Trophies<0 || Trophies>15 || SeasonWins<0 || SeasonWins>Wins || SeasonWins>28) return false;
            if(LastRival)
            {
                if(!LastEvent || LastRival!=Sponsor(LastEvent)+1 || LastScore<=0 || LastScore>10000000 ||
                    LastTarget<=0 || LastTarget>12000000 || SeasonWins>(LastEvent-1)%28+1) return false;
                const bool Won=LastScore>=LastTarget;
                const int Base=36+Season(LastEvent)*7+Sponsor(LastEvent)*3;
                if(Won ? (LastPrize!=Base && LastPrize!=Base+20) || !SeasonWins : LastPrize!=0) return false;
                if(SeasonWins && !(Trophies&(1<<Season(LastEvent)))) return false;
            }
            else if(LastScore || LastTarget || LastPrize || SeasonWins || Trophies) return false;
            int Cups=0;
            for(int I=0;I<4;++I) if(Trophies&(1<<I)) ++Cups;
            if(Cups>Wins || MarketDelta< -68*Sold-36*(Stock-Sold)-18*Wins-6*int(Technique!=0) ||
                MarketDelta>75*Stock+33*Repairs+36*Wins+OldPriceCredit()) return false;
            return Wallet()>=0;
        }
    };
}
