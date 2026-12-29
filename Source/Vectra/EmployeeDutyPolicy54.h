#pragma once

#include "GarageLife48.h"

namespace Vectra
{
    // Occupancy is a transient view of the paid production record. It must
    // never advance its clock, change inventory, pay Sam or finish an order.
    enum class EDutyStation54 : unsigned char { Bins, Jig, Tester, Scale, Cup, Log, None };

    struct FEmployeeDutyPolicy54
    {
        using EStation = EDutyStation54;
        using ETask = FGaragePose48::ETask;

        static EStation Station(const FLine45& Line, double Now, const FGaragePose48& Pose,
                                bool Interrupt, bool Talking, bool Reduced)
        {
            if (Interrupt || Pose.Yielding || Reduced) return EStation::None;
            const int Stage = Line.Stage(Now);
            if (Line.Auto && Stage == FLine45::Assembling)
            {
                if (Pose.Task == ETask::Pick) return EStation::Bins;
                if (Pose.Task == ETask::Assemble) return EStation::Jig;
            }
            if (Line.Auto && Stage == FLine45::Testing)
            {
                if (Pose.Task == ETask::Qualify) return EStation::Tester;
                if (Pose.Task == ETask::Stage) return EStation::Scale;
            }
            if (Stage != FLine45::Idle) return EStation::None;
            // A reply lowers the mug using the existing sip animation. It must
            // not release the counter until Sam puts the mug down.
            if (Pose.Task == ETask::Coffee) return EStation::Cup;
            if (Talking) return EStation::None;
            if (Pose.Task != ETask::Stand || Pose.X != FGarageLife48::Mat.X ||
                Pose.Y != FGarageLife48::Mat.Y) return EStation::None;
            return ReviewWeight(Line, Now) > 0. ? EStation::Log : EStation::None;
        }

        // Match the existing break clock. Check the paper log between jobs,
        // before walking to the coffee station and once after returning.
        static double ReviewWeight(const FLine45& Line, double Now)
        {
            const double T = std::fmod(Now - (Line.PaidAt >= 0. ? Line.PaidAt : 0.), 90.);
            const double Age = T > 40. ? T - 53. : T - 9.;
            const double Weight = FGarageLife48::Clamp(Age * 1.25) * FGarageLife48::Clamp((3. - Age)*1.25);
            return Weight * Weight * (3. - 2. * Weight);
        }
    };
}
