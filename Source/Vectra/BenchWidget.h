#pragma once

#include "CoreMinimal.h"
#include "CompanySimulation.h"

namespace Vectra
{
    // Both passive renderers consume the same value snapshot. Slate never
    // holds an actor, reads the live game mode or advances a benchmark.
    struct FBenchFace
    {
        int32 Selection;
        bool Starter;
        int32 Stage;
        int32 Chips;
        bool Connected;
        bool Running;
        bool Ready;
        float Progress;

        FBenchFace(const FCompanySimulation& Company, bool bConnected)
            : Selection(Company.GetOrder().Lab.Selection()), Starter(Company.Starter()), Stage(Company.Fitted()),
              Chips(Company.ChipsFitted()), Connected(bConnected), Running(Company.IsRunning()),
              Ready(Company.HasResult()), Progress(Running ? FMath::Clamp(Company.Progress(),0.f,1.f) : 1.f)
        {}

        bool operator==(const FBenchFace&) const = default;
        void Paint(TFunctionRef<void(double,double,double,double,FLinearColor)> Rect,
                   TFunctionRef<void(FVector2D,FVector2D,double,FLinearColor)> Stroke) const;
    };
}
