#pragma once
#include "CoreMinimal.h"

// The game builds without NVIDIA. Only the generated internal editor
// target opts in through its module rules and pinned plugin descriptor.
#ifndef VECTRA_NV54_NGX
#define VECTRA_NV54_NGX 0
#endif
#ifndef VECTRA_NV54_SL
#define VECTRA_NV54_SL 0
#endif

// User preference survives a change of GPU. Only Effective participates in rendering.
// 0 engine, 1 DLAA, 2 Quality, 3 Balanced, 4 Performance, 5 Ultra Performance.
struct FNV54Provider
{
    int32 Requested=0, Effective=0;
    int32 Generation=0, AppliedGeneration=0;
    bool bReflex=false, bRRCapable=false, bPresented=false;
    bool bFG[6]={true,false,false,false,false,false};
    float Scales[6]={100,0,0,0,0,0};
    FString Reason=TEXT("SDK not included");
    FString FrameReason=TEXT("Requires Streamline");
    bool Allows(int32 Index) const {return Index==0 || (Index>0 && Index<6 && Scales[Index]>0.f);}
    bool Any() const {return Allows(1)||Allows(2)||Allows(3)||Allows(4)||Allows(5);}
    bool CanGenerate(int32 Index) const {return Index==0 || (Index>0 && Index<6 && bFG[Index]);}
    float Scale(float Engine) const {return Effective ? Scales[Effective] : Engine;}
    void Discover(bool Interactive);
    bool Commit();
    // Control readback only. -2 external, -1 unknown, 0 verified disabled, >0 local mode.
    int32 FrameState() const;
    void StopFrames();
    void ApplyFrames(bool Sync, int32 Reflex);
    void SetLatency(int32 Mode);
    int32 LatencyMode() const;
    float LatencyMs() const;
    FString PresentStatus() const;
};
