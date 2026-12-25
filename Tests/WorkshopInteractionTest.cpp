#include "WorkshopInteraction.h"
#include "WorkshopMovement.h"
#include "PlantPlacement.h"
#include "Worktop.h"
#include "StrayVisit.h"
#include "CherryQuizState.h"
#include <cstdio>
#include <cassert>
#include <cmath>
#include <limits>
#include <numbers>

static void CheckPots()
{
    using namespace WorkshopMovement;
    static_assert(PotDeskHeight==75.);
    FSeats Room{};
    assert(ValidPots(Room));
    assert(!FindPotSpot(Room,-1) && !FindPotSpot(Room,2) && Room==FSeats{});
    assert(FindPotSpot(Room,0) && Room.OnDesk[0] && !Room.OnDesk[1]);
    assert(Room.PotX[0]==-27. && Room.PotY[0]==32.);
    const auto RightOnly=Room;
    assert(FindPotSpot(Room,1) && Room.OnDesk[1] && ValidPots(Room));
    assert(Room.PotX[1]==-27. && Room.PotY[1]==-47.);
    assert(Room.PotX[0]==RightOnly.PotX[0] && Room.PotY[0]==RightOnly.PotY[0]);
    auto Reverse=FSeats{};
    assert(FindPotSpot(Reverse,1) && FindPotSpot(Reverse,0) && Reverse==Room);

    // Swap rooms, turn the parent and leave the printer in its custom spot.
    // The desk children remain local, including when a placement is undone.
    const auto Initial=Room;
    Room.CustomDesk=true;
    Room.DeskX=-62.; Room.DeskY=459.; Room.DeskYaw=37.;
    Room.PrinterX=-19.; Room.PrinterY=72.;
    Room.ToolY[1]=-2.;
    const auto Swapped=Room;
    assert(ValidPots(Room) && FindPotSpot(Room,1) && Room==Swapped);
    const auto Desk=Room.Desk();
    for(int I=0; I<2; ++I)
    {
        const double X=Room.PotX[I]*Desk.C-Room.PotY[I]*Desk.S;
        const double Y=Room.PotX[I]*Desk.S+Room.PotY[I]*Desk.C;
        assert(std::abs(X*Desk.C+Y*Desk.S-Initial.PotX[I])<1.e-6);
        assert(std::abs(Y*Desk.C-X*Desk.S-Initial.PotY[I])<1.e-6);
    }
    Room.PrinterX=-20.; Room.PrinterY=40.;
    assert(!ValidPots(Room) && FindPotSpot(Room,0) && ValidPots(Room));
    assert(Room.PotY[0]!=Initial.PotY[0]);
    auto Unchanged=Room;
    Unchanged.PrinterX=Swapped.PrinterX; Unchanged.PrinterY=Swapped.PrinterY;
    Unchanged.PotX[0]=Swapped.PotX[0]; Unchanged.PotY[0]=Swapped.PotY[0];
    assert(Unchanged==Swapped);

    // Empty printer slot reserves the original case. At (-11,53) its case
    // clears the pot but the extended label crosses it.
    Room=RightOnly;
    Room.PotX[0]=-32.; Room.PotY[0]=53.;
    assert(!ValidPots(Room));
    Room.PrinterX=-11.;
    assert(!ValidPots(Room));
    Room.PrinterY=72.;
    assert(ValidPots(Room));

    Room=Initial;
    Room.PotY[1]=-45.; // green tips would enter the seated camera's field
    assert(!ValidPots(Room));
    Room=Swapped; // both individual positions clear this printer
    Room.PotY[1]=Room.PotY[0];
    assert(!ValidPots(Room));
    Room.OnDesk[0]=false;
    Room.PotX[0]=Room.PotY[0]=0.;
    assert(ValidPots(Room));
    Room=RightOnly;
    Room.PotX[0]=-33.;
    assert(!ValidPots(Room));
    Room=Initial;
    Room.PotY[0]=std::numeric_limits<double>::quiet_NaN();
    assert(!ValidPots(Room));
    Room=FSeats{};
    Room.PotY[1]=1.;
    const auto Invalid=Room;
    assert(!ValidPots(Room) && !FindPotSpot(Room,0) && Room==Invalid);
    Room.PotY[1]=0.; Room.PotX[0]=-20.;
    assert(!ValidPots(Room));
    std::puts("PASS - paired desk plants, seated view, printer feed, room swap and off-desk recovery.");
}

static void CheckWorktop()
{
    using namespace WorkshopMovement;
    const FSeats Empty{};
    assert(!WorktopIssue(Empty));
    int Moves=0;
    for(int I=1;I<=6;++I)
    {
        auto Layout=Empty;
        const bool Moved=OtherSide(Layout,I);
        if(I<=2)
        {
            assert(!Moved && Layout==Empty);
            continue;
        }
        assert(Moved && !WorktopIssue(Layout) && Layout.ToolY[I]<-50.);
        const auto Left=Layout;
        for(int J=1;J<=6;++J)
        {
            if(J==I) continue;
            assert(!Layout.ToolX[J] && !Layout.ToolY[J]);
            auto Pair=Left;
            if(OtherSide(Pair,J))
            {
                assert(!WorktopIssue(Pair));
                assert(Pair.ToolX[I]==Left.ToolX[I] && Pair.ToolY[I]==Left.ToolY[I]);
            }
            else assert(Pair==Left);
        }
        assert(OtherSide(Layout,I) && Layout==Empty);
        ++Moves;
    }
    auto Broad=Empty;
    Broad.ToolX[1]=2.;
    assert(OtherSide(Broad,6) && !WorktopIssue(Broad));
    assert(OtherSide(Broad,6) && Broad.ToolX[1]==2. && !Broad.ToolY[6]);
    assert(Moves==4);
    std::puts("PASS - worktop grip lanes, quick setup clearance, side changes and blocked moves.");
}

static void CheckCherryQuiz()
{
    using namespace Vectra::CherryQuiz;
    assert(Detail::Valid());
    FGame Game;
    static_assert(FGame::Rounds==5);
    int Last[Count]{},Slots[Count]{},Frequency[3]{};
    // Complete five three-deck cycles, including games spanning a reshuffle.
    for(int Play=0;Play<3*Count;++Play)
    {
        int Points=0;
        for(int Round=1;Round<=5;++Round)
        {
            const int Index=Game.Index();
            const int Draw=5*Play+Round;
            assert(Index>=0 && Index<Count);
            assert(!Last[Index] || (Draw-Last[Index]>10 && (Draw-1)/Count!=(Last[Index]-1)/Count));
            Last[Index]=Draw;
            assert(!Game.Advance() && !Game.Answer(-1) && !Game.Answer(3));
            assert(!Game.Finished() && !Game.Revealed() && Game.Selected()==-1 &&
                   Game.Index()==Index && Game.Round()==Round && Game.Score()==Points);

            // Score against the source answer, independently of CorrectSlot().
            const auto& Q=Questions[Index];
            int Right=-1,Mask=0;
            for(int Slot=0;Slot<3;++Slot)
            {
                const int Choice=Game.Choice(Slot);
                assert(Choice>=0 && Choice<3 && Q.Answers[Choice][0]);
                Mask|=1<<Choice;
                if(Choice==Q.Correct) Right=Slot;
            }
            assert(Mask==7 && Right>=0 && Game.CorrectSlot()==Right);
            ++Frequency[Right];
            if(Draw%Count==0)
                for(int& N : Frequency) { assert(N*3==Count); N=0; }
            Slots[Index]|=1<<Right;
            if(Draw%(3*Count)==0)
                for(int& Seen : Slots) { assert(Seen==7); Seen=0; }
            // Perfect, both wrong alternatives, then a mixed 3/5.
            const int Offset=Play%4==3 ? (Round+1)%2 : Play%4;
            const int Pick=(Right+Offset)%3;
            Points+=Pick==Right;
            assert(Game.Answer(Pick));
            for(int Retry=0;Retry<3;++Retry) assert(!Game.Answer(Retry));
            assert(Game.Revealed() && !Game.Finished() && Game.Selected()==Pick &&
                   Game.CorrectSlot()==Right && Game.Index()==Index && Game.Round()==Round &&
                   Game.Score()==Points);
            assert(Game.Advance());
        }
        assert(Game.Finished() && !Game.Revealed() && Game.Selected()==-1 && Game.Round()==5);
        assert(Game.Score()==(Play%4==0 ? 5 : Play%4==3 ? 3 : 0));
        assert(!Game.Answer(0) && Game.Finished() && Game.Score()==Points);
        assert(Game.Advance() && !Game.Finished() && !Game.Revealed() &&
               Game.Round()==1 && Game.Selected()==-1 && Game.Score()==0);
    }
    std::puts("PASS - Channel 18 scoring, locked reveals, five-question finish and replay.");
}

static void CheckSeats()
{
    using namespace WorkshopMovement;
    static_assert(Radius*2.==56.);
    const auto Near=[](double A,double B){ return std::abs(A-B)<1.e-6; };
    const auto Walk=[](FTravel& P,const FSeats& Seats,double DX,double DY,
                       EChair Rail=EChair::Home,double DeskX=0.)
    {
        // New Game has no workbench yet.
        P.Move(DX,DY,false,false,false,Rail,false,0.,0.,DeskX,0.,&Seats);
    };
    FSeats Moved;
    FTravel Spawn{-295.,-32.};
    Walk(Spawn,Moved,-100.,0.);
    assert(Spawn.BlockedX && Near(Spawn.X,-326.));
    Moved.X=-150.;
    Moved.Y=445.;
    Walk(Spawn,Moved,-100.,0.);
    assert(Spawn.BlockedX && Near(Spawn.X,-377.)); // Wall behind the original sofa.
    Walk(Spawn,Moved,0.,180.);
    assert(Spawn.BlockedY && Near(Spawn.Y,52.)); // Reading table stays put.
    FTravel Table{-295.,102.};
    Walk(Table,Moved,-140.,0.);
    assert(Table.BlockedX && Near(Table.X,-348.));

    for(int Step : {0,1,2})
    for(EChair Rail : {EChair::Home,EChair::Rolling,EChair::Aside})
    for(bool Custom : {false,true})
    {
        FSeats Seats;
        Seats.ChairX=-150.;
        Seats.ChairY=445.;
        Seats.CustomChair=Custom;
        const double Desk=HomeOffset(Step);
        FTravel Home{-220.,-130.},Aside{-220.,0.},Remote{-300.,445.};
        Walk(Home,Seats,200.,0.,Rail,Desk);
        Walk(Aside,Seats,200.,0.,Rail,Desk);
        Walk(Remote,Seats,200.,0.,Rail,Desk);
        assert(Near(Home.X,Custom || Rail==EChair::Aside ? -20. : Desk-142.));
        assert(Near(Aside.X,Custom || Rail==EChair::Home ? Desk-68. : Desk-142.));
        assert(Near(Remote.X,Custom ? -211.5 : -100.));
    }

    // Use the empty lab floor as an unobstructed sweep fixture. Derive contact
    // from the four physical corners independently of Hits and Clip.
    enum class EPiece { Sofa, Chair, Desk };
    for(EPiece Piece : {EPiece::Sofa,EPiece::Chair,EPiece::Desk})
    for(int Yaw=-180;Yaw<=180;++Yaw)
    {
        FSeats Seats;
        double HX=37.,HY=77.;
        if(Piece==EPiece::Chair)
        {
            HX=33.5; HY=33.;
            Seats.CustomChair=true;
            Seats.ChairX=-150.; Seats.ChairY=445.; Seats.ChairYaw=Yaw;
        }
        else if(Piece==EPiece::Desk)
        {
            HX=40.; HY=90.;
            Seats.CustomDesk=true;
            Seats.DeskX=-150.; Seats.DeskY=445.; Seats.DeskYaw=Yaw;
        }
        else { Seats.X=-150.; Seats.Y=445.; Seats.Yaw=Yaw; }
        const double Angle=Yaw*std::numbers::pi/180.;
        const double C=std::cos(Angle),S=std::sin(Angle);
        for(bool AlongX : {false,true})
        for(int D : {-1,1})
        {
            double Edge=-1.e9,Across=0.;
            for(double A : {-HX,HX})
            for(double B : {-HY,HY})
            {
                const double X=C*A-S*B,Y=S*A+C*B;
                const double Dist=D*(AlongX ? X : Y);
                if(Dist>Edge) { Edge=Dist; Across=AlongX ? Y : X; }
            }
            FTravel P{-150.+(AlongX ? D*140. : Across),445.+(AlongX ? Across : D*140.)};
            Walk(P,Seats,AlongX ? -D*260. : 0.,AlongX ? 0. : -D*260.);
            const double End=D*(Edge+28.);
            assert(Near(P.X,-150.+(AlongX ? End : Across)));
            assert(Near(P.Y,445.+(AlongX ? Across : End)));
            assert(P.BlockedX==AlongX && P.BlockedY!=AlongX);
        }
    }

    // Align the swivel with the sofa's rightmost corner. Check the centre line
    // and both margins from either end of the aisle, including exact contact.
    for(int Yaw : {0,36,37})
    for(double Gap : {54.,54.23,56.,60.})
    {
        FSeats Seats;
        Seats.X=-230.; Seats.Y=445.; Seats.Yaw=Yaw;
        const double Angle=Yaw*std::numbers::pi/180.;
        const double Right=Seats.X+37.*std::cos(Angle)+77.*std::sin(Angle);
        Seats.CustomChair=true;
        Seats.ChairX=Right+Gap+33.5;
        Seats.ChairY=Seats.Y+(Yaw ? 37.*std::sin(Angle)-77.*std::cos(Angle) : 0.);
        for(double Offset : {27.9,Gap*.5,Gap-27.9})
        for(int D : {-1,1})
        {
            FTravel P{Right+Offset,445.-D*140.};
            Walk(P,Seats,0.,D*280.);
            const bool Clear=Offset>=28. && Gap-Offset>=28.;
            assert(!P.BlockedX && P.BlockedY!=Clear && Near(P.X,Right+Offset));
            if(Clear) assert(Near(P.Y,445.+D*140.));
            else assert(D*(P.Y-Seats.ChairY)<0.);
        }
    }
    // Also exercise the actual living room. Line up the chair with the left
    // tip of the turned couch, in the route from the delivery area to the door.
    for(double Gap : {54.,54.23,60.})
    {
        FSeats Room;
        Room.X=-145.; Room.Yaw=37.;
        Room.CustomChair=true;
        const double Angle=37.*std::numbers::pi/180.;
        const double Left=Room.X-37.*std::cos(Angle)-77.*std::sin(Angle);
        Room.ChairX=Left-Gap-33.5;
        Room.ChairY=77.*std::cos(Angle)-37.*std::sin(Angle);
        for(int D : {-1,1})
        {
            FTravel P{Left-.5*Gap,20.-D*135.};
            Walk(P,Room,0.,D*270.);
            assert(!P.BlockedX && P.BlockedY==(Gap<56.));
            if(Gap>=56.) assert(Near(P.Y,20.+D*135.));
            else assert(D*(P.Y-Room.ChairY)<0.);
        }
    }
    std::puts("PASS - movable seats, chair rail, reading table and 54-60 cm aisles");
}

static void CheckOfficeDesk()
{
    using namespace WorkshopMovement;
    const auto Near=[](double A,double B){return std::abs(A-B)<1.e-6;};
    // The V17 desk moves independently of the preset rail. The player's
    // right corner meets the sloping front face at different depths beside
    // the computer and the printer, even after a long movement frame.
    const double Angle=2.*std::numbers::pi/180.;
    for(int Step : {0,1,2})
    {
        const double Rail=HomeOffset(Step);
        FSeats Room;
        Room.CustomDesk=true;
        Room.DeskX=-20.;
        Room.DeskYaw=2.;
        const auto Walk=[&](FTravel& P,double DX)
        {
            P.Move(DX,0.,false,false,false,EChair::Home,false,0.,0.,Rail,0.,&Room);
        };
        for(double Y : {-14.,53.})
        {
            FTravel P{-295.,Y};
            const double Edge=-20.-28.-40./std::cos(Angle)-(Y+28.)*std::tan(Angle);
            Walk(P,320.);
            assert(P.BlockedX && !P.BlockedY && Near(P.X,Edge) && Near(P.Y,Y));
            Walk(P,1.);
            assert(P.BlockedX && Near(P.X,Edge));
            Walk(P,-6.);
            assert(!P.BlockedX && Near(P.X,Edge-6.));
        }
        FTravel Chair{-220.,-130.};
        Walk(Chair,200.);
        assert(Chair.BlockedX && Near(Chair.X,Rail-142.));
        Room=FSeats{};
        FTravel Preset{-295.,-14.};
        Walk(Preset,320.);
        assert(Preset.BlockedX && Near(Preset.X,Rail-68.) && Near(Room.Desk(Rail).X,Rail));
    }
    // A rotated chair is flush at the sum of the physical half widths.
    // The placement test must be symmetric and exclude player clearance.
    FSeats Pair;
    Pair.CustomChair=Pair.CustomDesk=true;
    Pair.DeskYaw=Pair.ChairYaw=37.;
    const double Turn=37.*std::numbers::pi/180.;
    for(double Gap : {-.01,0.,.01})
    {
        Pair.ChairX=-(73.5+Gap)*std::cos(Turn);
        Pair.ChairY=-(73.5+Gap)*std::sin(Turn);
        assert(Pair.Desk().Overlaps(Pair.Swivel())==(Gap<0.));
        assert(Pair.Swivel().Overlaps(Pair.Desk())==(Gap<0.));
    }
    std::puts("PASS - custom desk sweeps, computer and printer approaches, independent rail and preset restore.");
}

static void CheckTVStand()
{
    using namespace WorkshopMovement;
    static_assert(TVConsole.MinX==-119. && TVConsole.MaxX==33. &&
                  TVConsole.MinY==-215. && TVConsole.MaxY==-185.);
    static_assert(TVConsoleClearance.MinX==-147. && TVConsoleClearance.MaxY==-157.);
    static_assert(ChairBody.MinY-TVConsole.MaxY==21.); // The rail clears the stand, a player cannot.
    static_assert(TVConsoleClearance.MinX-Blockers[3].MaxX==7.); // 63 cm between parcel and cabinet.
    // Validate the actual chair footprint, separate from player clearance.
    for(double Yaw : {0.,16.,37.,90.,-37.})
    {
        const double Angle=Yaw*std::numbers::pi/180.;
        FSeats Chair;
        Chair.CustomChair=true;
        Chair.ChairX=-85.;
        Chair.ChairYaw=Yaw;
        Chair.ChairY=-185.+33.5*std::abs(std::sin(Angle))+33.*std::abs(std::cos(Angle));
        assert(!Chair.Swivel().Hits(TVConsole));
        Chair.ChairY-=.01;
        assert(Chair.Swivel().Hits(TVConsole));
    }
    const auto Near=[](double A,double B){return std::abs(A-B)<1.e-6;};
    const FSeats Stock;
    const auto Walk=[&](FTravel& P,double DX,double DY,EChair Rail=EChair::Aside,double Desk=0.)
    {
        P.Move(DX,DY,false,false,false,Rail,false,0.,0.,Desk,0.,&Stock);
    };

    // Probe both edges of the narrow gap, then every accessible centimetre
    // of the cabinet front. A backward step must release a blocked player.
    for(int X=-155;X<=7;++X)
    {
        FTravel P{double(X),-125.};
        Walk(P,0.,-100.);
        const double Stop=X< -154 ? -139. : X<=-147 ? -167. : -157.;
        assert(!P.BlockedX && P.BlockedY && P.X==X && Near(P.Y,Stop));
        Walk(P,0.,18.);
        assert(!P.BlockedX && !P.BlockedY && Near(P.Y,Stop+18.));
    }
    FTravel Legacy{-30.,-125.};
    Legacy.Move(0.,-100.,false,false,false,EChair::Aside,false);
    assert(Legacy.BlockedY && Near(Legacy.Y,-167.)); // No live furniture pointer.
    for(EChair Rail : {EChair::Home,EChair::Rolling,EChair::Aside})
    {
        FTravel Side{-150.,-125.};
        Walk(Side,0.,-36.,Rail);
        assert(!Side.BlockedY && Near(Side.Y,-161.));
        Walk(Side,60.,0.,Rail);
        assert(Side.BlockedX && Near(Side.X,-147.));
        Walk(Side,-60.,0.,Rail);
        assert(Side.BlockedX && Near(Side.X,-154.));
        Walk(Side,0.,36.,Rail);
        assert(!Side.BlockedY && Near(Side.Y,-125.));
    }
    for(int Step : {0,1,2})
    for(EChair Rail : {EChair::Home,EChair::Rolling,EChair::Aside})
    {
        const double Desk=HomeOffset(Step);
        FTravel Aisle{-195.,-134.};
        Walk(Aisle,150.,0.,Rail,Desk);
        const bool Aside=Rail==EChair::Aside;
        assert(Aisle.BlockedX!=Aside && Near(Aisle.X,Aside ? -45. : Desk-142.));
        if(Aside)
        {
            assert(!CanRollChair(Aisle.X-Desk,Aisle.Y));
            Walk(Aisle,0.,-60.,Rail,Desk);
            assert(Aisle.BlockedY && Near(Aisle.Y,-157.));
            Walk(Aisle,0.,90.,Rail,Desk);
            assert(Aisle.BlockedY && Near(Aisle.Y,-118.));
        }
    }

    // Continuous New Game walks, including the 37/16 degree HomePlayback
    // arrangement. Check exact-centre reach from the eye. The station test
    // uses game code, UE still owns competing prompts and actual line of sight.
    int Trips=0;
    for(int Step : {0,1,2})
    for(EChair Rail : {EChair::Home,EChair::Rolling,EChair::Aside})
    for(bool Moved : {false,true})
    {
        const double Desk=HomeOffset(Step);
        FSeats Seats;
        if(Moved) Seats={-300.,105.,37.,-120.,-60.,16.,true};
        FTravel P{-295.,-32.};
        const auto To=[&](double X,double Y)
        {
            P.Move(X-P.X,Y-P.Y,false,false,false,Rail,false,0.,0.,Desk,0.,&Seats);
            if(P.BlockedX || P.BlockedY)
                std::fprintf(stderr,"Desk %d rail %d moved %d: wanted (%.1f,%.1f), reached (%.3f,%.3f)\n",
                             Step,int(Rail),int(Moved),X,Y,P.X,P.Y);
            assert(!P.BlockedX && !P.BlockedY && Near(P.X,X) && Near(P.Y,Y));
        };
        const auto Reach=[&](double X,double Y,double Z)
        {
            return std::hypot(X-P.X,Y-P.Y,Z-165.);
        };
        To(-305.,-32.);
        assert(Reach(-414.,91.,94.)<190.); // Reading lamp
        To(-220.,-32.);
        To(-220.,-110.);
        assert(std::hypot(P.X+220.,P.Y+190.)<=175.); // Parcel, facing south
        To(-193.,-110.);
        To(-193.,-125.);
        const double Switch=Reach(-135.,-217.,117.);
        assert(Switch<205. && (P.Y+217.)/Switch>.1);
        // Reach the center of either screen and the independent radio.
        assert(Reach(-74.,-179.,183.)<225.);
        assert(Reach(-65.,-192.,137.)<225.);
        const double StandRadio=Reach(11.,-190.,87.);
        assert(StandRadio<264. && (P.Y+190.)/StandRadio>.2);
        To(-193.,-32.);
        assert(Vectra::NearbyStation(P.X,P.Y,1.,0.,0.,0.,Desk)==Vectra::EStation::Office);
        To(-193.,122.);
        To(-100.,122.);
        assert(Reach(-90.,186.,101.61)<180.); // Stove
        To(-193.,122.);
        To(-193.,320.); // Through bedroom door and back to spawn
        To(-193.,-32.);
        To(-295.,-32.);
        ++Trips;
    }
    std::printf("PASS - TV stand, 7 cm spare, chair and desk clearance, %d living room round trips.\n",Trips);
}

static void CheckTurnedConsole()
{
    using namespace WorkshopMovement;
    static_assert(ConsoleHalfX==76. && ConsoleHalfY==15.);
    FSeats Room;
    const auto Walk=[&](FTravel& P,double DX,double DY,EChair Rail=EChair::Aside)
    {
        P.Move(DX,DY,false,false,false,Rail,false,0.,0.,0.,0.,&Room);
    };
    const auto Near=[](double A,double B){return std::abs(A-B)<1.e-6;};
    Room.ConsoleX=-45.;
    Room.ConsoleY=-180.;
    Room.ConsoleYaw=15.;
    const double Angle=15.*std::numbers::pi/180.;
    const double C=std::cos(Angle),S=std::sin(Angle);
    for(EChair Rail : {EChair::Home,EChair::Rolling,EChair::Aside})
    {
        FTravel Eye{-295.,-32.};
        Walk(Eye,105.,0.,Rail);
        assert(!Eye.BlockedX && Near(Eye.X,-190.));
        Walk(Eye,0.,-63.,Rail);
        assert(!Eye.BlockedY && Near(Eye.Y,-95.));
        // Independent centre-aim checks in cabinet space. The speaker and
        // tabletop TV follow the cabinet, the wall anchor stays in the room.
        const double Side=(Eye.X+45.)*C+(Eye.Y+180.)*S;
        const double Front=(Eye.Y+180.)*C-(Eye.X+45.)*S;
        const double Radio=std::hypot(Side-54.,Front-10.,165.-87.);
        const double Screen=std::hypot(Side+22.,Front-8.,165.-137.);
        const double Swivel=20.*std::numbers::pi/180.;
        assert(Radio<264. && Front-10.>.2*Radio);
        assert(Screen<225. && (Front-8.)*std::cos(Swivel)-(Side+22.)*std::sin(Swivel)>.1*Screen);
        assert(std::hypot(Eye.X+74.,Eye.Y+179.,165.-183.)<225.);
        Walk(Eye,0.,63.,Rail);
        Walk(Eye,-105.,0.,Rail);
        assert(Near(Eye.X,-295.) && Near(Eye.Y,-32.));
    }

    // When the chair is aside, the player's right corner reaches the
    // sloping front face. A bounding rectangle would stop all probes alike.
    for(double X : {-144.,-120.,-90.,-30.})
    {
        FTravel P{X,-120.};
        Walk(P,0.,-100.);
        const double Front=-180.+15./C+(X+28.+45.)*S/C+28.;
        assert(!P.BlockedX && P.BlockedY && Near(P.Y,Front));
        Walk(P,0.,-5.);
        assert(P.BlockedY && Near(P.Y,Front));
        Walk(P,0.,1.);
        assert(!P.BlockedY && Near(P.Y,Front+1.));
    }
    FTravel Edge{-152.,-163.};
    Walk(Edge,50.,0.);
    assert(Edge.BlockedX && Near(Edge.X,-45.-76.*C-15.*S-28.));
    Walk(Edge,-50.,0.);
    assert(Edge.BlockedX && Near(Edge.X,-154.)); // Parcel on the other side

    // Use empty lab floor for isolated geometry, outside the placement UI.
    // Prove the old footprint clears and returns only on restoring the pose.
    Room.ConsoleX=-135.;
    Room.ConsoleY=385.;
    FTravel Old{-90.,-120.};
    Walk(Old,0.,-45.);
    assert(!Old.BlockedY && Near(Old.Y,-165.));
    Walk(Old,0.,45.);
    const FSeats Isolated=Room;
    Room=FSeats{};
    Walk(Old,0.,-45.);
    assert(Old.BlockedY && Near(Old.Y,-157.));

    // A 63 cm gap between the long face and a parallel chair at zero yaw
    // narrows to 56.43 cm at 5 degrees and 55.14 cm at 6. Place the chair
    // opposite the protruding corner. Follow its tangent in both directions.
    Room=Isolated;
    Room.CustomChair=true;
    Room.ChairY=385.+15.+63.+33.;
    for(int Sign : {-1,1})
    for(int Yaw : {5,6})
    for(int D : {-1,1})
    {
        const double Turn=Yaw*std::numbers::pi/180.;
        Room.ConsoleYaw=Sign*Yaw;
        Room.ChairX=-135.+Sign*(76.*std::cos(Turn)-15.*std::sin(Turn));
        FTravel P{-155.-145.*D,435.}; // Chair edge Y=463 minus 28 cm
        Walk(P,290.*D,0.);
        assert(!P.BlockedY && Near(P.Y,435.));
        if(Yaw==5) assert(!P.BlockedX && Near(P.X,-155.+145.*D));
        else assert(P.BlockedX && D*(Room.ChairX-P.X)>=28.-1.e-6);
    }
    std::puts("PASS - turned media cabinet, original footprint, 5 and 6 degree aisle turns.");
}

int main()
{
    CheckPots();
    CheckWorktop();
    CheckCherryQuiz();
    CheckSeats();
    CheckOfficeDesk();
    CheckTVStand();
    CheckTurnedConsole();
    using Vectra::EStation;
    using Vectra::NearbyStation;
    // Gaze passes to the side of a nearer desk, then meets the workbench.
    static_assert(Vectra::WorktopFace(-70.,110.,1.,0.,90.)<0.);
    static_assert(Vectra::WorktopFace(-210.,15.,1.,0.,95.)==170.);
    static_assert(Vectra::WorktopFace(-70.,89.,1.,0.,90.)==30.);
    static_assert(Vectra::WorktopFace(-70.,-110.,1.,0.,90.)<0.);
    static_assert(Vectra::WorktopFace(-70.,0.,-1.,0.,90.)<0.);
    using Vectra::FitsBenchContact;

    using Vectra::FPadRun;
    for (int N : {2,4,6,8})
    {
        for (int Before=0;Before<=N;++Before)
        {
            auto Old=FPadRun::Sequential(Before);
            assert(Old.Valid(N) && Old.Count()==Before && Old.Next(N)==(Before==N ? -1 : Before));
        }
        FPadRun Run;
        for (int Socket=N-1;Socket>=0;--Socket)
        {
            assert(Run.Place(Socket,N) && !Run.Place(Socket,N));
            assert(Run.Last()==Socket && Run.Has(Socket) && Run.Valid(N));
        }
        assert(!Run.Place(-1,N) && !Run.Place(N,N) && Run.Next(N)==-1);
        for (int I=0;I<N;++I)
        {
            assert(Run.Last()==I);
            Run.Lift();
            assert(!Run.Has(I) && Run.Count()==N-I-1);
        }
    }
    FPadRun Loose;
    for (const int Socket : {5,1,3}) assert(Loose.Place(Socket,6));
    assert(Loose.Order==0x624 && !Loose.Place(5,6) && !Loose.Place(6,6));
    Loose.Lift();
    assert(Loose.Has(5) && Loose.Has(1) && !Loose.Has(3) && Loose.Next(6)==0);
    assert(!FPadRun{0x101}.Valid(6) && !FPadRun{0x66}.Valid(6) && !FPadRun{0x71}.Valid(6));

    // The package and its thermal pad share one hit test. Sweep across the
    // boundary of each pair, including both orientations of the side bank.
    for (int pair=0;pair<8;pair+=2)
    {
        const bool side=pair>=4;
        const auto accepts=[side](int socket,double along,double across)
        {
            return FitsBenchContact(1,socket,side ? along : across,side ? across : along);
        };
        assert(accepts(pair,1.13,.90) && accepts(pair+1,-1.13,-.90));
        assert(!accepts(pair,1.29,0.) && !accepts(pair+1,-1.29,0.));
        assert(!accepts(pair+1,-1.40,0.) && !accepts(pair,0.,1.16));
        for(int step=-150;step<=150;++step)
        {
            const double along=step*.01;
            assert(!accepts(pair,along+1.29,0.) || !accepts(pair+1,along-1.29,0.));
        }
    }
    static_assert(FitsBenchContact(0,0,0.,0.) && !FitsBenchContact(0,0,4.16,1.29));
    static_assert(FitsBenchContact(2,0,1.,-2.) && !FitsBenchContact(2,0,0.,12.));
    static_assert(FitsBenchContact(3,0,0.,0.) && !FitsBenchContact(3,0,-5.4,14.35));
    static_assert(!FitsBenchContact(1,8,0.,0.) && !FitsBenchContact(4,0,0.,0.));

    // Desk, chair travel and the targeting volume share all three settings.
    for(int step=0;step<=2;++step)
    {
        using namespace WorkshopMovement;
        const auto x=HomeOffset(step);
        assert(RoomForDesk(step,-295.,-32.) && !RoomForDesk(step,x-78.,-130.));
        assert(NearbyStation(x-220.,-15.,1.,0.,0.,0.,x)==EStation::Office);
        assert(NearbyStation(x-221.,-15.,1.,0.,0.,0.,x)==EStation::None);
        assert(Sweep(-200.,72.,190.,true,false,false,EChair::Home,true,0.,0.,x)==x-68.);
        assert(Sweep(-200.,-130.,190.,true,false,false,EChair::Home,true,0.,0.,x)==x-142.);
        assert(Sweep(-200.,-130.,190.,true,false,false,EChair::Aside,true,0.,0.,x)>x-68.);
    }
    assert(!WorkshopMovement::RoomForDesk(3,-295.,-32.));

    // Spawn and the equivalent position in the lab.
    assert(NearbyStation(-165., -32., 1., 0.) == EStation::Office);
    assert(NearbyStation(-165., 460., 1., 0.) == EStation::Lab);

    // QA views: chair at -44 degrees, wayfinding at +35, then the doorway walk.
    assert(NearbyStation(-165., -32., 0.71934, -0.69466) == EStation::None);
    assert(NearbyStation(-165., -32., 0.81915, 0.57358) == EStation::None);
    assert(NearbyStation(-165., 99., 0., 1.) == EStation::None);
    assert(NearbyStation(-165., 99., 0.8, -0.6) == EStation::Office);
    assert(NearbyStation(-165., 460., 0.71934, -0.69466) == EStation::None);

    // Backing away while still looking at the station.
    assert(NearbyStation(-205., -32., 1., 0.) == EStation::Office);
    assert(NearbyStation(-220., -15., 1., 0.) == EStation::Office);
    assert(NearbyStation(-221., -15., 1., 0.) == EStation::None);
    assert(NearbyStation(-300., 460., 1., 0.) == EStation::None);
    assert(NearbyStation(-165., 610., 1., 0.) == EStation::None);

    // Looking away, turning sideways, or passing through the doorway.
    assert(NearbyStation(-165., -32., -1., 0.) == EStation::None);
    assert(NearbyStation(-68., 460., 0., 1.) == EStation::None);
    assert(NearbyStation(-220., 220., 0., 1.) == EStation::None);
    assert(NearbyStation(0., 219., 0., 1.) == EStation::None);
    assert(NearbyStation(0., 221., 0., -1.) == EStation::None);

    // Along the collision bounds, facing a bench end instead of its center.
    assert(NearbyStation(-68., 118., 1., 0.) == EStation::Office);
    assert(NearbyStation(-68., 337., 1., 0.) == EStation::Lab);
    assert(NearbyStation(-68., 583., 1., 0.) == EStation::Lab);
    assert(NearbyStation(-68., 583., -1., 0.) == EStation::None);
    assert(NearbyStation(0., 337., 0., 1.) == EStation::Lab);
    assert(NearbyStation(0., 337., 0., -1.) == EStation::None);

    // The same off-center aim is forgiving up close and stricter at a distance.
    assert(NearbyStation(-100., 460., 0.6, 0.8) == EStation::Lab);
    assert(NearbyStation(-220., 460., 0.6, 0.8) == EStation::None);

    using namespace WorkshopMovement;
    // The pawn is a 56 cm square, even when the 80 x 190 bench is turned.
    // Approach each face in one long frame. Contact should stop only the
    // moving axis, and stepping away from that same boundary must work.
    for(int Degree=-180;Degree<=180;++Degree)
    {
        const FTurned Bench(-150.,445.,Degree);
        for(int Direction : {-1,1})
        for(bool AlongX : {false,true})
        {
            const double DX=AlongX ? Direction : 0.;
            const double DY=AlongX ? 0. : Direction;
            FTravel P{Bench.X-150.*DX,Bench.Y-150.*DY};
            const auto Move=[&](double Distance){
                P.Move(Distance*DX,Distance*DY,false,false,false,EChair::Home,true,
                       Bench.X,Bench.Y-460.,0.,Degree);
            };
            assert(!Bench.Hits(P.X,P.Y));
            Move(310.);
            if(P.BlockedX!=AlongX || P.BlockedY==AlongX)
                std::fprintf(stderr,"Yaw %d, %c direction %d: blocked %d %d, stopped at %.12f, %.12f\n",
                             Degree,AlongX?'X':'Y',Direction,int(P.BlockedX),int(P.BlockedY),P.X,P.Y);
            assert(P.BlockedX==AlongX && P.BlockedY!=AlongX);
            assert(!Bench.Hits(P.X,P.Y) && Bench.Hits(P.X+.01*DX,P.Y+.01*DY));
            const double X=P.X,Y=P.Y;
            Move(-12.);
            assert(!P.BlockedX && !P.BlockedY && !Bench.Hits(P.X,P.Y));
            assert(std::abs(P.X-X+12.*DX)<1.e-6 && std::abs(P.Y-Y+12.*DY)<1.e-6);
        }
    }
    // The old bench footprint must disappear after moving to the inset pose.
    FTravel OldEnd{-200.,575.};
    OldEnd.Move(170.,0.,false,false,false,EChair::Home,true,-30.,-15.);
    assert(!OldEnd.BlockedX && std::abs(OldEnd.X+30.)<1.e-6);
    // Opening the slider allows crossing the wall only. A moved bench
    // still blocks the direct line to the patio in either direction.
    for(bool Open : {false,true})
    {
        FTravel Out{-250.,614.},Back{0.,614.};
        Out.Move(450.,0.,Open,false,false,EChair::Home,true,-130.,85.);
        Back.Move(-250.,0.,Open,false,false,EChair::Home,true,-130.,85.);
        assert(Out.BlockedX && std::abs(Out.X+198.)<1.e-6);
        assert(Back.BlockedX && std::abs(Back.X+62.)<1.e-6);
    }
    // There is still a path around the south end to the open slider.
    FTravel Around{-250.,614.};
    Around.Move(0.,-214.,true,false,false,EChair::Home,true,-130.,85.);
    Around.Move(220.,0.,true,false,false,EChair::Home,true,-130.,85.);
    Around.Move(0.,214.,true,false,false,EChair::Home,true,-130.,85.);
    Around.Move(180.,0.,true,false,false,EChair::Home,true,-130.,85.);
    assert(std::abs(Around.X-150.)<1.e-6 && std::abs(Around.Y-614.)<1.e-6);
    std::puts("PASS - 1,444 workbench approaches, old footprint, slider obstruction and alternate route.");
    static_assert(Area(7.)==EArea::Apartment && Area(8.)==EArea::Slider);
    static_assert(Area(101.)==EArea::Patio && Area(292.)==EArea::Patio);
    static_assert(Area(293.)==EArea::Gate && Area(359.)==EArea::Gate && Area(360.)==EArea::Yard);
    int Trips=0;
    for(double Hz : {24.,30.,45.,60.,90.,100.,120.,144.,165.,240.})
    for(double Speed : {205.,330.})
    for(double Along : {592.,614.,647.})
    {
        FTravel P{-175.,Along};
        const double Step=Speed/Hz;
        auto Walk=[&](double To,bool Slider,bool Gate,bool Held=false)
        {
            const double Direction=P.X<To ? 1. : -1.;
            for(int I=0;I<2000 && (To-P.X)*Direction>1.e-6;++I)
            {
                const double Last=P.X, PrevDrop=P.Drop();
                P.Move(Direction*Step,0.,Slider,Gate,Held);
                assert(P.Y==Along && P.Drop()>=0. && P.Drop()<=14.);
                assert(std::abs(P.Drop()-PrevDrop)<=.438*Step+.0001);
                if(P.X==Last) break;
            }
        };
        Walk(580.,false,false);
        assert(P.X==7.);
        Walk(580.,true,false);
        assert(P.X==292.);
        Walk(580.,true,true);
        assert(P.X>=580.-1.e-6 && P.Drop()==14.);
        Walk(0.,true,true,true);
        assert(P.X==360.);
        Walk(0.,true,false);
        assert(P.X==360.);
        Walk(-90.,false,true);
        assert(P.X==101.);
        Walk(-90.,true,false);
        assert(P.X<=-90.+1.e-6 && P.Drop()==0.);
        ++Trips;
    }
    FTravel Rail{260.,530.};
    Rail.Move(400.,0.,true,true,false);
    assert(Rail.X==292.);
    FTravel Tree{630.,-235.};
    Tree.Move(-1200.,0.,true,true,false);
    assert(Tree.X==510.);
    FTravel Post{575.,580.};
    Post.Move(2400.,0.,true,true,false);
    assert(Post.X==1068.);
    FTravel Pocket{370.,615.};
    Pocket.Move(-65.,0.,true,true,false);
    Pocket.Move(0.,-180.,true,true,false);
    assert(std::abs(Pocket.X-305.)<1.e-6 && Pocket.Y==585.);
    FTravel Door{150.,510.};
    Door.Move(-450.,0.,true,true,false);
    assert(Door.X==101.);
    using namespace Vectra::Stray;
    assert(MealDelay(false,0.)==4.5);
    FPath Last=Route(0.);
    for(int Frame=0;Frame<=38*120;++Frame)
    {
        const double Age=Frame/120.;
        const FPath Current=Route(Age);
        const FPath Fed=Route(-MealDelay(true,Age));
        assert(std::hypot(Current.X-Fed.X,Current.Y-Fed.Y)<.001);
        assert(std::abs(Current.Yaw-Fed.Yaw)<.001);
        assert(std::hypot(Current.X-Last.X,Current.Y-Last.Y)<2.5);
        if(Current.Y>=-345. && Current.Y<=-125.) assert(Current.X>510.);
        if(Age>=10. && Age<=26.) assert(Current.Y==213. && Current.Pace==0.);
        if(Age>=27. && Age<=29.2) assert(Current.Y<=201.);
        Last=Current;
    }
    assert(Last.X==384. && Last.Y==-738.);
    std::puts("PASS - Stray path, bowl alignment and mid-visit feeding over 4,561 times.");
    std::printf("PASS - %d door and gate round trips, ball restriction, posts, planter and long frames.\n",Trips);
}
