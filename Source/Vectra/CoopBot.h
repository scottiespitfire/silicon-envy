#pragma once

#include "CoreMinimal.h"
#include "VisitFounder.h"
#include "CoopBotDialogue.h"

namespace Vectra
{
    enum class EBotWorkflow : uint8
    {
        Follow = 0,       // Walks beside/behind player & greets with waves
        BenchHelper = 1,  // Stands at the workbench inspecting/observing GPUs
        CourierFetch = 2, // Heads to the front door whenever deliveries arrive
        Wander = 3        // Natural roommate loop (window, TV, sofa, kitchen, door)
    };

    // Dev playtest spawner & foundation for future hireable AI employees.
    // Reuses the exact 8-joint FVisitFounder mesh rig (Cast0..Cast3.sev).
    // Game state stays strictly deterministic in C++ (ready for optional
    // NVIDIA ACE / NVIGI local SLM dialogue & function calling later).
    struct FCoopBot
    {
        FVisitFounder Rig;
        bool bActive = false;
        uint8 StyleId = 1; // 0..3 (Eli/Nora/Maya/Ren-style founder looks)
        EBotWorkflow Mode = EBotWorkflow::Follow;
        FVector LocalFeet{-150., -90., 0.};
        FVector TargetFeet{-150., -90., 0.};
        float HeadingYaw = 180.f;
        int32 Emote = 0;         // 0 none, 1 wave, 2 thumbs-up
        double EmoteUntil = -1.;
        double NextWanderAt = 0.;
        int32 WanderSpot = 0;
        FString StatusLine;
        FCoopBotDialogue Dialogue;
        bool bPrevDoorDelivery = false;
        bool bPrevCatInBox = false;
        bool bBuiltWithBot = false;

        void Reset()
        {
            bActive = false;
            Rig.Clear();
            Dialogue.Clear();
            bPrevDoorDelivery = false;
            bPrevCatInBox = false;
            bBuiltWithBot = false;
            Mode = EBotWorkflow::Follow;
            Emote = 0;
            EmoteUntil = -1.;
            NextWanderAt = 0.;
            WanderSpot = 0;
            StatusLine.Reset();
        }

        static const TCHAR* ModeName(EBotWorkflow M)
        {
            switch (M)
            {
            case EBotWorkflow::Follow:       return TEXT("FOLLOW");
            case EBotWorkflow::BenchHelper:  return TEXT("BENCH HELPER");
            case EBotWorkflow::CourierFetch: return TEXT("COURIER CHECK");
            default:                         return TEXT("WANDER");
            }
        }

        static const TCHAR* CastName(uint8 Id)
        {
            static constexpr const TCHAR* Names[4] = {TEXT("Alex"), TEXT("Maya"), TEXT("Devon"), TEXT("Sam")};
            return Names[Id & 3];
        }

        bool Toggle(UWorld* World, UMaterialInterface* Paint, const FVector& PlayerLocal, double Now)
        {
            if (bActive)
            {
                bActive = false;
                Rig.Clear();
                Dialogue.Clear();
                bPrevDoorDelivery = false;
                bPrevCatInBox = false;
                StatusLine.Reset();
                return false;
            }
            if (!World || !Paint) return false;
            if (!Rig.Create(World, Paint, StyleId & 3)) return false;
            bActive = true;
            LocalFeet = {FMath::Clamp(PlayerLocal.X + 75., -290., 25.), FMath::Clamp(PlayerLocal.Y - 65., -135., 140.), 0.};
            TargetFeet = LocalFeet;
            Emote = 1;
            EmoteUntil = Now + 2.8;
            NextWanderAt = Now + 3.5;
            StatusLine = TEXT("Joined apartment — waving hello!");
            Dialogue.Say(CastName(StyleId), TEXT("Hey! Hit G to chat or assign me a studio task."), Now, 4.8);
            return true;
        }

        void CycleMode(double Now)
        {
            Mode = static_cast<EBotWorkflow>((uint8(Mode) + 1) % 4);
            Emote = 2;
            EmoteUntil = Now + 1.4;
            NextWanderAt = Now;
            StatusLine = FString::Printf(TEXT("Mode: %s"), ModeName(Mode));
        }

        void CycleLook(UWorld* World, UMaterialInterface* Paint, double Now)
        {
            StyleId = uint8((StyleId + 1) & 3);
            if (!bActive || !World || !Paint) return;
            if (!Rig.Create(World, Paint, StyleId))
            {
                bActive = false;
                Dialogue.Clear();
                StatusLine.Reset();
                return;
            }
            Emote = 1;
            EmoteUntil = Now + 1.8;
            StatusLine = FString::Printf(TEXT("Swapped look to %s"), CastName(StyleId));
        }

        void TriggerWave(double Now, bool bCelebrate = false)
        {
            if (!bActive) return;
            Emote = bCelebrate ? 2 : 1;
            EmoteUntil = Now + (bCelebrate ? 2.4 : 2.6);
            StatusLine = bCelebrate ? TEXT("Nice build!") : TEXT("Hey!");
            if (bCelebrate)
                Dialogue.Say(CastName(StyleId), TEXT("BOOM—new personal best! Wait till the buyer sees those logs."), Now, 4.6);
        }

        void ApplyAction(EBotAction Act, UWorld* World, UMaterialInterface* Paint, double Now)
        {
            switch (Act)
            {
            case EBotAction::SetFollow:
                Mode = EBotWorkflow::Follow; NextWanderAt = Now; StatusLine = TEXT("Mode: FOLLOW"); break;
            case EBotAction::SetBenchHelper:
                Mode = EBotWorkflow::BenchHelper; NextWanderAt = Now; StatusLine = TEXT("Mode: BENCH HELPER"); break;
            case EBotAction::SetCourierCheck:
                Mode = EBotWorkflow::CourierFetch; NextWanderAt = Now; StatusLine = TEXT("Mode: COURIER CHECK"); break;
            case EBotAction::SetWander:
                Mode = EBotWorkflow::Wander; NextWanderAt = Now; StatusLine = TEXT("Mode: WANDER"); break;
            case EBotAction::Wave:
                Emote = 1; EmoteUntil = Now + 2.6; break;
            case EBotAction::Celebrate:
                Emote = 2; EmoteUntil = Now + 2.6; break;
            case EBotAction::SwapLook:
                CycleLook(World, Paint, Now); break;
            default: break;
            }
        }

        void Tick(AActor* Office, const FVector& PlayerLocal, const FVector& CameraWorld,
                  bool bDoorDelivery, bool bBenchActive, double Now, float Delta, bool bReduced)
        {
            if (!bActive || !Office || !Rig.Body.IsValid()) return;
            Delta = FMath::Clamp(Delta, 0.001f, 0.08f);

            // Pick target position based on active AI workflow.
            switch (Mode)
            {
            case EBotWorkflow::Follow:
            {
                const FVector Desired(
                    FMath::Clamp(PlayerLocal.X + 72., -350., 28.),
                    FMath::Clamp(PlayerLocal.Y - 78., -155., 145.), 0.);
                if (FVector::Dist2D(Desired, LocalFeet) > 55.) TargetFeet = Desired;
                StatusLine = FVector::Dist2D(TargetFeet, LocalFeet) > 12. ? TEXT("Walking over") : TEXT("Hanging out");
                break;
            }
            case EBotWorkflow::BenchHelper:
                TargetFeet = {-168., 488., 0.};
                StatusLine = bBenchActive ? TEXT("Watching Relay / assembly") : TEXT("Waiting at workbench");
                break;
            case EBotWorkflow::CourierFetch:
                if (bDoorDelivery)
                {
                    TargetFeet = {-18., -126., 0.};
                    if (FVector::Dist2D(TargetFeet, LocalFeet) < 28. && EmoteUntil < Now)
                    {
                        Emote = 1;
                        EmoteUntil = Now + 2.2;
                    }
                    StatusLine = TEXT("Package at front door!");
                }
                else
                {
                    TargetFeet = {-118., -128., 0.};
                    StatusLine = TEXT("Watching for courier");
                }
                break;
            case EBotWorkflow::Wander:
            {
                static const FVector Spots[5] = {
                    {-225., -30., 0.},   // Window / PC view
                    {-105., -122., 0.},  // TV console
                    {-95., 118., 0.},    // Kitchen coffee counter
                    {-240., 48., 0.},    // Rug center
                    {-168., 488., 0.},   // Bedroom workbench
                };
                static const TCHAR* Labels[5] = {
                    TEXT("Checking the window"), TEXT("Watching TV"), TEXT("Checking espresso"),
                    TEXT("Looking around"), TEXT("Checking the bench")
                };
                if (Now >= NextWanderAt)
                {
                    WanderSpot = (WanderSpot + 1) % 5;
                    TargetFeet = Spots[WanderSpot];
                    NextWanderAt = Now + 7.5;
                }
                StatusLine = Labels[WanderSpot];
                break;
            }
            }

            // Doorway- & obstacle-aware locomotion inside apartment floor.
            auto InBox = [](const FVector& P, double X0, double X1, double Y0, double Y1)
            {
                return P.X > X0 && P.X < X1 && P.Y > Y0 && P.Y < Y1;
            };
            auto Blocked = [&](const FVector& P)
            {
                // Clamp inside outer walls.
                if (P.X < -402. || P.X > 32. || P.Y < -192. || P.Y > 650.) return true;
                // Room divider wall (doorway opening between X=-310 and X=-160).
                if (P.Y > 202. && P.Y < 238. && (P.X < -310. || P.X > -160.)) return true;
                // Desk & PC area along north-east window wall.
                if (InBox(P, -45., 45., -135., 165.)) return true;
                // TV console.
                if (InBox(P, -180., -30., -205., -142.)) return true;
                // Sofa footprint.
                if (InBox(P, -365., -295., -145., 70.)) return true;
                // Bed footprint (bedroom west).
                if (InBox(P, -425., -315., 340., 560.)) return true;
                return false;
            };
            // Route across living/bedroom divider wall through doorway (-235, 220).
            FVector NavGoal = TargetFeet;
            const bool CrossWall = (LocalFeet.Y < 210. && TargetFeet.Y > 230.) ||
                                   (LocalFeet.Y > 230. && TargetFeet.Y < 210.);
            if (CrossWall && (LocalFeet.X < -305. || LocalFeet.X > -165.))
                NavGoal = {-235., 220., 0.};

            const FVector To = NavGoal - LocalFeet;
            const double Dist = To.Size2D();
            constexpr double WalkSpeed = 128.;
            if (Dist > 5.)
            {
                const FVector Dir = To.GetSafeNormal2D();
                const double StepLen = FMath::Min(Dist, WalkSpeed * Delta);
                FVector Next = LocalFeet + Dir * StepLen;
                if (Blocked(Next) && !Blocked(LocalFeet))
                {
                    // Try sliding orthogonally along X or Y before giving up.
                    const FVector TryX = LocalFeet + FVector(Dir.X * StepLen, 0., 0.);
                    const FVector TryY = LocalFeet + FVector(0., Dir.Y * StepLen, 0.);
                    if (!Blocked(TryX)) Next = TryX;
                    else if (!Blocked(TryY)) Next = TryY;
                    else Next = LocalFeet;
                }
                const FVector Moved = Next - LocalFeet;
                if (Moved.SizeSquared2D() > 0.01)
                {
                    LocalFeet = Next;
                    HeadingYaw = float(FMath::RadiansToDegrees(FMath::Atan2(Moved.Y, Moved.X)));
                }
            }
            else
            {
                // Turn smoothly to look at the player when idle.
                const FVector ToPlayer = PlayerLocal - LocalFeet;
                if (ToPlayer.SizeSquared2D() > 100.)
                    HeadingYaw = float(FMath::RadiansToDegrees(FMath::Atan2(ToPlayer.Y, ToPlayer.X)));
            }

            const FVector WorldFeet = Office->GetActorTransform().TransformPosition(LocalFeet);
            const FRotator Aim(0.f, Office->GetActorRotation().Yaw + HeadingYaw, 0.f);
            const bool Hands = (Mode == EBotWorkflow::BenchHelper && bBenchActive && Dist < 35.);
            const int32 ActiveEmote = (EmoteUntil > Now) ? Emote : 0;
            Rig.Pose(WorldFeet, Aim, CameraWorld, Delta, Now, Hands, Hands, bReduced, ActiveEmote);
        }
    };
}
