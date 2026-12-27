#pragma once
#include <cstdint>

namespace Vectra::Craft
{
    // Each item is a property of the current build, never a cumulative click counter.
    enum EMark : uint8_t { Joints=1, Pads=2, Contact=4, Film=8, Stable=16, Fast=32, Cool=64, Quiet=128 };
    constexpr int Prep=Joints|Pads|Contact|Film;
    constexpr int All=Prep|Stable;
    constexpr int Extras=Fast|Cool|Quiet;
    constexpr int Known=All|Extras;
    constexpr int BaseValue(int Marks) { return ((Marks&Joints)?4:0)+((Marks&Pads)?6:0)+
               ((Marks&Contact)?7:0)+((Marks&Film)?3:0)+((Marks&Stable)?4:0); }
    constexpr bool Valid(int Marks,int GB)
    {
        return !(Marks & ~Known) && (!(Marks&Extras) || (GB>=8 && (Marks&Stable))) &&
               (!(Marks&Stable) || (Marks&Prep));
    }
    // Contract bonuses are reset on every retest and paid with the physical sample.
    constexpr int QuietLimit(int GB) { return GB>=32 ? 2150 : GB>=24 ? 2050 : GB>=16 ? 1950 : 1600; }
    constexpr int LoadMarks(int GB,int Target,int Score,float Celsius,float RPM,bool Safe)
    {
        if(!Safe || GB<8 || Target<=0 || Score<Target || !(RPM>0.f) || !(Celsius>0.f)) return 0;
        return (int64_t(Score)*10>=int64_t(Target)*11?Fast:0) |
               (Celsius<72.f?Cool:0) | (RPM<float(QuietLimit(GB))?Quiet:0);
    }
    constexpr int Value(int Marks)
    {
        return BaseValue(Marks)+((Marks&Fast)?12:0)+((Marks&Cool)?8:0)+((Marks&Quiet)?10:0);
    }
    constexpr int GradeCount(int Marks)
    {
        return !!(Marks&Joints)+!!(Marks&Pads)+!!(Marks&Contact)+!!(Marks&Film)+!!(Marks&Stable);
    }
    static_assert(Value(All)==24 && Value(Known)==54);
    static_assert(LoadMarks(8,11000,12100,71.9f,1599.f,true)==Extras);
    static_assert(!LoadMarks(8,11000,12099,72.f,1600.f,true));
    static_assert(!LoadMarks(4,8000,9800,57.f,930.f,true));
    static_assert(!LoadMarks(16,18000,20000,61.f,1234.f,false));
}
