// Standalone C++17 test. No engine, sound device or private recordings required.
#include "../Source/Vectra/WorkshopRadioDSP.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <fstream>
#include <string>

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

static void SpokenReport()
{
    FNewsVoice Voice;
    std::vector<std::int16_t> Clip(2*SampleRate,8000);
    std::fill(Clip.begin(),Clip.begin()+SampleRate,std::int16_t(-8000));
    auto Hear=[&](int Key,int Seek,float Pan,int Frames=4800) {
        Audio Mix(2*Frames);
        Voice.Add(Mix.data(),Frames,Key,Seek,Key ? Clip.data() : nullptr,
            Key ? int(Clip.size()) : 0,1.f,Pan,16500.f);
        return Mix;
    };
    const auto FromHalf=Hear(9,SampleRate,.8f);
    Require(FromHalf.back()>.04f && FromHalf.back()>2.f*FromHalf[FromHalf.size()-2],"live report seek and pan");
    Require(Hear(9,0,0.f).back()>0.f,"same report never restarts");
    Require(Hear(10,0,0.f).back()<0.f,"new report replaces old");
    Require(Peak(Hear(0,0,0.f),200)==0.f,"speech stops after switch off");
    Require(Peak(Hear(11,2*SampleRate+5,0.f))==0.f,"late tuning skips completed story");
    Audio Bed(2*SampleRate,.10f);
    Voice.Add(Bed.data(),SampleRate,12,0,Clip.data(),int(Clip.size()),1.f,0.f,16000.f);
    Require(Bed.back()<0.f,"music duck during speech");
    Audio Clear(4*SampleRate,.10f);
    Voice.Add(Clear.data(),2*SampleRate,0,0,nullptr,0,0.f,0.f,16000.f);
    Require(Clear.back()==.10f,"music returns after speech");
}

static void StudioRecording()
{
    FReceiver Local;
    std::vector<std::int16_t> First(2*SampleRate), Second(2*SampleRate);
    for(int I=0;I<SampleRate;++I)
    {
        First[2*I]=std::int16_t(9000+I/10);
        First[2*I+1]=std::int16_t(-First[2*I]);
        Second[2*I]=Second[2*I+1]=12000;
    }
    Local.Attach(1,First.data(),SampleRate);
    Local.Attach(2,Second.data(),SampleRate);
    const Audio Initial=Render(Local,1,.65f,2*SampleRate);
    Require(Initial.back()<0 && Initial[2*SampleRate-1]==Initial.back(),"stereo master wraps once");
    const Audio Next=Render(Local,2,.65f,4000);
    Require(Next.back()>0 && Next.back()==Next[Next.size()-2],"no old program under station two");
    Require(Peak(Render(Local,2,0.f,6000),2000)==0.f,"recording mute");
    Require(Peak(Render(Local,4,.8f,4000),2000)==0.f,"news has no music");
    Require(Peak(Render(Local,3,.65f))>.002f,"missing recording uses original");
    Render(Local,0,0.f,4000);
    Require(Render(Local,1,.65f,2*SampleRate)==Initial,"deterministic power cycle");
    FReceiver Title;
    Title.Attach(1,First.data(),SampleRate);
    FReceiver Reference;
    Require(Render(Title,1,.7f,SampleRate,true)==Render(Reference,1,.7f,SampleRate,true),"original title preserved");
}

static void StationHosts()
{
    FReceiver Radio;
    std::vector<std::int16_t> Music(2*11*SampleRate),Host(SampleRate,12000);
    Radio.Attach(1,Music.data(),11*SampleRate);
    Radio.AttachHost(1,0,Host.data(),SampleRate);
    Require(Peak(Render(Radio,1,1.f,9*SampleRate))==0.f,"station ID waits for break");
    Require(Peak(Render(Radio,1,1.f,512))>.02f,"station ID speaks");
    Audio Block(2048);
    Radio.Render(Block.data(),1024,1,1.f,false,false);
    Require(Peak(Block,192)==0.f,"TV interrupts host");
    Require(Peak(Render(Radio,1,1.f))==0.f,"interrupted ID cannot resume");
    Render(Radio,0,0.f,4000);
    Audio Quiet(2*10*SampleRate);
    Radio.Render(Quiet.data(),10*SampleRate,1,1.f,false,false);
    Require(Peak(Quiet)==0.f,"host yields entire break to TV");
    Render(Radio,0,0.f,4000);
    Require(Peak(Render(Radio,1,1.f,10*SampleRate))>.02f,"host returns after power cycle");
    Require(Peak(Render(Radio,1,1.f))==0.f,"no speech after ID ends");
}

// A program split over immutable pages must be sample-for-sample identical
// to one contiguous stream, including wraps inside an arbitrary callback.
static void Playlist()
{
    using PCM=std::vector<std::int16_t>;
    PCM Whole;
    FReceiver Segments,Reference;
    const auto MakePart=[](int Frames,int Seed) {
        PCM Result(2*Frames);
        for(int I=0;I<Frames;++I)
        {
            Result[2*I]=std::int16_t(Seed+I%997);
            Result[2*I+1]=std::int16_t(-Seed+I%733);
        }
        return Result;
    };
    const auto A=MakePart(SampleRate+73,3100);
    const auto B=MakePart(SampleRate+391,-8900);
    const auto C=MakePart(SampleRate+21,15600);
    for(const auto* Part:{&A,&B,&C}) Whole.insert(Whole.end(),Part->begin(),Part->end());
    Segments.Attach(2,A.data(),int(A.size()/2));
    Segments.Append(2,nullptr,SampleRate);
    Segments.Append(2,B.data(),1);
    Segments.Append(2,B.data(),int(B.size()/2));
    Segments.Append(2,C.data(),int(C.size()/2));
    Reference.Attach(2,Whole.data(),int(Whole.size()/2));
    const auto Compare=[&](int Station,float Gain,int Frames){
        Require(Render(Segments,Station,Gain,Frames)==Render(Reference,Station,Gain,Frames),
                "playlist keeps exact stereo continuity");
    };
    Compare(2,.7f,SampleRate+72);
    Compare(2,.7f,1);
    Compare(2,.7f,1);
    Compare(2,.7f,SampleRate-512);
    Compare(2,0.f,4097);
    Compare(2,.7f,10003);
    Compare(4,.7f,5001);
    Compare(2,.7f,4*SampleRate+8191);
    Compare(0,0.f,4000);
    Compare(2,.7f,SampleRate+2048);
}

static void ContextualHosts()
{
    constexpr int Lead=9*SampleRate,Length=Lead+SampleRate;
    const std::vector<std::int16_t> Bed(2*Length),Normal(SampleRate,12000);
    std::vector<std::int16_t> Special[15];
    FReceiver Radio;
    for(int Station=1;Station<=3;++Station)
    {
        Radio.Attach(Station,Bed.data(),Length);
        Radio.AttachHost(Station,0,Normal.data(),SampleRate);
        for(int Context=0;Context<5;++Context)
        {
            const int Id=(Station-1)*5+Context;
            Special[Id].assign(SampleRate,std::int16_t(-6000-Id*500));
            Radio.AttachBreak(Station,Context,Special[Id].data(),SampleRate);
        }
    }
    for(int Station=1;Station<=3;++Station)
    {
        const auto Hear=[&](int Frames,int Context,bool Allowed=true,float Gain=1.f) {
            Audio Samples(2*Frames);
            Radio.Render(Samples.data(),Frames,Station,Gain,false,Allowed,Context);
            return Samples;
        };
        for(int Context=0;Context<5;++Context)
        {
            Render(Radio,0,0.f,4096);
            Require(Peak(Hear(Lead-1,Context))==0.f,"context waits for station break");
            const auto Edge=Hear(2,Context);
            const int Id=(Station-1)*5+Context;
            const float Expected=Special[Id][0]*1.55f*.066f/32768.f;
            Require(Edge[0]==0.f && std::abs(Edge[2]-Expected)<1.e-6f && Edge[2]==Edge[3],
                    "correct station and context selected at nine seconds");
            Require(Peak(Hear(1024,Context,false),192)==0.f,"context yields to other speech");
            Require(Peak(Hear(512,Context))==0.f,"interrupted context stays off");
        }
        Render(Radio,0,0.f,4096);
        Hear(Lead,0);
        Require(Peak(Hear(256,0,false))==0.f && Peak(Hear(512,0))==0.f,"skip occupied break");
        Render(Radio,0,0.f,4096);
        Hear(Lead,0);
        Require(Peak(Hear(256,0,true,0.f))==0.f && Peak(Hear(512,0))==0.f,"skip muted break");
        Render(Radio,0,0.f,4096);
        Require(Hear(Lead+1,2).back()<0.f,"context overrides ordinary ID");
        Require(Hear(Length,2).back()>0.f,"avoid back-to-back identical context");
        Require(Hear(Length,3).back()<0.f,"new context on next eligible break");
        Require(Hear(Length,5).back()>0.f,"unknown context uses ordinary ID");
    }
    std::puts("Playlist transitions and all 15 contextual breaks passed");
}

// The optional installed-bank sweep keeps all storage alive until the last
// render. Bind programs in playback order even if the index order changes.
struct FStationBank
{
    using PCM=std::vector<std::int16_t>;
    PCM Music[3][3],Hosts[9],Breaks[15];

    void Load(const char* Path,bool Page)
    {
        std::ifstream In(Path,std::ios::binary);
        auto Read=[&In](void* To,std::size_t N){
            Require(bool(In.read(static_cast<char*>(To),std::streamsize(N))),"read station bank");
        };
        std::uint32_t Header[3]{};
        Read(Header,sizeof(Header));
        Require(Header[0]==0x31425645u && Header[1]==SampleRate && Header[2]<=256,"station header");
        for(std::uint32_t I=0;I<Header[2];++I)
        {
            char Name[17]{};
            std::uint32_t Count=0;
            Read(Name,16);
            Read(&Count,sizeof(Count));
            Require(Count>0 && Count<=1200u*SampleRate,"station sample count");
            const std::string Key(Name);
            PCM* Samples=nullptr;
            for(int S=0;S<3;++S)
            {
                const std::string Song="Song"+std::to_string(S+1);
                for(int Part=Page ? 1 : 0;Part<=(Page ? 2 : 0);++Part)
                    if(Key==Song+(Page ? "P0"+std::to_string(Part) : ""))
                        Samples=&Music[S][Part];
            }
            if(Samples) Require(Count%2==0 && Count>=2*SampleRate,"valid stereo program");
            else
            {
                for(int Id=0;Id<(Page ? 15 : 9);++Id)
                    if(Key==(Page ? "DayDJ" : "Host")+std::to_string(Id))
                        Samples=Page ? &Breaks[Id] : &Hosts[Id];
                if(Samples) Require(Count<=SampleRate*12,"valid host break");
            }
            if(!Samples)
            {
                In.seekg(std::streamoff(Count)*2,std::ios::cur);
                continue;
            }
            Require(Samples->empty(),"duplicate station clip");
            Samples->resize(Count);
            Read(Samples->data(),Count*2u);
        }
    }

    void AttachPrograms(FReceiver& Radio)
    {
        Load("Content/WorkshopAudio/Airwaves.pcm",false);
        Load("Content/WorkshopAudio/Airwaves01.pcm",true);
        for(int S=0;S<3;++S)
        {
            for(int Part=0;Part<3;++Part)
            {
                const auto& Track=Music[S][Part];
                Require(!Track.empty(),"missing station program");
                if(Part==0) Radio.Attach(S+1,Track.data(),int(Track.size()/2));
                else Radio.Append(S+1,Track.data(),int(Track.size()/2));
                const auto& Host=Hosts[S*3+Part];
                Require(!Host.empty(),"missing station ID");
                Radio.AttachHost(S+1,Part,Host.data(),int(Host.size()));
            }
            for(int Context=0;Context<5;++Context)
            {
                const auto& Host=Breaks[S*5+Context];
                Require(!Host.empty(),"missing contextual host");
                Radio.AttachBreak(S+1,Context,Host.data(),int(Host.size()));
            }
        }
    }
};

int main(int Argc,char** Argv)
{
    for (int Station=1;Station<=3;++Station) Preset(Station);
    Bulletin();
    StudioRecording();
    SpokenReport();
    StationHosts();
    Playlist();
    ContextualHosts();
    if (Argc>1)
    {
        // Optional full 30-minute signal sweep for each preset, no file output.
        FStationBank Bank;
        FReceiver Radio;
        if(std::string(Argv[1])=="--masters") Bank.AttachPrograms(Radio);
        Audio Block(2*SampleRate);
        for (int Station=1;Station<=3;++Station)
        {
            float Max=0.f;
            int Quiet=0;
            for (int N=0;N<1800;++N)
            {
                Radio.Render(Block.data(),SampleRate,Station,1.f,false,true,(N/120)%5);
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
