#include "LivingWorld48.h"
#include "GpuTuning.h"

#include <cassert>
#include <cstdio>
#include <set>

using W=Vectra::FLiving48;

// Exercise the actual archive operators without requiring the Unreal editor.
struct Archive
{
    int Data[(W::Bytes+W::ExtraBytes)/4]{};
    bool Read=false;
    int Index=0;
    Archive& operator<<(int& Value)
    {
        assert(Index<int(sizeof(Data)/sizeof(int)));
        if(Read) Value=Data[Index++]; else Data[Index++]=Value;
        return *this;
    }
};

W Reload(W State,int Approved,int Day,bool Old=false)
{
    Archive A;
    State.Fields(A);
    if(!Old) State.Extras(A);
    const int Bytes=A.Index*4;
    assert(Bytes==W::Bytes+(Old ? 0 : W::ExtraBytes));
    W Copy;
    A.Read=true;
    A.Index=0;
    Copy.Fields(A);
    if(Old) Copy.Migrate48(); else Copy.Extras(A);
    assert(A.Index*4==Bytes && Copy.Valid(Approved,Day));
    if(!Old) assert(Copy==State);
    return Copy;
}

// Compare completed transactions. A stored part is worth zero until it fits
// a real repair. All three paths include the same free neighbor job.
void Market50()
{
    int RepairWins=0,SaleWins=0,KeepWins=0,StockWins=0,TunedWins=0,Waivers=0;
    for(int Day=1;Day<=112;++Day) for(int Pick=1;Pick<=3;++Pick)
    {
        W Card;
        assert(Card.Start(Pick,Day) && Card.HandleDoor() && Card.Bench(0,Day) && Card.Bench(0,Day));
        const int Fault=Card.Fault(), Before=Card.Wallet(), Fee=Card.RepairCost(Fault);
        assert(Fee>=7 && Fee<=W::Credit(Fault));
        W Fixed=Card;
        assert(Fixed.Bench(Fault,Day) && Fixed.Wallet()==Before && Fixed.Invoice()==Fee);
        Fixed=Reload(Fixed,0,Day);
        W Invalid=Fixed;
        Invalid.Parts49+=1000;
        assert(!Invalid.Valid(0,Day));
        W Stock=Fixed, Tuned=Fixed;
        assert(Stock.Bench(0,Day) && Stock.Resale(Day)==W::Offer(Pick,Day)-Fee);
        assert(Stock.Bench(0,Day) && Stock.Wallet()==Before+W::Offer(Pick,Day)-Fee && !Stock.Invoice());
        const int Mode=Fixed.Preference() ? Fixed.Preference() : 1;
        assert(Tuned.Bench(Mode,Day));
        Tuned=Reload(Tuned,0,Day);
        assert(Tuned.Bench(0,Day) && !Tuned.Bench(0,Day));
        StockWins+=int(Stock.Wallet()>Tuned.Wallet());
        TunedWins+=int(Stock.Wallet()<Tuned.Wallet());
        const int BestFix=(Stock.Wallet()>Tuned.Wallet() ? Stock.Wallet() : Tuned.Wallet());
        int BestSale=0, BestUse=0;
        for(int Part=0;Part<3;++Part)
        {
            if(Part==Fault) continue;
            W Cash=Card;
            assert(Cash.Bench(3,Day) && Cash.Bench(Part,Day));
            assert(Cash.Resale(Day)==Card.Resale(Day));
            W Kept=Cash;
            assert(Cash.Bench(0,Day) && Cash.Wallet()==Before+Card.SalvageValue(Part,Day));
            assert(Kept.Bench(1,Day) && Kept.Wallet()==Before && Kept.Spares(Part)==1);
            Kept=Reload(Kept,0,Day);
            if(Cash.Wallet()>BestSale) BestSale=Cash.Wallet();
            W Personal=Kept;
            bool Used=false;
            for(int D=Day;D<=Day+14;++D)
            {
                assert(Kept.Start(4,D));
                if(Kept.Fault()!=Part) {assert(Kept.Cancel());continue;}
                assert(Kept.HandleDoor() && Kept.Bench(0,D) && Kept.Bench(0,D));
                assert(Kept.Bench(Part,D) && !Kept.Spares(Part) && !Kept.Invoice());
                assert(Kept.Bench(0,D) && Kept.Bench(0,D));
                Kept=Reload(Kept,0,D);
                const int SameNeighborFee=Kept.ReturnFee();
                assert(Kept.HandleDoor() && !Kept.HandleDoor());
                const int WithPart=Kept.Wallet()-SameNeighborFee;
                assert(WithPart==Before+W::Credit(Part));
                if(WithPart>BestUse) BestUse=WithPart;
                Used=true;
                break;
            }
            assert(Used);
            for(int D=Day;D<=Day+14;++D)
            {
                if(!Personal.Start(1,D)) continue;
                if(Personal.Fault()!=Part) { assert(Personal.Cancel()); continue; }
                assert(Personal.HandleDoor() && Personal.Bench(0,D) && Personal.Bench(0,D));
                const int CashAtFit=Personal.Wallet();
                assert(!Personal.RepairCost(Part) && Personal.Bench(Part,D));
                Personal=Reload(Personal,0,D);
                assert(!Personal.Invoice() && !Personal.Spares(Part) && Personal.Wallet()==CashAtFit);
                assert(Personal.Bench(0,D) && Personal.Bench(0,D));
                assert(Personal.Wallet()==CashAtFit+W::Offer(1,D));
                ++Waivers;
                break;
            }
        }
        RepairWins+=int(BestFix>BestSale && BestFix>BestUse && BestFix>60);
        SaleWins+=int(BestSale>BestFix && BestSale>BestUse && BestSale>60);
        KeepWins+=int(BestUse>BestFix && BestUse>BestSale && BestUse>60);
    }
    assert(RepairWins>0 && SaleWins>0 && KeepWins>0 && StockWins>0 && TunedWins>0 && Waivers>0);
    std::printf("MARKET50 profitable strict wins, repair %d / part sale %d / part reused %d; stock %d / tuned %d, %d supplier waivers\n",
        RepairWins,SaleWins,KeepWins,StockWins,TunedWins,Waivers);
}

int main()
{
    Market50();
    W Life;
    assert(Life.Valid(0,1) && Life.Wallet()==60);
    assert(!Life.Start(1,1,false) && !Life.Start(4,1,false) && Life==W{});
    for(int Pick=1;Pick<=4;++Pick)
    {
        W Copy;
        assert(Copy.Start(Pick,1,true));
        assert(!Copy.Start(1) && !Copy.Bench(0));
        assert(Copy.Wallet()==60-Copy.BuyPrice(Pick,1));
        Copy=Reload(Copy,0,5);
        assert(Copy.HandleDoor() && Copy.Cancel() && !Copy.Cancel() && Copy==W{});
    }
    // Version 46 keeps its original prices, active card and prior repairs.
    W Old;
    Old.Repairs=4; Old.Sold=1; Old.Lot=3; Old.Stage=W::Open; Old.Display=16;
    const int LegacyCash=Old.Wallet();
    Old=Reload(Old,0,1,true);
    assert(Old.Wallet()==LegacyCash && Old.Trust[0]==2 && Old.Trust[1]==1 && Old.Trust[2]==1);
    assert(Old.Bench(0) && Old.Bench(Old.Fault()) && Old.Bench(0) && Old.Resale(27)==74);
    assert(Old.Bench(0,27) && Old.Wallet()==LegacyCash+74);
    Old=Reload(Old,0,27);
    // A pre-50 signed repair has no reserved supplier bill. A new sale may
    // settle later too, but the fee is locked when the part is seated.
    W Prior47;
    Prior47.Stage=W::Verified; Prior47.Lot=1; Prior47.DealDay=3; Prior47.Technique=1;
    Prior47=Reload(Prior47,0,3);
    const int OldGross=Prior47.Wallet()+W::Offer(1,3)+Prior47.Premium(1);
    assert(!Prior47.Invoice() && Prior47.Bench(0,3) && Prior47.Wallet()==OldGross);
    W Owned;
    Owned.Sold=6; Owned.Owned=W::Coffee|W::Textile; Owned.Display=Owned.Owned;
    Owned=Reload(Owned,0,2,true);
    assert(Owned.Wallet()==60+6*39-110-85 && Owned.Furnish(W::Coffee) && Owned.Furnish(W::Coffee));
    W Untrusted;
    Untrusted.Sold=12;
    assert(Untrusted.Wallet()>W::Cost(W::Coffee) && !Untrusted.Furnish(W::Coffee));
    W Repeat;
    std::set<int> Diagnosis;
    for(int I=0;I<6;++I)
    {
        assert(Repeat.Start(4) && Repeat.HandleDoor() && Repeat.Bench(0) && Repeat.Bench(0));
        if(Repeat.Client()==0) Diagnosis.insert(Repeat.Fault());
        assert(Repeat.Bench(Repeat.Fault()) && Repeat.Bench(0) && Repeat.Bench(0) && Repeat.HandleDoor());
        if(!I) assert(Repeat.Wallet()==102);
    }
    assert(Diagnosis.size()==2 && !Repeat.Furnish(W::Coffee));
    assert(Repeat.Wallet()<W::Cost(W::Battery)+W::Cost(W::Lamp)+W::Cost(W::Textile)+W::Cost(W::Coffee));
    // An empty wallet always leaves a no-cost route via customer work.
    W Broke;
    assert(Broke.Furnish(W::Lamp) && !Broke.Start(1) && Broke.Start(4));
    // Exhaust remaining cash with a legitimate neighborhood purchase.
    W Empty;
    assert(Empty.Start(1,2) && Empty.HandleDoor() && Empty.Bench(0,2) && Empty.Bench(0,2));
    assert(Empty.Bench(Empty.Fault(),2) && Empty.Bench(0,2) && Empty.Bench(0,2));
    assert(Empty.Wallet()==70 && Empty.Furnish(W::Battery));
    Empty=Reload(Empty,0,2);
    assert(!Empty.Wallet() && Empty.Start(4,2) && Empty.HandleDoor());
    assert(Empty.Bench(0,2) && Empty.Bench(0,2) && Empty.Bench(Empty.Fault(),2) && !Empty.Bench(1,2));
    assert(Empty.Bench(0,2) && Empty.Bench(0,2) && Empty.HandleDoor() && Empty.Wallet()==42);
    // A full tray never blocks backing out or selling, and no duplicate
    // click can credit the same part again. Keep all prior spares intact.
    W Full;
    Full.Sold=10;
    Full.Stripped=9;
    Full.Parts49=9;
    assert(Full.Start(1) && Full.HandleDoor() && Full.Bench(0) && Full.Bench(0));
    assert(Full.Fault()!=0 && Full.Bench(3) && Full.Bench(0));
    Full=Reload(Full,0,1);
    const W Locked=Full;
    assert(!Full.Bench(1) && Full==Locked && Full.Bench(2) && Full.Bench(0));
    const int FullCash=Full.Wallet()+Full.SalvageValue(0,1);
    assert(Full.Bench(0) && !Full.Bench(0) && Full.Wallet()==FullCash && Full.Spares(0)==9);
    Full=Reload(Full,0,1);
    // Buy during the power shortage. Demand moves but the agreed fee cannot.
    W LockedFee;
    assert(LockedFee.Start(2,1) && LockedFee.HandleDoor() && LockedFee.Bench(0) && LockedFee.Bench(0));
    assert(LockedFee.Fault()==2 && LockedFee.RepairCost(2)==42 && W::Supplier(2,3)<42);
    assert(LockedFee.Bench(2,3) && LockedFee.Invoice()==42 && LockedFee.Bench(0,3));
    LockedFee=Reload(LockedFee,0,4);
    const int PaidLater=LockedFee.Wallet()+W::Offer(2,4)-42;
    assert(LockedFee.Bench(0,4) && LockedFee.Wallet()==PaidLater && !LockedFee.Invoice());
    for(int Day=1;Day<=9;++Day)
    {
        const int Before=Life.Wallet(), I=Life.Client(), Quote=Life.ServiceQuote();
        assert(Life.Start(4,Day) && Life.HandleDoor() && Life.Bench(0,Day) && !Life.Cancel());
        assert(Life.Bench(0,Day) && !Life.Bench(3,Day));
        W Prior=Life;
        assert(!Life.Bench((Life.Fault()+1)%3,Day) && Prior==Life);
        assert(Life.Bench(Life.Fault(),Day));
        const int Profile=Day<=3 ? Life.Preference() : 0;
        assert(Life.Bench(Profile,Day) && Life.Bench(0,Day));
        Life=Reload(Life,0,Day);
        assert(Life.ReturnFee()==Quote+(Profile ? 15 : 0));
        assert(Life.HandleDoor() && !Life.HandleDoor() && !Life.Bench(0,Day));
        assert(Life.Wallet()==Before+Quote+(Profile ? 9 : 0));
        assert(Life.Trust[I]==Life.Visits(I)+1);
        assert(Life.Valid(0,Day));
    }
    assert(Life.Ask()==25);
    std::set<int> Prices[3],Bids[3],Margins[3],Rivals,Opponents;
    W Contest;
    for(int Day=1;Day<=112;++Day)
    {
        for(int Pick=1;Pick<=3;++Pick)
        {
            const int Price=Life.BuyPrice(Pick,Day);
            assert(Price==W{}.BuyPrice(Pick,Day)-10);
            assert(Life.Start(Pick,Day) && Life.Cancel());
            W Card=Life;
            const int Before=Card.Wallet();
            assert(Card.Start(Pick,Day) && Card.HandleDoor() && Card.Bench(0,Day) && Card.Bench(0,Day));
            assert(Card.Wallet()==Before-Price && Card.Valid(0,Day));
            W Salvaged=Card;
            assert(Salvaged.Bench(3,Day));
            Salvaged=Reload(Salvaged,0,Day);
            assert(!Salvaged.Bench(Salvaged.Fault(),Day));
            const int Healthy=(Card.Fault()+1)%3, Parts=Card.SalvageValue(Healthy,Day);
            assert(Salvaged.Bench(Healthy,Day) && Salvaged.Wallet()==Before-Price);
            Salvaged=Reload(Salvaged,0,Day);
            W Kept=Salvaged;
            assert(Kept.Bench(1,Day) && Kept.Spares(Healthy)==1 && Kept.Wallet()==Before-Price);
            Kept=Reload(Kept,0,Day);
            for(int D=Day;D<=Day+14;++D)
            {
                assert(Kept.Start(4,D));
                if(Kept.Fault()!=Healthy) {assert(Kept.Cancel()); continue;}
                assert(Kept.HandleDoor() && Kept.Bench(0,D) && Kept.Bench(0,D) && Kept.Bench(Healthy,D));
                assert(!Kept.Spares(Healthy) && Kept.Wallet()==Before-Price+W::Credit(Healthy));
                Kept=Reload(Kept,0,D);
                break;
            }
            assert(!Kept.Spares(Healthy));
            assert(Salvaged.Bench(0,Day) && Salvaged.Wallet()==Before-Price+Parts);
            assert(Salvaged.Stripped==1 && !Salvaged.Bench(Healthy,Day) && Salvaged.Valid(0,Day));
            assert(Card.Bench(3,Day) && Card.Bench(3,Day) && Card.Stage==W::Tested);
            assert(Card.Bench(Card.Fault(),Day) && Card.Bench(0,Day));
            const int Bid=Card.Resale(Day+1);
            assert(Card.Bench(0,Day+1) && Card.Wallet()==Before-Price+Bid);
            assert(Card.Discounted()==1 && Card.Valid(0,Day+1));
            Prices[Pick-1].insert(Price);
            Bids[Pick-1].insert(Bid);
            Margins[Pick-1].insert(Bid-Price);
        }
        const int Target=Vectra::RequiredScoreFor(Vectra::Boards[0]);
        assert(Target==18000 && Vectra::RequiredScoreFor(Vectra::StarterBoards[0])==8000);
        const int Before=Contest.Wallet(), Prize=Contest.Prize(Day);
        const int Rival=W::Rival(Target,Day,16,2);
        assert(Contest.Enter(18450,Target,Day,16,2));
        assert(Contest.LastTarget==Rival && Contest.Wallet()==Before+(18450>=Rival ? Prize : 0));
        Contest=Reload(Contest,1,Day);
        W Prior=Contest;
        assert(!Contest.Enter(50000,Target,Day) && Prior==Contest && !Contest.Valid(0,Day));
        Rivals.insert(Rival);
        Opponents.insert(Contest.LastRival);
    }
    assert(Contest.Trophies==15 && Contest.Wins>4 && Contest.Wins<112 && Opponents.size()==4 && Rivals.size()>14);
    for(int I=0;I<3;++I) assert(Prices[I].size()>4 && Bids[I].size()>8 && Margins[I].size()>8);
    Life.Sold+=14;
    for(int Item=1;Item<=8;Item*=2)
    {
        const int Value=Life.Wallet();
        assert(Life.Furnish(Item) && Life.Furnish(Item) && Life.Furnish(Item));
        assert(Life.Wallet()==Value-W::Cost(Item) && Life.Valid(0,9));
    }
    assert(Life.Style()==15);
    W Bad=Life;
    Bad.Piece=2; assert(!Bad.Valid(1,9));
    Bad=Life; Bad.Lot=4; assert(!Bad.Valid(1,9));
    Bad=Life; Bad.Owned=0; assert(!Bad.Valid(1,9));
    Bad=Life; Bad.Display=999; assert(!Bad.Valid(1,9));
    Bad=Life; Bad.Trust[0]=1000; assert(!Bad.Valid(0,9));
    Bad=Contest; Bad.MarketDelta=1000000000; assert(!Bad.Valid(1,112));
    Bad=Contest; Bad.Trophies=16; assert(!Bad.Valid(1,112));
    Bad=Contest; Bad.LastPrize=87; assert(!Bad.Valid(1,112));
    std::printf("LivingWorld48 passed, 112 heats against four companies, %d distinct targets and %d wins. Verified v46 migration, v47 reload, 336 repairs and 336 salvage bids.\n",
        int(Rivals.size()),Contest.Wins);
}
