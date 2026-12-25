#pragma once

#include "../../Source/Vectra/ModularBay.h"
#include <string_view>

namespace Vectra::Bay
{
    enum class EIntent { None, Current, Move, Undo };

    // Draw the candidate as a footprint, keeping the installed bay and sound
    // sources in place. Use one lime action when ready. When blocked, show
    // the reason and mark the obstruction with a hatch, even in reduced motion.
    struct FPlacementPreview
    {
        FId Revision = 0;
        EIntent Intent = EIntent::None;
        EIssue Issue = EIssue::NoPreview;
        std::optional<FPose> Ghost;
        std::optional<FRect> Obstruction;

        bool CanApply() const
        {
            return (Intent==EIntent::Move || Intent==EIntent::Undo) &&
                   Issue==EIssue::Clear && Ghost.has_value();
        }

        std::string_view Hint() const
        {
            switch (Issue)
            {
            case EIssue::Clear:       return Intent==EIntent::Undo ? "Undo move" : "Move workbench";
            case EIssue::Outside:     return "Keep the workbench inside the room.";
            case EIssue::Furniture:   return "Clear the workbench footprint.";
            case EIssue::Slider:      return "Leave the balcony door clear.";
            case EIssue::TrayRoute:   return "Clear the tray route from the shelf.";
            case EIssue::Operator:    return "Leave room to use the mat, monitor and lamp.";
            case EIssue::Power:       return "Move closer to the power outlet.";
            case EIssue::Unsupported: return "Choose a marked position.";
            case EIssue::Stale:       return "The layout changed. Check the preview again.";
            case EIssue::NoPreview:
                if (Intent==EIntent::Current) return "The workbench is already here.";
                if (Intent==EIntent::Undo) return "No move to undo.";
                return "Choose a workbench position.";
            default:                  return "Check the room layout.";
            }
        }
    };

    // Session-only edit history. Only Installed() is a candidate for persistence.
    // Both move and undo use the existing bay's revision and commit checks.
    class FBayPlacement
    {
    public:
        const FLayout& Installed() const { return Bay.Installed(); }
        const FPlacementPreview& Preview() const { return Draft; }
        bool HasUndo() const { return Previous.has_value(); }

        bool Restore(const FLayout& Layout, std::span<const FRect> Extra = {})
        {
            if (!Bay.Restore(Layout,Extra)) return false;
            Previous.reset();
            ClearDraft();
            return true;
        }

        void Cancel()
        {
            Bay.Cancel();
            ClearDraft();
        }

        FPlacementPreview Select(FPose Pose, std::span<const FRect> Extra = {})
        {
            if (Pose==Installed().Pose)
            {
                Cancel();
                Draft.Intent=EIntent::Current;
                return Draft;
            }
            return Plan(Pose,EIntent::Move,Extra);
        }

        FPlacementPreview SelectUndo(std::span<const FRect> Extra = {})
        {
            if (Previous) return Plan(*Previous,EIntent::Undo,Extra);
            Cancel();
            Draft.Intent=EIntent::Undo;
            return Draft;
        }

        // Supply the current room obstacles again, including any new occupant.
        // A failed undo remains available. A stale click leaves newer input alone.
        EIssue Apply(FId Expected, std::span<const FRect> Extra = {})
        {
            const auto Before=Installed().Pose;
            const auto Result=Bay.Commit(Expected,Extra);
            if (Result==EIssue::Clear)
            {
                if (Draft.Intent==EIntent::Undo) Previous.reset();
                else Previous=Before;
                ClearDraft();
            }
            else if (Result!=EIssue::Stale && Result!=EIssue::NoPreview && Draft.Ghost)
            {
                Describe(*Draft.Ghost,Draft.Intent,Result,Extra);
            }
            return Result;
        }

    private:
        FModularBay Bay;
        std::optional<FPose> Previous;
        FPlacementPreview Draft;

        void ClearDraft()
        {
            Draft={};
            Draft.Revision=Bay.Revision();
        }

        FPlacementPreview Plan(FPose Pose, EIntent Intent, std::span<const FRect> Extra)
        {
            Describe(Pose,Intent,Bay.Preview(Pose,Extra),Extra);
            return Draft;
        }

        void Describe(FPose Pose, EIntent Intent, EIssue Issue, std::span<const FRect> Extra)
        {
            ClearDraft();
            Draft.Intent=Intent;
            Draft.Issue=Issue;
            // Do not send invalid or arbitrary coordinates to a renderer.
            if (Pose!=Original && Pose!=Inset) return;
            Draft.Ghost=Pose;
            if (Issue==EIssue::Clear || Issue==EIssue::Invalid) return;
            // Use the authoritative geometry rules to identify the first
            // matching blocker. Copy it so transient obstacle lists are safe.
            for (const auto& R : Extra)
                if (Check(Pose,{&R,1})==Issue)
                {
                    Draft.Obstruction=R;
                    break;
                }
        }
    };
}
