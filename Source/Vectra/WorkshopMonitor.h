#pragma once

#include "CoreMinimal.h"

class AActor;
class UCanvas;
class UMaterialInterface;
class UPrimitiveComponent;
class USceneComponent;
struct FDrawToRenderTargetContext;

namespace Vectra
{
    USceneComponent* BuildFan(AActor* Office, UMaterialInterface* Paint);
    void BuildMonitor(AActor* Office, UMaterialInterface* Paint);
    void ShowCustomerMail(AActor* Office, bool Unread);
    UPrimitiveComponent* MonitorScreenMesh(AActor* Office);
    bool BeginMonitorCanvas(AActor* Office, UCanvas*& OutCanvas, FDrawToRenderTargetContext& OutContext);
    void EndMonitorCanvas(AActor* Office, const FDrawToRenderTargetContext& Context);
    void SetMonitorBrightness(AActor* Office, float Gain);
}
