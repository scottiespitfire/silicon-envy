#pragma once

namespace Vectra
{
    enum class ECooler { None, Standard, Quiet };
    enum class ETune { Stock, Quiet, TooSlow };
    enum class ELoad { Untested, Failed, Passed, Quiet };
    enum class EFit { Unfitted, BoardSeated, CoolerMounted, FanConnected };

    // One local sale to Kit. The supplier has already populated the board.
    // Purchases are final. Handling, retuning and retesting cost nothing.
    class FGarageOrder
    {
    public:
        static constexpr int StartingCash = 300;
        static constexpr int MemoryGB = 8;
        static constexpr int PowerWatts = 140;
        static constexpr int BoardCost = 180;
        static constexpr int StandardCost = 20;
        static constexpr int QuietCost = 50;
        static constexpr int DepositCost = 80;
        static constexpr int BasePrice = 265;
        static constexpr int QuietBonus = 40;

        constexpr unsigned Revision() const { return Version; }
        constexpr int Cash() const { return Balance; }
        constexpr bool HasBoard() const { return BoardPurchased; }
        constexpr ECooler Cooler() const { return Cooling; }
        constexpr int Deposit() const { return Credit; }
        constexpr int SecondBoardDue() const { return BoardCost - Credit; }
        constexpr EFit Stage() const { return Assembly; }
        constexpr int Fitted() const { return static_cast<int>(Assembly); }
        constexpr ETune Tune() const { return Profile; }
        constexpr ELoad Result() const { return Run; }
        constexpr bool Sold() const { return Paid; }

        // In this scenario overheating throttles the replay. An aborted run
        // cannot establish a quiet pass, even with a barely spinning fan.
        constexpr bool ThermalPass() const { return Run == ELoad::Passed || Run == ELoad::Quiet; }
        constexpr bool SmoothPass() const { return ThermalPass(); }
        constexpr bool QuietPass() const { return Run == ELoad::Quiet; }

        constexpr int Offer() const
        {
            if (!ThermalPass() || !SmoothPass()) return 0;
            return BasePrice + (QuietPass() ? QuietBonus : 0);
        }

        constexpr bool CanSell() const { return !Paid && Offer() > 0; }

        constexpr bool BuyBoard(unsigned Expected)
        {
            if (!Open(Expected) || BoardPurchased || Balance < BoardCost) return false;
            BoardPurchased = true;
            Balance -= BoardCost;
            ++Version;
            return true;
        }

        constexpr bool BuyCooler(ECooler Choice, unsigned Expected)
        {
            if (!Open(Expected) || !BoardPurchased || Cooling != ECooler::None) return false;
            if (Choice != ECooler::Standard && Choice != ECooler::Quiet) return false;
            const int Cost = Choice == ECooler::Standard ? StandardCost : QuietCost;
            if (Balance < Cost) return false;
            Cooling = Choice;
            Balance -= Cost;
            ++Version;
            return true;
        }

        // The deposit stays with the supplier. Only the remaining price would
        // be due on collection. The second order is outside this prototype.
        constexpr bool ReserveSecond(unsigned Expected)
        {
            if (!Open(Expected) || Cooling == ECooler::None || Credit || Balance < DepositCost)
                return false;
            Credit = DepositCost;
            Balance -= DepositCost;
            ++Version;
            return true;
        }

        constexpr bool FitNext(unsigned Expected)
        {
            if (!Open(Expected) || Cooling == ECooler::None || Assembly == EFit::FanConnected)
                return false;
            // Seat the board and check the pre-applied pads, fasten the
            // cooler, then connect the fan lead. Undo reverses these steps.
            Assembly = static_cast<EFit>(Fitted() + 1);
            InvalidateTest();
            return true;
        }

        constexpr bool UndoFit(unsigned Expected)
        {
            if (!Open(Expected) || Assembly == EFit::Unfitted) return false;
            Assembly = static_cast<EFit>(Fitted() - 1);
            InvalidateTest();
            return true;
        }

        constexpr bool SetTune(ETune Choice, unsigned Expected)
        {
            if (!Open(Expected) || Assembly != EFit::FanConnected || Profile == Choice) return false;
            if (Choice != ETune::Stock && Choice != ETune::Quiet && Choice != ETune::TooSlow)
                return false;
            Profile = Choice;
            InvalidateTest();
            return true;
        }

        // Kit's fixed race replay and meter position yield authored outcomes.
        // A true return means the test ran. Result() reports whether it passed.
        constexpr bool TestLoad(unsigned Expected)
        {
            if (!Open(Expected) || Assembly != EFit::FanConnected || Run != ELoad::Untested)
                return false;
            if (Profile == ETune::TooSlow) Run = ELoad::Failed;
            else if (Profile == ETune::Quiet && Cooling == ECooler::Quiet) Run = ELoad::Quiet;
            else Run = ELoad::Passed;
            ++Version;
            return true;
        }

        constexpr bool Sell(unsigned Expected)
        {
            if (!Open(Expected) || !CanSell()) return false;
            Balance += Offer();
            Paid = true;
            ++Version;
            return true;
        }

    private:
        constexpr bool Open(unsigned Expected) const { return !Paid && Expected == Version; }
        constexpr void InvalidateTest()
        {
            Run = ELoad::Untested;
            ++Version;
        }

        unsigned Version = 0;
        int Balance = StartingCash;
        int Credit = 0;
        bool BoardPurchased = false;
        bool Paid = false;
        ECooler Cooling = ECooler::None;
        EFit Assembly = EFit::Unfitted;
        ETune Profile = ETune::Stock;
        ELoad Run = ELoad::Untested;
    };
}
