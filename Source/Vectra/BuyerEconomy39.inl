// FCompanySimulation. Use the sold edition and its own test marks, never a
// later board's readings. A review grants negotiating room, never a payment.
        const char* BuyerName(int Job,int Who) const
        {
            if(Who) return FEdition::Contact(Who);
            const int GB=JobBoard(Job).MemoryGB;
            return GB==4 ? "Eli" : GB==8 ? "Nora" : "Maya Ortiz";
        }
        const char* BuyerBrief(int Job,int Who) const
        {
            switch(Who) {
            case 1: return "Esports / frame latency";
            case 2: return "Editing / stable memory";
            case 3: return "Home theater / quiet power";
            case 4: return "Overclocking / core margin";
            case 5: return "Retail / standard parts";
            default: return JobBoard(Job).MemoryGB==4 ? "First PC / budget" :
                            JobBoard(Job).MemoryGB==8 ? "Sim racing / cooling" : "Northline / cool display";
            }
        }
        const char* BuyerGoal(int Job,int Who) const
        {
            switch(Who) {
            case 1: return Capacity(Job)<8 ? "Stable 60 FPS est. / 16.7 ms" : "Stable score 10% over target";
            case 2: return JobBoard(Job).ChipsRequired()>6 ? "Stable 32 GB with pads" : "Extra RAM + stable test";
            case 3: return "Quiet award, under rated watts";
            case 4: return "+40 MHz headroom, fast award";
            case 5: return "Stock fit, stable, $30 resale";
            default: return JobBoard(Job).MemoryGB==4 ? "Stable 4 GB, $189 base quote" : "Cool award / below 72 C";
            }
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
        bool PriorityMet(int I) const
        {
            const auto& E=Venture.Cards[I];
            const auto& Card=JobBoard(I);
            const int M=Marks[I];
            if(!(M&Craft::Stable)) return false;
            switch(E.Buyer) {
            case 1: return Capacity(I)<8 ? CustomerScore(I)>=8400 : (M&Craft::Fast)!=0;
            case 2: return Card.ChipsRequired()>6 ? (M&Craft::Pads)!=0 : E.Extra!=0;
            case 3: return (M&Craft::Quiet) && E.RPM>0 && E.Watts>0 && E.Watts<Card.PowerWatts;
            case 4: return E.Headroom()>=40 && (M&Craft::Fast);
            case 5: return E.ReferenceLayout() && ResaleMargin(I)>=30;
            default: return Card.MemoryGB==4 ? !E.Extra && !E.Bid : (M&Craft::Cool)!=0;
            }
        }
        int RatingFor(int I) const
        {
            if(I<0 || I>=JobCount()) return 0;
            return 3+int(Craft::GradeCount(Marks[I]&Craft::Prep)>=3)+int(PriorityMet(I));
        }
        const char* CustomerReview(int I) const
        {
            const int Who=Venture.Cards[I].Buyer;
            if(!(Marks[I]&Craft::Stable)) return "It ran, but I wanted a signed stability check before shipping.";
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
        int Reputation(int N) const
        {
            if(N<=0 || N>JobCount()) return 0;
            int Stars=0; for(int I=0;I<N;++I) Stars+=RatingFor(I);
            return (Stars+N/2)/N;
        }
        int ReferralFor(int I) const
        {
            if(I<0 || I>=JobCount()-1 || I>=ApprovedCount() || RatingFor(I)<5) return -1;
            constexpr int Next[]={3,4,5,2,1,3};
            return Next[Venture.Cards[I].Buyer];
        }
        bool RepeatBuyer(int Job,int Who) const
        {
            if(Job<=0 || Job>=JobCount() || Job>ApprovedCount()) return false;
            return Venture.Cards[Job-1].Buyer==Who && RatingFor(Job-1)>=4 &&
                (Who!=0 || JobBoard(Job-1).MemoryGB>=16);
        }
        bool ReferredBuyer(int Job,int Who) const
        {
            return Who>0 && ReferralFor(Job-1)==Who;
        }
        int QuoteLimit(int I,int Who) const
        {
            const int Base=FFoundry::Ceiling(Who,Reputation(I),Venture.Cards[I].Tech);
            return Base+5*(RepeatBuyer(I,Who) || ReferredBuyer(I,Who));
        }
        bool ValidQuote(int I) const
        {
            const auto& E=Venture.Cards[I];
            if(E.Bid<=QuoteLimit(I,E.Buyer)) return true;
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
