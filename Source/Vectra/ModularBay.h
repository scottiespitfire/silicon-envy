#pragma once

#include "WorkshopInteraction.h"
#include "WorkshopMovement.h"
#include <cstdint>
#include <iterator>
#include <optional>
#include <span>

// Apartment-local centimetres. The live desk and bench use fixed outlets
// in each room. The two-preset planning model below retains its old route.
namespace Vectra::Bay
{
    using FRect = WorkshopMovement::FFootprint;
    using FId = std::uint64_t;

    struct FPoint
    {
        double X, Y, Z;
        bool operator==(const FPoint&) const = default;
    };

    // Explicit socket numbers are stable across moves. Coordinates are offsets
    // from the floor under the bench, with +X away from the operator.
    struct FSocket { unsigned Id; FPoint Offset; };
    inline constexpr FSocket
        Worktop{1, {.15, 0., 78.03}}, Mat{2, {0., 5., 80.5}},
        Jig{3, {0., 0., 94.}}, RestingCard{4, {0., 0., 83.23}},
        Organizer{5, {8., 33., 85.}}, // WorkshopDelivery, yaw +90
        TestComputer{6, {19., -69., 84.3}}, Glass{7, {17.5, -69., 109.}},
        MonitorEye{8, {-33.5, -69., 109.}}, Keyboard{9, {-15., -71., 80.96}},
        RigPort{10, {0., -39., 82.}}, MainsLead{11, {38., -69., 74.}},
        Driver{12, {-32., 50., 81.6}}, Fasteners{13, {-3., 58., 80.52}},
        Salvage{14, {-3., 79., 80.52}}, LampHead{15, {10., 64., 132.}},
        LampTarget{16, {8., 60., 125.}}, TaskLight{17, {4., 55., 116.}},
        TaskFill{18, {30., 2., 155.}}, KeyLight{19, {-20., -25., 136.}},
        FillLight{20, {-19., 36., 102.}}, RimLight{21, {22., 7., 114.}};

    inline constexpr FPoint Outlet{55., 411., 59.}, Shelf{-350., -194., 91.};
    // Choose by furniture origin, never by a rear corner crossing the wall
    // during a rotation. Match the exposed end of each installed plug.
    inline constexpr FPoint DeskOutlet(double CenterY)
    {
        return {54.,CenterY>220. ? 553. : 93.,22.};
    }
    inline constexpr FPoint BenchOutlet(double CenterY)
    {
        return {52.,CenterY>220. ? Outlet.Y : Outlet.Y-460.,Outlet.Z};
    }
    inline constexpr double FlexReach=270.;
    inline constexpr bool DeskReach(double CenterY,double TipX,double TipY)
    {
        const auto P=DeskOutlet(CenterY);
        const double X=TipX-P.X,Y=TipY-P.Y,Z=1.-P.Z;
        return X*X+Y*Y+Z*Z<=FlexReach*FlexReach;
    }
    inline constexpr bool BenchReach(double CenterY,double TipX,double TipY)
    {
        const auto P=BenchOutlet(CenterY);
        const double X=TipX-P.X,Y=TipY-P.Y;
        return X*X+Y*Y<=FlexReach*FlexReach;
    }
    inline constexpr FPoint Pickup{-276.5,-65.,165.}; // within the scripted shelf reach, clear of sofa on turn
    inline constexpr double LaneX = -186.5; // WorkshopPlayback, between the jamb and interaction limit

    struct FPose
    {
        double X, Y;
        bool operator==(const FPose&) const = default;
        constexpr FPoint At(FSocket Socket) const
        {
            return {X + Socket.Offset.X, Y + Socket.Offset.Y, Socket.Offset.Z};
        }
        // Unpadded physical footprint, as used by WorkshopShipping.
        constexpr FRect Desk() const { return {X - 40., X + 40., Y - 95., Y + 95.}; }
    };
    inline constexpr FPose Original{0., 460.}, Inset{-30., 445.};

    // Host-owned identities, never actor addresses or indices in a render batch.
    // The product record, test status, pair progress and cash stay in the company.
    struct FEmitterKey
    {
        FId BayId;
        unsigned SocketId;
        bool operator==(const FEmitterKey&) const = default;
    };
    struct FLayout
    {
        FPose Pose = Original;
        FId BayId = 1, ProductId = 0, PairId = 0, UnitId = 0;
        bool operator==(const FLayout&) const = default;
        constexpr FEmitterKey Emitter(FSocket Socket) const { return {BayId, Socket.Id}; }
    };

    enum class EIssue
    {
        Clear, Invalid, Outside, Furniture, Slider, TrayRoute, Operator, Power,
        Unsupported, Stale, NoPreview
    };

    constexpr FRect Expand(FRect R, double Pad)
    {
        return {R.MinX-Pad, R.MaxX+Pad, R.MinY-Pad, R.MaxY+Pad};
    }

    constexpr bool Overlaps(FRect A, FRect B)
    {
        return A.MinX < B.MaxX && B.MinX < A.MaxX && A.MinY < B.MaxY && B.MinY < A.MaxY;
    }

    // Consume the real pawn obstacles. Fail at compile time if the final box
    // ceases to be the fixed bench. Substitute the candidate instead of keeping
    // a phantom obstacle at the original location.
    inline constexpr auto FixedCount = std::size(WorkshopMovement::Blockers) - 1;
    static_assert([]{
        constexpr auto A = WorkshopMovement::Blockers[FixedCount];
        constexpr auto B = Expand(Original.Desk(), WorkshopMovement::Radius);
        return A.MinX == B.MinX && A.MaxX == B.MaxX && A.MinY == B.MinY && A.MaxY == B.MaxY;
    }());

    // Extra footprints describe solid, unpadded obstacles (including occupants).
    // Continuous swept corridors certify one path, not arbitrary navigation.
    inline EIssue Check(FPose Pose, std::span<const FRect> Extra = {})
    {
        using namespace WorkshopMovement;
        if (!std::isfinite(Pose.X) || !std::isfinite(Pose.Y)) return EIssue::Invalid;
        const auto Body = Pose.Desk();
        if (Body.MinX < -430. || Body.MaxX > 56. || Body.MinY < 229. || Body.MaxY > 685.)
            return EIssue::Outside;
        for (const auto& R : Extra)
        {
            if (!std::isfinite(R.MinX) || !std::isfinite(R.MaxX) || !std::isfinite(R.MinY) ||
                !std::isfinite(R.MaxY) || R.MinX >= R.MaxX || R.MinY >= R.MaxY) return EIssue::Invalid;
            if (Overlaps(Body,R)) return EIssue::Furniture;
        }
        for (std::size_t I=0; I<FixedCount; ++I)
            if (Overlaps(Body,Blockers[I])) return EIssue::Furniture;

        const auto Blocked = [&](FRect Path)
        {
            if (Overlaps(Path,Expand(Body,Radius))) return true;
            for (std::size_t I=0; I<FixedCount; ++I)
                if (Overlaps(Path,Blockers[I])) return true;
            for (const auto& R : Extra)
                if (Overlaps(Path,Expand(R,Radius))) return true;
            return false;
        };

        // Preserve the entire allowed approach to the patio slider, not just
        // the centerline. Its sliding leaf is on the far side of the wall.
        if (Blocked({LaneX,7.,592.,647.})) return EIssue::Slider;

        // Turn at the shelf, then walk diagonally toward the aisle and
        // straight through the divider. Bound the 30 x 44 organizer by a 28 cm
        // radius at the 46 cm camera offset, including the final turn to +X.
        constexpr double Carry = 46.;
        if (Blocked({Pickup.X-Carry,Pickup.X+Carry,Pickup.Y-Carry,Pickup.Y+Carry}) ||
            Blocked({Pickup.X,LaneX+Carry,Pickup.Y,-32.+Carry}) ||
            Blocked({LaneX,LaneX,-32.,Pose.Y+Carry}) ||
            Blocked({LaneX,LaneX+Carry,Pose.Y,Pose.Y+Carry}))
            return EIssue::TrayRoute;

        // Continuous walking access to the monitor, mat, lamp and exit.
        // Evaluate reach in the original bench frame; room division stays fixed.
        const double Front = Body.MinX - Radius;
        if (NearbyStation(LaneX-Pose.X,Original.Y,1.,0.) != EStation::Lab ||
            Blocked({LaneX,LaneX,Pose.At(Glass).Y,623.}) ||
            Blocked({LaneX,Front,Pose.At(Glass).Y,Pose.At(LampTarget).Y}))
            return EIssue::Operator;

        // Lab() in WorkshopRooms: two segments via (43,402,38) total 63.8 cm.
        // Leave ~3 cm for slack; the wall end never translates with the PC.
        const auto Plug = Pose.At(MainsLead);
        const double DX=Plug.X-Outlet.X, DY=Plug.Y-Outlet.Y, DZ=Plug.Z-Outlet.Z;
        if (DX*DX + DY*DY + DZ*DZ > 60.75*60.75) return EIssue::Power;
        return Pose == Original || Pose == Inset ? EIssue::Clear : EIssue::Unsupported;
    }

    class FModularBay
    {
    public:
        const FLayout& Installed() const { return Current; }
        std::optional<FPose> PreviewPose() const { return Candidate; }
        FId Revision() const { return Version; }

        // Only the committed layout belongs in a future save. Resolve nonzero
        // references against the host's product and pair records before loading.
        bool Restore(const FLayout& Layout, std::span<const FRect> Extra = {})
        {
            if (!Layout.BayId || (Layout.UnitId && !Layout.ProductId) ||
                (Layout.PairId && !Layout.UnitId) || Check(Layout.Pose,Extra)!=EIssue::Clear)
                return false;
            Current = Layout;
            Cancel();
            return true;
        }

        EIssue Preview(FPose Pose, std::span<const FRect> Extra = {})
        {
            Cancel(); // A rejected pick must never commit the previous ghost.
            const auto Issue = Check(Pose,Extra);
            if (Issue==EIssue::Clear) Candidate = Pose;
            return Issue;
        }

        void Cancel()
        {
            Candidate.reset();
            ++Version;
        }

        EIssue Commit(FId Expected, std::span<const FRect> Extra = {})
        {
            if (Expected!=Version) return EIssue::Stale;
            if (!Candidate) return EIssue::NoPreview;
            const auto Issue = Check(*Candidate,Extra);
            if (Issue==EIssue::Clear) Current.Pose = *Candidate;
            Cancel();
            return Issue;
        }
    private:
        FLayout Current{};
        std::optional<FPose> Candidate;
        FId Version=0;
    };
}
