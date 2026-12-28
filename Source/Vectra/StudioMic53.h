#pragma once
#include <cmath>
#include <cstdint>

// The three Night Drive voicemails share the dry recording's cursor, level,
// filter and stop ramp. Never schedule a separate ambient or looping voice.
namespace Vectra::Foley53
{
    class FStudioMic
    {
        static constexpr int Rate=48000;
        std::uint32_t Seed=219875u;
        float Air=0.f, Bass=0.f, Voice=0.f, Phase=0.f, Drift=0.f;

        float Noise()
        {
            Seed=Seed*1664525u+1013904223u;
            return float(Seed>>8)*(1.f/8388608.f)-1.f;
        }
        // Two pallet contacts a few milliseconds apart. The pendulum
        // returns on the opposite side on alternate seconds.
        float Contact(int Age,bool Reverse)
        {
            if(Age<0 || Age>=1700) return 0.f;
            const float Tail=1.f-float(Age)/1700.f;
            const float Ring=std::sin((Reverse ? .214f : .268f)*Age)+.51f*std::sin(.398f*Age);
            return Tail*Tail*Tail*(.068f*Ring+.089f*Noise());
        }
    public:
        float Room(int Clip,int Cursor,int Length,float Spoken)
        {
            if(Clip<92 || Clip>94) return 0.f;
            // Restore room tone in the actual gaps between phrases. The
            // voice itself is never compressed, normalized or time shifted.
            Voice+=(std::abs(Spoken)-Voice)*(std::abs(Spoken)>Voice ? .009f : .0005f);
            const float Space=.36f+.64f/(1.f+Voice*80.f);
            const int Edge=Cursor<Length-Cursor ? Cursor : Length-Cursor;
            const float Fade=Edge<2200 ? float(Edge)/2200.f : 1.f;
            if(Clip==93)
            {
                // A one-second tick lands just before the last "Thank you".
                const int Age=Cursor%Rate-Rate*53/100;
                const bool Reverse=(Cursor/Rate)%2!=0;
                return Fade*Space*(Contact(Age,Reverse)+.49f*Contact(Age-810,!Reverse));
            }
            // Requests and failed orders retain the same old fan. Air rush
            // and a gently wandering nine-blade pass near 2,160 RPM.
            const float N=Noise();
            Air+=.28f*(N-Air);
            Bass+=.026f*(Air-Bass);
            Drift+=.00015f*(N-Drift);
            Phase+=.0424115f+.022f*Drift;
            if(Phase>=6.2831853f) Phase-=6.2831853f;
            const float Rotor=std::sin(Phase);
            const float Blade=.017f*Rotor+.009f*std::sin(Phase*2.f+.4f);
            return Fade*Space*(Blade+.098f*(Air-Bass)*(1.f+.21f*Rotor));
        }
    };

    // Reshape the recorded heel and toe inside one stereo voice. Keep shoe
    // parity, room reflections and stereo timing. Avoid a second impact.
    inline void RollStep(std::int16_t* Pairs,int Frames,bool Carpet,bool Quick,std::uint32_t Step)
    {
        std::uint32_t Seed=Step*2654435761u+34271u;
        auto Draw=[&](){
            Seed=Seed*1664525u+1013904223u;
            return float(Seed>>8)*(1.f/16777216.f);
        };
        const float Weight=Draw();
        const float Heel=.79f+.34f*Weight;
        const float Toe=.80f+.41f*Draw()+.14f*(1.f-Weight);
        const float Bite=(Carpet ? .26f : .45f)*(Weight-.56f);
        const float Brush=(Carpet ? .55f : .36f)*(Draw()-.31f);
        const int Roll=(Quick ? 1160 : 1640)+int(1100.f*Draw());
        float Body[2]{};
        for(int I=0; I<Frames && I<10800; ++I)
        {
            // Smoothly hand the load off to the forefoot, then leave
            // the tail of the room unaltered after 225 ms.
            const float T=I<Roll ? 0.f : I>=Roll+1440 ? 1.f : float(I-Roll)/1440.f;
            const float End=I<8160 ? 1.f : float(10800-I)/2640.f;
            const float Level=1.f+End*(Heel-1.f+T*(Toe-Heel));
            const float Edge=End*(Bite+T*(Brush-Bite));
            for(int C=0;C<2;++C)
            {
                auto& Sample=Pairs[2*I+C];
                const float Dry=float(Sample);
                Body[C]+=.105f*(Dry-Body[C]);
                const float Output=Dry*Level+(Dry-Body[C])*Edge;
                Sample=std::int16_t(Output>32767.f ? 32767.f : Output<-32767.f ? -32767.f : Output);
            }
        }
    }
}
