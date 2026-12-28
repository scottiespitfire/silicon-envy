#pragma once
#include "StudioMic53.h"
#include <cmath>
#include <cstdint>

// One local receiver clocked by the mixer, independent of the game frame rate.
namespace Vectra::Radio
{
    inline constexpr int SampleRate=48000;

    class FReceiver
    {
        using Phase=std::uint32_t;
        enum EVoice { Keys, Bass, Lead, Pad, Pluck, Bell, Breath, Kick, Rim, Hat };
        struct FNote
        {
            EVoice Type{};
            int Age=0, Length=0, Release=0, Delay=0;
            Phase PhaseA=0, PhaseB=0, StepA=0, StepB=0;
            float Level=0, Decay=1, Rise=0, AttackStep=0, Pan=0;
            float NoiseLP=0, Bend=0, Brightness=1.f, Darken=1.f;
        };
        struct FBar { int Root; int Tones[4]; };

        // An eight-bar head and an eight-bar bridge per station. The score
        // revisits these on different instruments across eight sections.
        static constexpr FBar Jazz[]={
            {41,{57,60,64,67}}, {40,{55,59,62,67}}, {38,{53,57,60,64}}, {43,{53,59,62,64}},
            {36,{55,59,62,64}}, {45,{55,59,60,64}}, {38,{53,57,60,64}}, {43,{53,57,59,62}},
            {44,{55,58,60,63}}, {43,{53,57,58,62}}, {41,{56,60,63,67}}, {34,{56,60,62,67}},
            {39,{55,58,62,65}}, {33,{55,58,61,64}}, {38,{53,57,60,64}}, {43,{53,57,59,64}}
        };
        static constexpr FBar Air[]={
            {43,{55,62,69,71}}, {38,{54,62,64,69}}, {40,{55,59,62,66}}, {36,{55,60,64,71}},
            {43,{57,62,67,71}}, {47,{54,59,62,69}}, {45,{55,60,64,67}}, {38,{54,57,62,64}},
            {40,{55,59,66,71}}, {36,{55,60,62,64}}, {43,{57,59,62,67}}, {42,{57,62,64,69}},
            {41,{57,60,64,67}}, {36,{55,59,62,67}}, {45,{55,60,62,64}}, {38,{55,57,62,69}}
        };
        static constexpr FBar Drive[]={
            {38,{53,57,62,65}}, {34,{53,58,62,65}}, {41,{53,57,60,64}}, {36,{52,55,60,64}},
            {38,{53,57,62,65}}, {34,{53,58,62,65}}, {43,{53,58,62,67}}, {36,{52,55,60,64}},
            {43,{53,57,58,62}}, {45,{53,57,62,65}}, {34,{53,57,62,70}}, {33,{52,55,60,64}},
            {43,{53,58,62,65}}, {41,{53,57,60,64}}, {33,{52,55,62,64}}, {33,{52,55,61,64}}
        };

        // One melody at a time. Entries are start subdivision, MIDI pitch
        // and gate length. Empty entries deliberately leave breathing space.
        struct FBeat { int Step, Midi, Length; };
        static constexpr FBeat CurrentLine[16][4]={
            {{2,67,2},{4,69,4},{9,72,3},{13,76,2}}, {{0,74,6},{8,71,3},{12,67,3}},
            {{2,64,2},{4,65,4},{8,69,3},{12,72,3}}, {{1,71,7},{10,69,2},{12,64,3}},
            {{2,64,2},{4,67,3},{7,71,4},{12,74,3}}, {{0,72,6},{7,71,2},{10,67,4}},
            {{1,65,2},{4,69,3},{8,72,3},{11,76,4}}, {{0,74,5},{7,71,3},{11,67,4}},
            {{3,70,2},{6,72,4},{11,75,4}}, {{0,74,7},{9,69,3},{13,70,2}},
            {{2,68,3},{6,67,2},{8,65,6}}, {{1,62,5},{8,65,3},{12,68,3}},
            {{0,67,5},{6,70,2},{8,74,6}}, {{1,73,5},{8,70,3},{12,67,3}},
            {{2,65,2},{4,64,3},{8,62,4},{13,65,2}}, {{0,64,6},{9,62,3},{13,59,2}}
        };
        static constexpr FBeat Neon[16][5]={
            {{0,69,2},{3,72,2},{6,74,5},{12,69,2},{14,65,2}}, {{2,65,4},{7,62,3},{12,70,3}},
            {{0,69,2},{3,72,2},{6,76,5},{12,72,3}}, {{0,67,6},{8,64,3},{11,62,4}},
            {{0,69,2},{3,72,2},{6,74,6},{13,77,2}}, {{0,77,5},{6,74,3},{10,72,4}},
            {{2,70,4},{7,69,2},{10,67,5}}, {{0,64,4},{6,67,3},{10,72,5}},
            {{0,70,4},{5,69,2},{8,67,4},{13,62,2}}, {{0,65,6},{8,69,6}},
            {{2,74,5},{8,72,3},{11,70,3}}, {{0,69,7},{9,64,2},{12,60,3}},
            {{0,62,3},{4,65,3},{7,67,4},{12,70,3}}, {{0,69,5},{7,65,2},{10,72,5}},
            {{2,74,4},{6,76,3},{10,74,5}}, {{0,73,5},{6,69,2},{9,64,3},{12,61,3}}
        };
        static constexpr FBeat Glass[16][3]={
            {{0,71,4},{5,74,5}}, {{3,69,7}},
            {{1,67,4},{6,71,2},{8,78,4}}, {{2,76,8}},
            {{0,71,4},{5,74,6}}, {{2,78,4},{7,74,4}},
            {{0,72,6},{7,67,5}}, {{1,66,4},{6,64,5}},
            {{2,66,4},{7,71,4}}, {{0,72,6},{7,67,4}},
            {{1,69,4},{6,71,5}}, {{0,74,8}},
            {{0,76,4},{5,72,3},{9,69,3}}, {{1,67,7}},
            {{0,64,5},{6,67,4}}, {{0,69,6},{8,62,4}}
        };

        // Keep one musical position per preset. Only the selected score
        // consumes mixer time. A power cycle deliberately clears all three.
        struct FProgram
        {
            FNote Voices[16]{};
            int Active=0, Tick=0, UntilTick=0, Cycle=0;
            Phase Seed=455411;
        };
        FProgram Programs[3]{};
        // Owned by the immutable studio bank. Only the mixer moves these heads.
        struct FSegment { const std::int16_t* Stereo=nullptr; int Frames=0; };
        struct FTrack
        {
            FSegment Parts[64]{};
            int Count=0, Part=0, Head=0, LastContext=-1;
            bool Started=false;
        };
        FTrack Tracks[3]{};
        struct FHost { const std::int16_t* Mono=nullptr; int Length=0; };
        FHost Hosts[3][3]{}, Breaks[3][5]{};
        FHost OnAir{};
        int HostHead=0;
        float HostGain=0.f,UnderVoice=1.f;
        bool TitleSource=false;
        int Current=0;
        float Table[4097]{};
        // Four short early reflections. No recursive tail across a retune.
        static constexpr int RoomSize=8192;
        float Room[RoomSize]{};
        int Tap=0;
        float Volume=0;
        int TitleFrame=0;

        float Tone(Phase P) const
        {
            const int I=int(P>>20);
            return Table[I]+(Table[I+1]-Table[I])*float(P&1048575u)*(1.f/1048576.f);
        }
        float Noise()
        {
            Phase& Seed=Programs[Current-1].Seed;
            Seed=1664525u*Seed+1013904223u;
            return float(Seed>>8)*(1.f/8388608.f)-1.f;
        }
        void Play(EVoice Type, int Midi, float Level, float Seconds, float Pan=0, int Delay=0)
        {
            auto& PartState=Programs[Current-1];
            if (PartState.Active>=16) return;
            FNote& N=PartState.Voices[PartState.Active++];
            N=FNote{};
            N.Type=Type;
            N.Delay=Delay;
            const double Hz=440.*std::exp2((Midi-69)/12.);
            N.StepA=Phase(Hz*(4294967296./SampleRate));
            N.StepB=Phase(double(N.StepA)*(Type==Bell?2.708:Type==Keys?2.008:Type==Lead?1.997:
                Type==Pad?1.0034:Type==Pluck?1.005:1.0014));
            N.Pan=Pan;
            N.Level=Level*(1.f+.035f*Noise());
            N.Length=int(Seconds*SampleRate);
            N.Release=int((Type==Pad?.65f:Seconds*.23f)*SampleRate);
            const float Attack=Type==Pad?(Current==2?.21f:.42f):Type==Bass?.010f:Type==Keys?.006f:
                Type==Breath?.122f:Type==Pluck?.005f:Type>=Kick?.0018f:.011f;
            N.AttackStep=1.f/(Attack*SampleRate);
            const float Fall=Type==Pad?.34f:Type==Kick?5.8f:Type==Bass?1.50f:Type==Pluck?1.36f:
                Type==Keys?1.82f:Type==Lead?1.86f:Type==Breath?.68f:Type==Bell?2.2f:3.4f;
            N.Decay=std::exp(-Fall/float(N.Length));
            N.Darken=std::exp(-1.f/(SampleRate*(Type==Bell?.52f:Type==Pluck?.11f:.20f)));
            if (Type==Kick) N.Bend=1.86f;
        }

        void Sequence()
        {
            auto& PartState=Programs[Current-1];
            int& Tick=PartState.Tick;
            const int Count=Current==3?12:16;
            const int Bar=Tick/Count, Step=Tick%Count, Part=Bar/8, Row=Bar%8;
            const int Cycle=PartState.Cycle;
            // Four-cycle rotation (~10–13 min unique program per station):
            // 0 original, 1 warm +2st, 2 intimate -2st, 3 late-night +5st.
            static constexpr int KeyShift[4]={0, 2, -2, 5};
            const int Transpose=KeyShift[Cycle & 3];
            Tick=(Tick+1)%(64*Count);
            if (Tick==0) PartState.Cycle=(PartState.Cycle+1)&3;
            const int Figure=Row+((Part==2 || Part==3 || Part==6)?8:0);
            const bool Lift=Part==1 || Part==3 || Part==5;
            const bool Sparse=Part==2 || Part==6 || (Cycle==2 && Part==4);
            const bool Outro=Part==7 && Row>=4;
            const int Grid=Current==1?9000:Current==2?6400:12000;
            const int Swing=Current==1?(Step%2?-680:680):0;
            PartState.UntilTick=Grid+Swing;
            // Pair the long and short swing ticks exactly. Stop the melody
            // 12.5 ms before its next possible attack, even across a bar line.
            const auto Gate=[Grid,Swing](int Ticks)
            {
                return float(Grid*Ticks+(Ticks%2?Swing:0)-600)/SampleRate;
            };
            if (Current==1)
            {
                // Slow Current. A lilting 80 BPM piano trio. The left hand
                // switches to offbeat comping as the brushes come forward.
                const FBar& Chord=Jazz[Figure];
                const bool Split=Lift || (Row%2 && !Sparse && !Outro);
                if (Step==0 || (Split && Step==10))
                    for (int I=0; I<(Sparse?3:4); ++I)
                        Play(Cycle==3 && Part>=4 ? Pad : Keys,Chord.Tones[I]+Transpose,Step==0?.195f:.145f,
                            Step==0?(Split?1.75f:2.88f):1.02f,(I-1.5f)*.15f,375*I);
                if (Step==0 || (!Outro && !Sparse && (Step==7 || Step==10)))
                    Play(Bass,Chord.Root+Transpose+(Step==7?7:0),Step==7?.2f:.32f,
                        Step==0?(Sparse?2.17f:1.15f):Step==7?.37f:.88f);
                if (!Outro && (!Sparse || Row>=4))
                {
                    if (Step==0 || (Step==9 && Row!=7)) Play(Kick,33,.42f,.24f);
                    if (Step==4 || Step==12) Play(Rim,55,.218f,.21f,-.15f);
                    if (Step%4==2 || (Lift && Step%4==0))
                        Play(Hat,60,Step%4?.113f:.055f,.096f,.23f);
                    if (Lift && Row%4==3 && Step==15) Play(Rim,54,.118f,.117f,-.18f);
                }
                const bool UseBreath=(Part==6) || (Cycle==1 && (Part==1 || Part==5));
                for (const FBeat& Note : CurrentLine[Figure])
                    if (Note.Length && Note.Step==Step && (!Outro || Note.Length>=3))
                        Play(UseBreath?Breath:Lead,Note.Midi+Transpose,Note.Length>=4?.26f:.226f,Gate(Note.Length),-.085f);
            }
            else if (Current==2)
            {
                // Night Drive. A single clipped pulse melody at 112.5 BPM.
                // The breakdown exposes sustained notes and leaves the kick out.
                const FBar& Chord=Drive[Figure];
                if (Step==0 && (!Outro || Row<7))
                    for (int I=0; I<3; ++I)
                        Play(Pad,Chord.Tones[I]+Transpose,Sparse?.118f:.081f,2.12f,(I-1)*.26f);
                if (!Outro && (!Sparse || (Part==2 && Row>=4)))
                {
                    if (Step==0 || Step==8 || (Lift && Step%4==0) || (!Lift && Step==11 && Row%2))
                        Play(Kick,34,.493f,.228f);
                    if (Step==4 || Step==12) Play(Rim,52,.246f,.166f,-.12f);
                    if (Step%4==2) Play(Hat,60,Step==14?.119f:.089f,Step==14?.152f:.087f,.18f);
                    if (Lift && Row%4==3 && Step==15) Play(Hat,60,.061f,.062f,.25f);
                }
                if (Step==0 || (!Sparse && !Outro && (Step==7 || Step==10 || (Lift && Step==14))))
                    Play(Bass,Chord.Root+Transpose+(Step==7?12:0),Step==7?.2f:.32f,
                        Step==0?(Sparse?1.6f:.83f):Step==10?.496f:.236f);
                for (const FBeat& Note : Neon[Figure])
                {
                    if (!Note.Length || Note.Step!=Step || ((Sparse || Outro) && Note.Length<4)) continue;
                    const int Shift=Transpose+((Part==5 && Row<4) || Part==6 || Cycle==2 ? -12 : 0);
                    Play(Cycle==3 && Part<4 ? Bell : Pluck,Note.Midi+Shift,Note.Length>=5?.27f:.23f,Gate(Note.Length),.045f);
                }
            }
            else
            {
                // Cloud Garden. Six slow eighths per bar. Glass mallet and
                // breathy reed trade phrases over a bowed, gently opened chord.
                const FBar& Chord=Air[Figure];
                if (Step==0)
                {
                    Play(Pad,Chord.Root+Transpose,.226f,2.98f);
                    for (int I=0; I<(Sparse?2:4); ++I)
                        Play(Pad,Chord.Tones[I]+Transpose,.142f,2.95f-I*.076f,(I-1.5f)*.29f,3500*I);
                }
                const bool Reed=(Cycle==2) ^ (Part==6 || (Lift && Row%4>=2) || (Part==4 && Row<4));
                for (const FBeat& Note : Glass[Figure])
                    if (Note.Length && Note.Step==Step && (!Outro || Note.Length>=5))
                        Play(Reed?Breath:Bell,Note.Midi+Transpose+(Part==5 && !Reed?12:0),
                            Reed?.205f:.232f,Gate(Note.Length),Reed?.13f:-.14f);
            }
        }

        void Mix(float& L, float& R)
        {
            auto& PartState=Programs[Current-1];
            if (PartState.UntilTick==0) Sequence();
            --PartState.UntilTick;
            for (int I=0; I<PartState.Active; )
            {
                FNote& N=PartState.Voices[I];
                if (N.Delay>0) { --N.Delay; ++I; continue; }
                N.PhaseA+=N.StepA;
                N.PhaseB+=N.StepB;
                const Phase A=N.PhaseA;
                float Wave=0;
                switch (N.Type)
                {
                    case Keys: Wave=Tone(A)+(.095f+.16f*N.Brightness)*Tone(N.PhaseB)+.105f*Tone(4*A)*N.Brightness; break;
                    case Lead:
                        // The phase modulation of the piano tine decays after the attack.
                        Wave=Tone(A+Phase(int(Tone(N.PhaseB)*N.Brightness*288000000.f)))
                            +(.105f+.155f*N.Brightness)*Tone(2*A);
                        break;
                    case Pad: Wave=.63f*Tone(A)+.37f*Tone(N.PhaseB)+.125f*Tone(2*A); break;
                    case Bell: Wave=Tone(A)+N.Brightness*(.254f*Tone(N.PhaseB)+.094f*Tone(5*A)); break;
                    case Breath:
                    {
                        N.NoiseLP+=.21f*(Noise()-N.NoiseLP);
                        const Phase Vibrato=Phase(int(Tone(Phase(N.Age)*426812u)*(1.f-N.Brightness)*97000000.f));
                        Wave=Tone(A+Vibrato)+.184f*Tone(2*(A+Vibrato))+.113f*Tone(3*(A+Vibrato))
                            +(.054f+.097f*N.Brightness)*N.NoiseLP;
                        break;
                    }
                    case Bass: Wave=Tone(A)+.31f*Tone(2*A)+.14f*Tone(3*A); break;
                    case Pluck:
                        // Hollow pulse lead. The upper harmonics soften as the note rings.
                        Wave=.80f*Tone(A)+.20f*Tone(N.PhaseB)+(.234f+.178f*N.Brightness)*Tone(3*A)
                            +(.083f+.136f*N.Brightness)*Tone(5*A)+.103f*N.Brightness*Tone(7*A);
                        break;
                    case Kick:
                        N.PhaseA+=Phase(float(N.StepA)*N.Bend);
                        N.Bend*=.9981f;
                        Wave=Tone(A);
                        break;
                    case Rim:
                    case Hat:
                    {
                        const float White=Noise();
                        N.NoiseLP+=(N.Type==Rim && Current==1?.265f:.60f)*(White-N.NoiseLP);
                        Wave=N.Type==Hat?White-N.NoiseLP:Current==1?.85f*N.NoiseLP+.136f*Tone(A):
                            .68f*N.NoiseLP+.26f*Tone(A)+.14f*Tone(2*A);
                        break;
                    }
                }
                N.Level*=N.Decay;
                N.Brightness*=N.Darken;
                N.Rise+=N.AttackStep;
                if (N.Rise>1.f) N.Rise=1.f;
                const int Left=N.Length-N.Age;
                const float Out=Wave*N.Level*N.Rise*(Left<N.Release?float(Left)/N.Release:1.f);
                L+=Out*(1.f-N.Pan);
                R+=Out*(1.f+N.Pan);
                if (++N.Age>=N.Length) N=PartState.Voices[--PartState.Active];
                else ++I;
            }
        }

        void Select(int Station)
        {
            Current=Station;
            OnAir={};
            HostGain=0.f;
            UnderVoice=1.f;
            if (Station==0)
            {
                for (auto& Program : Programs) Program=FProgram{};
                for (auto& Track : Tracks) { Track.Part=Track.Head=0; Track.LastContext=-1; Track.Started=false; }
            }
            Tap=0;
            for (float& V : Room) V=0.f;
        }
    public:
        FReceiver()
        {
            for (int I=0; I<=4096; ++I) Table[I]=float(std::sin(I*(6.283185307179586/4096.)));
        }

        void Attach(int Station,const std::int16_t* Samples,int Frames)
        {
            if(Station>=1 && Station<=3 && Samples && Frames>=SampleRate)
            {
                Tracks[Station-1]=FTrack{};
                Append(Station,Samples,Frames);
            }
        }

        void Append(int Station,const std::int16_t* Samples,int Frames)
        {
            if(Station<1 || Station>3 || !Samples || Frames<SampleRate) return;
            auto& Track=Tracks[Station-1];
            if(Track.Count<64) Track.Parts[Track.Count++]={Samples,Frames};
        }

        void AttachBreak(int Station,int Context,const std::int16_t* Samples,int Frames)
        {
            if(Station>=1 && Station<=3 && Context>=0 && Context<5 && Samples && Frames>0)
                Breaks[Station-1][Context]={Samples,Frames};
        }

        void AttachHost(int Station,int Spot,const std::int16_t* Samples,int Frames)
        {
            if(Station>=1 && Station<=3 && Spot>=0 && Spot<3 && Samples && Frames>0)
                Hosts[Station-1][Spot]={Samples,Frames};
        }

        void Render(float* Output,int Frames,int Station,float Gain,bool Intro=false,bool AllowHosts=true,int Context=-1,int Day=1)
        {
            // Preset 4 carries captions and chimes but no score. Keeping it
            // distinct from power-off preserves the other presets.
            if (Station<1 || Station>4) Station=0;
            if (!(Gain>0.f)) Gain=0.f;
            else if (Gain>1.f) Gain=1.f;
            // The title sits 3 dB above the previous 4x presentation. Ramp
            // it independently of the slider and 24 ms station/mute fade.
            // Return to exact room gain by frame 40,000, even mid-reversal.
            const bool TitleRequested=Intro && Station>0 && Station<4 && Tracks[Station-1].Count>0;
            constexpr int FadeFrames=SampleRate*5/6;
            constexpr float TitleGain=4.f*1.41253754f;
            for (int I=0; I<Frames; ++I)
            {
                if(Intro && TitleFrame<FadeFrames) ++TitleFrame;
                else if(!Intro && TitleFrame>0) --TitleFrame;
                // At zero gain, keep the score and its room taps advancing
                // behind an exact digital mute. Retune only after fading out.
                if (Station!=Current || TitleRequested!=TitleSource || Gain==0.f)
                {
                    Volume-=1.f/(.024f*SampleRate);
                    if (Volume<=.00001f)
                    {
                        Volume=0.f;
                        if (Station!=Current || TitleRequested!=TitleSource)
                        {
                            TitleSource=TitleRequested;
                            Select(Station);
                        }
                    }
                }
                else if (Current>=1 && Current<=3)
                {
                    const float Delta=Gain-Volume;
                    Volume=std::abs(Delta)<.000025f ? Gain : Volume+Delta*.00135f;
                }
                if (!Current || Current==4)
                {
                    Output[2*I]=Output[2*I+1]=0.f;
                    continue;
                }
                auto& Track=Tracks[Current-1];
                if(Track.Count && !TitleSource)
                {
                    // The master already contains its own space. Don't add a second
                    // delay line or layer the old synth under the recording.
                    // Station IDs ride the music clock. Skip a missed break entirely
                    // when another receiver is speaking or the player has muted it.
                    const bool CanSpeak=AllowHosts && !Intro && Station==Current && Gain>0.f;
                    // Choose an opening cut only on the first actual tune.
                    // Day one preserves the studio mix, day two premieres
                    // the newest master. A retune keeps the exact bookmark.
                    if(!Track.Started)
                    {
                        Track.Started=true;
                        if(Day>1) Track.Part=(Track.Count-(Day-1)%Track.Count)%Track.Count;
                    }
                    const auto& Segment=Track.Parts[Track.Part];
                    const int Spot=Track.Head==9*SampleRate ? 0 : Track.Head==102*SampleRate ? 1 :
                        Track.Head==329*SampleRate ? 2 : -1;
                    const bool Break=Track.Head==205*SampleRate || (Spot==0 && Track.Part%2==0);
                    if((Spot>=0 || Break) && CanSpeak)
                    {
                        const bool Special=Break && Context>=0 && Context<5 && Track.LastContext!=Context &&
                            Breaks[Current-1][Context].Mono;
                        Track.LastContext=Special ? Context : -1;
                        OnAir=Special ? Breaks[Current-1][Context] : Spot>=0 ? Hosts[Current-1][(Spot+Track.Part)%3] : FHost{};
                        HostHead=0;
                        HostGain=1.f;
                    }
                    float Voice=0.f;
                    if(OnAir.Mono)
                    {
                        if(!CanSpeak || HostGain<1.f) HostGain-=1.f/192.f;
                        if(HostGain>0.f) Voice=1.55f*HostGain*OnAir.Mono[HostHead++];
                        if(HostGain<=0.f || HostHead>=OnAir.Length) OnAir={};
                    }
                    if(OnAir.Mono) UnderVoice+=(.29f-UnderVoice)*.0015f;
                    else if(UnderVoice<.9995f) UnderVoice+=(1.f-UnderVoice)*.00012f;
                    else UnderVoice=1.f;
                    const float Scale=Volume*(.066f/32768.f);
                    Output[2*I]=(Segment.Stereo[2*Track.Head]*UnderVoice+Voice)*Scale;
                    Output[2*I+1]=(Segment.Stereo[2*Track.Head+1]*UnderVoice+Voice)*Scale;
                    if(++Track.Head==Segment.Frames)
                    {
                        Track.Head=0;
                        if(++Track.Part==Track.Count) Track.Part=0;
                    }
                    continue;
                }
                float L=0,R=0;
                Mix(L,R);
                const float Wet=Current==3?.195f:Current==2?.065f:.095f;
                Room[Tap]=(L+R)*.5f;
                const float T=float(TitleFrame)/FadeFrames;
                const float Presentation=1.f+(TitleGain-1.f)*T*T*(3.f-2.f*T);
                const float Scale=Presentation*Volume*(Current==2?.055f:.050f);
                constexpr int Mask=RoomSize-1;
                const float Left=Room[(Tap+RoomSize-937)&Mask]+.52f*Room[(Tap+RoomSize-3871)&Mask];
                const float Right=Room[(Tap+RoomSize-1391)&Mask]+.52f*Room[(Tap+RoomSize-5387)&Mask];
                Output[2*I]=(L+Wet*Left)*Scale;
                Output[2*I+1]=(R+Wet*Right)*Scale;
                Tap=(Tap+1)&Mask;
            }
        }
    };

    // A single live newsreader shared by the TV and radio. The incoming
    // position is authoritative on tune-in. Consecutive mixer callbacks use
    // the local sample clock rather than the less precise game tick.
    class FNewsVoice
    {
        Foley53::FStudioMic Mic;
        std::uint64_t Playing=0;
        int Cursor=0;
        float ReadGain=0.f,Side=0.f,Low=0.f,Duck=1.f,Previous=0.f,Tail=0.f;
        int Release=0;
    public:
        void Add(float* Output,int Frames,std::uint64_t Key,int Seek,const std::int16_t* Take,
                 int Length,float Level,float Target,float Cutoff)
        {
            if(!Key && !Playing && !Release && Duck==1.f) return;
            if(Key!=Playing)
            {
                // A short de-click ramp removes the previous sample without
                // playing the old sentence over the next one.
                Release=192;
                Tail=Previous;
                Playing=Key;
                Mic={};
                Cursor=Seek;
                ReadGain=Low=0.f;
            }
            if(!Release && Cursor>=Length && Duck==1.f && Low==0.f) return;
            const float Pole=1.f-std::exp(-6.283185307f*Cutoff/SampleRate);
            for(int I=0;I<Frames;++I)
            {
                const bool Live=Take && Cursor>=0 && Cursor<Length;
                const float Floor=Live && Level>.02f ? .28f : 1.f;
                Duck+=(Floor-Duck)*(Floor<1.f ? .0018f : .00012f);
                if(Floor==1.f && Duck>.9997f) Duck=1.f;
                Side+=.001f*(Target-Side);
                ReadGain+=.0025f*((Live ? Level : 0.f)-ReadGain);
                float X=0.f;
                if(Live)
                {
                    const float Spoken=Take[Cursor]*(1.f/32768.f);
                    X=.21f*(Spoken+Mic.Room(int(Key&127u),Cursor,Length,Spoken));
                    ++Cursor;
                }
                Low+=Pole*(X-Low);
                if(!Live && std::abs(Low)<1.e-12f) Low=0.f;
                Previous=Low*ReadGain;
                if(Release>0) Previous+=Tail*(float(--Release)/192.f);
                Output[2*I]=Output[2*I]*Duck+Previous*std::sqrt(1.f-Side);
                Output[2*I+1]=Output[2*I+1]*Duck+Previous*std::sqrt(1.f+Side);
            }
        }
    };

    // Mixer-owned state for the two-note station ident and the single
    // forecast key. Observe one bulletin at a time, never queue missed news.
    class FNewsChime
    {
        static constexpr int Length=SampleRate*9/10;
        static constexpr int Settle=SampleRate/10;
        int LastSlot=-1, LastWeather=-1, Age=Length, Cooldown=0;
        bool Opening=false, WasTuned=false, Cancelled=false;
        float Volume=0.f;

        static float Key(float Seconds,float Hz)
        {
            if (Seconds<=0.f || Seconds>=.60f) return 0.f;
            const float Tail=1.f-Seconds/.60f;
            const float Phase=6.28318530718f*Hz*Seconds;
            const float Attack=Seconds<.0125f ? Seconds*80.f : 1.f;
            return Attack*Tail*Tail*(std::sin(Phase)+.19f*Tail*std::sin(2.01f*Phase));
        }
    public:
        void Add(float* Output,int Frames,bool Tuned,float Level,int Slot,int Weather,bool Forecast)
        {
            const bool Entering=Tuned && !WasTuned;
            const bool NewForecast=Tuned && Slot!=LastSlot && Forecast && Weather!=LastWeather;
            if (Tuned && (Entering || (Forecast && Slot!=LastSlot))) LastWeather=Weather;
            if (Tuned) LastSlot=Slot;
            WasTuned=Tuned;
            if (!Tuned || !(Level>0.f)) Cancelled=true;
            else if ((Entering || NewForecast) && Cooldown==0 && (Age>=Length || Age<Settle))
            {
                Opening=Entering;
                Cancelled=false;
                Volume=0.f;
                Age=0;
            }
            // Skip channel surfing and muted announcements. A heard chime
            // gets eight seconds of quiet even if the player tunes back.
            Cooldown=Cooldown>Frames ? Cooldown-Frames : 0;
            if (Cancelled && Age<=Settle) Age=Length;
            for (int I=0; I<Frames && Age<Length; ++I,++Age)
            {
                if (Age==Settle) Cooldown=Frames-I<8*SampleRate ? 8*SampleRate-(Frames-I) : 0;
                Volume+=((Cancelled ? 0.f : Level)-Volume)*.008f;
                if (Cancelled && Volume<.00001f) { Age=Length; break; }
                if (Age<Settle) continue;
                const float T=float(Age-Settle)/SampleRate;
                const float Signal=Opening ? .022f*(Key(T,293.665f)+.75f*Key(T-.186f,440.f))
                                           : .013f*Key(T,369.994f);
                Output[2*I]+=Signal*Volume;
                Output[2*I+1]+=Signal*Volume;
            }
        }
    };
}
