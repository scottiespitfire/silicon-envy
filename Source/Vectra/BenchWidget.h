#pragma once

#include "CoreMinimal.h"
#include "CompanySimulation.h"
#include "GpuTuning.h"

namespace Vectra
{
    // Value snapshot consumed by the 3D workbench Relay monitor widget.
    // Slate never holds an actor, reads the live game mode, or advances a benchmark.
    struct FBenchFace
    {
        int32 Selection = 0;
        bool Starter = true;
        int32 Stage = 0;
        int32 Chips = 0;
        int32 RequiredScore = 8000;
        int32 RequiredVRAM = 4;
        int32 LastScore = 0;
        bool Connected = false;
        bool Running = false;
        bool Ready = false;
        bool MeetsSpec = false;
        float Progress = 0.f;
        float SiliconQuality = 1.f;
        FGpuTuning Tuning = FGpuTuning::Stock();
        FBenchTuningConfig Config{};
        FAssemblyDefects Defects = FAssemblyDefects::Clean();
        EBenchFailReason FailState = EBenchFailReason::None;
        float FailProgress = 0.f;
        FString ModelName;

        FBenchFace(const FCompanySimulation& Company, bool bConnected,
                   const FGpuTuning& InTuning = FGpuTuning::Stock(),
                   float InSiliconQuality = 1.f,
                   const FBenchTuningConfig& InConfig = {},
                   const FAssemblyDefects& InDefects = FAssemblyDefects::Clean(),
                   EBenchFailReason InFailState = EBenchFailReason::None,
                   float InFailProgress = 0.f)
            : Selection(Company.GetOrder().Lab.Selection()),
              Starter(Company.Starter()),
              Stage(Company.Fitted()),
              Chips(Company.ChipsFitted()),
              RequiredScore(Company.RequiredScore()),
              RequiredVRAM(Company.BoardAt(Company.Tier()).MemoryGB),
              LastScore(Company.GetOrder().Lab.LastScore()),
              Connected(bConnected),
              Running(Company.IsRunning()),
              Ready(Company.HasResult()),
              MeetsSpec(Company.MeetsSpec()),
              Progress(Running ? FMath::Clamp(Company.Progress(), 0.f, 1.f) : (Ready ? 1.f : 0.f)),
              SiliconQuality(InSiliconQuality),
              Tuning(InTuning),
              Config(InConfig),
              Defects(InDefects),
              FailState(InFailState),
              FailProgress(InFailProgress),
              ModelName(UTF8_TO_TCHAR(Company.Brand().Models[FMath::Clamp(Selection, 0, BoardCount - 1)]))
        {}

        bool operator==(const FBenchFace& Other) const
        {
            return Selection == Other.Selection && Starter == Other.Starter && Stage == Other.Stage &&
                   Chips == Other.Chips && RequiredScore == Other.RequiredScore && RequiredVRAM == Other.RequiredVRAM &&
                   LastScore == Other.LastScore && Connected == Other.Connected && Running == Other.Running &&
                   Ready == Other.Ready && MeetsSpec == Other.MeetsSpec &&
                   FMath::IsNearlyEqual(Progress, Other.Progress, 0.004f) &&
                   FMath::IsNearlyEqual(SiliconQuality, Other.SiliconQuality, 0.001f) &&
                   Tuning == Other.Tuning && FailState == Other.FailState &&
                   FMath::IsNearlyEqual(FailProgress, Other.FailProgress, 0.004f) &&
                   Defects.bCoolerFilmRemoved == Other.Defects.bCoolerFilmRemoved &&
                   Defects.bThermalPasteApplied == Other.Defects.bThermalPasteApplied &&
                   Defects.MissingVramPads == Other.Defects.MissingVramPads &&
                   Defects.bColdSolderJoint == Other.Defects.bColdSolderJoint &&
                   Defects.bBoardScorch == Other.Defects.bBoardScorch &&
                   Defects.bLiquidMetalShort == Other.Defects.bLiquidMetalShort &&
                   ModelName == Other.ModelName;
        }

        void Paint(TFunctionRef<void(double, double, double, double, FLinearColor)> Rect,
                   TFunctionRef<void(FVector2D, FVector2D, double, FLinearColor)> Stroke) const;
    };
}
