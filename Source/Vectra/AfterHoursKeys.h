#pragma once
#include <cmath>
#include <cstdio>
#include <initializer_list>

namespace Vectra::AfterHours
{
    // Eight keys on a sixteen-step tape. Notes are part of this instrument,
    // independent of the world clock, radio transport and company records.
    struct FKeys
    {
        bool Over=false,Playing=false;
        int Score=0,Note=0,Voice=0,Head=0,Cursor=0,Length=0,Beat=0;
        int Tape[16]{},Tone[16]{};
        float Time=0.f,Remaining=0.f,Glow=0.f;
        int Sound=-1,Recent=0;
        static constexpr int Rate=24000;
        static constexpr int Samples=10800;
        static constexpr float Frequency[8]={261.626f,293.665f,329.628f,349.228f,391.995f,440.f,493.883f,523.251f};
        static constexpr const char* Names[8]={"C","D","E","F","G","A","B","C"};
        static constexpr unsigned Accents[3]={0x84E6BC,0xFFAF6D,0xDEAFF6};

        static short Sample(int Id,int Index)
        {
            if(Index<0 || Index>=Samples || Id<0 || Id>=24) return 0;
            const float T=float(Index)/Rate;
            const int Mode=Id/8;
            const float Phase=T*6.2831853f*Frequency[Id%8]*(Mode==1?.5f:1.f);
            const float Attack=T<.008f ? T/.008f : 1.f;
            const float End=Index>Samples-481 ? float(Samples-1-Index)/480.f : 1.f;
            const float ToneA=std::sin(Phase);
            const float V=Mode==0 ? ToneA+.24f*std::sin(Phase*2.003f)+.09f*std::sin(Phase*4.f) :
                Mode==1 ? ToneA+.42f*std::sin(2*Phase)+.17f*std::sin(3*Phase) :
                ToneA+.38f*std::sin(Phase*2.76f)*std::exp(-T*8.f)+.18f*std::sin(Phase*5.4f);
            return short(11300.f*V*Attack*End*std::exp(-T*(Mode==1?6.f:4.2f)));
        }
        void Play(int Which,int Instrument)
        {
            Recent=Which;
            Sound=Which+8*Instrument;
            Glow=.27f;
        }
        void Strike(int Which)
        {
            if(Which<0 || Which>7) return;
            Note=Which;
            Play(Note,Voice);
            if(Playing) return;
            Tape[Cursor]=Note;
            Tone[Cursor]=Voice;
            if(Length<16) ++Length;
            Cursor=(Cursor+1)%16;
        }
        int TakeSound(){ const int Pending=Sound; Sound=-1; return Pending; }
        void Tick(float Delta,int /*Held*/,int Pressed)
        {
            Time+=Delta;
            if(Glow>0) Glow-=Delta;
            if(Pressed&1) Note=(Note+7)%8;
            if(Pressed&2) Note=(Note+1)%8;
            if(Pressed&4) Voice=(Voice+1)%3;
            if((Pressed&8) && Length)
            {
                Playing=!Playing;
                Head=0;
                Remaining=0;
            }
            if(Pressed&16) Strike(Note);
            if(!Playing) return;
            Remaining-=Delta;
            if(Remaining<=0.f)
            {
                Beat=Head;
                Play(Tape[Head],Tone[Head]);
                Head=(Head+1)%Length;
                Remaining+=.30f;
            }
        }
        template<class T> void Draw(T& P) const
        {
            constexpr unsigned Ink=0x131924,White=0xF4EDD7,Dim=0x7A858F;
            const unsigned Highlight=Accents[Voice];
            P.Rect(0,0,960,540,0x212D36);
            P.Rect(0,0,36,540,0xAA5D40);
            P.Rect(924,0,36,540,0xAA5D40);
            for(int I=0;I<6;++I)
            {
                const float X=I*5.f+3;
                P.Line(X,8,X+2,528,2,0xC67A52);
                P.Line(924+X,8,926+X,528,2,0xC67A52);
            }
            P.Rect(63,29,416,128,Ink);
            P.Label(84,48,26,Voice==0?"ELECTRIC PIANO":Voice==1?"BASS":"GLASS BELLS",Highlight);
            P.Label(84,104,21,Playing?"LOOP ON   /   PLAY OVER TAPE":"REC   /   16 STEPS",White);
            P.Rect(499,29,396,128,Ink);
            for(int I=0; I<60; ++I)
            {
                const float X=518+6.f*I;
                const float H=8.f+std::abs(std::sin(I*.41f+Time*3.4f))*
                    (11.f+Fading()*28.f+std::abs(std::sin(I*.13f))*7.f);
                P.Rect(X,93-H,3,2*H,Highlight);
            }
            for(int I=0;I<16;++I)
            {
                const float X=64+52.f*I;
                P.Rect(X,178,45,61,Ink);
                if(I<Length)
                {
                    P.Rect(X+2,179,41,43,Accents[Tone[I]]);
                    P.Label(X+14,189,21,Names[Tape[I]],Ink);
                }
                if((Playing?Beat:Cursor)==I) P.Rect(X+2,228,41,6,White);
            }
            for(int I=0;I<8;++I)
            {
                const float X=64+105.f*I;
                P.Rect(X,268,99,229,Ink);
                P.Rect(X,268,99,Glow>0 && Recent==I ? 207.f : 220.f,Glow>0 && Recent==I?Highlight:White);
                if(Note==I) P.Rect(X,496,99,8,Highlight);
                P.Label(X+43,435,25,Names[I],Ink);
                char Key[2]={char('1'+I),0};
                P.Label(X+43,398,20,Key,Dim);
            }
            for(int I:{0,1,3,4,5})
            {
                const float X=136+105.f*I;
                P.Rect(X,268,58,114,Ink);
                P.Rect(X+5,271,48,94,0x303645);
                P.Rect(X+5,362,48,4,Dim);
            }
        }
        float Fading() const {return Glow>0 ? Glow/.27f : 0.f;}
    };
}
