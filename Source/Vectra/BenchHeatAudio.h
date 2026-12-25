#pragma once

#include "Math/Vector.h"

class UWorld;

namespace Vectra
{
    struct FContactAudio;
    // Call once when the cycle starts, with the committed world-space mat.
    void PlayReflow(UWorld* World,FVector Mat,FContactAudio& Contacts);
}
