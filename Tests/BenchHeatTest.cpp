// Run from VectraReal. Reads only the existing room bank. Writes no assets.
#include "../Source/Vectra/BenchHeatDSP.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>

using namespace Vectra::ReflowSound;
using Take=std::vector<std::int16_t>;

static void Check(bool Condition,const char* Message)
{
    if (!Condition) { std::fprintf(stderr,"FAIL %s\n",Message); std::exit(1); }
}

static std::vector<float> Fan()
{
    std::ifstream File("Content/WorkshopAudio/Rooms.pcm",std::ios::binary);
    char Magic[4]{};
    File.read(Magic,4);
    auto Read=[&](){
        std::uint32_t U=0;
        File.read(reinterpret_cast<char*>(&U),4);
        return U;
    };
    Check(std::string(Magic,4)=="VXR1" && Read()==Rate,"room bank");
    const auto N=Read();
    for (unsigned I=0;I<N;++I)
    {
        char Key[17]{};
        File.read(Key,16);
        const auto Size=Read();
        Check(File.good() && Size<Rate*60,"bank offset");
        if (std::string(Key)=="DeskFan")
        {
            Take Source(Size);
            File.read(reinterpret_cast<char*>(Source.data()),2*Size);
            Check(File.good() && Size>Frames*1.48,"recorded impeller length");
            std::vector<float> PCM;
            for (auto X:Source) PCM.push_back(X/32768.f);
            return PCM;
        }
        File.seekg(2*Size,std::ios::cur);
    }
    Check(false,"missing blower sample");
    return {};
}

static double Level(const Take& Audio,int FromMs,int ToMs)
{
    double Power=0.;
    for (int I=48*FromMs;I<48*ToMs;++I) Power+=double(Audio[I])*Audio[I];
    return 10.*std::log10(std::max(1.e-12,Power/(48*(ToMs-FromMs))/(32768.*32768.)));
}

int main()
{
    static_assert(Frames==153600);
    auto Motor=Fan();
    Take Audio(Frames);
    for (int Pass=0;Pass<2;++Pass)
    {
        Render(Audio.data(),Pass ? nullptr : Motor.data(),Pass ? 0 : int(Motor.size()));
        Check(Audio.front()==0 && Audio.back()==0,"start and end at zero");
        int Peak=0;
        for (auto X:Audio) Peak=std::max(Peak,std::abs(int(X)));
        Check(Peak>256 && Peak<7208,"excessive or missing motor");
        for (int T=100;T<3100;T+=50)
            Check(Level(Audio,T,T+50)>-58.,"missing airflow during active heat");
        double First=Level(Audio,260,740), Soak=Level(Audio,900,1490);
        double Hot=Level(Audio,2150,2400), Cool=Level(Audio,2900,3190);
        std::printf("%s | %.2f preheat, %.2f soak, %.2f reflow, %.2f cool dBFS, peak %d\n",
                    Pass ? "fallback" : "recorded",First,Soak,Hot,Cool,Peak);
        Check(Hot>First && Hot>Soak && Hot>Cool+3.,"load envelope");
        Check(Level(Audio,3190,3200)<-80.,"tail click");
    }
    std::puts("PASS 3.20 s reflow");
}
