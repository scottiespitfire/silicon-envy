// Standalone C++17 test. No engine, sound device or private recordings required.
#include "../Source/Vectra/WorkshopRadioDSP.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <vector>

using namespace Vectra::Radio;
using Audio=std::vector<float>;

static void Require(bool Condition,const char* Name)
{
    if (!Condition) { std::fprintf(stderr,"FAIL %s\n",Name); std::exit(1); }
}

static float Peak(const Audio& Samples,int First=0)
{
    float Max=0.f;
    for (size_t I=size_t(First)*2; I<Samples.size(); ++I)
    {
        Require(std::isfinite(Samples[I]),"finite PCM");
        Max=std::max(Max,std::abs(Samples[I]));
    }
    return Max;
}

static Audio Render(FReceiver& Source,int Station,float Level,int Count=SampleRate,bool Title=false)
{
    Audio Samples(2*Count);
    Source.Render(Samples.data(),Count,Station,Level,Title);
    return Samples;
}

static bool SameTail(const Audio& A,const Audio& B)
{
    return std::equal(A.end()-12000,A.end(),B.end()-12000);
}

static void Preset(int Station)
{
    FReceiver Radio,Control;
    const auto Start=Render(Radio,Station,.5f);
    Require(Start==Render(Control,Station,.5f) && Peak(Start)>.002f,"audible deterministic opening");
    for (const int Count : {177,12000,77033})
    {
        auto Quiet=Render(Radio,Station,0.f,Count);
        Render(Control,Station,.5f,Count);
        if (Count>1152) Require(Peak(Quiet,1152)==0.f,"mute ramp ends by 24 ms");
        auto Resumed=Render(Radio,Station,.5f);
        Require(SameTail(Resumed,Render(Control,Station,.5f)),"mute keeps musical position");
    }
    // At half volume the retune advances 575 samples of the old score.
    // News runs in the meantime. The next music sample must follow that bookmark.
    Require(Peak(Render(Radio,4,.5f),1152)==0.f,"no music under the bulletin");
    Render(Control,Station,.5f,575);
    Require(SameTail(Render(Radio,Station,.5f),Render(Control,Station,.5f)),"news return bookmark");
    const auto Other=Render(Radio,Station%3+1,.5f);
    Require(Peak(Other)>.002f,"second preset plays");
    auto Back=Render(Radio,Station,.5f);
    Require(SameTail(Back,Render(Control,Station,.5f)),"score returns after switching music");
    Require(Peak(Render(Radio,0,0.f),1152)==0.f,"power off");
    Require(Start==Render(Radio,Station,.5f),"explicit power cycle resets score");
    FReceiver Title;
    auto Menu=Render(Title,Station,1.f,2*SampleRate,true);
    Require(Peak(Menu)<1.f,"title headroom");
    Require(Peak(Render(Title,Station,0.f,4096,true),1152)==0.f,"title mute");
    std::printf("Preset %d passed, title sample peak %.4f\n",Station,Peak(Menu));
}

static Audio News(FNewsChime& Chime,bool On,int Slot,int Weather,float Level,int Count)
{
    Audio Samples(Count*2);
    // Deliberately render irregular blocks, including one-sample edges.
    for (int I=0; I<Count; )
    {
        int N=std::min(Count-I,1+(I%997));
        Chime.Add(Samples.data()+2*I,N,On,Level,Slot,Weather,Slot%6==3);
        I+=N;
    }
    return Samples;
}

static void Bulletin()
{
    FNewsChime Signal;
    Require(Peak(News(Signal,true,0,0,1.f,4500))==0.f,"ignore brief pass over news");
    News(Signal,false,0,0,1.f,1000);
    const float Ident=Peak(News(Signal,true,0,0,1.f,SampleRate));
    Require(Ident>.01f && Ident<.05f,"news ident");
    News(Signal,false,0,0,1.f,5000);
    Require(Peak(News(Signal,true,1,0,1.f,SampleRate))==0.f,"no repeat on rapid retune");
    News(Signal,true,2,0,1.f,8*SampleRate);
    Require(Peak(News(Signal,true,3,0,1.f,SampleRate))==0.f,"unchanged forecast");
    const float Weather=Peak(News(Signal,true,9,2,1.f,SampleRate));
    Require(Weather>.005f && Weather<Ident,"single softer weather cue");
    Require(Peak(News(Signal,true,9,2,1.f,10*SampleRate))==0.f,"no replay in same slot");
    Require(Peak(News(Signal,true,15,1,0.f,7000))==0.f,"mute suppresses new cue");
    Require(Peak(News(Signal,true,15,1,1.f,SampleRate))==0.f,"unmute has no delayed sting");
    News(Signal,false,15,1,1.f,4000);
    Require(Peak(News(Signal,true,21,3,1.f,16000))>.005f,"return to news");
    Require(Peak(News(Signal,true,21,3,0.f,4096),1600)==0.f,"news fades to silence");
    Require(Peak(News(Signal,true,21,3,1.f,SampleRate))==0.f,"no truncated second key");
    std::printf("Cecil News passed, ident %.4f, forecast %.4f\n",Ident,Weather);
}

int main(int Argc,char**)
{
    for (int Station=1;Station<=3;++Station) Preset(Station);
    Bulletin();
    if (Argc>1)
    {
        // Optional full 30-minute signal sweep for each preset, no file output.
        FReceiver Radio;
        Audio Block(2*SampleRate);
        for (int Station=1;Station<=3;++Station)
        {
            float Max=0.f;
            int Quiet=0;
            for (int N=0;N<1800;++N)
            {
                Radio.Render(Block.data(),SampleRate,Station,1.f);
                const float P=Peak(Block);
                Max=std::max(Max,P);
                Quiet=P<.00001f ? Quiet+1 : 0;
                Require(Quiet<3 && Max<1.f,"long dropout or clipping");
            }
            std::printf("Station %d passed 1800 seconds, peak %.4f\n",Station,Max);
        }
    }
    std::puts("PASS radio continuity");
}
