#pragma once

class AActor;
class USceneComponent;
class UMaterialInterface;

namespace Vectra
{
    USceneComponent* BuildFan(AActor* Office, UMaterialInterface* Paint);
    void BuildMonitor(AActor* Office, UMaterialInterface* Paint);
    void ShowCustomerMail(AActor* Office, bool Unread);
}
