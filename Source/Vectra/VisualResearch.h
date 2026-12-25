#pragma once

#include "CompanySimulation.h"

namespace Vectra
{
    // The retail-only route has three jobs. New companies have two gamer
    // referrals first. In either case, pickup alone is not buyer approval.
    static inline int VisualTier(const FCompanySimulation& Company)
    {
        const int Delivered = Company.JobIndex() + (Company.AtDestination() ? 1 : 0);
        return Delivered >= Company.JobCount() ? 3 : Delivered >= 2 ? 2 : Delivered;
    }
}
