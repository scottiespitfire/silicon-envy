#pragma once

#include <cmath>
#include <cstdio>

namespace Vectra::AfterHours
{
    // Pocket Kingdoms. Towns spread along shared edges. The opponent gets
    // the same frontier as a human player and only sees the current map.
    struct FKingdoms
    {
        static constexpr int Columns=7, Rows=5, Tiles=Columns*Rows, Rounds=12;
        static constexpr int Blue=1, Red=2;
        static constexpr int Gem[Tiles]={
            2,3,1,4,1,3,2,
            1,2,3,1,3,2,1,
            0,1,2,4,2,1,0,
            2,3,1,2,1,3,2,
            3,1,2,4,2,1,3
        };
        int Score=0, Rival=0, Round=1, Cursor=15, Reply=-1, Recent=-1;
        int Owner[Tiles]{};
        float Time=0.f, Think=0.f, Raised=0.f, Denied=0.f;
        bool Over=false;

        FKingdoms() { Owner[14]=Blue; Owner[20]=Red; }

        static bool Adjacent(int A, int B)
        {
            if (A/Columns==B/Columns) return A==B+1 || B==A+1;
            return A==B+Columns || B==A+Columns;
        }

        bool CanClaim(int At, int Side) const
        {
            if (At<0 || At>=Tiles || Owner[At]) return false;
            return (At%Columns>0 && Owner[At-1]==Side) ||
                   (At%Columns<Columns-1 && Owner[At+1]==Side) ||
                   (At>=Columns && Owner[At-Columns]==Side) ||
                   (At<Tiles-Columns && Owner[At+Columns]==Side);
        }

        int Choice(int Side) const
        {
            int Best=-1, Highest=-1;
            for (int I=0;I<Tiles;++I)
            {
                if (!CanClaim(I,Side)) continue;
                // Prefer contested gems and positions opening a valuable
                // next move. The AI commits before displaying its marker.
                int Potential=0;
                for (int J=0; J<Tiles; ++J)
                    if (!Owner[J] && Adjacent(I,J) && Gem[J]>Potential) Potential=Gem[J];
                const int Value=Gem[I]*6 + (CanClaim(I,3-Side) ? 5 : 0) + Potential*2;
                if (Value>Highest) { Highest=Value; Best=I; }
            }
            return Best;
        }

        void Claim(int At, int Side)
        {
            Owner[At]=Side;
            (Side==Blue ? Score : Rival)+=Gem[At];
            Recent=At;
            Raised=.36f;
        }

        void Tick(float Seconds, int /*Held*/, int Pressed)
        {
            if (Over || !(Seconds>0.f)) return;
            Time=std::fmod(Time+Seconds,120.f);
            if (Raised>0.f) Raised-=Seconds;
            if (Denied>0.f) Denied-=Seconds;
            if (Think>0.f)
            {
                Think-=Seconds;
                if (Think>0.f) return;
                if (Reply>=0) Claim(Reply,Red);
                Reply=-1;
                // Keep the cursor near the human's last move rather than
                // choosing the strongest next turn on the player's behalf.
                int Next=-1, Nearest=Tiles;
                for (int I=0;I<Tiles;++I)
                {
                    if (!CanClaim(I,Blue)) continue;
                    const int DX=I%Columns-Cursor%Columns, DY=I/Columns-Cursor/Columns;
                    const int Distance=(DX<0 ? -DX : DX)+(DY<0 ? -DY : DY);
                    if (Distance<Nearest) { Nearest=Distance; Next=I; }
                }
                if (Round==Rounds || (Next<0 && Choice(Red)<0)) { Over=true; return; }
                ++Round;
                if (Next>=0) Cursor=Next;
                return;
            }
            if ((Pressed&1) && Cursor%Columns>0) --Cursor;
            if ((Pressed&2) && Cursor%Columns<Columns-1) ++Cursor;
            if ((Pressed&4) && Cursor>=Columns) Cursor-=Columns;
            if ((Pressed&8) && Cursor<Tiles-Columns) Cursor+=Columns;
            if (Choice(Blue)>=0)
            {
                if (!(Pressed&16)) return;
                if (!CanClaim(Cursor,Blue)) { Denied=.7f; return; }
                Claim(Cursor,Blue);
                Denied=0.f;
            }
            Reply=Choice(Red);
            Think=.61f;
        }

        template<class T>
        void Draw(T& P) const
        {
            constexpr unsigned Sky=0x275070, Ink=0x13273B, Gold=0xFFD870;
            P.Rect(0,0,960,540,Sky);
            P.Rect(0,0,960,66,Ink);
            P.Rect(0,466,960,74,Ink);
            for (int I=0;I<52;++I)
            {
                const float X=std::fmod(float(I*179)+Time*9.f,928.f);
                P.Rect(X,72.f+float((I*47)%381),8.f+float((I*53)%21),3,0x387891);
            }
            char Status[48]{};
            std::snprintf(Status,sizeof(Status),"YOU   %02d",Score);
            P.Label(46,17,28,Status,0x95EDFF);
            std::snprintf(Status,sizeof(Status),"ROUND  %02d / %d",Round,Rounds);
            P.Label(356,18,25,Status,0xFFEDC1);
            std::snprintf(Status,sizeof(Status),"RED   %02d",Rival);
            P.Label(742,17,28,Status,0xFFA787);
            for (int I=0;I<Tiles;++I)
            {
                const float X=79.f+115.f*float(I%Columns), Y=78.f+76.f*float(I/Columns);
                const bool Reach=Think<=0.f && !Over && CanClaim(I,Blue);
                const bool Aim=!Over && (Think>0.f ? I==Reply : I==Cursor);
                const unsigned Tint=Owner[I]==Blue ? 0x287493 : Owner[I]==Red ? 0xA84B47 :
                    (Reach ? 0x8BCD85 : ((I%2) ? 0x447762 : 0x4E846C));
                P.Rect(X,Y+6,111,70,0x182C3F);
                P.Rect(X,Y,111,70,Tint);
                P.Rect(X,Y,111,4,Owner[I] ? (Owner[I]==Blue ? 0x8BDEFA : 0xFFAB8A) :
                    (Reach ? 0xD2FF9E : 0x72A67E));
                if (Owner[I])
                {
                    const bool Home=!Gem[I];
                    const float Base=Y+52, CX=X+54, Top=Y+29-(Home ? 5.f : 0.f)+
                        (Recent==I && Raised>0.f ? Raised*22.f : 0.f);
                    P.Rect(CX-27,Base,54,5,0x23344B);
                    P.Rect(CX-16,Top+6,32,Base-Top-6,0xD3BB91);
                    P.Rect(CX-5,Base-10,10,10,Ink);
                    for (int K=-1;K<=1;K+=2)
                    {
                        const float TX=CX+17.f*float(K);
                        P.Rect(TX-6,Top,12,Base-Top,0xF9E3AF);
                        P.Rect(TX+1,Top,5,Base-Top,0xDDC091);
                        P.Rect(TX-2,Top+3,4,6,Ink);
                        P.Tri(TX-9,Top,TX,Top-10,TX+9,Top,0x26394B);
                    }
                    P.Rect(CX-1,Top-16,2,22,Ink);
                    const float Wave=std::sin(Time*4.f+float(I)) * 2.f;
                    if (Owner[I]==Blue) P.Tri(CX+1,Top-16,CX+20,Top-12+Wave,CX+1,Top-6,0x98F7FF);
                    else P.Rect(CX+1,Top-16,14,9+Wave,0xFFBE93);
                }
                else
                {
                    for (int K=0;K<2;++K)
                    {
                        const float TX=X+19.f+72.f*float(K), TY=Y+43.f+float((I+K)%3)*6.f;
                        P.Rect(TX-2,TY-10,4,12,0x483424);
                        P.Tri(TX-10,TY-5,TX,TY-26,TX+10,TY-5,0x204D45);
                        P.Tri(TX-8,TY-13,TX,TY-32,TX+8,TY-13,0x2D6651);
                    }
                    for (int J=0;J<Gem[I];++J)
                    {
                        const float GX=X+55.f+float(J*2-Gem[I]+1)*7.f;
                        const float GY=Y+34.f+(Reach ? 2.f*std::sin(Time*4.f+float(J)) : 0.f);
                        P.Tri(GX-6,GY,GX,GY-10,GX+6,GY,0xFFF2AA);
                        P.Tri(GX-6,GY,GX,GY+10,GX+6,GY,0xE39235);
                    }
                    if (Reach) P.Rect(X+36,Y+56,38,4,0x254A44);
                }
                if (Aim)
                {
                    const unsigned Border=Think>0.f ? 0xFF9976 : Denied>0.f ? 0xFF652C : 0xFFFFE9;
                    P.Rect(X,Y,111,5,Border);
                    P.Rect(X,Y+65,111,5,Border);
                    P.Rect(X,Y,5,70,Border);
                    P.Rect(X+106,Y,5,70,Border);
                }
            }
            const char* Hint=Over ? (Score>Rival ? "Victory! Your banners rule the islands." :
                Score==Rival ? "A draw. The crowns share the islands." : "Red wins the islands.") :
                Think>0.f ? (Reply<0 ? "Red has no moves." : "Red is raising a banner...") :
                Denied>0.f ? "Choose an underlined tile beside your kingdom." :
                "Claim underlined land. Each gem is one point.";
            P.Label(76,486,26,Hint,Gold);
        }
    };

    // Orbital Defense. The pilot and station share a shield. Waiting between
    // bursts charges a lance that crosses the entire screen in one frame.
    struct FOrbital
    {
        struct FDrone
        {
            float X=0.f, Y=0.f, Origin=0.f, Age=0.f, Reload=0.f;
            int Kind=0, Hull=0;
        };
        struct FBolt { float X=0.f, Y=0.f, VX=0.f, VY=0.f; };
        struct FFlare { float X=0.f, Y=0.f, Life=0.f; };
        FDrone Drones[16]{};
        FBolt Bolts[48]{};
        FFlare Sparks[12]{};
        int Score=0, Wave=1, Shield=6, Sent=0, Chain=0;
        float X=480.f, Y=425.f, Time=0.f, Spawn=.4f, Cooldown=0.f, Charge=1.f;
        float Flash=0.f, Beam=0.f, RayX=0.f, RayY=0.f;
        bool Over=false;
        static constexpr int FinalWave=6;

        int Total() const { return 5+Wave; }

        void Hit(FDrone& D, int Damage)
        {
            D.Hull-=Damage;
            if (D.Hull>0) return;
            for (auto& F:Sparks) if (F.Life<=0.f) { F={D.X,D.Y,.34f}; break; }
            if (Chain<5) ++Chain;
            Score+=100*(1+D.Kind)+25*(Chain-1);
        }

        void DamageShield()
        {
            if (Flash>0.f) return;
            --Shield;
            Flash=.72f;
            Chain=0;
            if (Shield==0) Over=true;
        }

        void Shoot(float PX,float PY,float VX,float VY)
        {
            for (auto& B:Bolts) if (B.VY==0.f) { B={PX,PY,VX,VY}; return; }
        }

        void Launch(FDrone& D)
        {
            static constexpr int Lanes[]={4,2,6,1,7,3,5,0,8,2,6};
            static constexpr int Fleet[][6]={
                {0,0,0,0,0,0},{1,0,1,1,0,1},{2,0,1,0,2,1},
                {1,1,2,1,2,0},{2,1,2,0,2,1},{2,2,1,1,2,2}
            };
            D={};
            D.X=D.Origin=104.f+94.f*float(Lanes[(Sent+(Wave-1)*3)%11]);
            D.Y=64.f;
            D.Kind=Fleet[Wave-1][Sent%6];
            D.Hull=D.Kind==2 ? 3 : 1;
            D.Reload=1.4f;
            ++Sent;
            Spawn=.96f-.055f*float(Wave);
        }

        void Tick(float Seconds, int Held, int Pressed)
        {
            if (Over || !(Seconds>0.f)) return;
            Time+=Seconds;
            Spawn-=Seconds;
            if (Cooldown>0.f) Cooldown-=Seconds;
            if (Flash>0.f) Flash-=Seconds;
            if (Beam>0.f) Beam-=Seconds;
            for (auto& F:Sparks) if (F.Life>0.f) F.Life-=Seconds;
            const int Keys=Held|Pressed;
            const int DX=((Keys&2)!=0)-((Keys&1)!=0), DY=((Keys&8)!=0)-((Keys&4)!=0);
            const float Step=(DX && DY ? 323.f : 456.f)*Seconds;
            X+=float(DX)*Step;
            Y+=float(DY)*Step;
            X=X<30.f ? 30.f : X>930.f ? 930.f : X;
            Y=Y<265.f ? 265.f : Y>455.f ? 455.f : Y;

            if (Sent<Total() && Spawn<=0.f)
                for (auto& D:Drones) if (D.Hull<=0) { Launch(D); break; }
            if ((Keys&16)==0)
            {
                Charge+=Seconds*1.25f;
                if (Charge>1.f) Charge=1.f;
            }
            else if (Cooldown<=0.f)
            {
                if (Charge>=1.f)
                {
                    RayX=X;
                    RayY=Y-16.f;
                    Beam=.14f;
                    for (auto& D:Drones)
                        if (D.Hull>0 && D.Y<=Y && std::fabs(D.X-X)<35.f) Hit(D,3);
                    for (auto& B:Bolts)
                        if (B.VY>0.f && B.Y<=Y && std::fabs(B.X-X)<35.f) B.VY=0.f;
                }
                else Shoot(X,Y-15.f,0.f,-685.f);
                Cooldown=.135f;
                Charge=0.f;
            }

            for (auto& D:Drones) if (D.Hull>0)
            {
                D.Age+=Seconds;
                const float Speed=D.Kind==1 ? 91.f : D.Kind==2 ? 49.f : 66.f;
                D.Y+=Seconds*(Speed+float(Wave)*6.f);
                D.X=D.Origin+(D.Kind==1 ? 64.f*std::sin(D.Age*3.5f) : 26.f*std::sin(D.Age*1.8f));
                if (D.Kind==2 && D.Y<Y-65.f)
                {
                    D.Reload-=Seconds;
                    if (D.Reload<=0.f)
                    {
                        const float Aim=X-D.X, Depth=Y-D.Y;
                        const float Scale=205.f/std::sqrt(Aim*Aim+Depth*Depth);
                        Shoot(D.X,D.Y+11.f,Aim*Scale,Depth*Scale);
                        D.Reload=1.8f;
                    }
                }
                if (D.Y>=477.f || (std::fabs(D.X-X)<26.f && std::fabs(D.Y-Y)<23.f))
                {
                    D.Hull=0;
                    DamageShield();
                    if (Over) return;
                }
            }
            for (auto& B:Bolts) if (B.VY!=0.f)
            {
                B.X+=B.VX*Seconds;
                B.Y+=B.VY*Seconds;
                if (B.X<6.f || B.X>954.f || B.Y<43.f || B.Y>480.f) { B.VY=0.f; continue; }
                if (B.VY>0.f)
                {
                    if (std::fabs(B.X-X)<15.f && std::fabs(B.Y-Y)<16.f)
                    {
                        B.VY=0.f;
                        DamageShield();
                        if (Over) return;
                    }
                }
                else for (auto& D:Drones)
                {
                    if (D.Hull<=0 || std::fabs(D.X-B.X)>20.f || std::fabs(D.Y-B.Y)>15.f) continue;
                    Hit(D,1);
                    B.VY=0.f;
                    break;
                }
            }
            if (Sent==Total())
            {
                for (const auto& D:Drones) if (D.Hull>0) return;
                Score+=Shield*75;
                if (Wave==FinalWave) { Over=true; return; }
                ++Wave;
                if (Shield<6) ++Shield;
                for (auto& B:Bolts) B.VY=0.f;
                Sent=0;
                Spawn=1.8f;
            }
        }

        template<class T>
        void Draw(T& P) const
        {
            constexpr unsigned Ink=0x100D30, Ice=0xA7F8FF, Flare=0xFFBB65;
            P.Rect(0,0,960,540,Ink);
            P.Disc(687,244,198,198,0x2D1B51);
            P.Disc(687,244,187,187,0x573273);
            P.Disc(665,260,171,171,0x2F2153);
            P.Line(437,342,937,146,6,0x754883);
            P.Line(457,344,917,163,2,0xBE7296);
            P.Disc(448,159,26,26,0x85516F);
            P.Disc(441,164,20,20,0x41274D);
            for (int I=0;I<104;++I)
            {
                const float PY=49.f+std::fmod(float((I*59)%424)+Time*(14.f+float(I%4)*15.f),424.f);
                P.Rect(3.f+float((I*293)%950),PY,I%4 ? 2.f : 3.f,I%4 ? 2.f : 5.f,I%4 ? 0x6F6DA3 : 0xDAB1CB);
            }
            for (const auto& D:Drones) if (D.Hull>0)
            {
                const unsigned Tint=D.Kind==2 ? Flare : D.Kind==1 ? 0xCF91FF : 0xFF6F7D;
                const float A=D.X,B=D.Y;
                const float Span=D.Kind==1 ? 19.f : D.Kind==2 ? 24.f : 15.f;
                if (D.Kind==2) P.Rect(A-20,B-11,40,21,0x924043);
                for (float Side=-1.f; Side<=1.f; Side+=2.f)
                {
                    P.Tri(A+Side*Span,B-9,A+Side*16,B+14,A+Side*4,B+2,Tint);
                    P.Tri(A+Side*Span,B-9,A+Side*5,B-5,A,B+11,0x9D486E);
                }
                P.Tri(A-11,B-7,A,B+17,A+11,B-7,Tint);
                P.Rect(A-8,B-5,16,7,Ink);
                P.Rect(A-4,B-4,8,4,0xFFF1D0);
                if (D.Kind==2) for (int I=0;I<D.Hull;++I)
                    P.Rect(A-13.f+10.f*float(I),B-17,8,4,Tint);
            }
            for (const auto& B:Bolts)
            {
                if (B.VY<0.f) { P.Rect(B.X-4,B.Y,8,16,0x2086A3); P.Rect(B.X-2,B.Y,4,13,Ice); }
                if (B.VY>0.f) { P.Disc(B.X,B.Y,6,6,0xFF695A); P.Disc(B.X,B.Y,3,3,0xFFF4B3); }
            }
            for (const auto& F:Sparks) if (F.Life>0.f)
            {
                const float Distance=(.34f-F.Life)*76.f;
                for (int I=0;I<7;++I)
                {
                    const float A=.898f*float(I);
                    const float PX=F.X+std::cos(A)*Distance, PY=F.Y+std::sin(A)*Distance;
                    P.Rect(PX,PY,F.Life*19.f,F.Life*19.f,I%2 ? Flare : Ice);
                }
            }
            if (Beam>0.f)
            {
                P.Rect(RayX-Beam*150.f,44,Beam*300.f,RayY-44,0x166E97);
                P.Rect(RayX-Beam*36.f,44,Beam*72.f,RayY-44,0xC7FDFF);
            }
            const float Jet=21.f+4.f*std::sin(Time*38.f);
            if (Flash>0.f) P.Disc(X,Y,28,25,0x72365B);
            P.Tri(X-7,Y+8,X,Y+Jet,X+7,Y+8,0x36CEF7);
            P.Tri(X-23,Y+15,X,Y-12,X+23,Y+15,0x47AECF);
            P.Tri(X-10,Y+13,X,Y-22,X+10,Y+13,0xDBF7F7);
            P.Tri(X-5,Y+5,X,Y-9,X+5,Y+5,0x173655);
            if (Charge>=1.f) P.Disc(X,Y-24,5,5,Ice);
            P.Rect(0,0,960,44,0x161335);
            char Info[48]{};
            std::snprintf(Info,sizeof(Info),"WAVE %02d / %d",Wave,FinalWave);
            P.Label(26,10,22,Info,0xFAF2EF);
            P.Label(367,10,22,"SHIELD",0xFAF2EF);
            for (int I=0;I<6;++I)
                P.Rect(476.f+25.f*float(I),14,21,16,I>=Shield ? 0x4B4361 : Shield<3 ? 0xFF8364 : 0x6BE8CC);
            std::snprintf(Info,sizeof(Info),"CHAIN  x%d",Chain);
            P.Label(768,10,22,Info,Flare);
            P.Rect(0,488,960,52,0x161335);
            P.Rect(0,482,960,6,Flash>0.f ? 0xFF8364 : 0x358DA4);
            P.Label(26,500,23,Charge>=1.f ? "READY" : "LANCE",Ice);
            P.Rect(126,506,234,12,0x484666);
            if (Charge>0.f) P.Rect(126,506,234.f*Charge,12,0x69E7ED);
            const char* Status=Over ? (Shield ? "Station secured" : "Shields breached") :
                (Sent==0 && Spawn>.48f ? "Sector clear" : "Release fire to charge your lance");
            P.Label(409,500,22,Status,0xF6E1CB);
        }
    };
}
