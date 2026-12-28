#pragma once

#include "CoreMinimal.h"

class FSlateWindowElementList;
struct FGeometry;

namespace Vectra::JulesPortrait
{
    // Phone and optional rig use the same normalized controls. No audio or
    // character assets are copied into the public project.
    struct FFace
    {
        float Jaw = 0, Funnel = 0, Stretch = 0, Blink = 0, Smile = 0, Concern = 0;
        float Glance = 0, Lean = 0, Nod = 0, Tilt = 0;

        // UE 5.9 raw expression controls, before RigLogic. A lab face can
        // consume these in its animation graph without linking the SDK here.
        void VisitMetaHuman(TFunctionRef<void(const TCHAR*, float)> Set) const;
    };

    // Samples are the active mono 48 kHz recording, indexed by absolute
    // playback time. Seeking does not depend on previous animation frames.
    FFace Sample(TConstArrayView<int16> Voice, int32 Clip, int32 Frame, bool Reduced, int32 Pose);
    // Explicit QA route only. Exercises all four private takes.
    bool Check();
    void Paint(const FGeometry& Geometry, FSlateWindowElementList& Out, int32 Layer,
               int32 Clip, int32 Frame, bool Playing, bool Reduced, int32 Pose,const TArray<int16>* Reply54=nullptr);
}
