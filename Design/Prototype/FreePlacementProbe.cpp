// Round 31 design probe. Compile separately from the game, from a VS x64 prompt.
// cl /std:c++20 /EHsc /W4 /WX FreePlacementProbe.cpp
#include "../../Source/Vectra/ModularBay.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <numbers>
#include <optional>
#include <vector>

namespace
{
    using namespace Vectra;
    using P = Bay::FPoint;

    void Require(bool ok, const char* reason)
    {
        if (!ok) { std::fprintf(stderr, "FAIL %s\n", reason); std::exit(1); }
    }

    P Add(P a, P b) { return {a.X+b.X,a.Y+b.Y,a.Z+b.Z}; }
    P Sub(P a, P b) { return {a.X-b.X,a.Y-b.Y,a.Z-b.Z}; }
    double Length(P p) { return std::hypot(p.X,p.Y,p.Z); }

    P Turn(P v, double degrees)
    {
        const double radians=degrees*std::numbers::pi/180.;
        const double c=std::cos(radians), s=std::sin(radians);
        return {c*v.X-s*v.Y, s*v.X+c*v.Y, v.Z};
    }

    struct Pose
    {
        P Origin;
        double Yaw;
        P World(P local) const { return Add(Origin,Turn(local,Yaw)); }
        P Local(P world) const { return Turn(Sub(world,Origin),-Yaw); }
    };

    struct Station { EStation Kind; Pose Root; double HalfLength; };

    // Example only. Aim a unit ray at each front edge in its own coordinates.
    // Runtime must also test real blockers, object heights and specific controls.
    EStation Pick(const std::array<Station,2>& stations, P eye, P aim)
    {
        EStation hit=EStation::None;
        double nearest=220.;
        for (const Station& station : stations)
        {
            const P p=station.Root.Local(eye), d=Turn(aim,-station.Root.Yaw);
            if (d.X<=1.e-9) continue;
            const double t=(-40.-p.X)/d.X;
            if (t<0. || t>nearest || std::abs(p.Y+t*d.Y)>station.HalfLength) continue;
            nearest=t;
            hit=station.Kind;
        }
        return hit;
    }

    // Room-local centimetres. Existing blockers already include the pawn's
    // clearance. Only new solids get a radius here. Match WorkshopMovement's
    // axis-aligned pawn bounds, including flush contact along an edge.
    using Box = WorkshopMovement::FFootprint;
    constexpr double R = WorkshopMovement::Radius;
    constexpr double Eps = 1.e-8;
    struct Solid
    {
        Pose Root;
        double HalfX, HalfY;
        P Axis = Turn({1.,0.,0.},Root.Yaw);

        // Separating axes of the oriented solid and the swept pawn box.
        // For an axis-aligned step the entire sweep is a single rectangle.
        bool Hits(P mid, double hx, double hy) const
        {
            const auto d=Sub(mid,Root.Origin);
            const double c=Axis.X, s=Axis.Y, a=std::abs(c), b=std::abs(s);
            return std::abs(d.X) < hx+HalfX*a+HalfY*b-Eps &&
                   std::abs(d.Y) < hy+HalfX*b+HalfY*a-Eps &&
                   std::abs(d.X*c+d.Y*s) < HalfX+hx*a+hy*b-Eps &&
                   std::abs(d.Y*c-d.X*s) < HalfY+hx*b+hy*a-Eps;
        }
    };

    struct Layout
    {
        Station Desk{EStation::Office,{{0.,0.,0.},0.},90.};
        Station Bench{EStation::Lab,{{Bay::Original.X,Bay::Original.Y,0.},0.},95.};
        std::optional<Solid> Cabinet;
        double ChairX=0.;
    };
    struct Access
    {
        bool Desk=false, Bench=false, Entry=false, Exit=false;
        bool operator==(const Access&) const = default;
    };
    constexpr Access All{true,true,true,true};

    Access Explore(const Layout& room, int startX=-200, int startY=0)
    {
        using namespace WorkshopMovement;
        const Solid desk{room.Desk.Root,40.,room.Desk.HalfLength};
        const Solid bench{room.Bench.Root,40.,room.Bench.HalfLength};
        Box chair=ChairBounds(EChair::Home);
        chair.MinX+=room.ChairX;
        chair.MaxX+=room.ChairX;
        const auto clear=[&](double x,int y,double u,int v)
        {
            // Axis-aligned edges only. Endpoint sampling alone can skip a corner.
            const Box path{std::min(x,u),std::max(x,u),
                           double(std::min(y,v)),double(std::max(y,v))};
            if (path.MinX<-430.+WallClearance || path.MaxX>60.-WallClearance ||
                path.MinY<-220.+WallClearance || path.MaxY>700.-WallClearance) return false;
            for (int i=0;i<DeskIndex;++i)
                if (Bay::Overlaps(path,Blockers[i])) return false;
            if (Bay::Overlaps(path,chair)) return false;
            const P mid{(x+u)*.5,(y+v)*.5,0.};
            const double hx=R+std::abs(x-u)*.5,hy=R+std::abs(y-v)*.5;
            return !desk.Hits(mid,hx,hy) && !bench.Hits(mid,hx,hy) &&
                   (!room.Cabinet || !room.Cabinet->Hits(mid,hx,hy));
        };

        // Search the connected floor at 5 cm intervals, including alternate aisles.
        // Off-grid paths in arbitrary layouts still require in-engine validation.
        // Also visit the exact legal jamb edges. A regular lattice alone
        // misses both 56.15 cm aisles for the 37 degree case below.
        constexpr int step=5, left=-375, bottom=-165, nx=77+2, ny=163;
        std::array<double,nx> xs{};
        for (int i=0;i<nx-2;++i) xs[i]=left+step*i;
        xs[nx-2]=Blockers[5].MaxX;
        xs[nx-1]=Blockers[6].MinX;
        std::sort(xs.begin(),xs.end());
        const int seed=int(std::lower_bound(xs.begin(),xs.end(),startX)-xs.begin());
        const auto index=[](int col,int y){ return (y-bottom)/step*nx+col; };
        const auto inside=[](int col,int y)
        {
            return col>=0 && col<nx && y>=bottom && y<bottom+step*ny;
        };
        Require(inside(seed,startY) && xs[seed]==startX && startY%step==0,"bad route seed");
        if (!clear(startX,startY,startX,startY)) return {};
        struct Node { int Col,Y; };
        std::vector<Node> queue{{seed,startY}};
        std::array<bool,nx*ny> seen{};
        seen[index(seed,startY)]=true;
        Access result;
        constexpr Node moves[]={{1,0},{-1,0},{0,step},{0,-step}};
        for (std::size_t i=0;i<queue.size();++i)
        {
            const auto [col,y]=queue[i];
            const double x=xs[col];
            const P here{x,double(y),0.};
            const auto atFront=[&](const Station& station)
            {
                // Reach a standing position aimed at the working edge near
                // its centre. A walkable spot behind the furniture never counts.
                const P local=station.Root.Local(here);
                return local.X>=-105. && local.X<=-40.-R && std::abs(local.Y)<=20. &&
                    Pick({room.Desk,room.Bench},here,Turn({1.,0.,0.},station.Root.Yaw))==station.Kind;
            };
            result.Desk=result.Desk || atFront(room.Desk);
            result.Bench=result.Bench || atFront(room.Bench);
            // Front parcel staging area and the actual patio slider throat.
            result.Entry=result.Entry || (x>=-245 && x<=-195 && y<=-110);
            result.Exit=result.Exit || (x==5 && y>=592 && y<=647 && clear(x,y,7,y));
            if (result==All) return result;
            for (const auto& move:moves)
            {
                const int u=col+move.Col, v=y+move.Y;
                if (!inside(u,v) || seen[index(u,v)] || !clear(x,y,xs[u],v)) continue;
                seen[index(u,v)]=true;
                queue.push_back({u,v});
            }
        }
        return result;
    }

    void CheckAccess()
    {
        // Distinguish a rotated corner from the empty space inside its bounding box.
        const Solid corner{{{0.,0.,0.},45.},40.,40.};
        const double tip=R+40.*std::sqrt(2.)-.25;
        Require(!corner.Hits({-R-2.5,tip,0.},R,R) &&
                !corner.Hits({-R-2.5,tip-1.,0.},R,R) &&
                corner.Hits({-R-2.5,tip-2.5,0.},R,R),"rotated corner clearance");

        // Both original bench placements and all three desk/rail positions.
        for (int n=0;n<3;++n)
            for (auto bay : {Bay::Original,Bay::Inset})
            {
                Layout old;
                old.Desk.Root.Origin.X=old.ChairX=WorkshopMovement::HomeOffset(n);
                old.Bench.Root.Origin={bay.X,bay.Y,0.};
                Require(Explore(old)==All,"existing layout lost a route");
            }

        Layout moved;
        moved.Desk.Root={{-45.,10.,0.},-22.};
        moved.Bench.Root={{-62.,459.,0.},37.};
        Require(Explore(moved)==All,"diagonal stations");
        std::swap(moved.Desk.Root,moved.Bench.Root);
        Require(Explore(moved)==All,"cross-room diagonal stations");

        Layout backwards;
        backwards.Desk.Root.Yaw=180.;
        Require(Explore(backwards)==Access{false,true,true,true},"desk working edge faces wall");
        backwards.Desk.Root.Yaw=0.;
        backwards.Bench.Root.Yaw=180.;
        Require(Explore(backwards)==Access{true,false,true,true},"bench working edge faces wall");

        // The 225 cm divider opening runs from -350 to -125 at Y=220.
        // A 114 x 36 cm cabinet at 12 degrees touches neither jamb. Both
        // side gaps look open. At the centreline each is under one diameter.
        constexpr P door{-237.5,220.,0.};
        Layout split;
        split.Cabinet=Solid{{door,12.},57.,18.};
        const double gap=112.5-57./split.Cabinet->Axis.X;
        Require(gap>0. && gap<2.*R && 57.*std::abs(split.Cabinet->Axis.Y/split.Cabinet->Axis.X)<18.,
                "centreline gap construction");
        Require(!split.Cabinet->Hits({-350.,220.,0.},0.,25.) &&
                !split.Cabinet->Hits({-125.,220.,0.},0.,25.),"physical jamb contact");
        Require(Explore(split)==Access{true,false,true,false},"looks open, too narrow from entry");
        Require(Explore(split,-200,460)==Access{false,true,false,true},"too narrow from bedroom");
        split.Cabinet=Solid{{door,90.},57.,18.};
        Require(Explore(split)==All,"turn cabinet to reopen passage");
        split.Cabinet=Solid{{{-181.,220.,0.},90.},57.,18.};
        Require(split.Cabinet->Hits({Bay::LaneX,220.,0.},R,R) && Explore(split)==All,
                "walk around blocked scripted lane");

        // Analytical check for this centred rectangular cabinet. Its
        // widest X corner at the passing threshold lies between the jambs.
        // At 36 degrees both side gaps are too small. At 37 both just fit.
        int passable=0;
        for (int angle=0;angle<360;++angle)
        {
            split.Cabinet=Solid{{door,double(angle)},57.,18.};
            const P axis=split.Cabinet->Axis;
            const double side=112.5-57.*std::abs(axis.X)-18.*std::abs(axis.Y);
            const bool fits=side>=2.*R;
            Require(Explore(split)==(fits ? All : Access{true,false,true,false}),
                    "doorway sweep disagrees with physical width");
            passable+=fits;
        }
        std::printf("PASS doorway sweep: %d passable, %d blocked orientations\n",passable,360-passable);

        Layout blocked;
        blocked.Cabinet=Solid{{{-30.,620.,0.},90.},57.,18.};
        Require(Explore(blocked)==Access{true,true,true,false},"patio exit blocked");
        blocked.Cabinet=Solid{{{-220.,-114.,0.},0.},57.,18.};
        Require(Explore(blocked)==Access{true,true,false,true},"front door staging blocked");
        std::printf("PASS access: 6 legacy layouts, diagonal swap, reversed fronts, "
                    "%.2f cm centreline gaps vs %.0f cm pawn, alternate lane, entry and patio\n",gap,2.*R);
    }
}

int main()
{
    using namespace Vectra;
    CheckAccess();
    // Characterize the 0.21.1 selectors. These results are observations, not
    // tests that should break when the original limitations are removed.
    const auto nudge=Bay::Check({Bay::Original.X-1.,Bay::Original.Y});
    std::printf("Existing bay, 1 cm left: %s\n",
                nudge==Bay::EIssue::Unsupported ? "Unsupported" : "check current rules");
    const auto homeRoom=NearbyStation(-100.,0.,1.,0.,0.,-460.);
    const auto labRoom=NearbyStation(-100.,460.,1.,0.);
    std::printf("Existing selector at swapped positions: %s\n",
                homeRoom==EStation::Office && labRoom==EStation::Lab ?
                "Office then Lab (both reversed)" : "check current rules");

    // Deliberately swap the two stations. Isolate aim and transforms from
    // feasibility. This is not a claim that power or access is valid here.
    const Station pc{EStation::Office,{{0.,460.,0.},0.},90.};
    const Station bench{EStation::Lab,{{0.,0.,0.},0.},95.};
    Require(Pick({pc,bench},{-100.,0.,0.},{1.,0.,0.})==EStation::Lab,"bench across divider");
    Require(Pick({pc,bench},{-100.,460.,0.},{1.,0.,0.})==EStation::Office,"PC across divider");
    Require(Pick({pc,bench},{-100.,0.,0.},{-1.,0.,0.})==EStation::None,"looking away");
    Require(Pick({pc,bench},{-300.,0.,0.},{1.,0.,0.})==EStation::None,"outside reach");
    const Station farther{EStation::Office,{{100.,0.,0.},0.},90.};
    Require(Pick({farther,bench},{-100.,0.,0.},{1.,0.,0.})==EStation::Lab,"near target");

    constexpr P grab{23.,-47.,0.}, target{-117.5,12.25,0.};
    constexpr std::array sockets{
        Bay::Mat,Bay::Jig,Bay::RestingCard,Bay::Organizer,Bay::Glass,
        Bay::MonitorEye,Bay::MainsLead,Bay::Driver,Bay::LampHead,Bay::TaskLight
    };
    for (int yaw=0; yaw<360; ++yaw)
    {
        const Pose pose{Sub(target,Turn(grab,yaw)),double(yaw)};
        Require(Length(Sub(pose.World(grab),target))<1.e-8,"grab drift");
        for (const auto& s : sockets)
            Require(Length(Sub(pose.Local(pose.World(s.Offset)),s.Offset))<1.e-8,"socket drift");
        const Station moved{EStation::Lab,pose,95.};
        const P eye=pose.World({-100.,0.,0.});
        Require(Pick({pc,moved},eye,Turn({1.,0.,0.},yaw))==EStation::Lab,"turned approach");
    }
    std::printf("PASS proposed picker, 360 grab angles and %zu socket round trips\n",360*sockets.size());
}
