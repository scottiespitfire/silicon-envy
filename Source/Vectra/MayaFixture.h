#pragma once
#include "CompanySimulation.h"

#if !UE_BUILD_SHIPPING
namespace Vectra
{
    // Exercise the same commands as the order fixture on a fresh company.
    // Never modify player slots or patch balance directly.
    inline bool PrepareMayaReferral(Vectra::FCompanySimulation& Company,const Vectra::FProductIdentity& Brand)
    {
        using namespace Vectra;
        if (!Company.SetBrand(Brand,Company.Revision())) return false;
        constexpr int Closing[]={898,1082,1252};
        for (int I=0; I<BoardCount; ++I)
        {
            if (Company.Tier()!=I || Company.Brand()!=Brand || Company.PairUnlocked() ||
                !Company.BuyKit(Company.Revision())) return false;
            Company.Advance(FCompanySimulation::DeliverySeconds);
            if (!Company.Unpack(Company.Revision()) || !Company.TakeKit(Company.Revision()) ||
                !Company.SetDown(Company.Revision())) return false;
            // The PCB is already on the mat when the kit is set down.
            for (int Piece=1; Piece<Company.Pieces(); ++Piece)
                if (!Company.FitNext(Company.Revision())) return false;
            if (!Company.Assembled() || !Company.StartBenchmark(Company.Revision())) return false;
            Company.Advance(FCompanySimulation::BenchmarkSeconds);
            if (!Company.MeetsSpec() || !Company.LiftCard(Company.Revision()) ||
                !Company.PackCard(Company.Revision()) || !Company.PrintLabel(Company.Revision()) ||
                !Company.TakeLabel(Company.Revision()) || !Company.ApplyLabel(Company.Revision()) ||
                !Company.TakeParcel(Company.Revision()) || !Company.StageBox(Company.Revision()) ||
                !Company.SchedulePickup(Company.Revision())) return false;
            Company.Advance(FCompanySimulation::PickupSeconds);
            Company.Advance(119.f);
            if (Company.Cash()!=Closing[I] || Company.AtDestination() || Company.PairUnlocked() ||
                Company.StartPair(PairJon,Company.Revision())) return false;
            Company.Advance(1.f);
            if (!Company.AtDestination() || Company.Brand()!=Brand) return false;
            if (I+1<BoardCount && !Company.BeginNextOrder(Company.Revision())) return false;
        }
        auto Rewrite=Brand;
        Rewrite.Stripe[0]=2;
        return Company.PairUnlocked() && !Company.SetBrand(Rewrite,Company.Revision()) && Company.Brand()==Brand;
    }
}
#endif
