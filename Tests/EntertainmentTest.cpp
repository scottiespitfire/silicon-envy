#include "Entertainment.h"

#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <tuple>

using Vectra::FEntertainment;

// Keep the checks, including calls that change game state, active under NDEBUG.
static void Check(bool Passed, const char* Expression, int Line)
{
    if (Passed) return;
    std::fprintf(stderr, "EntertainmentTest.cpp(%d) failed: %s\n", Line, Expression);
    std::exit(EXIT_FAILURE);
}
#define CHECK(Expr) Check((Expr), #Expr, __LINE__)

static void TestFilms()
{
    FEntertainment TV;
    CHECK(TV.Site == 0 && TV.ClipIndex == 0 && !TV.bPlaying && TV.ClipTime == 0.f);
    TV.Watch(1.f);
    CHECK(TV.ClipTime == 0.f);
    const int Lengths[] = {24, 18, 30};
    for (int Film = 0; Film < 3; ++Film)
    {
        TV.PlayClip(Film);
        CHECK(TV.ClipIndex == Film && TV.bPlaying && TV.ClipTime == 0.f);
        CHECK(TV.Duration(Film) == Lengths[Film]);
        TV.Watch(-1.f);
        TV.Watch(.75f);
        TV.ToggleClip();
        TV.Watch(100.f);
        CHECK(!TV.bPlaying && TV.ClipTime == .75f);
        TV.ToggleClip();
        const float End = float(Lengths[Film]);
        TV.Watch(End - 1.f);
        CHECK(TV.bPlaying && TV.ClipTime == End - .25f);
        TV.Watch(Film == 0 ? .25f : 1.f);
        CHECK(!TV.bPlaying && TV.ClipTime == End);
        TV.ToggleClip();
        CHECK(TV.bPlaying && TV.ClipTime == 0.f);
        TV.Watch(2.f);
    }
}

// Find a route from tile shapes alone. Do not read the generator's paths,
// repeat its shuffle or edit the live board to manufacture a solution.
struct FCircuitSolution
{
    int Wanted[12]{};

    static bool Straight(int Mask) { return Mask == 5 || Mask == 10; }

    bool WithinTarget(const FEntertainment& Game) const
    {
        int Cost = 0;
        for (int I = 0; I < 12; ++I)
            for (int Ports = Game.Ports[I]; Ports != Wanted[I]; Ports = (Ports * 2) % 16 + Ports / 8)
                if (++Cost > Game.GoldTarget) return false;
        return true;
    }

    bool Find(const FEntertainment& Game, int Tile, int Entry, int Depth)
    {
        if (Wanted[Tile] != 0) return false;
        struct FStep { int DX, DY, Out, In; };
        constexpr FStep Steps[] = {{0,-1,1,4}, {1,0,2,8}, {0,1,4,1}, {-1,0,8,2}};
        for (const FStep& Step : Steps)
        {
            const int Pair = Entry | Step.Out;
            if (Entry == Step.Out || Straight(Pair) != Straight(Game.Ports[Tile])) continue;
            Wanted[Tile] = Pair;
            if (Depth == 12 && Tile == Game.Sink && Step.Out == 2 && WithinTarget(Game)) return true;
            const int X = Tile % 4 + Step.DX, Y = Tile / 4 + Step.DY;
            if (X >= 0 && X < 4 && Y >= 0 && Y < 3 &&
                Find(Game, X + Y * 4, Step.In, Depth + 1)) return true;
            Wanted[Tile] = 0;
        }
        return false;
    }
};

static void TestCircuits()
{
    FEntertainment Game;
    CHECK(Game.Game == 0 && Game.Board == 0 && !Game.bSolved);
    Game.Rotate(-1);
    Game.Rotate(12);
    CHECK(Game.Moves == 0 && Game.Powered == 0);
    CHECK(Game.GoldTarget == 5 && !Game.GoldCircuit() && !Game.UndoTurn());
    const int Start = Game.Ports[0];
    Game.Rotate(0);
    CHECK(Game.Powered == 3 && Game.UndoTurn() && !Game.UndoTurn());
    CHECK(Game.Moves == 0 && Game.Powered == 0 && Game.Ports[0] == Start);
    // Match the actual five clicks in the Home walkthrough, including the
    // turn on the disconnected section that doesn't immediately light up.
    const int Tiles[] = {0, 3, 5, 7, 10};
    const int Lit[] = {3, 4, 4, 10, 12};
    for (int I = 0; I < 5; ++I)
    {
        Game.Rotate(Tiles[I]);
        CHECK(Game.Moves == I + 1 && Game.Cursor == Tiles[I]);
        CHECK(Game.Powered == Lit[I] && Game.bSolved == (I == 4));
    }
    CHECK(Game.GoldCircuit() && !Game.UndoTurn());
    Game.NewBoard(0);
    for (int I = 0; I < 4; ++I) Game.Rotate(0);
    for (int Tile : Tiles) Game.Rotate(Tile);
    CHECK(Game.Moves == 9 && Game.bSolved && !Game.GoldCircuit());
    for (int Number = 0; Number < 1200; ++Number)
    {
        Game.NewBoard(Number);
        CHECK(Game.Board == Number && Game.Moves == 0 && !Game.bSolved);
        CHECK(Game.GoldTarget > 0 && Game.GoldTarget <= 36 && !Game.UndoTurn());
        CHECK(Game.Source >= 0 && Game.Source < 12 && Game.Source % 4 == 0);
        CHECK(Game.Sink >= 0 && Game.Sink < 12 && Game.Sink % 4 == 3);
        const auto Initial = Game;
        FCircuitSolution Solution;
        CHECK(Solution.Find(Game, Game.Source, 8, 1));
        for (int Tile = 0; Tile < 12 && !Game.bSolved; ++Tile)
        {
            for (int Turn = 0; Game.Ports[Tile] != Solution.Wanted[Tile] && !Game.bSolved; ++Turn)
            {
                CHECK(Turn < 3);
                const int Before = Game.Ports[Tile], Moves = Game.Moves;
                Game.Rotate(Tile);
                CHECK(Game.Ports[Tile] == (Before * 2) % 16 + Before / 8);
                CHECK(Game.Cursor == Tile && Game.Moves == Moves + 1);
            }
        }
        CHECK(Game.bSolved && Game.Powered == 12 && Game.Moves > 0);
        CHECK(Game.GoldCircuit() && Game.Moves <= Game.GoldTarget && !Game.UndoTurn());
        for (bool On : Game.Lit) CHECK(On);
        const auto Solved = Game;
        Game.Rotate(Game.Source);
        CHECK(Game.Moves == Solved.Moves && Game.Ports[Game.Source] == Solved.Ports[Game.Source]);
        Game.NewBoard(Number);
        CHECK(!Game.bSolved && Game.Moves == 0 && Game.Cursor == Game.Source);
        CHECK(Game.GoldTarget == Initial.GoldTarget && !Game.GoldCircuit());
        for (int I = 0; I < 12; ++I) CHECK(Initial.Ports[I] == Game.Ports[I]);
    }
}

static auto FlightState(const FEntertainment& Game)
{
    return std::tuple{Game.Lane, Game.Flight, Game.Travel, Game.Wave, Game.Rings, Game.Hearts,
                      Game.Best, Game.Flash, Game.bHit, Game.bRunning, Game.Streak, Game.Points,
                      Game.BestPoints, Game.LastPoints, Game.RushLeft, Game.Charge};
}

static int CrossWave(FEntertainment& Game, int Lane, int Hz)
{
    CHECK(Game.bRunning && Lane >= 0 && Lane <= 2);
    const int Start = Game.Wave;
    Game.Lane = Lane;
    int Frames = 0;
    while (Game.Wave == Start && Frames < 5 * Hz)
    {
        Game.Fly(1.f / float(Hz));
        ++Frames;
    }
    CHECK(Game.Wave == Start + 1 && Game.Flight == float(Lane));
    return Frames;
}

static void TestFlight(int Hz)
{
    FEntertainment Game;
    const auto Idle = FlightState(Game);
    Game.Fly(.1f);
    CHECK(FlightState(Game) == Idle);
    Game.ToggleRun();
    CHECK(Game.bRunning && Game.Hearts == 3 && Game.Lane == 1);
    Game.Fly(-1.f);
    Game.Fly(0.f);
    CHECK(Game.Travel == 0.f);
    const int Frames = CrossWave(Game, 0, Hz);
    const float Expected = 736.f / 225.f * float(Hz);
    CHECK(float(Frames) >= Expected - .01f && float(Frames) <= Expected + 1.01f);
    CHECK(Game.Rings == 1 && Game.Best == 1 && Game.Hearts == 3 && !Game.bHit);
    Game.ToggleRun();
    const auto Paused = FlightState(Game);
    Game.Fly(20.f);
    CHECK(!Game.bRunning && FlightState(Game) == Paused);
    Game.ToggleRun();
    const int Neutral = 3 - Game.RingLane(Game.Wave) - Game.StormLane(Game.Wave);
    CrossWave(Game, Neutral, Hz);
    CHECK(Game.Rings == 1 && Game.Hearts == 3 && Game.Flash == 0.f);
    // Follow all incoming rings through the maximum speed and a full lane cycle.
    for (int I = 0; I < 50; ++I)
    {
        const int Prize = Game.RingLane(Game.Wave);
        CHECK(Prize != Game.StormLane(Game.Wave));
        CrossWave(Game, Prize, Hz);
        CHECK(Game.Rings == I + 2 && Game.Best == Game.Rings && Game.Hearts == 3);
        CHECK(Game.Flash > 0.f && !Game.bHit);
    }
    for (int Remaining = 2; Remaining >= 0; --Remaining)
    {
        CrossWave(Game, Game.StormLane(Game.Wave), Hz);
        CHECK(Game.bHit && Game.Hearts == Remaining && Game.Rings == 51);
        CHECK(Game.bRunning == (Remaining > 0));
    }
    const auto Finished = FlightState(Game);
    Game.Fly(10.f);
    CHECK(FlightState(Game) == Finished);
    Game.ToggleRun();
    CHECK(Game.bRunning && Game.Hearts == 3 && Game.Wave == 0 && Game.Rings == 0);
    CHECK(Game.Travel == 0.f && Game.Lane == 1 && Game.Flight == 1.f && !Game.bHit);
    CrossWave(Game, 0, Hz);
    CHECK(Game.Rings == 1 && Game.Best == 51);
}

static void TestRush(int Hz)
{
    FEntertainment Game;
    Game.StartRun();
    for (int I = 0; I < 3; ++I)
    {
        CHECK(!Game.StartRush() && Game.NextPoints() == (I + 1) * 100);
        CrossWave(Game, Game.RingLane(Game.Wave), Hz);
        CHECK(Game.Streak == I + 1 && Game.Charge == I + 1 && Game.LastPoints == (I + 1) * 100);
    }
    CHECK(Game.Points == 600 && Game.BestPoints == 600 && Game.RushLeft == 0);
    Game.ToggleRun();
    CHECK(!Game.StartRush() && Game.Charge == 3);
    Game.ToggleRun();
    auto Normal = Game;
    CHECK(Game.StartRush() && !Game.StartRush() && Game.Charge == 0);
    CHECK(Game.Airspeed() > Normal.Airspeed() && Game.NextPoints() == 600);
    auto Miss = Game;
    const int Neutral = 3 - Miss.RingLane(Miss.Wave) - Miss.StormLane(Miss.Wave);
    CrossWave(Miss, Neutral, Hz);
    CHECK(!Miss.Streak && !Miss.RushLeft && !Miss.Charge && Miss.Hearts == 3 && Miss.Points == 600);
    CHECK(Miss.NextPoints() == 100 && !Miss.StartRush());
    auto Crash = Game;
    CrossWave(Crash, Crash.StormLane(Crash.Wave), Hz);
    CHECK(Crash.Hearts == 2 && !Crash.RushLeft && !Crash.Streak && Crash.Points == 600);
    for (int I = 0; I < 3; ++I)
    {
        const int Lane = Game.RingLane(Game.Wave);
        const int Frames = CrossWave(Game, Lane, Hz);
        CHECK(Frames < CrossWave(Normal, Lane, Hz));
        CHECK(Game.RushLeft == 2 - I && Game.Charge == 0 && !Game.StartRush());
        CHECK(Game.LastPoints == 600 && Game.Points == 600 + (I + 1) * 600);
        Game.ToggleRun();
        const auto Paused = FlightState(Game);
        Game.Fly(10.f);
        CHECK(FlightState(Game) == Paused);
        Game.ToggleRun();
    }
    CHECK(Game.Airspeed() == Normal.Airspeed() && Game.Streak == 6 && Game.NextPoints() == 300);
    CHECK(Game.BestPoints == 2400 && Normal.Points == 1500 && Normal.Charge == 3);
    CHECK(Game.Rings == Normal.Rings && Game.Hearts == 3);
    Game.StartRun();
    CHECK(!Game.Points && !Game.Streak && !Game.RushLeft && !Game.Charge && Game.BestPoints == 2400);
    // A last-moment lane change must resolve the storm at the crossing,
    // even if the plane reaches the safe lane by the end of the frame.
    Game.Fly(3.2f);
    Game.Lane = 0;
    Game.Fly(.21f);
    CHECK(Game.Wave == 1 && Game.Hearts == 2 && Game.Rings == 0 && Game.Flight == 0.f);
}

int main()
{
    TestFilms();
    TestCircuits();
    for (int Hz : {10, 24, 30, 60, 90, 120, 144})
    {
        TestFlight(Hz);
        TestRush(Hz);
    }
    std::puts("PASS - Drift TV replay, 1200 Power Path gold targets and undo, Cloud Courier Rush, collisions, pause and restart at 7 rates.");
    return 0;
}
