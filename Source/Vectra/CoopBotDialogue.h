#pragma once

#include "CoreMinimal.h"

namespace Vectra
{
    // Deterministic game actions emitted by either the built-in local persona
    // backend or an optional NVIDIA ACE / NVIGI local SLM via function calling.
    enum class EBotAction : uint8
    {
        None = 0,
        SetFollow,
        SetBenchHelper,
        SetCourierCheck,
        SetWander,
        Wave,
        Celebrate,
        SwapLook
    };

    // Live apartment + studio snapshot passed to every dialogue turn.
    struct FBotContext
    {
        FString FriendName = TEXT("Maya");
        uint8 StyleId = 1;
        uint8 WorkflowMode = 0; // Mirrors EBotWorkflow
        int32 Cash = 750;
        int32 OrderIndex = 0;
        FString OrderLabel;
        float BestFPS = 0.f;
        float BestEfficiency = 0.f;
        float QuietestDBA = 0.f;
        int32 BonusEarnedUSD = 0;
        int32 UnpackedCount = 7;
        bool bDoorDelivery = false;
        bool bBenchActive = false;
        bool bCatInside = false;
        bool bCatInPizzaBox = false;
        bool bPizzaAtDoor = false;
        bool bPizzaPlaced = false;
    };

    struct FBotReply
    {
        FString Text;
        EBotAction Action = EBotAction::None;
        FString SourceTag = TEXT("LOCAL AI"); // Becomes "NVIGI SLM" when plug-in is attached.
    };

    // Clean adapter interface so an optional NVIDIA ACE / NVIGI UE plugin
    // (running Qwen3 8B / Nemotron-4 4B locally on RTX GPUs via CUDA-in-Graphics)
    // can swap in without changing any game, HUD, or save code.
    class IBotDialogueBackend
    {
    public:
        virtual ~IBotDialogueBackend() = default;
        virtual bool IsAvailable() const = 0;
        virtual FString BackendName() const = 0;
        virtual bool RequestReply(const FString& UserText, const FBotContext& Ctx, FBotReply& OutReply) = 0;
    };

    // Offline, zero-dependency, personality-driven persona + function-calling engine.
    // Distinct voices for Alex (0), Maya (1), Devon (2), Sam (3).
    class FLocalRuleDialogueBackend final : public IBotDialogueBackend
    {
    public:
        virtual bool IsAvailable() const override { return true; }
        virtual FString BackendName() const override { return TEXT("LOCAL AI"); }

        virtual bool RequestReply(const FString& UserText, const FBotContext& Ctx, FBotReply& OutReply) override
        {
            const FString Lower = UserText.ToLower();
            OutReply.SourceTag = TEXT("LOCAL AI");
            OutReply.Action = EBotAction::None;

            auto Voice = [&](const TCHAR* Alex, const TCHAR* Maya, const TCHAR* Devon, const TCHAR* Sam) -> FString
            {
                switch (Ctx.StyleId & 3)
                {
                case 0:  return Alex;
                case 1:  return Maya;
                case 2:  return Devon;
                default: return Sam;
                }
            };

            // 1. Workflow / action commands (mirrors NVIGI SLM function calling).
            if (Lower.Contains(TEXT("bench")) || Lower.Contains(TEXT("build")) && Lower.Contains(TEXT("help")) || Lower.Contains(TEXT("rig")))
            {
                OutReply.Action = EBotAction::SetBenchHelper;
                OutReply.Text = Voice(
                    TEXT("Stationing at the bench—benchmarks run 25% faster while I'm here."),
                    TEXT("Heading to the bench! +25% faster Relay tests & I'll flag unstable OCs."),
                    TEXT("Grabbing my ESD strap—Relay runs 25% faster with two sets of eyes."),
                    TEXT("At the bench. Assisting Relay speed (+25%) and thermal safety."));
                return true;
            }
            if (Lower.Contains(TEXT("door")) || Lower.Contains(TEXT("courier")) || Lower.Contains(TEXT("package")) || Lower.Contains(TEXT("delivery")))
            {
                OutReply.Action = EBotAction::SetCourierCheck;
                OutReply.Text = Ctx.bDoorDelivery
                    ? Voice(
                        TEXT("I see a box at the door! Calling out drops as they land."),
                        TEXT("Delivery's already waiting—I'll guard it until you grab it!"),
                        TEXT("Package spotted! I'll keep watch on every doorstep drop."),
                        TEXT("Doorstep has cargo. Announcing all arrivals."))
                    : Voice(
                        TEXT("Watching the hallway—I'll call out every box the moment it lands."),
                        TEXT("On courier watch! I'll ping you for parts, groceries, or pizza."),
                        TEXT("Doorstep patrol active. No porch pirates today."),
                        TEXT("Monitoring front door for incoming deliveries."));
                return true;
            }
            if (Lower.Contains(TEXT("wander")) || Lower.Contains(TEXT("chill")) || Lower.Contains(TEXT("break")))
            {
                OutReply.Action = EBotAction::SetWander;
                OutReply.Text = Voice(
                    TEXT("Sounds good, I'll check the view and coffee."),
                    TEXT("Stretching my legs—let me know when you need me!"),
                    TEXT("Taking a lap past the TV and window."),
                    TEXT("Roaming the apartment for a bit."));
                return true;
            }
            if (Lower.Contains(TEXT("follow")) || Lower.Contains(TEXT("come here")) || Lower.Contains(TEXT("with me")))
            {
                OutReply.Action = EBotAction::SetFollow;
                OutReply.Text = Voice(
                    TEXT("Right behind you."),
                    TEXT("Sticking with you—lead the way!"),
                    TEXT("On your wing, boss."),
                    TEXT("Following your lead."));
                return true;
            }
            if (Lower.Contains(TEXT("wave")) || Lower.Contains(TEXT("hey")) || Lower.Contains(TEXT("hi")) || Lower.Contains(TEXT("hello")))
            {
                OutReply.Action = EBotAction::Wave;
                OutReply.Text = Voice(
                    TEXT("Hey! Good to see the studio humming."),
                    TEXT("Hey! Ready to build something wild today?"),
                    TEXT("Yo! Coffee's fresh and the bench is clear."),
                    TEXT("Hello! Systems look green from here."));
                return true;
            }
            if (Lower.Contains(TEXT("celebrate")) || Lower.Contains(TEXT("nice")) || Lower.Contains(TEXT("gg")) || Lower.Contains(TEXT("cheers")))
            {
                OutReply.Action = EBotAction::Celebrate;
                OutReply.Text = Voice(
                    TEXT("Huge win. That card is a beast."),
                    TEXT("We nailed it! Wait till the buyer sees these logs."),
                    TEXT("BOOM! That's going on the studio wall."),
                    TEXT("Solid result. Clean engineering."));
                return true;
            }
            if (Lower.Contains(TEXT("swap")) || Lower.Contains(TEXT("change look")))
            {
                OutReply.Action = EBotAction::SwapLook;
                OutReply.Text = TEXT("Switching shifts with the crew!");
                return true;
            }

            // 2. Context-aware live studio Q&A.
            if (Lower.Contains(TEXT("cat")) || Lower.Contains(TEXT("tabby")))
            {
                if (Ctx.bCatInPizzaBox)
                    OutReply.Text = TEXT("The tabby officially claimed that empty pizza box. Zero regrets.");
                else if (Ctx.bCatInside)
                    OutReply.Text = TEXT("Tabby's lounging indoors—finish a pizza and watch what happens to the box.");
                else
                    OutReply.Text = TEXT("Check the balcony bowl! Keeping the tabby fed brings it inside.");
                return true;
            }
            if (Lower.Contains(TEXT("pizza")))
            {
                if (Ctx.bPizzaAtDoor)
                    OutReply.Text = TEXT("Smells like Cherry Hill Slice is already at the front door!");
                else if (Ctx.bPizzaPlaced)
                    OutReply.Text = TEXT("Fresh pie's already out. Save a slice for morale.");
                else
                    OutReply.Text = TEXT("Pop Q for the phone—Slice app gets a hot pizza here in 15 seconds.");
                return true;
            }
            if (Lower.Contains(TEXT("nvidia")) || Lower.Contains(TEXT("nvigi")) || Lower.Contains(TEXT("ace")))
            {
                OutReply.Text = TEXT("Running right here on your machine—zero cloud lag, all studio energy.");
                return true;
            }
            if (Lower.Contains(TEXT("record")) || Lower.Contains(TEXT("status")) || Lower.Contains(TEXT("how")) || Lower.Contains(TEXT("cash")))
            {
                if (Ctx.BestFPS > 0.f)
                {
                    OutReply.Text = FString::Printf(
                        TEXT("Cash $%d • Best %.1f FPS / %.2f FPS/W / %.1f dBA • Bonus +$%d."),
                        Ctx.Cash, Ctx.BestFPS, Ctx.BestEfficiency, Ctx.QuietestDBA, Ctx.BonusEarnedUSD);
                }
                else
                {
                    OutReply.Text = FString::Printf(
                        TEXT("Cash $%d • %s • Finish order #2 to unlock the Relay tuning lab!"),
                        Ctx.Cash, Ctx.OrderLabel.IsEmpty() ? TEXT("Ready to build") : *Ctx.OrderLabel);
                }
                return true;
            }

            // Friendly fallback grounded in live studio context.
            OutReply.Text = Ctx.bDoorDelivery
                ? TEXT("Heads up—courier dropped something at the door!")
                : Voice(
                    TEXT("Try asking about the bench, door, records, or the tabby."),
                    TEXT("Hit 1–6 or G to give me a task or ask about our best GPU!"),
                    TEXT("I'm game for bench duty, courier watch, or just hanging out."),
                    TEXT("Ready for commands: bench, door, follow, wander, or status."));
            return true;
        }
    };

    // Quick-chat prompt presets (pressed via 1–6 or clicked when G chat bar is open).
    struct FBotQuickPrompt
    {
        const TCHAR* ShortLabel;
        const TCHAR* Prompt;
    };

    inline const FBotQuickPrompt* QuickPrompts(int32& OutCount)
    {
        static constexpr FBotQuickPrompt List[6] = {
            {TEXT("Follow me"),       TEXT("Follow me")},
            {TEXT("Help at bench"),   TEXT("Help at the bench")},
            {TEXT("Check door"),      TEXT("Check the front door")},
            {TEXT("Take a break"),    TEXT("Wander around for a bit")},
            {TEXT("Studio status"),   TEXT("How are our cash and GPU records?")},
            {TEXT("Cat & pizza"),     TEXT("Any word on the tabby cat and pizza?")}
        };
        OutCount = 6;
        return List;
    }

    // Owns the active backend (LocalRule by default, swappable for NVIGI at runtime),
    // live speech bubble text, and quick-chat bar open state.
    struct FCoopBotDialogue
    {
        TSharedPtr<IBotDialogueBackend> CustomBackend;
        FLocalRuleDialogueBackend LocalBackend;
        bool bChatOpen = false;
        FString LastSpeaker;
        FString LastLine;
        FString LastSource = TEXT("LOCAL AI");
        double ShowUntil = -1.;
        double LastAutoAt = -20.;

        IBotDialogueBackend& ActiveBackend()
        {
            if (CustomBackend.IsValid() && CustomBackend->IsAvailable())
                return *CustomBackend;
            return LocalBackend;
        }

        // Attach an optional NVIDIA ACE / NVIGI local SLM plugin backend at runtime.
        void SetBackend(TSharedPtr<IBotDialogueBackend> NewBackend)
        {
            CustomBackend = MoveTemp(NewBackend);
        }

        FString BackendLabel() const
        {
            return (CustomBackend.IsValid() && CustomBackend->IsAvailable())
                ? CustomBackend->BackendName()
                : LocalBackend.BackendName();
        }

        void Clear()
        {
            bChatOpen = false;
            LastLine.Reset();
            LastSpeaker.Reset();
            ShowUntil = -1.;
        }

        void Say(const FString& Speaker, const FString& Text, double Now, double Duration = 4.6, const FString& Source = FString())
        {
            LastSpeaker = Speaker;
            LastLine = Text;
            LastSource = Source.IsEmpty() ? BackendLabel() : Source;
            ShowUntil = Now + Duration;
        }

        EBotAction Submit(const FString& UserText, const FBotContext& Ctx, double Now)
        {
            FBotReply Reply;
            ActiveBackend().RequestReply(UserText, Ctx, Reply);
            Say(Ctx.FriendName, Reply.Text, Now, 5.4, Reply.SourceTag);
            return Reply.Action;
        }

        bool IsVisible(double Now) const
        {
            return !LastLine.IsEmpty() && Now < ShowUntil;
        }
    };
}
