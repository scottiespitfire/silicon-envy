#pragma once
#include "CoreMinimal.h"
#include "NV54Provider.h"

class AWorkshopPawn;
class UPostProcessComponent;

// Scene scale, lens and window are independent of the lighting preset.
struct FRealismGraphics
{
    // IDs are persisted. Keep the original Quality (2) and Custom (3) intact.
    static constexpr int32 Custom=3, Studio=4, Ultra=5, Cinematic=6, EfficientLumen=3;
    FNV54Provider NV;
    // An old Custom save with no origin retains its legacy behavior.
    int32 CustomOrigin=Custom;
    void BeginCustom() { if(Preset!=Custom) CustomOrigin=Preset; Preset=Custom; }
    bool QualityBudget() const {return (Preset==2 || (Preset==Custom && CustomOrigin==2)) &&
        (ScaleIndex==3 || NV.Effective!=0);}
    float InputScale() const {return NV.Scale(float(Percent()));}
    int32 Preset=1, ScaleIndex=3, FrameLimit=3;
    int32 Shadows=1, Reflections=1, GI=1;
    bool bShowFPS=false;
    bool bEvolution=false;
    int32 Output=0, VSync=0, Temporal=0, Textures=2, Filtering=3, Foliage=2, Atmosphere=1, Effects=1;
    int32 Lens=2, Motion=0, Focus=0, Grain=0, Fringe=0, Vignette=1, Sharpen=1;
    int32 OutputChoices=0;
    bool bSyncLocked=false;
    int32 WalkingFOV() const { constexpr int32 Degrees[]={70,80,87,95,105}; return Degrees[Lens]; }
    int32 AAMethod() const { return NV.Effective ? 4 : Temporal==1 ? 2 : Temporal==2 ? 4 : QualityBudget() ? 2 : GI>=2 || ScaleIndex<3 ? 4 : 2; }
    void ApplyView(AWorkshopPawn* Walker,UPostProcessComponent* Post) const;
    void ChangeOutput(int32 Requested);
    bool bReflexAvailable=false;
    int32 ReflexMode=0; // 0 off, 1 low latency, 2 low latency with boost
    int32 AppliedReflex=0;
    void ConfigureReflex();
    bool VerifyReflex();
    void StopReflex();
    bool ReflexMatches(int32 Mode) const;
    float ReflexLatencyMs() const;
    int32 Percent() const { constexpr int32 Values[]={50,67,83,100}; return Values[ScaleIndex]; }
    int32 Cap() const { constexpr int32 Values[]={60,90,100,120,0}; return Values[FrameLimit]; }
    static int32 ChoiceToValue(int32 Row,int32 Column)
    {
        if(Row==0) return Column>=4 ? Column+1 : Column==2 ? Studio : Column==3 ? 2 : Column;
        if(Row==4 || Row==5) return Column==2 ? EfficientLumen : Column==3 ? 2 : Column;
        return Column;
    }
    static int32 ValueToChoice(int32 Row,int32 Stored)
    {
        if(Row==0) return Stored>=Ultra ? Stored-1 : Stored==Custom ? INDEX_NONE : Stored==Studio ? 2 : Stored==2 ? 3 : Stored;
        // The Lumen and Lumen+ columns are a swap, so the mapping is its own inverse.
        return ChoiceToValue(Row,Stored);
    }
    void SelectPreset(int32 Level)
    {
        if(Level!=Studio && Level!=Ultra && Level!=Cinematic) Level=FMath::Clamp(Level,0,2);
        // Preserve the original Balanced, Studio and Quality render paths.
        Textures=Level==0 ? 1 : 2;
        Filtering=Level==0 ? 1 : 3;
        Foliage=Level==0 ? 1 : 2;
        Atmosphere=Effects=Level==0 ? 0 : Level>=Ultra ? Level-Ultra+2 : 1;
        if(Level==Studio)
        {
            Preset=Studio;
            Shadows=1;
            GI=Reflections=EfficientLumen;
            return;
        }
        Preset=Level;
        Shadows=GI=Reflections=FMath::Min(Preset,2);
    }
    void Read(const FString& Filename);
    void Write(const FString& Filename) const;
    void Configure(bool ApplyLimit);
private:
    bool bDisplayInitialized=false;
    void InitializeOutput();
};
