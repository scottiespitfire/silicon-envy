#include "ModularBay.h"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace Vectra::Bay;

namespace
{
    constexpr FSocket Sockets[] = {Worktop, Mat, Jig, RestingCard, Organizer, TestComputer,
        Glass, MonitorEye, Keyboard, RigPort, MainsLead, Driver, Fasteners, Salvage, LampHead,
        LampTarget, TaskLight, TaskFill, KeyLight, FillLight, RimLight};

    // Check the original authored coordinates, including the input and camera
    // targets that do not originate from a physical actor.
    static_assert(Original.At(Jig) == FPoint{0.,460.,94.});
    static_assert(Original.At(RestingCard) == FPoint{0.,460.,94.-10.77});
    static_assert(Original.At(Glass) == FPoint{17.5,391.,109.});
    static_assert(Original.At(MonitorEye) == FPoint{-33.5,391.,109.});
    static_assert(Original.At(RigPort) == FPoint{0.,421.,82.});
    static_assert(Original.At(Organizer) == FPoint{8.,493.,85.});
    static_assert(Original.At(LampTarget) == FPoint{8.,520.,125.});
    static_assert(Original.At(TaskLight) == FPoint{4.,515.,116.});
    static_assert(Original.At(TaskFill) == FPoint{30.,462.,155.});
    static_assert(Inset.At(MainsLead) == FPoint{8.,376.,74.});

    void CheckWalk(FPose Pose, double Hz, double Speed)
    {
        using namespace WorkshopMovement;
        // Use the live collision solver. Check both the occupied boundary and
        // the floor freed when the table shifts away from its old position.
        const double BX=Pose.X-Original.X, BY=Pose.Y-Original.Y;
        FTravel Contact{-175.,Pose.Y};
        Contact.Move(160.,0.,false,false,false,EChair::Home,true,BX,BY);
        assert(Contact.BlockedX && Contact.X==Pose.X-40.-Radius);
        FTravel Cleared{-175.,577.};
        Cleared.Move(125.,0.,false,false,false,EChair::Home,true,BX,BY);
        assert(Cleared.BlockedX==(Pose==Original));
        FTravel Empty{-175.,Pose.Y};
        Empty.Move(125.,0.,false,false,false,EChair::Home,false,BX,BY);
        assert(!Empty.BlockedX);
        FTravel Walker{-295.,-32.};
        const FRect Block = Expand(Pose.Desk(),Radius);
        const auto Go = [&](double X, double Y, bool Door=false)
        {
            const double DX=X-Walker.X, DY=Y-Walker.Y;
            const int Steps=int(std::ceil(std::hypot(DX,DY)*Hz/Speed));
            for (int I=0; I<Steps; ++I)
            {
                Walker.Move(DX/Steps,DY/Steps,Door,false,false,EChair::Home,true,BX,BY);
                assert(!Overlaps({Walker.X,Walker.X,Walker.Y,Walker.Y},Block));
            }
            assert(std::hypot(Walker.X-X,Walker.Y-Y)<1.e-6);
        };
        Go(Pickup.X,Pickup.Y);
        assert(std::hypot(Shelf.X-Walker.X,Shelf.Y-Walker.Y)<175.);
        Go(LaneX,-32.);
        Go(LaneX,220.);
        Go(LaneX,Pose.Y);
        assert(Vectra::NearbyStation(Walker.X,Walker.Y,1.,0.,BX,BY) ==
               Vectra::EStation::Lab);
        Go(Pose.X-132.,Pose.At(Glass).Y);
        assert(Pose.At(Glass).X-Walker.X < 262.);
        Go(Pose.X-132.,Pose.At(LampTarget).Y);
        assert(std::hypot(Pose.At(LampTarget).X-Walker.X,165.-Pose.At(LampTarget).Z)<184.);
        Go(LaneX,623.);
        Go(150.,623.,true);
        Go(LaneX,623.,true);
        Go(LaneX,Pose.Y);
        Go(LaneX,-32.);
        Go(-172.,-32.);
        assert(Vectra::NearbyStation(Walker.X,Walker.Y,1.,0.)==Vectra::EStation::Office);
    }
}

int main()
{
    for (const auto Pose : {Original,Inset})
    {
        assert(Check(Pose)==EIssue::Clear);
        for (double Hz : {24.,30.,60.,100.,144.,240.})
            for (double Speed : {205.,330.}) CheckWalk(Pose,Hz,Speed);
        const auto Plug=Pose.At(MainsLead);
        const double Length=std::hypot(12.,9.,21.) + std::hypot(5.,11.,36.);
        assert(std::hypot(Plug.X-Outlet.X,Plug.Y-Outlet.Y,Plug.Z-Outlet.Z)+3. < Length);
        const auto Tray=Pose.At(Organizer);
        const auto Desk=Pose.Desk();
        assert(Tray.X-22.>Desk.MinX && Tray.X+22.<Desk.MaxX);
        assert(Tray.Y-15.3>Desk.MinY && Tray.Y+15.3<Desk.MaxY);
    }
    for (const auto A : Sockets)
    {
        const auto Start=Original.At(A), End=Inset.At(A);
        assert(Start.X-30.==End.X && Start.Y-15.==End.Y && Start.Z==End.Z);
        assert(A.Id!=0);
        for (const auto B : Sockets)
            assert(A.Id!=B.Id || A.Offset==B.Offset);
    }

    constexpr double Nan=std::numeric_limits<double>::quiet_NaN();
    assert(Check({Nan,460.})==EIssue::Invalid);
    assert(Check({0.,std::numeric_limits<double>::infinity()})==EIssue::Invalid);
    assert(Check({25.,460.})==EIssue::Outside);
    assert(Check({0.,311.})==EIssue::Outside);
    assert(Check({-300.,460.})==EIssue::Furniture); // bed
    assert(Check({0.,473.})==EIssue::Slider);
    assert(Check({-100.,460.})==EIssue::TrayRoute);
    assert(Check({0.,390.})==EIssue::Power);
    assert(Check({0.,459.})==EIssue::Unsupported);

    constexpr FRect Jamb[]={{-164.,-160.,211.,212.}};
    constexpr FRect Turn[]={{-120.,-115.,464.,467.}}; // body clears, forward tray hits
    constexpr FRect Screen[]={{-115.,-110.,390.,392.}};
    constexpr FRect Slider[]={{-28.,-26.,642.,644.}};
    constexpr FRect Invalid[]={{Nan,1.,2.,3.}};
    constexpr FRect Occupied[]={{-63.,-60.,351.,352.}};
    assert(Check(Original,Jamb)==EIssue::TrayRoute);
    assert(Check(Original,Turn)==EIssue::TrayRoute);
    assert(Check(Original,Screen)==EIssue::Operator);
    assert(Check(Inset,Slider)==EIssue::Slider);
    assert(Check(Original,Invalid)==EIssue::Invalid);
    assert(Check(Inset,Occupied)==EIssue::Furniture);

    // A loaded bay refers to one in-progress unit. A preview cannot duplicate
    // that unit, rebuild the product or move an audible source.
    constexpr FLayout Loaded{Original,101,202,303,404};
    FModularBay Bay;
    assert(Bay.Commit(Bay.Revision())==EIssue::NoPreview);
    assert(Bay.Restore(Loaded));
    assert(Bay.Preview(Inset)==EIssue::Clear);
    const auto Token=Bay.Revision();
    assert(Bay.Installed()==Loaded && Bay.PreviewPose()==Inset);
    Bay.Cancel();
    assert(!Bay.PreviewPose() && Bay.Installed()==Loaded);
    assert(Bay.Preview(Inset)==EIssue::Clear);
    assert(Bay.Commit(Token)==EIssue::Stale && Bay.PreviewPose()==Inset);
    assert(Bay.Commit(Bay.Revision(),Occupied)==EIssue::Furniture);
    assert(!Bay.PreviewPose() && Bay.Installed()==Loaded);
    assert(Bay.Preview(Inset)==EIssue::Clear);
    assert(Bay.Preview(Inset,Jamb)==EIssue::TrayRoute);
    assert(Bay.Commit(Bay.Revision())==EIssue::NoPreview && Bay.Installed()==Loaded);

    FLayout Moved=Loaded;
    Moved.Pose=Inset;
    for (int I=0; I<101; ++I)
    {
        const FLayout& Next=(I%2==0) ? Moved : Loaded;
        assert(Bay.Preview(Next.Pose)==EIssue::Clear);
        const auto Expected=Bay.Revision();
        assert(Bay.Commit(Expected)==EIssue::Clear);
        assert(Bay.Commit(Expected)==EIssue::Stale);
        assert(Bay.Installed()==Next && !Bay.PreviewPose());
        for (const auto Socket : Sockets)
            assert(Bay.Installed().Emitter(Socket)==Loaded.Emitter(Socket));
    }

    FModularBay Resumed;
    assert(Resumed.Restore(Bay.Installed()) && Resumed.Installed()==Moved);
    assert(!Resumed.Restore(Moved,Occupied));
    assert(!Resumed.Restore({Original,0}));
    assert(!Resumed.Restore({Original,1,0,2,3}));
    assert(!Resumed.Restore({Original,1,2,3,0}));
    assert(!Resumed.Restore({{1.,460.},1}));
    assert(Resumed.Installed()==Moved);
    assert(Resumed.Preview(Original)==EIssue::Clear);
    const auto Old=Resumed.Revision();
    assert(Resumed.Restore(Moved) && !Resumed.PreviewPose());
    assert(Resumed.Commit(Old)==EIssue::Stale && Resumed.Installed()==Moved);
    assert(Resumed.Restore({Original,102,202,0,404}));
    assert(Resumed.Installed().Emitter(RestingCard)!=Loaded.Emitter(RestingCard));
    std::puts("ModularBay PASS: 2 poses, 24 walk routes, 21 anchors, 101 loaded moves");
}
