#pragma once

#include "FirstOrder.h"
#include "Service41.h"
#include "Line45.h"
#include "Team44.h"
#include "Expansion43.h"
#include "Research42.h"
#include "CraftFeedback.h"
#include "Foundry.h"
#include "WorkshopEquipment.h"
#include "Household.h"
#include "ProductIdentity.h"
#include "PairOrders.h"
#include "PartsCatalog.h"
#include <cmath>
#include <algorithm>
#include <cstring>

namespace Vectra
{
    enum class EKit { Empty, Ordered, Delivered, Stored, Carried, AtBench };
    enum class EDispatch { Bench, Carrying, Packed, Printed, Labelled, Staged, Scheduled, Collected, LabelInHand, Sealed }; // Append only: saved as an integer.

    struct FCompanyHistory
    {
        static constexpr int Capacity = 32;
        double Elapsed = 0.;
        int Count = 0;
        double Time[Capacity]{};
        int Value[Capacity]{};
        int PairNet[Capacity]{}; // Cumulative cash delta of partner orders at each sample.
        int Spent[Capacity]{}; // Cumulative household spending at each value event.

        bool operator==(const FCompanyHistory&) const = default;

        int Gross(int I) const { return Value[I] + Spent[I] - PairNet[I]; }

        void Remove(int First, int Number)
        {
            Count -= Number;
            for (int I = First; I < Count; ++I)
            {
                Value[I] = Value[I + Number];
                Time[I] = Time[I + Number];
                PairNet[I] = PairNet[I + Number];
                Spent[I] = Spent[I + Number];
            }
            for (int I = Count; I < Count + Number; ++I) Spent[I] = PairNet[I] = 0;
        }

        int MakeRoom(int LampRow=0)
        {
            if (Count < Capacity) return LampRow;
            // Retain both sides of the single lamp debit. Its exact bill must
            // remain distinguishable from the nearby grocery delivery clock.
            const auto Trim=[&](int First,int Number)
            {
                Remove(First,Number);
                return LampRow>First ? LampRow-Number : LampRow;
            };
            // Keep every first test, booking and settlement. Compare gross
            // amounts because an older charge may have been folded forward.
            for (int I = 1; I + 2 < Count; ++I)
            {
                if (I+2!=LampRow-1 && Gross(I) == Gross(I + 2) && Gross(I) > Gross(I + 1))
                    return Trim(I+1,2);
            }
            // Retain the date and exact price of the newest household order,
            // even if the bag sits by the door across many production runs.
            for (int I=1; I<Count-1; ++I)
            {
                if (I!=LampRow-1 && PairNet[I]!=PairNet[I-1] && Spent[I]==Spent[I-1] && Gross(I)==Gross(I-1))
                {
                    // A buy followed by a full refund may return to precisely the
                    // preceding balance. Removing one side invents a zero-cost shop
                    // event on reload. Never fold a household or lamp boundary.
                    const bool Reversed=I+1!=LampRow &&
                        PairNet[I+1]==PairNet[I-1] && Spent[I+1]==Spent[I-1] && Gross(I+1)==Gross(I-1);
                    if(Reversed && I+2==LampRow) continue;
                    return Trim(I,Reversed ? 2 : 1);
                }
            }
            // Otherwise an older grocery event must exist. Each grocery event
            // can interrupt at most one rework cycle. Leave the newest basket
            // intact and let the next retained sample carry the older spend.
            static_assert(Capacity > 1 + 3 * (BoardCount+StarterCount) + 3 * 4);
            for (int I = 1; I < Count; ++I)
                if (I!=LampRow && I!=LampRow-1 && Gross(I) == Gross(I - 1)) return Trim(I,1);
            return LampRow;
        }
    };

    // Version 6 adds sequential contracts and tier-specific purchases.
    // Serialize individual fields if persisted. The in-memory layout isn't a file format.
    struct FCompanySnapshot
    {
        static constexpr unsigned CurrentFormat = 8;
        FService41 Service{};
        FLine45 Line45{};
        FTeam44 Team44{};
        FExpansion43 Expansion43{};
        FResearch42 Research42{};
        // 0 original save, 1 personal orders, 2 retail after both personal orders.
        int Campaign = 0;
        FProductIdentity GamerBrand{};
        unsigned FormatVersion = 0;
        int Tier = 0;
        EKit Kit = EKit::Empty;
        int Cart[PartCount]{};
        int Unpacked = 0;
        int Cash = 0;
        double DeliveryElapsed = 0.;
        double BenchmarkRemaining = 0.;
        int Selection = 0;
        int Stages[BoardCount]{};
        int Chips[BoardCount]{};
        int Scores[BoardCount]{};
        bool ResultValid[BoardCount]{};
        int ReferenceIndex = -1;
        EDispatch Dispatch = EDispatch::Bench;
        double PickupRemaining = 0.;
        FCompanyHistory History{};
        FHousehold Household{};
        FWorkshopEquipment Equipment{EquipmentLegacy};
        FPairOrders Pairs{};
        FProductIdentity Brand{};
        char FirstSeller[21]{};
        char LaterSellers[StarterCount+BoardCount-1][21]{};
        int LeasePaid=0;
        int SecondSpin=0;
        std::uint8_t RailPaid=0; // Bit 0: Balcony Telescope ($120), Bit 1: Weather Station ($95).
        FFoundry Product{};
        std::uint8_t CraftMarks[StarterCount+BoardCount]{};
        std::uint16_t TuningBonusCash=0; // V31: real spendable cash earned from tuning bonus badges (0..165).

        bool operator==(const FCompanySnapshot&) const = default;
    };

    // Lifetime receipts and cash uses, in whole dollars. Derived on demand so
    // trimming the market graph or resuming an older save loses no sales.
    struct FCompanyStatement
    {
        int Orders=0, Units=0, Revenue=0, CostOfSales=0, Fees=0, Profit=0;
        int Equipment=0, Household=0, InProgress=0, Opening=0, Balance=0;
        bool operator==(const FCompanyStatement&) const = default;
    };

    // One company per game. Commands apply to the revision the caller inspected.
    // Only completed clock events invalidate commands already in flight.
    class FCompanySimulation
    {
    public:
        static constexpr float BenchmarkSeconds = 12.f;
        static constexpr float DeliverySeconds = 15.f;
        static constexpr float PickupSeconds = 10.f;
        static constexpr double TransitDuration = 120.;
        static constexpr int StartingCash = 750;
        static constexpr int KitCost = FFirstOrder::KitCost;

        FCompanySimulation() { RecordValue(); }

        const FFirstOrder& GetOrder() const { return Order; }
        unsigned Revision() const { return Version; }
        int Tier() const { return CurrentTier; }
        static constexpr int OpeningCash(int TierIndex)
        {
            if (TierIndex < 0 || TierIndex > BoardCount) return 0;
            int Total = StartingCash;
            for (int I = 0; I < TierIndex; ++I) Total += FFirstOrder::Profit(Boards[I]);
            return Total;
        }
        static FCompanySimulation NewCompany(bool LegacyWorkshop=false)
        {
            FCompanySimulation S;
            S.Campaign=1;
            constexpr char FoundingName[]="Cherry Hill Graphics";
            static_assert(sizeof(FoundingName)==sizeof(S.Identity.Company));
            std::memcpy(S.Identity.Company,FoundingName,sizeof(FoundingName));
            if (!LegacyWorkshop) S.Gear.Mask=0;
            S.Order.Lab.StarterFamily=true;
            for (auto& Model:S.Identity.Models) Model[3]='1';
            return S;
        }
        bool Starter() const { return Campaign==1; }
        int FamilySize() const { return Starter() ? StarterCount : BoardCount; }
        int JobIndex() const { return CurrentTier+(Campaign==2 ? StarterCount : 0); }
        int JobCount() const { return BoardCount+(Campaign ? StarterCount : 0); }
        const FBoardSpec& BoardAt(int I) const { return Order.Lab.BoardAt(I); }
        const FBoardSpec& JobBoard(int I) const
        {
            return !Campaign ? Boards[I] : I<StarterCount ? StarterBoards[I] : Boards[I-StarterCount];
        }
        const FBoardSpec& NextBoard() const { return BoardAt(CurrentTier+1<BoardCount ? CurrentTier+1 : CurrentTier); }
        int CraftMarksForJob(int Job) const
        {
            return Job>=0 && Job<JobCount() ? Marks[Job] : 0;
        }
        int CraftPremium(int Job) const
        {
            return Craft::Value(CraftMarksForJob(Job));
        }
        int CertifiedPremium() const
        {
            return MeetsSpec() && Order.Lab.Selection()==CurrentTier ? CraftPremium(JobIndex()) : 0;
        }
        // Host-side snapshots keep the marks through packing, reloading and collection.
        // Edits never touch the wallet. Only CreditSale settles a particular order.
        bool SetCraft(int Mask,unsigned Expected)
        {
            if (!CanUseBench(Expected) || Order.Lab.Selection()!=CurrentTier || IsRunning() ||
                Fitted()<2 || !Craft::Valid(Mask,Capacity(JobIndex())) || Marks[JobIndex()]==Mask ||
                ((Mask & Craft::Stable) && !MeetsSpec()) ||
                ((Mask & Craft::Fast) && Order.Lab.LastScore()*10LL<RequiredScore()*11LL)) return false;
            Marks[JobIndex()]=std::uint8_t(Mask);
            ++Version;
            return true;
        }
        const FFoundry& Foundry() const { return Venture; }
        const FEdition& BuildSpec() const {return Venture.Cards[JobIndex()];}
        int ApprovedCount() const {return JobIndex()+int(AtDestination());}
#include "BuyerEconomy39.inl"
        int Capacity(int I) const
        {
            const auto& Card=JobBoard(I);
            return Card.MemoryGB + 2*Card.PackageGB*Venture.Cards[I].Extra;
        }
        bool SetCapacity(bool Expand,unsigned Expected)
        {
            if(Expected!=Version || KitState!=EKit::Empty || bool(BuildSpec().Extra)==Expand ||
               (Expand && JobBoard(JobIndex()).ChipsRequired()>6) ||
               (!Expand && CartCount(MemoryItem)>JobBoard(JobIndex()).ChipsRequired())) return false;
            Venture.Cards[JobIndex()].Extra=int(Expand);
            RefreshCapacity();
            if(GroceryBudget()<0 || PartsCost()>=PriceFor(JobIndex())-10)
            {
                Venture.Cards[JobIndex()].Extra=int(!Expand); RefreshCapacity(); return false;
            }
            ++Version; return true;
        }
        int ProductCost(int I) const
        {
            const auto& Card=JobBoard(I);
            const auto& E=Venture.Cards[I];
            const int ChipPrice=Card.PackageGB==2 ? 15 : 22;
            return Card.CostUSD+E.Cost(Card.ChipsRequired()+2*E.Extra)+2*ChipPrice*E.Extra;
        }
        int QuoteFor(int I,int Who,int Bid) const
        {
            auto E=Venture.Cards[I];
            E.Buyer=Who;
            E.Bid=Bid;
            return FFirstOrder::UnitPrice(JobBoard(I).Score)+E.QuoteDelta()+
                (E.Extra ? (E.Buyer==2 ? (JobBoard(I).PackageGB==2 ? 42 : 58) : 12) : 0);
        }
        int PriceFor(int I) const {return QuoteFor(I,Venture.Cards[I].Buyer,Venture.Cards[I].Bid);}
        int DealNet(int I) const {return PriceFor(I)-ProductCost(I)+CraftPremium(I);}
        int PriceLimit(int Buyer) const {return QuoteLimit(JobIndex(),Buyer);}
        bool SetLook(int Look,bool Pending)
        {
            if (Look<0 || Look>26) return false;
            if(Pending) {
                if(DispatchState<EDispatch::Packed || JobIndex()+1>=JobCount()) return false;
                Venture.PendingLook=Look;
            } else {
                if(DispatchState>=EDispatch::Packed) return false;
                Venture.Apply(Look); Venture.Cards[JobIndex()].Look=Look;
            }
            ++Version; return true;
        }
        bool SetOption(int Row,int Option,unsigned Expected)
        {
            if(Expected!=Version || KitState!=EKit::Empty || Row<0 || Row>=6 || Option<0 || Option>2) return false;
            auto& E=Venture.Cards[JobIndex()];
            const auto Old=E;
            E.Choice(Row)=Option;
            if(E==Old || GroceryBudget()<0 || ProductCost(JobIndex())>=PriceFor(JobIndex())-10) { E=Old; return false; }
            RefreshCapacity(); ++Version; return true;
        }
        bool Offer(int Buyer,int Extra,bool Decline,unsigned Expected)
        {
            if(Buyer<0 || Buyer>=FEdition::BuyerCount(JobIndex())) return false;
            return SelectOffer47(Buyer,Extra,Decline,Expected);
        }
        // A letter may replace an unpaid draft or start a new one after an
        // approval. Commit both steps together, without purchasing the kit.
        bool DraftMail47(int Buyer,unsigned Expected)
        {
            if(Expected!=Version || !(Buyer==FEdition::Jules47 ? JulesAvailable47() : JulesLead47(Buyer))) return false;
            if(!CanBeginNextOrder()) return Buyer!=BuildSpec().Buyer && SelectOffer47(Buyer,0,false,Expected);
            auto Next=*this;
            if(!Next.BeginNextOrder(Expected) || !Next.SelectOffer47(Buyer,0,false,Next.Revision())) return false;
            *this=Next;
            return true;
        }
    private:
        bool SelectOffer47(int Buyer,int Extra,bool Decline,unsigned Expected)
        {
            const int Count=FEdition::BuyerCount(JobIndex());
            if(Expected!=Version || KitState!=EKit::Empty || Extra<0 ||
               Extra>PriceLimit(Buyer) || Extra%5) return false;
            auto& E=Venture.Cards[JobIndex()];
            if(E.Declined&(1<<Buyer)) return false;
            const auto Old=E;
            if(Decline) {
                E.Declined|=1<<Buyer;
                if(E.Declined==FEdition::OfferMask(JobIndex())){ E=Old; return false; }
                if(E.Buyer==Buyer) {
                    for(int I=0;I<Count;++I) if(!(E.Declined&(1<<I))) { E.Buyer=I; break; }
                    E.Bid=0;
                }
            } else { E.Buyer=Buyer; E.Bid=Extra; }
            if(E==Old || GroceryBudget()<0 || ProductCost(JobIndex())>=PriceFor(JobIndex())-10) { E=Old; return false; }
            ++Version; return true;
        }
    public:
        int Credits() const {return 2*ApprovedCount()-Venture.Studied();}
        bool Study(int Node,unsigned Expected)
        {
            if(Expected!=Version || Node<0 || Node>=10 || Credits()<=0 || (Venture.Research&(1<<Node)) ||
                (Node>=5 && !(Venture.Research&(1<<(Node-5))))) return false;
            Venture.Research|=1<<Node;
            if(KitState==EKit::Empty) { Venture.Cards[JobIndex()].Tech=Venture.Research|Data42.TechFor(JobIndex()); RefreshCapacity(); }
            ++Version; return true;
        }
        void RecordPeak(int Watts,int Temp,int RPM)
        {
            if(!HasResult() || Order.Lab.Selection()!=CurrentTier || DispatchState!=EDispatch::Bench) return;
            auto& E=Venture.Cards[JobIndex()];
            E.Watts=Watts; E.Temp=Temp; E.RPM=RPM;
        }
        int JobCash(int Paid) const
        {
            int Total=StartingCash;
            for(int I=0; I<Paid; ++I) Total+=DealNet(I);
            return Total;
        }
        int ReserveAt(int Job) const
        {
            // Protect the jump to retail even after buying groceries during production.
            int Needed=0;
            for (int I=JobCount()-1;I>=Job;--I)
            {
                const auto& Spec=JobBoard(I);
                const int Gap=Needed-FFirstOrder::UnitPrice(Spec.Score);
                Needed=Spec.CostUSD+(Gap>0 ? Gap : 0);
            }
            return Needed;
        }
        FPart Catalog(int Item) const {
            FPart Part=(Starter() ? StarterParts : Parts)[Item];
            Part.Price+=BuildSpec().UnitExtra(Item);
            if(Item==4 && BuildSpec().Cooler) Part.Name=BuildSpec().Cooler==1 ? "Single fan" : "Triple fan";
            if(Item==3 && BuildSpec().Interface) Part.Name=BuildSpec().Interface==1 ? "Sink + Pro TIM" : "Sink + LM";
            return Part;
        }
        int Required(int Item) const { return PartQuantity(Item, BoardAt(CurrentTier).ChipsRequired()); }
        int Pieces() const { return PieceCount - Parts[MemoryItem].Required + Required(MemoryItem); }
        int PieceAt(int Index) const { return PieceType(Index, Required(MemoryItem)); }
        int PartsCost() const { return ProductCost(JobIndex()); }
        int ProjectedProfit(int Index) const
        {
            return Index >= 0 && Index < FamilySize() ? (Index==CurrentTier ? PriceFor(JobIndex()) : FFirstOrder::UnitPrice(BoardAt(Index).Score)) - PartsCost() + (Index==CurrentTier ? CertifiedPremium() : 0) : 0;
        }
        int RequiredScore() const
        {
            if(Starter()) return CurrentTier ? 11000 : 8000;
            constexpr int Target[] = {18000, 20000, 21000};
            return Target[CurrentTier];
        }
        EKit Kit() const { return KitState; }
        double DeliverySecondsLeft() const
        {
            return KitState == EKit::Ordered ? DeliverySeconds - DeliveryElapsed : 0.;
        }
        EDispatch Dispatch() const { return DispatchState; }
        double PickupSecondsLeft() const { return PickupRemaining; }
        // Once booked, a shipment keeps its original schedule across updates.
        double EffectivePickupSeconds() const { return PickupPeriod; }
        double EffectiveTransitDuration() const { return TransitFor(PickupPeriod); }
        int Cash() const { return Balance; }
        const FService41& Service() const { return ServiceData; }
        int OperatingCosts41() const { return ServiceData.Spent()+Data43.Cost()+Data44.Spent(); }
    private:
        bool Spend41(int Cost, unsigned Expected)
        {
            if(Expected!=Version || Cost<0 || Cost>GroceryBudget()) return false;
            Balance-=Cost; ++Version;
            return true;
        }
    public:
        bool PowerDamaged41(int Design) const
        {
            return Design>=0 && Design<FamilySize() && (ServiceData.DamageMask&(1u<<Design));
        }
        bool ScorchPower41(int Design)
        {
            if(!CanUseBench(Version) || IsRunning() || !Assembled() || Design!=Order.Lab.Selection() || PowerDamaged41(Design)) return false;
            BreakSeal();
            ServiceData.DamageMask|=std::uint8_t(1u<<Design);
            ++Version;
            return true;
        }
        int RepairPrice41() const { return std::clamp(GroceryBudget(),0,18); }
        bool ReplacePower41(int Design,unsigned Expected)
        {
            const int Cost=RepairPrice41();
            if(!CanUseBench(Expected) || IsRunning() || Fitted()!=2 || HasResult() ||
               Order.Lab.Selection()!=Design || !PowerDamaged41(Design) ||
               ServiceData.RepairCost+Cost>65535 || !Spend41(Cost,Expected)) return false;
            ServiceData.RepairCost=std::uint16_t(ServiceData.RepairCost+Cost);
            ServiceData.DamageMask&=std::uint8_t(~(1u<<Design));
            return true;
        }
#include "Service41.inl"
        const FLine45& Line45() const {return Data45;}
        FLine45::FContext Context45() const
        {
            return {InGarage43(),Data43.Capacity(),int(Data42.Released),Data44.Hired!=0,int(Data43.Mask),History.Elapsed,GroceryBudget()};
        }
        bool Act45(int Action,int Arg,unsigned Expected)
        {
            if(Expected!=Version) return false;
            FLine45 Trial=Data45;
            if(!Trial.Act(Action,Arg,Context45())) return false;
            const int Delta=Trial.Net()-Data45.Net();
            if(Delta < -GroceryBudget() || Delta>INT_MAX-Balance) return false;
            Balance+=Delta;
            Data45=Trial;
            if(Delta) RecordValue();
            ++Version;
            return true;
        }
        bool InGarage43() const {return Data44.Leased!=0;}
        const FTeam44& Team44() const {return Data44;}
        bool CanLease44() const
        {
            return !InGarage43() && PairUnlocked() && Data43.Has(1) && Jobs.Active<0 && GroceryBudget()>=FTeam44::Lease;
        }
        bool Lease44(unsigned Expected)
        {
            if(!CanLease44() || !Spend41(FTeam44::Lease,Expected)) return false;
            Data44.Leased=1; Data44.AtMove=Jobs.Completed(); return true;
        }
        bool Hire44(unsigned Expected)
        {
            if(!InGarage43() || Data44.Hired || !Spend41(FTeam44::Onboard,Expected)) return false;
            Data44.Hired=1; return true;
        }
        int SavedPairs44() const {return Data44.Leased ? Jobs.Completed()-Data44.AtMove:0;}
        int PartnerDelta44() const
        {
            return Jobs.CashDelta()+Data45.Net()+50*(SavedPairs44()+int(InGarage43() && Jobs.Active>=0 && Jobs.Active!=PairJon));
        }
        FPairQuote Quote44(int Route,bool Receipt=false) const
        {
            auto Q=FPairOrders::Quote(Route);
            if(Q.BoardIndex>=0 && InGarage43() && (!Receipt || SavedPairs44()>0))
            {
                Q.Profit+=50;
                if(Route==PairJon) Q.Credit+=50;
                else Q.Upfront-=50;
            }
            return Q;
        }
        bool CanSign44(int Route) const
        {
            return PairUnlocked() && Jobs.Available(Route) && GroceryBudget()>=Quote44(Route).Upfront;
        }
        const FExpansion43& Expansion43() const {return Data43;}
        static int EquipmentCost43(int Row) {return FExpansion43::Price(Row);}
        bool CanBuy43(int Row) const
        {
            return Row>=0 && Row<3 && !Data43.Has(Row) && GroceryBudget()>=EquipmentCost43(Row) &&
                (Row==0 ? ApprovedCount()>=2 : Row==1 ? PairUnlocked() :
                Data43.Has(0) && Data43.Has(1) && Jobs.Completed()>0);
        }
        bool Buy43(int Row,unsigned Expected)
        {
            if(!CanBuy43(Row) || !Spend41(EquipmentCost43(Row),Expected)) return false;
            Data43.Mask|=std::uint8_t(1u<<Row);
            return true;
        }
        const FResearch42& Research42() const {return Data42;}
        bool CanRelease42() const
        {
            return ApprovedCount()>0 && !Data42.Released && Data42.Proofs==3 && (AtDestination() || KitState==EKit::Empty);
        }
        bool Choose42(int Design,unsigned Expected)
        {
            if(Version!=Expected || !Data42.Choose(Design,ApprovedCount())) return false;
            ++Version; return true;
        }
        bool Prove42(int Design,int Trial,unsigned Expected)
        {
            if(Version!=Expected || !Data42.Prove(Design,Trial,ApprovedCount())) return false;
            ++Version; return true;
        }
        bool Release42(int Design,unsigned Expected)
        {
            if(Version!=Expected || !CanRelease42() || !Data42.Release(Design,ApprovedCount())) return false;
            if(KitState==EKit::Empty)
            {
                Venture.Cards[JobIndex()].Tech|=Data42.TechFor(JobIndex());
                RefreshCapacity();
            }
            ++Version; return true;
        }
        FCompanyStatement Statement() const
        {
            FCompanyStatement Report;
            Report.Opening=StartingCash;
            Report.Equipment=Gear.Spent()+Data43.Cost();
            Report.Household=HomeSpend()+RailSpend()+LeasePaid;
            // Pickup pays immediately. The buyer's transit and review do not
            // defer that sale, and an unsubmitted parts cart moves no cash.
            Report.Orders=JobIndex();
            for(int I=0; I<JobIndex(); ++I)
            {
                    Report.Revenue+=PriceFor(I)+CraftPremium(I);
                Report.CostOfSales+=ProductCost(I);
            }
            if(Order.IsShipped())
            {
                ++Report.Orders;
                Report.Revenue+=PriceFor(JobIndex())+CraftPremium(JobIndex());
                Report.CostOfSales+=CartTotal();
            }
            else if(KitState!=EKit::Empty) Report.InProgress=CartTotal();
            Report.Units=Report.Orders;

            // CedarPaid includes Jon's orders. Show his production cost and
            // fee separately even though the buyer pays us only the remainder.
            const auto AddPairs=[&Report](int Route,int Paid)
            {
                const auto Quote=FPairOrders::Quote(Route);
                Report.Orders+=Paid;
                Report.Units+=2*Paid;
                Report.Revenue+=Paid*Quote.Sale;
                Report.CostOfSales+=Paid*Quote.PartnerCost();
                Report.Fees+=Paid*Quote.Fee;
            };
            AddPairs(PairCedar,Jobs.CedarPaid-Jobs.JonPaid);
            AddPairs(PairDrift,Jobs.DriftPaid);
            AddPairs(PairJon,Jobs.JonPaid);
            Report.InProgress+=FPairOrders::Quote(Jobs.Active).Upfront;
            Report.Revenue+=BonusPaidUSD;
            Report.Fees+=ServiceData.Spent()+Data44.Spent();
            Report.CostOfSales+=Data45.Costs()-SavedPairs44()*50;
            Report.Fees+=Data45.Wages();
            Report.Orders+=Data45.Orders();
            Report.Units+=Data45.Units();
            Report.InProgress+=Data45.InProgress();
            Report.Revenue+=Data45.Revenue();
            if(Data44.Leased && Jobs.Active>=0 && Jobs.Active!=PairJon) Report.InProgress-=50;
            Report.Profit=Report.Revenue-Report.CostOfSales-Report.Fees;
            Report.Balance=Report.Opening+Report.Profit-Report.Equipment-Report.Household-Report.InProgress;
            return Report;
        }
        const FWorkshopEquipment& Equipment() const { return Gear; }
        bool PurchaseEquipment(int Item,unsigned Expected)
        {
            if (Expected!=Version || !Gear.Buy(Item,Balance,PartsReserve())) return false;
            Balance-=EquipmentCatalog[Item].Price;
            // Equipment stays in the apartment as an asset at cost.
            ++Version;
            return true;
        }
        const FProductIdentity& Brand() const { return Identity; }
        const FProductIdentity& FirstEdition() const { return Campaign == 2 ? GamerBrand : Identity; }
        const char* OriginalSeller() const { return FirstSeller; }
        // Keep each job's issuer as it was on the packing slip. Older
        // files may lack an issuer. An empty name is safer than guessing.
        const char* EditionSeller(int Layout) const
        {
            if (Layout<0 || Layout>=FamilySize()) return "";
            if (Layout>CurrentTier || (Layout==CurrentTier && DispatchState<EDispatch::Packed))
                return Identity.Company;
            const int Job=Layout+(Campaign==2 ? StarterCount : 0);
            return Job ? LaterSellers[Job-1] : OriginalSeller();
        }
        bool FirstApproved() const { return JobIndex() > 0 || AtDestination(); }
        // Return an immutable sold edition. Never describe a quote, a pickup
        // or a later rename as a customer acceptance. Gross removes household
        // shopping and partner cash movements from the contract ledger.
        struct FAcceptedEdition
        {
            const char* Seller="";
            const char* Model="";
            int GB=0,Stripe=0,Score=0;
            double ApprovedAt=-1.;
        };
        FAcceptedEdition LatestApproval() const { return ApprovalFor47(ApprovedCount()-1); }
        FAcceptedEdition ApprovalFor47(int Job) const
        {
            if(Job<0 || Job>=ApprovedCount()) return {};
            const int Target=JobCash(Job+1);
            int Previous=0;
            for(int I=1; I<History.Count; ++I)
            {
                const int Gross=History.Gross(I);
                if(Gross==History.Gross(Previous)) continue;
                if(Gross==Target)
                {
                    const double Interval=History.Time[I]-History.Time[Previous];
                    const double When=History.Time[I]+TransitFor(std::abs(Interval-LegacyPickupSeconds)<=.00001 ?
                        LegacyPickupSeconds : PickupSeconds);
                    const bool Gamer=Campaign && Job<StarterCount;
                    const int Layout=Gamer || !Campaign ? Job : Job-StarterCount;
                    const auto& Edition=Gamer ? FirstEdition() : Brand();
                    const auto& Card=JobBoard(Job);
                    return {Job ? LaterSellers[Job-1] : FirstSeller,Edition.Models[Layout],
                        Capacity(Job),Edition.Stripe[Layout],Venture.Cards[Job].Score ? Venture.Cards[Job].Score : Card.Score,When};
                }
                Previous=I;
            }
            return {};
        }
        bool SetBrand(const FProductIdentity& Updated, unsigned Expected)
        {
            if (Expected!=Version || !Updated.Valid()) return false;
            // Retain each sold edition. The founder may rename the company.
            for (int I=0; I<BoardCount; ++I)
                if (I!=CurrentTier || DispatchState>=EDispatch::Packed)
                {
                    if (Updated.Stripe[I]!=Identity.Stripe[I]) return false;
                    for(int J=0; J<21; ++J) if(Updated.Models[I][J]!=Identity.Models[I][J]) return false;
                }
            if (!(Updated==Identity)) { Identity=Updated; ++Version; }
            return true;
        }
        const FPairOrders& Pairs() const { return Jobs; }
        bool PairUnlocked() const { return CurrentTier==BoardCount-1 && AtDestination(); }
        int PairNetAt(int I) const { return I>=0 && I<History.Count ? History.PairNet[I] : 0; }
        bool StartPair(int Route, unsigned Expected)
        {
            if(Expected!=Version || !CanSign44(Route)) return false;
            int Clearing=Balance+FPairOrders::Quote(Route).Upfront-Quote44(Route).Upfront;
            if(!Jobs.Start(Route,Clearing,History.Elapsed)) return false;
            Balance=Clearing;
            RecordValue(); ++Version; return true;
        }
        bool CollectPair(unsigned Expected)
        {
            const int LocalCredit=InGarage43() && Jobs.Active==PairJon ? 50:0;
            if(Expected!=Version || !PairUnlocked() || !Jobs.Collect(Balance,History.Elapsed)) return false;
            Balance+=LocalCredit;
            RecordValue(); ++Version; return true;
        }
        // Private estimate only. Retesting an unchanged card retains its last
        // known result. At collection the settled cash and owned tools remain.
        int CompanyValue() const
        {
            const int Capital=Balance+Gear.Spent();
            if (KitState == EKit::Empty || Order.IsShipped()) return Capital;
            const int Assets = Capital + PartsCost();
            if (!QualifyingScore()) return Assets;
            return Assets + ExpectedGain(JobIndex(), DispatchState == EDispatch::Scheduled);
        }
        double ElapsedSeconds() const { return History.Elapsed; }
        // Household purchases in transit may follow settlement. Only collection
        // changes the gross value to the next contract's opening amount.
        double TransitSeconds() const
        {
            if (DispatchState != EDispatch::Collected) return 0.;
            int Sale = History.Count - 1;
            while (Sale > 0 && History.Gross(Sale) == History.Gross(Sale - 1)) --Sale;
            return History.Elapsed - History.Time[Sale];
        }
        // Existing saves retain their courier schedule. For a new workshop the
        // second minute after collection belongs to the buyer's test run.
        double CourierSeconds() const { return Gear.Mask==EquipmentLegacy ? EffectiveTransitDuration() : (EffectiveTransitDuration()>60. ? EffectiveTransitDuration()-60. : EffectiveTransitDuration()); }
        bool BuyerTesting() const { return DispatchState==EDispatch::Collected && TransitSeconds()>=CourierSeconds() && !AtDestination(); }
        bool AtDestination() const { return static_cast<float>(TransitSeconds()) >= EffectiveTransitDuration(); }
        bool CanBeginNextOrder() const { return AtDestination() && JobIndex()+1 < JobCount(); }
        int ValueCount() const { return History.Count; }
        int CompanyValueAt(int Index) const { return Index >= 0 && Index < History.Count ? History.Value[Index] : 0; }
        int HouseholdSpentAt(int Index) const { return Index >= 0 && Index < History.Count ? History.Spent[Index] : 0; }
        double ValueTimeAt(int Index) const { return Index >= 0 && Index < History.Count ? History.Time[Index] : 0.; }

        int PartsReserve() const
        {
            if (Order.IsShipped()) return ReserveAt(JobIndex()+1);
            const int Extra=ReserveAt(JobIndex()+1)-PriceFor(JobIndex());
            return (KitState==EKit::Empty ? PartsCost() : 0)+(Extra>0 ? Extra : 0);
        }
        static constexpr int ScopePrice = 120;
        static constexpr int StationPrice = 95;
        int RailSpentBits() const { return RailPaidBits; }
        int RailSpend() const { return ((RailPaidBits & 1) ? ScopePrice : 0) + ((RailPaidBits & 2) ? StationPrice : 0); }
        bool BuyRailGear(int Bit, unsigned Expected)
        {
            const int Price = Bit == 1 ? ScopePrice : Bit == 2 ? StationPrice : 0;
            if (Expected != Version || !Price || (RailPaidBits & Bit) || Price > GroceryBudget()) return false;
            Balance -= Price;
            RailPaidBits |= std::uint8_t(Bit);
            ++Version;
            return true;
        }
        int TuningBonusSpent() const { return BonusPaidUSD; }
        bool CreditTuningBonus(int Amount, unsigned Expected)
        {
            if (Expected != Version || Amount <= 0 || BonusPaidUSD + Amount > 165) return false;
            BonusPaidUSD += Amount;
            Balance += Amount;
            ++Version;
            return true;
        }
        bool PayLease(int Amount, unsigned Expected)
        {
            if (Expected!=Version || Amount<=0 || Amount%5 || Amount>GroceryBudget()) return false;
            Balance-=Amount;
            LeasePaid+=Amount;
            ++Version;
            return true;
        }
        int GroceryBudget() const { return Balance - PartsReserve() - Gear.Remaining(); }
        int SecondSpinSpent() const { return LampCost; }
        int SecondSpinPrice() const { return LampPriceAt(History.Elapsed); }
        bool BuySecondSpin(int Price,unsigned Expected)
        {
            if (Expected!=Version || LampCost || Price!=SecondSpinPrice() || Price>GroceryBudget()) return false;
            Balance-=Price;
            LampCost=Price;
            RecordValue();
            LampRow=History.Count-1;
            ++Version;
            return true;
        }
        int Stock(int Item) const { return Item >= 0 && Item < GoodCount ? Pantry.Stock[Item] : 0; }
        int GroceryCount(int Item) const { return Item >= 0 && Item < GoodCount ? Pantry.Cart[Item] : 0; }
        int GroceryPending(int Item) const { return Item >= 0 && Item < GoodCount ? Pantry.Pending[Item] : 0; }
        int GroceryTotal() const { return FHousehold::Cost(Pantry.Cart); }
        bool GroceriesOrdered() const { return Pantry.OrderedAt >= 0.; }
        bool GroceriesAtDoor() const
        {
            return GroceriesOrdered() && static_cast<float>(History.Elapsed - Pantry.OrderedAt) >= DeliverySeconds;
        }
        double GrocerySecondsLeft() const
        {
            return GroceriesOrdered() && !GroceriesAtDoor() ? DeliverySeconds - (History.Elapsed - Pantry.OrderedAt) : 0.;
        }
        bool GroceryReady() const
        {
            const int Total = GroceryTotal();
            return !GroceriesOrdered() && Total > 0 && Total <= GroceryBudget();
        }
        double PlantAgeDays(bool Desk=false) const { return (History.Elapsed - (Desk ? Pantry.LastDeskWatered : Pantry.LastWatered)) / HouseholdDay; }
        EPlant PlantState(bool Desk=false) const
        {
            const double Days = PlantAgeDays(Desk);
            return Days >= 6. ? EPlant::Dead : Days >= 3. ? EPlant::Wilting : EPlant::Healthy;
        }
        int CartCount(int Item) const { return Item >= 0 && Item < PartCount ? Quantities[Item] : 0; }
        int CartTotal() const
        {
            int Total = 0;
            for (int Item = 0; Item < PartCount; ++Item)
                Total += Quantities[Item] * Catalog(Item).Price;
            return Total;
        }
        bool CartReady() const
        {
            if (KitState != EKit::Empty || Balance < CartTotal()) return false;
            for (int Item = 0; Item < PartCount; ++Item)
                if (Quantities[Item] != Required(Item)) return false;
            return true;
        }
        int UnpackedCount() const { return Unpacked; }
        bool IsRunning() const { return Remaining > 0.f; }
        float Progress() const { return IsRunning() ? static_cast<float>(1. - Remaining / BenchmarkSeconds) : 0.f; }
        int Fitted() const { return Order.Lab.Fitted(); }
        int ChipsFitted() const { return Order.Lab.ChipsFitted(); }
        int ChipsRequired() const { return Order.Lab.ChipsRequired(); }
        bool Assembled() const { return Order.Lab.Assembled(); }
        bool HasResult() const { return KitState == EKit::AtBench && !IsRunning() && Order.Lab.LastScore() > 0; }
        bool MeetsSpec() const { return HasResult() && QualifyingScore(); }
        bool WasTested(int Index) const { return Order.Lab.WasTested(Index); }

        FCompanySnapshot Snapshot() const
        {
            FCompanySnapshot Saved;
            Saved.FormatVersion = FCompanySnapshot::CurrentFormat;
            Saved.Tier = CurrentTier;
            Saved.Campaign=Campaign;
            Saved.GamerBrand=GamerBrand;
            Saved.Kit = KitState;
            for (int Item = 0; Item < PartCount; ++Item) Saved.Cart[Item] = Quantities[Item];
            Saved.Unpacked = Unpacked;
            Saved.Cash = Balance;
            Saved.DeliveryElapsed = KitState == EKit::Ordered ? DeliveryElapsed : 0.;
            Saved.BenchmarkRemaining = Remaining;
            Saved.Selection = Order.Lab.Selection();
            Saved.Dispatch = DispatchState;
            Saved.PickupRemaining = PickupRemaining;
            Saved.History = History;
            Saved.Household = Pantry;
            Saved.SecondSpin = LampCost;
            Saved.LeasePaid=LeasePaid;
            Saved.RailPaid = RailPaidBits;
            Saved.Product=Venture;
            std::memcpy(Saved.CraftMarks,Marks,sizeof(Marks));
            Saved.Service=ServiceData;
            Saved.Line45=Data45;
            Saved.Team44=Data44;
            Saved.Expansion43=Data43;
            Saved.Research42=Data42;
            Saved.TuningBonusCash = static_cast<std::uint16_t>(BonusPaidUSD);
            Saved.Equipment = Gear;
            Saved.Pairs=Jobs;
            Saved.Brand=Identity;
            std::memcpy(Saved.FirstSeller, FirstSeller, sizeof(FirstSeller));
            std::memcpy(Saved.LaterSellers, LaterSellers, sizeof(LaterSellers));
            for (int I = 0; I < BoardCount; ++I)
            {
                const auto& Sample = Order.Lab.Samples[I];
                Saved.Stages[I] = Sample.Stage;
                Saved.Chips[I] = Sample.Chips;
                Saved.Scores[I] = Sample.Score;
                Saved.ResultValid[I] = Sample.ResultValid;
                if (I<=CurrentTier && Order.Lab.WasTested(I) && Order.HasReference() && Order.Reference().MemoryGB == BoardAt(I).MemoryGB)
                    Saved.ReferenceIndex = I;
            }
            return Saved;
        }

        bool Restore(const FCompanySnapshot& Saved)
        {
            if (Saved.FormatVersion != FCompanySnapshot::CurrentFormat ||
                Saved.Kit < EKit::Empty || Saved.Kit > EKit::AtBench ||
                Saved.Dispatch < EDispatch::Bench || Saved.Dispatch > EDispatch::Sealed ||
                Saved.Campaign<0 || Saved.Campaign>2 || !Saved.GamerBrand.Valid() ||
                (Saved.Campaign!=2 && !(Saved.GamerBrand==FProductIdentity{})) ||
                Saved.Tier < 0 || Saved.Tier >= (Saved.Campaign==1 ? StarterCount : BoardCount) ||
                Saved.Selection < 0 || Saved.Selection > Saved.Tier ||
                Saved.ReferenceIndex < -1 || Saved.ReferenceIndex > Saved.Tier)
                return false;
            if (!(Saved.DeliveryElapsed >= 0. && Saved.DeliveryElapsed < DeliverySeconds &&
                  static_cast<float>(Saved.DeliveryElapsed) < DeliverySeconds) ||
                (Saved.Kit != EKit::Ordered && Saved.DeliveryElapsed != 0.) ||
                Saved.DeliveryElapsed > Saved.History.Elapsed ||
                (Saved.Kit >= EKit::Delivered && static_cast<float>(Saved.History.Elapsed) < DeliverySeconds) ||
                !(Saved.BenchmarkRemaining >= 0.f && Saved.BenchmarkRemaining <= BenchmarkSeconds) ||
                !(Saved.PickupRemaining >= 0. && Saved.PickupRemaining <= PickupSeconds) ||
                (Saved.Dispatch == EDispatch::Scheduled) != (Saved.PickupRemaining > 0.))
                return false;

            // Reconstruct a candidate without replaying purchases, test runs or payments.
            FCompanySimulation Next;
            Next.CurrentTier = Saved.Tier;
            Next.Campaign=Saved.Campaign;
            Next.GamerBrand=Saved.GamerBrand;
            Next.Order.Lab.StarterFamily=Next.Starter();
            if (!Saved.Brand.Valid() || !Saved.Pairs.Valid(Saved.History.Elapsed)) return false;
            const int Packed=Next.JobIndex()+(Saved.Dispatch>=EDispatch::Packed ? 1 : 0);
            for (int I=0; I<StarterCount+BoardCount; ++I)
            {
                const auto& Seller=I ? Saved.LaterSellers[I-1] : Saved.FirstSeller;
                if (Seller[0])
                {
                    if (I>=Packed || !FProductIdentity::Label(Seller)) return false;
                }
                else for (char C : Seller) if (C) return false;
            }
            std::memcpy(Next.FirstSeller, Saved.FirstSeller, sizeof(Next.FirstSeller));
            std::memcpy(Next.LaterSellers, Saved.LaterSellers, sizeof(Next.LaterSellers));
            Next.Identity=Saved.Brand;
            Next.Venture=Saved.Product;
            if(!Next.Venture.Valid(Next.JobIndex(),Next.JobIndex()+int(Saved.Dispatch==EDispatch::Collected))) return false;
            Next.Jobs=Saved.Pairs;
            Next.ServiceData=Saved.Service;
            Next.Data45=Saved.Line45;
            // Validate bounded counters before they can enter cash arithmetic.
            if(!Next.Data45.Valid({true,8,int(Saved.Research42.Released),true,7,Saved.History.Elapsed,0})) return false;
            Next.Data44=Saved.Team44;
            if(!Next.Data44.Valid(true,Next.Jobs.Completed())) return false;
            Next.Data43=Saved.Expansion43;
            Next.Data42=Saved.Research42;
            if(!Next.ServiceData.Valid(Next.JobCount()) || (Next.ServiceData.DamageMask>>(Next.Tier()+1)) ||
               (Next.ServiceData.DamageMask && Saved.Kit!=EKit::AtBench)) return false;
            if (Saved.SecondSpin!=0 && Saved.SecondSpin!=9 && Saved.SecondSpin!=12 && Saved.SecondSpin!=15) return false;
            Next.LampCost=Saved.SecondSpin;
            for(int I=0;I<StarterCount+BoardCount;++I)
            {
                const int M=Saved.CraftMarks[I];
                if(M && (I>Next.JobIndex() || !Craft::Valid(M,Next.Capacity(I)))) return false;
                Next.Marks[I]=std::uint8_t(M);
            }
            for(int I=0;I<=Next.JobIndex();++I)
            {
                const auto& E=Next.Venture.Cards[I];
                if ((E.Tech&~1023)!=Next.Data42.TechFor(I) || !Next.ValidQuote(I) ||
                    (E.Extra && Next.JobBoard(I).ChipsRequired()>6) || Next.ProductCost(I)>=Next.PriceFor(I)-10 || (I==Next.JobIndex() && E.Look!=Next.Venture.CurrentLook())) return false;
            }
            Next.RefreshCapacity();
            if (Saved.TuningBonusCash > 165) return false;
            if (!Saved.Household.Valid(Saved.History.Elapsed, Next.JobCash(Next.JobCount())+Next.Jobs.Profit()+50*Next.SavedPairs44()+Next.Data45.Revenue()-Next.Data45.Costs()+Saved.TuningBonusCash-Next.LampCost)) return false;
            Next.Gear = Saved.Equipment;
            if (!Next.Gear.Valid() || (!Next.Gear.Complete() &&
                (Saved.Campaign!=1 || Saved.Tier!=0 || (Saved.Kit!=EKit::Empty && !Next.Gear.BuildReady()) || Saved.Dispatch>EDispatch::Packed))) return false;
            Next.Pantry = Saved.Household;
            if (Saved.RailPaid > 3) return false;
            Next.RailPaidBits = Saved.RailPaid;
            if (Saved.LeasePaid<0 || Saved.LeasePaid>1000000 || Saved.LeasePaid%5) return false;
            Next.LeasePaid=Saved.LeasePaid;
            Next.BonusPaidUSD = Saved.TuningBonusCash;
            Next.Balance = Next.JobCash(Next.JobIndex()) + Next.BonusPaidUSD - Next.HomeSpend() - Next.Gear.Spent() - Next.RailSpend() - Next.LeasePaid - Next.OperatingCosts41();
            Next.KitState = Saved.Kit;
            // Unpaid baskets can be partial. A paid order has a fixed manifest.
            for (int Item = 0; Item < PartCount; ++Item)
            {
                const int Count = Saved.Cart[Item];
                if (Count < 0 || Count > Next.Required(Item) ||
                    (Saved.Kit != EKit::Empty && Count != Next.Required(Item)))
                    return false;
                Next.Quantities[Item] = Count;
            }
            if (Saved.Unpacked < 0 || Saved.Unpacked > Next.Pieces() ||
                (Saved.Unpacked > 0 && Saved.Unpacked < Next.Pieces() &&
                    Next.PieceAt(Saved.Unpacked - 1) == Next.PieceAt(Saved.Unpacked)) ||
                (Saved.Kit < EKit::Delivered && Saved.Unpacked != 0) ||
                (Saved.Kit >= EKit::Stored) != (Saved.Unpacked == Next.Pieces()))
                return false;
            Next.Unpacked = Saved.Unpacked;
            Next.DeliveryElapsed = Saved.DeliveryElapsed;
            Next.Remaining = Saved.BenchmarkRemaining;
            auto& Lab = Next.Order.Lab;
            if (Saved.Kit != EKit::AtBench && Saved.Selection != Saved.Tier)
                return false;
            Lab.Selected = Saved.Selection;
            for (int I = 0; I < BoardCount; ++I)
            {
                const int Stage = Saved.Stages[I];
                const int Chips = Saved.Chips[I];
                const int Needed = Next.BoardAt(I).ChipsRequired();
                const int Score = Saved.Scores[I];
                const bool ValidResult = Saved.ResultValid[I];
                if (Stage < 0 || Stage > FDesignSession::CompleteStage ||
                    Chips < 0 || Chips > Needed || (Stage == 0 && Chips != 0) ||
                    (Stage >= 2) != (Chips == Needed) ||
                    Score < 0 || (Score != 0 && (Score < Next.BoardAt(I).Score / 3 || Score > Next.BoardAt(I).Score * 2)) ||
                    (ValidResult && (Stage != FDesignSession::CompleteStage || Score == 0)) ||
                    ((Saved.Kit != EKit::AtBench || I > Saved.Tier) && (Stage != 0 || Score != 0 || ValidResult)))
                    return false;
                // A tested sample can have parts removed while its score stays in the log;
                // ResultValid tracks whether the current assembly passed a fresh benchmark.
                Lab.Samples[I] = {Stage, Chips, Score, ValidResult};
            }
            if (Next.IsRunning() && !Next.Assembled()) return false;
            if (Saved.ReferenceIndex >= 0)
            {
                if (!Lab.WasTested(Saved.ReferenceIndex)) return false;
                Next.Order.Snapshot = Next.BoardAt(Saved.ReferenceIndex);
            }
            if (Saved.Kit != EKit::Empty) Next.Balance -= Next.CartTotal();
            if (Saved.Dispatch != EDispatch::Bench && !Next.MeetsSpec()) return false;
            const int ActiveMarks=Next.Marks[Next.JobIndex()];
            if ((ActiveMarks && Saved.Stages[Saved.Tier]<2) ||
                ((ActiveMarks & Craft::Stable) && (!Saved.ResultValid[Saved.Tier] ||
                Saved.Scores[Saved.Tier]<Next.RequiredScore() ||
                ((ActiveMarks & Craft::Fast) && Saved.Scores[Saved.Tier]*10LL<Next.RequiredScore()*11LL) ||
                (Saved.Selection==Saved.Tier && Saved.BenchmarkRemaining>0.)))) return false;
            Next.DispatchState = Saved.Dispatch;
            Next.PickupRemaining = Saved.PickupRemaining;
            if (Saved.Dispatch == EDispatch::Collected) Next.CreditSale();
            Next.Balance+=Next.PartnerDelta44();
            if (Saved.Cash != Next.Balance || Next.GroceryBudget() < 0 ||
                !Next.ValidHistory(Saved.History, Next.PickupPeriod)) return false;
            Next.History = Saved.History;
            if(Next.Credits()<0 || !Next.Data42.Valid(Next.ApprovedCount()) || !Next.Data43.Valid(Next.ApprovedCount(),Next.PairUnlocked(),Next.Jobs.Completed()) || !Next.Data44.Valid(Next.PairUnlocked() && Next.Data43.Has(1),Next.Jobs.Completed()) || !Next.Data45.Valid(Next.Context45()) || !Next.ValidService41() ||
               (Next.PowerDamaged41(Next.Order.Lab.Selection()) && (Next.IsRunning() || Next.HasResult() || Next.Dispatch()!=EDispatch::Bench))) return false;
            if (!(Next.Jobs==FPairOrders{}))
            {
                if (!Next.PairUnlocked()) return false;
                const double Unlock=Next.History.Elapsed-Next.TransitSeconds()+Next.EffectiveTransitDuration();
                if(!Next.Jobs.Valid(Next.History.Elapsed,Unlock-0.00001)) return false;
            }
            Next.Version = Version + 1; // Invalidate any review open before loading.
            *this = Next;
            return true;
        }

        bool ChangeGrocery(int Item, int Delta, unsigned Expected)
        {
            if (Expected != Version || GroceriesOrdered() || Item < 0 || Item >= GoodCount || Delta == 0)
                return false;
            int& Count = Pantry.Cart[Item];
            if (Delta < -Count || Delta > MaxGroceryPacks - Count) return false;
            Count += Delta;
            ++Version;
            return true;
        }

        bool BuyGroceries(unsigned Expected)
        {
            if (Expected != Version || !GroceryReady()) return false;
            Balance -= GroceryTotal();
            for (int I = 0; I < GoodCount; ++I)
            {
                Pantry.Purchased[I] += Pantry.Cart[I];
                Pantry.Pending[I] = Pantry.Cart[I];
                Pantry.Cart[I] = 0;
            }
            Pantry.OrderedAt = History.Elapsed;
            RecordValue();
            ++Version;
            return true;
        }

        bool CollectGroceries(unsigned Expected)
        {
            if (Expected != Version || !GroceriesAtDoor()) return false;
            for (int I = 0; I < GoodCount; ++I)
            {
                Pantry.Stock[I] += Pantry.Pending[I] * Goods[I].Portions;
                Pantry.Pending[I] = 0;
            }
            Pantry.OrderedAt = -1.;
            ++Version;
            return true;
        }

        bool Consume(int Item, unsigned Expected)
        {
            if (Expected != Version || Item == GoodHouseplant || !Stock(Item)) return false;
            --Pantry.Stock[Item];
            ++Version;
            return true;
        }

        bool WaterPlant(unsigned Expected,bool Desk=false)
        {
            if (Expected != Version || PlantState(Desk) == EPlant::Dead || History.Elapsed == (Desk ? Pantry.LastDeskWatered : Pantry.LastWatered))
                return false;
            (Desk ? Pantry.LastDeskWatered : Pantry.LastWatered) = History.Elapsed;
            ++Version;
            return true;
        }

        bool ReplacePlant(unsigned Expected,bool Desk=false)
        {
            if (Expected != Version || PlantState(Desk) != EPlant::Dead || !Stock(GoodHouseplant)) return false;
            --Pantry.Stock[GoodHouseplant];
            (Desk ? Pantry.LastDeskWatered : Pantry.LastWatered) = History.Elapsed;
            ++Version;
            return true;
        }

        bool ChangeCart(int Item, int Delta, unsigned Expected)
        {
            if (Expected != Version || KitState != EKit::Empty || Item < 0 || Item >= PartCount || Delta == 0)
                return false;
            int& Count = Quantities[Item];
            // Compare before adding so even the largest signed delta is harmless.
            if (Delta < -Count || Delta > Required(Item) - Count) return false;
            Count += Delta;
            ++Version;
            return true;
        }

        bool Checkout(unsigned Expected)
        {
            if (!Gear.BuildReady() || !CartReady() || !MoveKit(Expected, EKit::Empty, EKit::Ordered)) return false;
            Balance -= CartTotal();
            return true;
        }

        bool UnpackOne(unsigned Expected)
        {
            // Each catalog line travels as one package, including the memory tray.
            const int Item = PieceAt(Unpacked);
            return Item >= 0 && StorePieces(Unpacked + Required(Item), Expected);
        }

        // Shortcuts for direct-to-bench development and regression test fixtures.
        bool BuyKit(unsigned Expected)
        {
            if (Expected != Version || !Gear.BuildReady() || KitState != EKit::Empty || Balance < PartsCost()) return false;
            for (int Item = 0; Item < PartCount; ++Item) Quantities[Item] = Required(Item);
            return Checkout(Expected);
        }
        bool Unpack(unsigned Expected) { return StorePieces(Pieces(), Expected); }

        bool TakeKit(unsigned Expected) { return MoveKit(Expected, EKit::Stored, EKit::Carried); }
        bool SetDown(unsigned Expected) { return MoveKit(Expected, EKit::Carried, EKit::AtBench); }

        bool Select(int Index, unsigned Expected)
        {
            if (!CanUseBench(Expected) || Index > CurrentTier || Index == Order.Lab.Selection() ||
                !Order.Lab.Select(Index))
                return false;
            // Changing boards cancels the previous run without recording a result.
            Remaining = 0.f;
            RecordValue();
            ++Version;
            return true;
        }

        bool FitNext(unsigned Expected)
        {
            if (!CanUseBench(Expected) || IsRunning() || !Order.Lab.FitNext())
                return false;
            RecordValue();
            ++Version;
            return true;
        }

        bool UndoFit(unsigned Expected)
        {
            if (!CanUseBench(Expected) || IsRunning() || !Order.Lab.UndoFit())
                return false;
            if(Order.Lab.Selection()==CurrentTier)
                Marks[JobIndex()] &= Fitted()<2 ? 0 : Fitted()==2 ? (Craft::Joints|Craft::Film) : Craft::Prep;
            RecordValue();
            ++Version;
            return true;
        }

        void BreakSeal()
        {
            if(IsRunning() || !HasResult() || DispatchState!=EDispatch::Bench) return;
            Order.Lab.InvalidateResult();
            if(Order.Lab.Selection()==CurrentTier) Marks[JobIndex()] &= Craft::Prep;
            RecordValue();
            ++Version;
        }

        bool StartBenchmark(unsigned Expected)
        {
            if (!CanUseBench(Expected) || IsRunning() || !Assembled() || PowerDamaged41(Order.Lab.Selection()))
                return false;
            if (Order.Lab.Selection()==CurrentTier) Marks[JobIndex()] &= Craft::Prep;
            PendingFaultTick=-1;
            PendingScore=0;
            Remaining = BenchmarkSeconds;
            ++Version;
            return true;
        }

        void ScheduleBenchmark(int Tick,int Score)
        {
            if(!IsRunning()) return;
            PendingFaultTick=Tick;
            PendingScore=Score;
        }
        void AbortBenchmark()
        {
            if (!IsRunning())
                return;
            Remaining = 0.;
            Order.Lab.InvalidateResult();
            RecordValue();
            ++Version;
        }

        void OverrideBenchmarkScore(int RecordedScore)
        {
            if (!HasResult() || RecordedScore <= 0)
                return;
            Order.Lab.Benchmark(RecordedScore);
            RecordValue();
            ++Version;
        }

        void Advance(float Seconds)
        {
            if (!(Seconds > 0.f) || !std::isfinite(Seconds)) return;
            const bool InTransit = GroceriesOrdered() && !GroceriesAtDoor();
            const EPlant Previous = PlantState(), PreviousDesk=PlantState(true);
            const bool Ready=Jobs.Ready(History.Elapsed);
            History.Elapsed += Seconds;
            AdvanceService41();
            if(!Ready && Jobs.Ready(History.Elapsed)) ++Version;
            if ((InTransit && GroceriesAtDoor()) || Previous != PlantState() || PreviousDesk != PlantState(true)) ++Version;
            if (DispatchState == EDispatch::Scheduled)
            {
                PickupRemaining -= Seconds;
                if (static_cast<float>(PickupPeriod - PickupRemaining) < PickupPeriod) return;

                // Timestamp payment at pickup so any excess tick time counts in transit.
                const double Overshoot = PickupRemaining < 0. ? -PickupRemaining : 0.;
                PickupRemaining = 0.;
                DispatchState = EDispatch::Collected;
                CreditSale();
                RecordValue(Overshoot);
                AdvanceService41();
                ++Version;
                return;
            }
            if (KitState == EKit::Ordered)
            {
                // Accumulate frame deltas in double precision and compare at the
                // input clock's precision so different frame rates finish together.
                DeliveryElapsed += Seconds;
                if (static_cast<float>(DeliveryElapsed) >= DeliverySeconds)
                    MoveKit(Version, EKit::Ordered, EKit::Delivered);
                return;
            }
            if (!IsRunning())
                return;
            // Sum frame deltas in double precision. Compare elapsed time once at
            // the input clock's precision so 12 s at 60 Hz and 144 Hz finish alike.
            if(PendingFaultTick>=0 && (BenchmarkSeconds-Remaining+Seconds)*20.+.0001>=PendingFaultTick)
            {
                AbortBenchmark();
                return;
            }
            Remaining -= Seconds;
            if (static_cast<float>(BenchmarkSeconds - Remaining) < BenchmarkSeconds)
                return;
            const double Overshoot = Remaining < 0. ? -Remaining : 0.;
            Remaining = 0.f;
            if(PendingScore>0) Order.Lab.Benchmark(PendingScore);
            else Order.Lab.Benchmark();
            RecordValue(Overshoot);
            ++Version;
        }

        bool Mount(unsigned Expected,bool ReplaceRun=false)
        {
            if (!CanUseBench(Expected) || !HasResult() ||
                (!ReplaceRun && Order.HasReference() && Order.Reference().MemoryGB == Order.Lab.Board().MemoryGB) ||
                !Order.Mount())
                return false;
            ++Version;
            return true;
        }

        bool LiftCard(unsigned Expected)
        {
            return !PowerDamaged41(Order.Lab.Selection()) && MeetsSpec() && MoveCard(Expected, EDispatch::Bench, EDispatch::Carrying);
        }
        bool ReturnCard(unsigned Expected)
        {
            // Only packing commits the seller. Returning the same physical
            // sample keeps its fitted parts, test history and comparison.
            if(!MoveCard(Expected, EDispatch::Carrying, EDispatch::Bench)) return false;
            ServiceData.Turn[JobIndex()]=0;
            return true;
        }
        bool PackCard(unsigned Expected)
        {
            if (!MoveCard(Expected, EDispatch::Carrying, EDispatch::Packed)) return false;
            auto& Seller=JobIndex() ? LaterSellers[JobIndex()-1] : FirstSeller;
            std::memcpy(Seller, Identity.Company, sizeof(Seller));
            return true;
        }
        bool UnpackCard(unsigned Expected)
        {
            // Allow taking a packed GPU back out before a shipping label is printed.
            if(!MoveCard(Expected, EDispatch::Packed, EDispatch::Carrying)) return false;
            auto& FormerSeller=JobIndex() ? LaterSellers[JobIndex()-1] : FirstSeller;
            std::memset(FormerSeller,0,sizeof(FormerSeller));
            return true;
        }
        bool PrintLabel(unsigned Expected) { return Gear.Has(EquipPrinter) && MoveCard(Expected, EDispatch::Packed, EDispatch::Printed); }
        bool TakeLabel(unsigned Expected) { return MoveCard(Expected, EDispatch::Printed, EDispatch::LabelInHand); }
        bool ApplyLabel(unsigned Expected) { return MoveCard(Expected, EDispatch::LabelInHand, EDispatch::Sealed); }
        bool TakeParcel(unsigned Expected) { return MoveCard(Expected, EDispatch::Sealed, EDispatch::Labelled); }
        bool StageBox(unsigned Expected) { return MoveCard(Expected, EDispatch::Labelled, EDispatch::Staged); }
        bool SchedulePickup(unsigned Expected)
        {
            if (!MeetsSpec() || !MoveCard(Expected, EDispatch::Staged, EDispatch::Scheduled)) return false;
            PickupPeriod = PickupSeconds;
            PickupRemaining = PickupPeriod;
            RecordValue();
            return true;
        }

        bool BeginNextOrder(unsigned Expected)
        {
            if (Expected != Version || !CanBeginNextOrder()) return false;
            FCompanySimulation Next;
            const bool Graduate=Starter() && CurrentTier+1==StarterCount;
            Next.Campaign=Graduate ? 2 : Campaign;
            Next.GamerBrand=Graduate ? Identity : GamerBrand;
            std::memcpy(Next.FirstSeller, FirstSeller, sizeof(FirstSeller));
            std::memcpy(Next.LaterSellers, LaterSellers, sizeof(LaterSellers));
            Next.Order.Lab.StarterFamily=Next.Starter();
            Next.CurrentTier = Graduate ? 0 : CurrentTier + 1;
            Next.Order.Lab.Select(Next.CurrentTier);
            Next.History = History;
            Next.Pantry = Pantry;
            Next.LampCost=LampCost;
            Next.RailPaidBits=RailPaidBits;
            AdvanceService41();
            Next.ServiceData=ServiceData;
            Next.Data45=Data45;
            Next.Data44=Data44;
            Next.Data43=Data43;
            Next.Data42=Data42;
            Next.ServiceData.DamageMask=0;
            Next.LeasePaid=LeasePaid;
            std::memcpy(Next.Marks,Marks,sizeof(Marks));
            Next.BonusPaidUSD=BonusPaidUSD;
            Next.LampRow=LampRow;
            Next.Gear = Gear;
            if(Graduate)
            {
                for(int I=0;I<21;++I) Next.Identity.Company[I]=Identity.Company[I];
            }
            else Next.Identity = Identity;
            Next.Venture=Venture;
            if(Next.Venture.PendingLook>=0) Next.Venture.Apply(Next.Venture.PendingLook);
            Next.Venture.PendingLook=-1;
            Next.Venture.Generation=Next.JobIndex()+1;
            Next.Venture.Cards[Next.JobIndex()].Look=Next.Venture.CurrentLook();
            Next.Venture.Cards[Next.JobIndex()].Tech=Next.Venture.Research|Data42.TechFor(Next.JobIndex());
            Next.Balance = Balance;
            Next.Version = Version + 1;
            *this = Next;
            return true;
        }

        bool Replay(unsigned Expected)
        {
            if (Expected != Version || !Order.IsShipped())
                return false;
            *this = Campaign ? NewCompany(Gear.Mask==EquipmentLegacy) : FCompanySimulation{};
            Version = Expected + 1; // Reject commands still in flight from the previous order.
            return true;
        }

    private:
        void RefreshCapacity()
        {
            auto& Lab=Order.Lab;
            Lab.ExpandedIndex=-1;
            if(!BuildSpec().Extra) return;
            Lab.Expanded=Lab.BoardAt(CurrentTier);
            Lab.Expanded.MemoryGB=Capacity(JobIndex());
            Lab.Expanded.CostUSD=PartsCost();
            Lab.ExpandedIndex=CurrentTier;
        }
        int HomeSpend() const { return FHousehold::Cost(Pantry.Purchased)+LampCost; }
        static int LampPriceAt(double Seconds)
        {
            // Mirror WorldClock.h's 09:43 start and local midnight without an engine dependency.
            const double Minutes=(Seconds>1.e12 ? 1.e12 : Seconds)/3.+583.;
            return 9+3*(int(std::floor(Minutes/1440.))%3);
        }
        bool QualifyingScore() const
        {
            return Order.Lab.InstalledMemoryGB() >= BoardAt(CurrentTier).MemoryGB &&
                   Order.Lab.LastScore() >= RequiredScore();
        }

        int ExpectedGain(int I, bool Scheduled) const
        {
            const int Net = PriceFor(I)-ProductCost(I);
            return Net * (Scheduled ? 3 : 2) / 4;
        }

        void RecordValue(double Overshoot = 0.)
        {
            const int Value = CompanyValue() - BonusPaidUSD + RailSpend() + LeasePaid + OperatingCosts41();
            if (History.Count && History.Value[History.Count - 1] == Value) return;
            LampRow=History.MakeRoom(LampRow);
            History.Time[History.Count] = History.Elapsed - Overshoot;
            History.PairNet[History.Count] = PartnerDelta44();
            History.Spent[History.Count] = HomeSpend();
            History.Value[History.Count++] = Value;
        }

        static constexpr float LegacyPickupSeconds = 6.f;
        static constexpr double TransitFor(float Period)
        {
            return Period == LegacyPickupSeconds ? 60. : TransitDuration;
        }

        bool ValidHistory(const FCompanyHistory& Log, float& ActivePeriod)
        {
            if (Log.Count < 1 || Log.Count > FCompanyHistory::Capacity ||
                !std::isfinite(Log.Elapsed) || Log.Elapsed < 0. ||
                Log.Time[0] != 0. || Log.Value[0] != StartingCash || Log.Spent[0] != 0 ||
                Log.Spent[Log.Count - 1] != HomeSpend() ||
                Log.PairNet[0]!=0 || Log.PairNet[Log.Count-1]!=PartnerDelta44() ||
                Log.Value[Log.Count - 1] != CompanyValue() - BonusPaidUSD + RailSpend() + LeasePaid + OperatingCosts41()) return false;

            if (!LampCost) return ValidEvents(Log,ActivePeriod,0);
            // Identically priced baskets are legal. Try each matching debit
            // until the remaining rows independently validate as groceries.
            for (int I=1; I<Log.Count; ++I)
            {
                if (static_cast<long long>(Log.Spent[I])-Log.Spent[I-1]!=LampCost ||
                    !ValidEvents(Log,ActivePeriod,I)) continue;
                LampRow=I;
                return true;
            }
            return false;
        }

        bool ValidEvents(const FCompanyHistory& Log,float& ActivePeriod,int Lamp) const
        {
            // Rebuild the contract-only timeline. The original gross values
            // distinguish payment from a purchase or an edit of the same card.
            FCompanyHistory Contracts;
            Contracts.Elapsed = Log.Elapsed;
            Contracts.Value[Contracts.Count++] = StartingCash;
            int Paid = 0;
            double LastShop = -1.;
            int LastBill = 0;
            for (int I = 1; I < Log.Count; ++I)
            {
                const int Reserve = Paid<JobCount() ? ProductCost(Paid)+std::max(0,ReserveAt(Paid+1)-PriceFor(Paid)) : 0;
                if (!(Log.Time[I] >= Log.Time[I - 1] && Log.Time[I] <= Log.Elapsed) ||
                    Log.PairNet[I] < -1140-(Data44.Leased?16*FLine45::Material+8*FLine45::Wage:0) ||
                    Log.PairNet[I]>Jobs.Profit()+50*SavedPairs44()+Data45.Revenue()-Data45.Costs() ||
                    (Paid<JobCount() && Log.PairNet[I]!=0) ||
                    Log.Value[I] < 0 || Log.Value[I] > JobCash(JobCount())+Log.PairNet[I] ||
                    Log.Spent[I] < Log.Spent[I - 1] || Log.Spent[I] > JobCash(Paid)+Log.PairNet[I]+BonusPaidUSD - Reserve)
                    return false;
                const int Bill = Log.Spent[I] - Log.Spent[I - 1];
                if (I==Lamp)
                {
                    if (Log.Gross(I)!=Log.Gross(I-1) || Log.PairNet[I]!=Log.PairNet[I-1] ||
                        LampPriceAt(Log.Time[I])!=LampCost) return false;
                    continue;
                }
                if (Log.Gross(I) == Log.Gross(I - 1))
                {
                    if (Paid==JobCount() && Log.PairNet[I]!=Log.PairNet[I-1] && !Bill) continue;
                    if (Bill < Goods[GoodRamen].Price ||
                        (LastShop >= 0. && static_cast<float>(Log.Time[I] - LastShop) < DeliverySeconds))
                        return false;
                    LastShop = Log.Time[I];
                    LastBill = Bill;
                    continue;
                }
                // Only a full history can fold an older spend into a later
                // contract event. The latest order must still have its own row.
                if (Bill && (Log.Count < Log.Capacity - 1 || Log.Spent[I] == HomeSpend()-(I<Lamp ? LampCost : 0)))
                    return false;
                Contracts.Time[Contracts.Count] = Log.Time[I];
                Contracts.Value[Contracts.Count++] = Log.Gross(I);
                if (Paid < JobCount() && Log.Gross(I) == JobCash(Paid + 1)) ++Paid;
            }
            if (GroceriesOrdered())
            {
                if (LastShop != Pantry.OrderedAt || LastBill != FHousehold::Cost(Pantry.Pending)) return false;
            }
            else if (LastShop >= 0. && static_cast<float>(Log.Elapsed - LastShop) < DeliverySeconds)
                return false;
            return ValidContracts(Contracts, ActivePeriod);
        }

        bool ValidContracts(const FCompanyHistory& Log, float& ActivePeriod) const
        {
            // A later contract needs every earlier payment and the buyer's transit wait.
            constexpr double Tolerance = .00001;
            double EarliestStart = 0.;
            int Event = 1;
            for (int Level = 0; Level <= JobIndex(); ++Level)
            {
                const int Opening = JobCash(Level);
                const int Tested = Opening + ExpectedGain(Level, false);
                const int Booked = Opening + ExpectedGain(Level, true);
                const bool Active = Level == JobIndex();
                if (Active)
                {
                    double RequiredTime = KitState >= EKit::Delivered ? DeliverySeconds : DeliveryElapsed;
                    for (int I = 0; I <= CurrentTier; ++I)
                        if (WasTested(I)) RequiredTime += BenchmarkSeconds;
                    if (IsRunning()) RequiredTime += BenchmarkSeconds - Remaining;
                    // A completed lap can miss the contract. Such a sample has
                    // a score but no increase in company value unless an older
                    // attempt qualified. A passing score always has that row.
                    const bool HasEstimate=Event < Log.Count && Log.Value[Event] == Tested;
                    const int SampleScore=Order.Lab.Samples[CurrentTier].Score;
                    if (Log.Elapsed + Tolerance < EarliestStart + RequiredTime ||
                        (HasEstimate && !SampleScore) || (!HasEstimate && SampleScore>=RequiredScore())) return false;
                }

                // Switching designs or removing parts can temporarily undo the estimate.
                while (Event < Log.Count && Log.Value[Event] == Tested)
                {
                    if (Log.Time[Event] + Tolerance < EarliestStart + DeliverySeconds + BenchmarkSeconds)
                        return false;
                    ++Event;
                    if (Event >= Log.Count || Log.Value[Event] != Opening) break;
                    ++Event;
                }

                if (Active && DispatchState != EDispatch::Scheduled && DispatchState != EDispatch::Collected)
                    return Event == Log.Count;
                if (Event >= Log.Count || Log.Value[Event - 1] != Tested || Log.Value[Event] != Booked)
                    return false;
                // Format 6 records the booking and settlement timestamps, or
                // elapsed time plus the pending countdown. Check each contract
                // independently so an older receipt can precede a new booking.
                const double BookedAt = Log.Time[Event++];
                const bool Pending = Active && DispatchState == EDispatch::Scheduled;
                if (Pending)
                {
                    if (Event != Log.Count) return false;
                }
                else if (Event >= Log.Count || Log.Value[Event] != JobCash(Level + 1))
                    return false;
                const double Interval = Pending ? Log.Elapsed - BookedAt + PickupRemaining
                                                : Log.Time[Event] - BookedAt;
                const float Period = std::abs(Interval - LegacyPickupSeconds) <= Tolerance
                    ? LegacyPickupSeconds : PickupSeconds;
                if (std::abs(Interval - Period) > Tolerance || (Pending && PickupRemaining > Period))
                    return false;
                if (Active) ActivePeriod = Period;
                if (Pending) return true;
                EarliestStart = Log.Time[Event++] + TransitFor(Period);
            }
            return Event == Log.Count;
        }

        void CreditSale()
        {
            // The parts were paid for at checkout. Maya buys the physical card.
            Order.Fulfilled = Order.Lab.Board();
            Venture.Cards[JobIndex()].Score=Order.Lab.LastScore();
            Balance += PriceFor(JobIndex())+CraftPremium(JobIndex());
        }

        bool MoveCard(unsigned Expected, EDispatch From, EDispatch To)
        {
            if (Expected != Version || DispatchState != From) return false;
            DispatchState = To;
            ++Version;
            return true;
        }

        bool StorePieces(int NewCount, unsigned Expected)
        {
            if (Expected != Version || KitState != EKit::Delivered || NewCount <= Unpacked || NewCount > Pieces())
                return false;
            Unpacked = NewCount;
            if (Unpacked == Pieces()) KitState = EKit::Stored;
            ++Version;
            return true;
        }

        bool MoveKit(unsigned Expected, EKit From, EKit To)
        {
            if (Expected != Version || KitState != From || Order.IsShipped())
                return false;
            KitState = To;
            ++Version;
            return true;
        }

        bool CanUseBench(unsigned Expected) const
        {
            return Expected == Version && KitState == EKit::AtBench && DispatchState == EDispatch::Bench;
        }

        FFirstOrder Order;
        FService41 ServiceData{};
        FLine45 Data45{};
        FTeam44 Data44{};
        FExpansion43 Data43{};
        FResearch42 Data42{};
        FFoundry Venture{};
        int CurrentTier = 0;
        int Campaign = 0;
        FProductIdentity GamerBrand{};
        EKit KitState = EKit::Empty;
        EDispatch DispatchState = EDispatch::Bench;
        FCompanyHistory History{};
        FHousehold Pantry{};
        int LampCost=0;
        std::uint8_t RailPaidBits=0;
        std::uint8_t Marks[StarterCount+BoardCount]{};
        int BonusPaidUSD=0;
        int LampRow=0; // Derived on restore, never written as a second source of truth.
        FWorkshopEquipment Gear{EquipmentLegacy};
        FPairOrders Jobs{};
        FProductIdentity Identity{};
        int Quantities[PartCount]{};
        int Unpacked = 0;
        int LeasePaid=0;
        int Balance = StartingCash;
        double DeliveryElapsed = 0.;
        int PendingFaultTick=-1,PendingScore=0;
        double Remaining = 0.;
        double PickupRemaining = 0.;
        float PickupPeriod = PickupSeconds; // Reconstructed from history, never serialized separately.
        unsigned Version = 0;
        char FirstSeller[21]{};
        char LaterSellers[StarterCount+BoardCount-1][21]{};
    };
}
