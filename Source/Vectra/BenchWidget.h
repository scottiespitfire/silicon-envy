#pragma once

#include "CoreMinimal.h"
#include "CompanySimulation.h"
#include "Relay37.h"

namespace Vectra
{
    // Immutable inputs only. Slate never touches the live board or scores a run.
    struct FBenchFace
    {
        FRun37 Run{};
        bool Running = false;
        bool Connected = false;
        bool Removed = false;
        bool ReducedMotion = false;
        int32 RequiredScore = 0;
        int32 RequiredVRAM = 0;
        float Progress = 0.f;
        FString FaultDetail;

        FBenchFace(const FCompanySimulation& Company, const FRunBook37& Runs,
                   bool bConnected, const FString& Detail, bool bReducedMotion)
            : Connected(bConnected), Removed(Company.Dispatch()!=EDispatch::Bench),
              ReducedMotion(bReducedMotion), RequiredScore(Company.RequiredScore()),
              RequiredVRAM(Company.BoardAt(Company.Tier()).MemoryGB)
        {
            const bool Live = Company.IsRunning();
            const auto& Attempt = Live ? Runs.Active : Runs.Latest;
            // A lifted card retains its receipt. A new layout, rework or an old
            // save with only a score must never synthesize a replacement trace.
            if (!Attempt.Id || Attempt.Job!=Company.JobIndex() ||
                Attempt.Spec!=Company.GetOrder().Lab.Board()) return;
            if (!Live)
            {
                if (Attempt.FaultTick>=0)
                {
                    if (Detail.IsEmpty()) return;
                    FaultDetail = Detail;
                }
                else if ((!Removed && !Company.HasResult()) ||
                         Attempt.Score!=Company.GetOrder().Lab.LastScore()) return;
            }
            Run = Attempt;
            Running = Live;
            Progress = Live ? FMath::Clamp(Company.Progress(),0.f,1.f) :
                Run.FaultTick>=0 ? float(Run.FaultTick)/BenchRunTicks : 1.f;
        }

        bool operator==(const FBenchFace& Other) const
        {
            return Running==Other.Running && Connected==Other.Connected && Removed==Other.Removed &&
                   ReducedMotion==Other.ReducedMotion && RequiredScore==Other.RequiredScore &&
                   RequiredVRAM==Other.RequiredVRAM && FMath::IsNearlyEqual(Progress,Other.Progress,.004f) &&
                   Run==Other.Run && FaultDetail==Other.FaultDetail;
        }

        void Paint(TFunctionRef<void(double, double, double, double, FLinearColor)> Rect,
                   TFunctionRef<void(FVector2D, FVector2D, double, FLinearColor)> Stroke) const;
    };
}
