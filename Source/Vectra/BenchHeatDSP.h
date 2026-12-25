#pragma once
#include <cmath>
#include <cstdint>

// Portable so the full heat cycle can be tested without a running mixer.
namespace Vectra::ReflowSound
{
    inline constexpr int Rate=48000;
    inline constexpr int Frames=Rate*32/10;

    inline void Render(std::int16_t* Out,const float* Blower,int Count)
    {
        // Times match the five line segments of the temperature graph in LabView.
        const auto Ease=[](float Time,float Begin,float End)
        {
            if (Time<=Begin) return 0.f;
            if (Time>=End) return 1.f;
            const float T=(Time-Begin)/(End-Begin);
            return T*T*(3.f-2.f*T);
        };
        std::uint32_t Seed=0x23feb301u;
        float Phase=0.f,Air=0.f,Body=0.f,Motor=0.f,Throat=0.f;
        double Cursor=0.;
        constexpr float Tau=6.28318530718f;
        for (int I=0;I<Frames;++I)
        {
            const float T=float(I)/Rate;
            const float Load=.46f*Ease(T,.00f,.85f)+.12f*Ease(T,.85f,1.66f)
                           +.42f*Ease(T,1.66f,2.15f)-.85f*Ease(T,2.41f,3.19f);
            const float Run=Ease(T,.005f,.24f)*(1.f-Ease(T,2.83f,3.197f));
            // Spin up the recorded impeller, with a separate soft jet and a
            // faint motor harmonic. The blower coasts after the heat drops.
            const float Speed=(.61f+.39f*Load)*(.55f+.45f*Run);
            const int J=int(Cursor);
            const float Mix=float(Cursor-J);
            const float Sample=Blower && J+1<Count ?
                Blower[J]+Mix*(Blower[J+1]-Blower[J]) : 0.f;
            Cursor+=1.48*Speed;
            Motor+=.51f*(Sample-Motor);
            Throat+=.034f*(Motor-Throat);
            Seed=1664525u*Seed+1013904223u;
            const float Noise=float(Seed>>8)*(1.f/8388608.f)-1.f;
            Air+=(.20f+.17f*Load)*(Noise-Air);
            Body+=.046f*(Air-Body);
            Phase+=Tau*(122.f+137.f*Speed)/Rate;
            if (Phase>=Tau) Phase-=Tau;
            const float MotorTone=.004f*std::sin(Phase)+.0016f*std::sin(3.f*Phase);
            const float Jet=(Air-Body)*(.022f+.018f*Load);
            const float Spin=.14f*(Motor-Throat)+MotorTone;
            const float Trigger=Ease(T,0.f,.002f)*(1.f-Ease(T,.002f,.038f));
            const float X=Run*(Jet+Spin)+Trigger*(.050f*Air+.017f*std::sin(Phase*3.f));
            Out[I]=std::int16_t(32767.f*(X<-.22f ? -.22f : X>.22f ? .22f : X));
        }
    }
}
