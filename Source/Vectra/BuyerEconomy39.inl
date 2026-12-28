// FCompanySimulation. Use the sold edition and its own test marks, never a
// later board's readings. A review grants negotiating room, never a payment.
        const char* SaleIssuer(int Job) const
        {
            if(Job<0 || Job>=ApprovedCount()) return "";
            return Job ? LaterSellers[Job-1] : FirstSeller;
        }
        // Preview technologies without mutating the future order before BeginNextOrder.
        int NextPartsCost() const
        {
            const int Next=JobIndex()+1;
            if(!CanBeginNextOrder()) return 0;
            auto Card=Venture.Cards[Next];
            Card.Tech=Venture.Research|Data42.TechFor(Next);
            return JobBoard(Next).CostUSD+Card.Cost(JobBoard(Next).ChipsRequired());
        }
        const char* BuyerName(int Job,int Who) const
        {
            if(Who) return FEdition::Contact(Who);
            const int GB=JobBoard(Job).MemoryGB;
            return GB==4 ? "Eli" : GB==8 ? "Nora" : "Maya Ortiz";
        }
        const char* BuyerBrief(int Job,int Who) const
        {
            switch(Who) {
            case 1: return "Esports / slowest turn";
            case 2: return "Editing / stable memory";
            case 3: return "Home theater / quiet power";
            case 4: return "Overclocking / core margin";
            case 5: return "Retail / standard parts";
            case FEdition::Jules47: return "Night Drive / studio PC";
            default: return JobBoard(Job).MemoryGB==4 ? "First PC / budget" :
                            JobBoard(Job).MemoryGB==8 ? "Sim racing / cooling" : "Northline / cool display";
            }
        }
        // The microphone beside the workstation is more sensitive than
        // the standard Quiet award. Expanding memory cannot relax this limit.
        int JulesLimit47(int Job) const
        {
            const int GB=JobBoard(Job).MemoryGB;
            return GB<=8 ? 1400 : GB==16 ? 1800 : 1900;
        }
        const char* BuyerGoal(int Job,int Who) const
        {
            switch(Who) {
            case 1:
                if(Job<ApprovedCount() && !TurnFPS41(Job))
                    return Capacity(Job)<8 ? "Stable 60 FPS est. / 16.7 ms" : "Stable score 10% over target";
                switch(TurnGoal41(Job))
                {
                case 35: return "Stable / 35+ FPS hairpin low";
                case 60: return "Stable / 60+ FPS hairpin low";
                case 75: return "Stable / 75+ FPS hairpin low";
                default: return "Stable / 100+ FPS hairpin low";
                }
            case 2: return JobBoard(Job).ChipsRequired()>6 ? "Stable 32 GB with pads" : "Extra RAM + stable test";
            case 3: return "Stable, quiet and under rated watts";
            case 4: return "+40 MHz headroom, fast award";
            case 5: return "Stock fit, Relay stability, $30 resale margin";
            case FEdition::Jules47:
                switch(JulesLimit47(Job))
                {
                case 1400: return "Stable + Quiet / finish below 1,400 RPM";
                case 1800: return "Stable + Quiet / finish below 1,800 RPM";
                default: return "Stable + Quiet / finish below 1,900 RPM";
                }
            default: return JobBoard(Job).MemoryGB==4 ? "Stable 4 GB, $189 base quote" : "Cool award / below 72 C";
            }
        }
        int TurnGoal41(int Job) const
        {
            const int GB=JobBoard(Job).MemoryGB;
            return GB==4 ? 35 : GB==8 ? 60 : GB==16 ? 75 : 100;
        }
        int CustomerScore(int I) const
        {
            const int Sold=Venture.Cards[I].Score;
            if(Sold) return Sold;
            return I==JobIndex() && Order.Lab.Selection()==CurrentTier && HasResult() ?
                Order.Lab.LastScore() : 0;
        }
        // Dev uses a fixed shelf price and covers any certified premium too.
        int ResaleMargin(int I) const
        {
            return FFirstOrder::UnitPrice(JobBoard(I).Score)+100-PriceFor(I)-CraftPremium(I);
        }
        bool PriorityMet(int I,int PreviewTurn50=0) const
        {
            const auto& E=Venture.Cards[I];
            const auto& Card=JobBoard(I);
            const int M=Marks[I];
            if(!(M&Craft::Stable)) return false;
            switch(E.Buyer) {
            case 1:
                // Old signed sales retain their score rule when no turn was sampled.
                if(TurnFPS41(I)) return TurnFPS41(I)>=TurnGoal41(I);
                if(I==JobIndex() && DispatchState==EDispatch::Bench && PreviewTurn50>0 && PreviewTurn50<=10000)
                    return PreviewTurn50>=TurnGoal41(I);
                return Capacity(I)<8 ? CustomerScore(I)>=8400 : (M&Craft::Fast)!=0;
            case 2: return Card.ChipsRequired()>6 ? (M&Craft::Pads)!=0 : E.Extra!=0;
            case 3: return (M&Craft::Quiet) && E.RPM>0 && E.Watts>0 && E.Watts<Card.PowerWatts;
            case 4: return E.Headroom()>=40 && (M&Craft::Fast);
            case 5: return E.ReferenceLayout() && ResaleMargin(I)>=30;
            // Quiet certifies the whole peak interval. The extra microphone
            // check uses the same rounded finish RPM shown on the receipt.
            case FEdition::Jules47: return (M&Craft::Quiet) && E.RPM>0 && E.RPM<JulesLimit47(I);
            default: return Card.MemoryGB==4 ? !E.Extra && !E.Bid : (M&Craft::Cool)!=0;
            }
        }
        int OriginalRating41(int I,int PreviewTurn50=0) const
        {
            if(I<0 || I>=JobCount()) return 0;
            return 3+int(Craft::GradeCount(Marks[I]&Craft::Prep)>=3)+int(PriorityMet(I,PreviewTurn50));
        }
        int RatingFor(int I,int PreviewTurn50=0) const { return OriginalRating41(I,PreviewTurn50)-ServicePenalty41(I); }
        const char* CustomerReview(int I) const
        {
            const int Who=Venture.Cards[I].Buyer;
            switch(ServiceStage41(I))
            {
            case EService41::Claim: return "It cuts out after a long session. Can you check the returned card?";
            case EService41::Inspected: return "Thanks for checking. Can you fix mine or arrange an exchange?";
            case EService41::Exchange: return "The replacement works. I'll try a different builder next time.";
            case EService41::Repaired: return "My card is back and running again. Thanks for fixing it.";
            default: break;
            }
            if(Who==FEdition::Jules47)
            {
                if(!(Marks[I]&Craft::Stable)) return "I need a stability certificate before I can put it on the air.";
                return PriorityMet(I) ? "I opened the mic and heard nothing from the PC. You're on Night Drive!" :
                    "I can hear the fans in the pauses. We'll use this one off the air.";
            }
            if(!(Marks[I]&Craft::Stable)) return "It passed the score target. Relay didn't certify stability on the run you shipped.";
            if(PriorityMet(I) && RatingFor(I)<5) return "The spec is right. I'd like a cleaner assembly next time.";
            const bool Hit=PriorityMet(I);
            switch(Who) {
            case 1: return Hit ? "I can track the last corner without losing a frame." :
                                 "It's playable. I'd trade some detail for a quicker frame.";
            case 2: return Hit ? "The full timeline fits now. I exported the whole cut in one go." :
                                 "I still need proxies. Leave me more memory for the next cut.";
            case 3: return Hit ? "I can hear every whisper in the movie, even with the PC under the TV." :
                                 "The fan cuts through quiet scenes. Try a lower power limit.";
            case 4: return Hit ? "I can push the clock and still finish a clean lap." :
                                 "I wanted a board with room to push the core and a fast test.";
            case 5: return Hit ? "Same shelf spares, enough left to cover returns. I'd restock." :
                                 "I need standard spares and $30 left after the invoice.";
            default:
                if(JobBoard(I).MemoryGB==4) return Hit ? "You kept the quote at $189. I can still buy the game." :
                    "I'd have taken the 4 GB card at $189 and kept the change.";
                return Hit ? "Cool even on the last lap. I'm keeping this one." :
                    "It passed. Can you keep the next card below 72 C?";
            }
        }
        // The contract, measured awards and approval time already live on
        // the sale. A later rename, repair or benchmark cannot award it twice.
        int JulesJob47() const
        {
            for(int I=JobIndex();I>0;--I)
                if(Venture.Cards[I].Buyer==FEdition::Jules47) return I;
            return -1;
        }
        bool JulesHit47(int I) const
        {
            return I>0 && I<JobCount() && Venture.Cards[I].Buyer==FEdition::Jules47 && PriorityMet(I);
        }
        double JulesApprovedAt47() const
        {
            const int I=JulesJob47();
            return JulesHit47(I) ? ApprovalFor47(I).ApprovedAt : -1.;
        }
        bool JulesMissed47() const
        {
            const int I=JulesJob47();
            return I>=0 && I<ApprovedCount() && !PriorityMet(I);
        }
        int MailOfferJob47() const
        {
            if(CanBeginNextOrder()) return JobIndex()+1;
            return KitState==EKit::Empty ? JobIndex() : -1;
        }
        bool JulesAvailable47() const
        {
            const int I=MailOfferJob47();
            // Relay load awards begin after the introductory order. Leave
            // another order for the two listener inquiries.
            const int Prior=JulesJob47();
            return I>0 && I+1<JobCount() && Prior!=I && !JulesHit47(Prior);
        }
        bool RadioReferral47(int Job,int Who) const
        {
            return (Who==2 || Who==3) && JulesHit47(Job-1);
        }
        bool JulesLead47(int Who) const
        {
            const int I=MailOfferJob47();
            return RadioReferral47(I,Who) && !(Venture.Cards[I].Declined&(1<<Who));
        }
        int Reputation(int N,bool BeforeService=false) const
        {
            if(N<=0 || N>JobCount()) return 0;
            int Stars=0;
            for(int I=0;I<N;++I) Stars+=BeforeService ? OriginalRating41(I) : RatingFor(I);
            const int Jules=JulesJob47();
            const bool Boost=Jules<N && JulesHit47(Jules) && (BeforeService || Jules<ApprovedCount());
            return std::min(5,(Stars+N/2)/N+int(Boost));
        }
        int ReferralFor(int I) const
        {
            if(I<0 || I>=JobCount()-1 || I>=ApprovedCount() || RatingFor(I)<5) return -1;
            if(Venture.Cards[I].Buyer==FEdition::Jules47) return -1; // Two listener leads, not a single specialist.
            constexpr int Next[]={3,4,5,2,1,3};
            return Next[Venture.Cards[I].Buyer];
        }
        bool RepeatBuyer(int Job,int Who) const
        {
            if(Job<=0 || Job>=JobCount() || Job>ApprovedCount() || Who==FEdition::Jules47) return false;
            return Venture.Cards[Job-1].Buyer==Who && !ServicePenalty41(Job-1) && RatingFor(Job-1)>=4 &&
                (Who!=0 || JobBoard(Job-1).MemoryGB>=16);
        }
        bool ReferredBuyer(int Job,int Who) const
        {
            return Who>0 && (ReferralFor(Job-1)==Who || (Job<=ApprovedCount() && RadioReferral47(Job,Who)));
        }
        // An introduction buys access to a brief, never cash. These are editable
        // Foundry quotes at the buyer's current ceiling, using ordinary parts.
        struct FBrief52
        {
            int Buyer=-1, GB=0, Pickup=0, PartsUSD=0;
            bool Repeat=false, Affordable=false;
            int Margin() const { return Pickup-PartsUSD; }
        };
        int Lead52(int Slot) const
        {
            if(!CanBeginNextOrder() || Slot<0 || Slot>1) return -1;
            const int Last=JobIndex(), Buyer=BuildSpec().Buyer;
            if(JulesHit47(Last)) return Slot ? 3 : 2;
            if(RepeatBuyer(Last+1,Buyer)) return Slot ? ReferralFor(Last) : Buyer;
            return Slot ? -1 : ReferralFor(Last);
        }
    private:
        FBrief52 PrepareBrief52(int Buyer)
        {
            const int Job=JobIndex();
            FBrief52 Result;
            Result.Buyer=Buyer;
            Result.Repeat=RepeatBuyer(Job+1,Buyer);
            if(!BeginNextOrder(Revision()) || !Offer(Buyer,PriceLimit(Buyer),false,Revision())) return Result;
            const auto Premium=[this](int Row){return SetOption(Row,2,Revision());};
            switch(Buyer)
            {
                case 0: Result.Affordable=Premium(3); break; // Northline, cooler display
                case 1: Result.Affordable=Premium(1); break; // Jae, faster core
                case 2: Result.Affordable=JobBoard(JobIndex()).ChipsRequired()>6 || SetCapacity(true,Revision()); break;
                case 3: Result.Affordable=Premium(5) && Premium(3); break; // Hana, efficient and quiet
                case 4: Result.Affordable=Premium(0) && Premium(5); break; // Quinn, +40 MHz
                case 5: Result.Affordable=true; break; // Dev needs the reference layout
            }
            if(Result.Affordable)
            {
                Result.GB=Capacity(JobIndex());
                Result.Pickup=PriceFor(JobIndex());
                Result.PartsUSD=PartsCost();
            }
            return Result;
        }
    public:
        FBrief52 PreviewBrief52(int Slot) const
        {
            const int Buyer=Lead52(Slot);
            if(Buyer<0) return {};
            auto Preview=*this;
            return Preview.PrepareBrief52(Buyer);
        }
        bool DraftBrief52(int Slot,unsigned Expected)
        {
            if(Expected!=Version) return false;
            const int Buyer=Lead52(Slot);
            if(Buyer<0) return false;
            auto Next=*this;
            if(!Next.PrepareBrief52(Buyer).Affordable) return false;
            *this=Next;
            return true;
        }
        int QuoteLimit(int I,int Who) const
        {
            if(Who==FEdition::Jules47) return 0;
            const int Base=FFoundry::Ceiling(Who,Reputation(I),Venture.Cards[I].Tech);
            const int Limit=Base+5*(RepeatBuyer(I,Who) || ReferredBuyer(I,Who));
            // Honor a price already negotiated. Changing buyer relinquishes it.
            const auto& Existing=Venture.Cards[I];
            return Who==Existing.Buyer && Existing.Bid>Limit ? Existing.Bid : Limit;
        }
        bool ValidQuote(int I) const
        {
            const auto& E=Venture.Cards[I];
            // Reconstruct the best price attainable before any returns. Including
            // the saved bid in its own ceiling would accept a forged quote.
            if(E.Buyer==FEdition::Jules47)
            {
                if(!I || I+1>=JobCount() || E.Bid) return false;
                for(int J=1;J<I;++J) if(JulesHit47(J)) return false;
                return true;
            }
            const int Average=Reputation(I,true);
            const int Prev=I ? Venture.Cards[I-1].Buyer : -1;
            const bool Repeat=I && E.Buyer==Prev && OriginalRating41(I-1)>=4 &&
                (Prev!=0 || JobBoard(I-1).MemoryGB>=16);
            constexpr int Leads[]={3,4,5,2,1,3};
            const bool Referral=RadioReferral47(I,E.Buyer) ||
                (I && Prev!=FEdition::Jules47 && OriginalRating41(I-1)==5 && Leads[Prev]==E.Buyer);
            if(E.Bid<=FFoundry::Ceiling(E.Buyer,Average,E.Tech)+5*(Repeat || Referral)) return true;
            // Grandfather offers signed under the old quiet-editor reviews.
            // Never rewrite the historical price, sale or balance on load.
            if(E.Buyer>2 || !I) return false;
            int LegacyStars=0;
            for(int J=0;J<I;++J) {
                const auto& Prior=Venture.Cards[J];
                if(Prior.Buyer>2) return false;
                LegacyStars+=FFoundry::Stars(J,Capacity(J)<8 ? 0 : Prior.Buyer,Marks[J]);
            }
            return E.Bid<=FFoundry::Ceiling(E.Buyer,(LegacyStars+I/2)/I,E.Tech);
        }
