# NVIDIA ACE / NVIGI Local NPC Setup (Optional)

Silicon Envy's AI Co-op Friend (`F8`–`F10`, `J`, `G`) ships with a **100% offline, zero-dependency persona & function-calling backend** ([CoopBotDialogue.h](../Source/Vectra/CoopBotDialogue.h)) so it works out of the box with no cloud API cost and no extra downloads.

When you want **generative on-device NPC dialogue** running locally on an RTX GPU alongside the game, attach NVIDIA's **In-Game Inferencing (NVIGI)** plugin via the existing `Vectra::IBotDialogueBackend` adapter.

## Official Repositories & Downloads

1. **Unreal Engine Sample Plugin:** https://github.com/NVIDIA-RTX/NVIGI-UEPlugin
2. **Core SDK & Plugins Source:** https://github.com/NVIDIA-RTX/NVIGI-Core and https://github.com/NVIDIA-RTX/NVIGI-Plugins
3. **Binary SDK Pack (`nvigi_pack_*.7z`):** https://developer.nvidia.com/rtx/in-game-inferencing

## Requirements

- **GPU:** NVIDIA RTX 30-series or newer (**12 GB+ VRAM** recommended for 4B–8B quantized models alongside UE 5.9).
- **Driver:** NVIDIA RTX Driver **r555.85** or newer.
- **Engine Note:** NVIDIA's sample plugin targets UE 5.6/5.7; expect minor API adjustments when compiling under **UE 5.9**.
- **Models:** Small Language Models such as **Qwen3 8B** or **Nemotron-4 4B** (GGUF / TensorRT-LLM backends).

## Wiring Into Silicon Envy

Keep all gameplay, movement, and save state strictly deterministic in C++ (`CoopBot.h`). Only dialogue text and optional `EBotAction` function calls pass through `IBotDialogueBackend`:

```cpp
class FNvigiBotBackend final : public Vectra::IBotDialogueBackend
{
public:
    virtual bool IsAvailable() const override { return bModelLoaded; }
    virtual FString BackendName() const override { return TEXT("NVIGI SLM"); }

    virtual bool RequestReply(
        const FString& UserText,
        const Vectra::FBotContext& Ctx,
        Vectra::FBotReply& OutReply) override
    {
        // Build system prompt with Ctx.FriendName, Ctx.Cash, Ctx.BestFPS,
        // Ctx.QuietestDBA, Ctx.bDoorDelivery, Ctx.bCatInPizzaBox.
        // Call NVIGI GPT inference on GPU (async worker thread recommended),
        // parse optional action tag ([FOLLOW|BENCH|DOOR|WANDER|WAVE|CELEBRATE]),
        // and populate OutReply.Text + OutReply.Action + OutReply.SourceTag = TEXT("NVIGI SLM").
        return true;
    }
};

// At startup (only when NVIGI plugin loads cleanly):
CoopBot.Dialogue.SetBackend(MakeShared<FNvigiBotBackend>());
```

If the plugin isn't installed or fails to initialize, `FCoopBotDialogue` falls back seamlessly to `FLocalRuleDialogueBackend` (`LOCAL AI`).
