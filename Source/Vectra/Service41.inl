// FCompanySimulation public methods. Never substitute the next build's heat or
// benchmark for a shipped card. Zero is the pre-41 "no turn recorded" sentinel.
        void RecordTurn41(int MinFPS)
        {
            if(DispatchState==EDispatch::Carrying && MinFPS>0 && MinFPS<=10000 && !ServiceData.Turn[JobIndex()])
                ServiceData.Turn[JobIndex()]=static_cast<std::uint16_t>(MinFPS);
        }
        int TurnFPS41(int Job) const
        {
            return Job>=0 && Job<JobCount() ? ServiceData.Turn[Job] : 0;
        }
        EService41 ServiceStage41(int Job) const
        {
            return Job>=0 && Job<JobCount() ? static_cast<EService41>(ServiceData.Stage[Job]) : EService41::Waiting;
        }
        int ServicePenalty41(int Job) const
        {
            const auto State=ServiceStage41(Job);
            return State==EService41::Exchange ? 1 :
                State==EService41::Claim || State==EService41::Inspected ? 2 : 0;
        }
        // Deterministic accelerated field check. Sustained exports and clock
        // experiments expose a weak interface sooner than home playback does.
        int Reliability41(int Job) const
        {
            if(Job<0 || Job>JobIndex()) return 0;
            const auto& Card=Venture.Cards[Job];
            if(!Card.Temp && !Card.Watts) return 100; // No stress evidence on legacy stock.
            const int Work[]={2,8,10,0,14,4,4};
            const int Heat=Card.Temp>72 ? 2*(Card.Temp-72) : 0;
            const int Assembly=6*(4-Craft::GradeCount(Marks[Job]&Craft::Prep));
            const int Load=Card.Watts>JobBoard(Job).PowerWatts ? 10 : 0;
            const int Risk=Work[Card.Buyer]+Heat+Assembly+Load+((Marks[Job]&Craft::Stable) ? 0 : 9);
            return Risk>=100 ? 0 : 100-Risk;
        }
        int ServiceCost41(int Job) const
        {
            if(Job<0 || Job>JobIndex() || Reliability41(Job)>=70) return 0;
            const auto& Card=Venture.Cards[Job];
            if(Card.Watts>JobBoard(Job).PowerWatts || !(Marks[Job]&Craft::Joints)) return 18;
            return !(Marks[Job]&Craft::Pads) ? 8 : 12;
        }
        const char* ServiceFault41(int Job) const
        {
            switch(ServiceCost41(Job))
            {
            case 18: return "Power drops under load. Rework the power rail.";
            case 8: return "Memory hot spots. Replace the thermal pads.";
            case 12: return "Core runs hot. Repaste and reseat the cooler.";
            default: return "No fault detected.";
            }
        }
        double ServiceAge41(int Job) const
        {
            if(Job<0 || Job>=ApprovedCount()) return 0.;
            // Match LatestApproval, including the original shorter courier route.
            const int Target=JobCash(Job+1);
            int Previous=0;
            for(int I=1;I<History.Count;++I)
            {
                if(History.Gross(I)==History.Gross(Previous)) continue;
                if(History.Gross(I)==Target)
                {
                    const double Gap=History.Time[I]-History.Time[Previous];
                    const double Age=History.Elapsed-History.Time[I]-
                        TransitFor(std::abs(Gap-LegacyPickupSeconds)<=.00001 ? LegacyPickupSeconds : PickupSeconds);
                    return Age>0. ? Age : 0.;
                }
                Previous=I;
            }
            return 0.;
        }
        double ServiceInterval41(int Job) const
        {
            if(Job<0 || Job>JobIndex()) return 0.;
            constexpr int Intervals[]={240,180,150,300,120,210,240};
            return Intervals[Venture.Cards[Job].Buyer];
        }
        double ServiceSeconds41(int Job) const
        {
            if(Job<0 || Job>=ApprovedCount()) return 0.;
            const double Left=ServiceInterval41(Job)-ServiceAge41(Job);
            return Left>0. ? Left : 0.;
        }
        bool AdvanceService41()
        {
            bool Changed=false;
            const int Count=ApprovedCount();
            for(int Job=0;Job<Count;++Job)
            {
                if(ServiceStage41(Job)!=EService41::Waiting || ServiceSeconds41(Job)>0.) continue;
                ServiceData.Stage[Job]=static_cast<std::uint8_t>(Reliability41(Job)<70 ? EService41::Claim : EService41::Healthy);
                Changed=true;
            }
            if(Changed) ++Version;
            return Changed;
        }
        bool Inspect41(int Job,unsigned Expected)
        {
            if(Expected!=Version || ServiceStage41(Job)!=EService41::Claim) return false;
            ServiceData.Stage[Job]=static_cast<std::uint8_t>(EService41::Inspected);
            ++Version;
            return true;
        }
        bool Resolve41(int Job,bool Repair,unsigned Expected)
        {
            if(ServiceStage41(Job)!=EService41::Inspected) return false;
            const int Charge=Repair ? ServiceCost41(Job) : 0;
            if(!Spend41(Charge,Expected)) return false;
            ServiceData.Bill[Job]=static_cast<std::uint8_t>(Charge);
            ServiceData.Stage[Job]=static_cast<std::uint8_t>(Repair ? EService41::Repaired : EService41::Exchange);
            return true;
        }
        bool ValidService41() const
        {
            if(!ServiceData.Valid(JobCount())) return false;
            for(int Job=0;Job<JobCount();++Job)
            {
                if(TurnFPS41(Job) && (Job>JobIndex() || (Job==JobIndex() && DispatchState==EDispatch::Bench))) return false;
                const auto State=ServiceStage41(Job);
                if(State==EService41::Waiting) continue; // Also covers saves predating field checks.
                if(Job>=ApprovedCount() || ServiceSeconds41(Job)>0. ||
                   (State==EService41::Healthy)!=(Reliability41(Job)>=70) ||
                   (State==EService41::Repaired && ServiceData.Bill[Job]!=ServiceCost41(Job))) return false;
            }
            return true;
        }
