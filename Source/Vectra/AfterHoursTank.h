#pragma once

#include "AfterHoursReef.h"
#include <cstdio>

namespace Vectra::AfterHours
{
    // A small planted display, shared by the editor and the physical screen.
    // Only Layout describes the contents. A lifted ornament, cursor, undo
    // stack or sprinkle of food never changes the display in another room.
    struct FTank
    {
        static constexpr int Columns=9,Rows=3,Cells=Columns*Rows;
        static constexpr int Species=4,Tools=12;
        enum EItem { Empty, Kelp, Rock, Wood, Coral };
        enum ETool { PlantTool,RockTool,WoodTool,CoralTool,MoveTool,EraseTool,
                     FishTool,LightTool,BedTool,FilterTool,UndoTool,WatchTool };
        enum class EMode { Watch, Palette, Arrange, Stock };
        struct FLayout
        {
            int Bed[Cells]={Kelp,Rock,Wood,Empty,Empty,Empty,Rock,Kelp,Kelp,
                            Empty,Coral,Empty,Empty,Empty,Wood,Empty,Coral,Empty,
                            Rock,Kelp,Empty,Empty,Empty,Empty,Kelp,Empty,Rock};
            int Fish[Species]={1,1,7,5};
            int Light=0,Floor=0,Flow=1;
            bool operator==(const FLayout&) const = default;
        };
        FLayout Layout{};
        int Score=0;
        bool Over=false;
        EMode Mode=EMode::Watch;
        int Tool=PlantTool,Cursor=13,Picked=-1,Kind=0;
        float Seconds=0.f,Feeder=480.f,FoodX=480.f,FoodAge=8.f,Marker=0.f;
        int Changes=0;

        static constexpr int Capacity(int I) { return I<2 ? 2 : 9; }
        static const char* Item(int Id)
        {
            constexpr const char* Names[]={"sand","kelp","stone","driftwood","coral"};
            return Names[Id];
        }

        void Tick(float Delta,int Held,int Pressed)
        {
            if(!(Delta>0.f) || !std::isfinite(Delta)) return;
            Seconds=std::fmod(Seconds+Delta,24.f);
            if(FoodAge<8.f) FoodAge+=Delta;
            if(Marker>0) Marker-=Delta;
            if(Notice>0) Notice-=Delta;
            const bool Tap=(Pressed&16)!=0;
            const int DX=((Pressed>>1)&1)-(Pressed&1);
            const int DY=((Pressed>>3)&1)-((Pressed>>2)&1);
            if(Mode==EMode::Watch)
            {
                const int Slide=((Held>>1)&1)-(Held&1);
                if(DX || Slide)
                {
                    Feeder+=float(DX)*32.f+float(Slide)*Delta*285.f;
                    Feeder=Feeder<150.f ? 150.f : Feeder>810.f ? 810.f : Feeder;
                    Marker=1.6f;
                }
                if(DY>0 && FoodAge>=5.f) { FoodX=Feeder; FoodAge=0.f; }
                if(DY<0) Cycle(Layout.Light,4);
                if(Tap)
                {
                    Mode=EMode::Palette;
                    if(Tool==WatchTool) Tool=PlantTool;
                    Notice=Marker=0.f;
                }
                return;
            }
            if(DX || DY || Tap) Notice=0.f;
            if(Mode==EMode::Stock)
            {
                Kind=(Kind+Species+DX)%Species;
                if(Tap) { Mode=EMode::Palette; return; }
                if(DY)
                {
                    int& Count=Layout.Fish[Kind];
                    if(Count-DY<0) Tell("Already empty");
                    else if(Count-DY>Capacity(Kind)) Tell("School full");
                    else { Remember(); Count-=DY; }
                }
                return;
            }
            if(Mode==EMode::Palette)
            {
                Tool=(Tool+Tools+DX)%Tools;
                if(!Tap && !DY) return;
                if(Tool<=EraseTool)
                {
                    Mode=EMode::Arrange;
                    if(DY) Cursor=Cursor%Columns+(DY<0 ? Cells-Columns : 0);
                }
                else if(Tool==FishTool) Mode=EMode::Stock;
                else if(Tool==LightTool) Cycle(Layout.Light,4,DY);
                else if(Tool==BedTool) Cycle(Layout.Floor,3,DY);
                else if(Tool==FilterTool) Cycle(Layout.Flow,3,DY);
                else if(Tool==UndoTool)
                {
                    if(!Changes) Tell("Nothing to undo");
                    else
                    {
                        Head=(Head+HistoryLength-1)%HistoryLength;
                        Layout=History[Head];
                        --Changes;
                        Tell("Undone");
                    }
                }
                else if(Tap) Mode=EMode::Watch;
                return;
            }
            const int Row=Cursor/Columns+DY;
            if(Row<0 || Row>=Rows)
            {
                // Back to the tools. Picking up an ornament is a preview.
                Picked=-1;
                Mode=EMode::Palette;
                return;
            }
            Cursor=Row*Columns+(Cursor%Columns+Columns+DX)%Columns;
            if(!Tap) return;
            auto& Cell=Layout.Bed[Cursor];
            if(Tool==MoveTool)
            {
                if(Picked<0)
                {
                    if(Cell==Empty) Tell("Choose a planted spot");
                    else Picked=Cursor;
                }
                else
                {
                    if(Layout.Bed[Picked]!=Cell)
                    {
                        Remember();
                        const int Temp=Layout.Bed[Picked];
                        Layout.Bed[Picked]=Cell;
                        Cell=Temp;
                    }
                    Picked=-1;
                }
                return;
            }
            const int What=Tool==EraseTool ? Empty : Tool+1;
            if(Cell!=What) { Remember(); Cell=What; }
            else Tell(What==Empty ? "Already empty" : "Already planted");
        }

        // This entry point does not require Label. Draw it at the apartment
        // clock, independent of pauses, editing, shelf focus or menu previews.
        template<class T> void DrawWater(T& P,float Time) const
        {
            Scene(P,Time,false);
        }
        template<class T> void Draw(T& P) const
        {
            Scene(P,Seconds,true);
            if(Mode!=EMode::Watch) Controls(P);
        }

    private:
        static constexpr int HistoryLength=12;
        FLayout History[HistoryLength]{};
        int Head=0;
        const char* Message="";
        float Notice=0.f;
        void Tell(const char* Text) { Message=Text; Notice=1.25f; }
        void Remember()
        {
            History[Head]=Layout;
            Head=(Head+1)%HistoryLength;
            if(Changes<HistoryLength) ++Changes;
        }
        void Cycle(int& Value,int Count,int Direction=1)
        {
            Remember();
            Value=(Value+Count+(Direction<0 ? -1 : 1))%Count;
        }
        static float Ease(float V)
        {
            return V<=0.f ? 0.f : V>=1.f ? 1.f : V*V*(3.f-2.f*V);
        }
        static float CellX(int I) { return 80.f+float(I%Columns)*100.f; }
        static float CellY(int I) { return 336.f+float(I/Columns)*55.f; }

        template<class T>
        void Scape(T& P,int I,int Id,float A) const
        {
            if(!Id) return;
            const float X=CellX(I),Y=CellY(I);
            const float S=.76f+.1f*float(I/Columns)+.05f*std::cos(float(I));
            const float Phase=3*A+float(I)*1.63f;
            const float W=std::sin(Phase)*float(Layout.Flow+1);
            const unsigned Shadow=Layout.Floor==0 ? 0x507074 : Layout.Floor==1 ? 0x192b44 : 0x9c6465;
            P.Tri(X-42*S,Y,X+38*S,Y-6,X+44*S,Y+3,Shadow);
            P.Tri(X-42*S,Y,X+44*S,Y+3,X-18*S,Y+6,Shadow);
            if(Id==Kelp)
            {
                // A tall blade and two younger shoots share the same root.
                ReefArt::Grass(P,X,Y,S*(130+31*std::sin(float(I))),W*4,Phase,true);
                for(int J=-1;J<=1;J+=2)
                {
                    const float D=float(J);
                    const float Tip=X+D*33*S+W*4;
                    P.Tri(X,Y,X+15*D,Y-66*S,Tip,Y-94*S,0x29a291);
                    P.Tri(X,Y,X+31*D,Y-39*S,Tip,Y-94*S,0x176a74);
                    P.Line(X,Y,Tip,Y-94*S,2,0x94d176);
                }
            }
            else if(Id==Rock)
            {
                const float H=S*(56+15*std::cos(float(I)*3));
                P.Tri(X-46*S,Y,X-21*S,Y-H,X+3,Y-6,0x4c7181);
                P.Tri(X-21*S,Y-H,X+26*S,Y-H*.72f,X+3,Y-6,0x2b5168);
                P.Tri(X-21*S,Y-H,X+26*S,Y-H*.72f,X-13*S,Y-H*.65f,0x91a699);
                P.Tri(X+3,Y-6,X+26*S,Y-H*.72f,X+44*S,Y,0x18394d);
                P.Tri(X-46*S,Y,X+3,Y-6,X+44*S,Y,0x1f415a);
                P.Tri(X+5,Y+2,X+28,Y-19,X+47,Y+2,0x456376);
                P.Tri(X+5,Y+2,X+28,Y-19,X+21,Y-3,0x7a9094);
                P.Line(X-21*S,Y-H,X+26*S,Y-H*.72f,3,0x63a78d);
            }
            else if(Id==Wood)
            {
                const float D=I%2 ? S : -S;
                P.Tri(X-43*D,Y,X+42*D,Y,X+4*D,Y-45*S,0x673e42);
                P.Tri(X-36*D,Y,X+4*D,Y-45*S,X+34*D,Y-11*S,0x965b48);
                P.Tri(X-35*D,Y,X+5*D,Y-28*S,X+38*D,Y-136*S,0x9a573c);
                P.Tri(X-31*D,Y,X+5*D,Y-28*S,X+38*D,Y-136*S,0x623e41);
                P.Tri(X+5*D,Y-72*S,X-36*D,Y-105*S,X+1*D,Y-45*S,0x995b3c);
                P.Tri(X-21*D,Y-86*S,X-19*D,Y-130*S,X-11*D,Y-74*S,0xa06944);
                P.Tri(X-6*D,Y-18*S,X+47*D,Y-70*S,X+13*D,Y-22*S,0x9e644e);
                P.Line(X-30*D,Y-6,X+36*D,Y-130*S,2,0xc58757);
                P.Line(X-25*D,Y-95*S,X+1*D,Y-71*S,3,0xb89252);
                P.Line(X-23*D,Y-10,X-1*D,Y-32*S,4,0x4e7f55);
            }
            else
            {
                // Branching staghorn corals, sized to stay within a planting cell.
                for(int J=-2;J<=2;++J)
                {
                    const float F=float(J),U=X+F*17*S;
                    const float V=Y-(76-7*F*F+12*std::cos(F+float(I)))*S;
                    P.Line(X,Y,U,Y-34*S,9*S,0xcb4961);
                    P.Line(U,Y-34*S,U+W,V,7*S,0xf26c62);
                    P.Line(U+W,V,U+W-8,V-14*S,5*S,0xff916f);
                    P.Line(U+W,V,U+W+7,V-17*S,5*S,0xffbe80);
                }
            }
        }

        template<class T>
        void Swim(T& P,float A,bool Live) const
        {
            const float Age=Live ? FoodAge : 8.f;
            const float Drift=Age<6.f ? Age : 6.f;
            const float Surface=45+34*Drift;
            for(int Group=0;Group<Species;++Group)
            for(int I=0;I<Layout.Fish[Group];++I)
            {
                const float N=float(I),G=float(Group);
                const bool Big=Group<2;
                const float Phase=Big ? A+G*2.43f+N*1.03f-.44f : 2*A+G*1.49f+N*.109f;
                const float FreeX=Big ? 480+321*std::sin(Phase) :
                    480+336*std::sin(Phase)+27*std::sin(N*31);
                const float FreeY=Big ? 213+53*std::sin(2*Phase)+34*G+26*N :
                    120+35*(G-2)+47*std::sin(2*Phase)+26*std::sin(N*4.7f);
                const float Delay=.22f*G+.047f*N;
                const float Pull=Ease((Age-Delay)/2.32f)*(1-Ease((Age-2.95f-Delay)/2.07f));
                const float FeedX=FoodX+(Big ? (G==0 ? -63 : 63)+10*N :
                    (G==2 ? -31.f : 31.f)+42*std::sin(N*2.36f+Phase*.3f));
                const float FeedY=Surface+(Big ? 31+69*N+20*G : -26+10*(G-2)+33*std::cos(N*2.08f+A));
                const float X=FreeX+(FeedX-FreeX)*Pull;
                const float Y=FreeY+(FeedY-FreeY)*Pull;
                const float Seeking=Ease((Age-Delay)*2)*(1-Ease((Age-3.45f-Delay)*1.6f));
                const float Direction=std::cos(Phase)*(1-Seeking)+Seeking*(FoodX-FreeX>0 ? 1.f : -1.f);
                if(Big)
                {
                    ReefArt::Butterfly(P,X,Y,1.03f-.16f*N,Direction,A*26+G+N,Group==0);
                    continue;
                }
                const float D=Direction/std::sqrt(.11f+Direction*Direction);
                const float Flick=25+3*std::sin(36*A+N);
                const unsigned Tint=Group==2 ? 0x4dc8e8 : 0xff855f;
                P.Tri(X-D*8,Y,X-D*Flick,Y-7,X-D*Flick,Y+7,Tint);
                P.Tri(X-D*15,Y,X+D*3,Y-7,X+D*16,Y,Tint);
                P.Tri(X-D*15,Y,X+D*2,Y+7,X+D*16,Y,Group==2 ? 0xdbffea : 0xffcb81);
                P.Line(X-D*10,Y,X+D*9,Y-1,2,Group==2 ? 0x6af4f5 : 0xfff1b0);
                P.Rect(X+D*9-1.5f,Y-2,3,3,0x122e47);
            }
            if(Age<4.5f)
            {
                const float Amount=1-Ease((Age-3.f)/1.5f);
                for(int I=0;I<8;++I)
                {
                    const float N=float(I),X=FoodX+std::sin(N*8+Drift)*34,Y=Surface+17*std::sin(N*3);
                    P.Rect(X,Y,6*Amount+.2f,4*Amount+.2f,0xffca6a);
                }
            }
            if(Live && Marker>0.f && Mode==EMode::Watch)
            {
                P.Tri(Feeder-15,13,Feeder+15,13,Feeder,32,0x103545);
                P.Tri(Feeder-10,15,Feeder+10,15,Feeder,28,0xffdc81);
            }
        }

        template<class T>
        void Scene(T& P,float Time,bool Live) const
        {
            Time=std::fmod(Time,24.f);
            const float A=Time*.2617993878f;
            constexpr unsigned Upper[]={0x37cbbf,0xe49884,0x3550a6,0x5fbc95};
            constexpr unsigned Lower[]={0x09385b,0x424370,0x09193e,0x0d474c};
            constexpr unsigned BedTop[]={0x799382,0x324959,0xab7767};
            constexpr unsigned BedFront[]={0xd5bc85,0x4e5669,0xf0af84};
            const int Light=Layout.Light,Floor=Layout.Floor;
            P.Rect(0,0,960,540,Lower[Light]);
            // Underwater caustics use reflected light from this tank's lamp.
            for(int I=0;I<20;++I)
            {
                const float Y=16*float(I);
                const unsigned Color=ReefArt::Blend(Upper[Light],Lower[Light],float(I)/19.f);
                P.Rect(0,Y,960,16,Color);
                const unsigned Sun=ReefArt::Blend(Color,0xb2edff,(1-Y/320.f)*(Light==2 ? .08f : .155f));
                for(int J=0;J<4;++J)
                {
                    const float N=float(J);
                    const float Slope=.25f+.08f*std::sin(A*2+N);
                    const float X=159+221*N-Y*Slope+24*std::sin(N+3*A);
                    const float W=32+21*std::cos(N+2*A)+.18f*Y;
                    const float B=X-16*Slope;
                    P.Tri(X,Y,X+W,Y,B,Y+16,Sun);
                    P.Tri(X+W,Y,B,Y+16,B+W+2.88f,Y+16,Sun);
                }
            }
            for(int I=0;I<25;++I)
            {
                const float U=41+float(I)*36+12*std::sin(float(I)+A);
                const float V=10+float((I*61)%24)+4*std::cos(6*A+U);
                P.Tri(U-25,V,U+5,V-3,U+30,V,ReefArt::Blend(Upper[Light],0xd0effa,.47f));
            }
            for(int I=0;I<14;++I)
                P.Rect(0,316+16*float(I),960,16,ReefArt::Blend(BedTop[Floor],BedFront[Floor],float(I)/13));
            for(int I=0;I<64;++I)
            {
                const float X=17+float((I*277)%920),Y=323+float((I*127)%205);
                P.Tri(X-8,Y,X+2,Y-3,X+12,Y,ReefArt::Blend(BedTop[Floor],BedFront[Floor],I%2 ? .28f : .68f));
            }
            for(int I=0;I<Cells;++I) Scape(P,I,Layout.Bed[I],A);

            // The return at the back of the display ventilates the water.
            P.Rect(914,0,17,293,0x17465d);
            P.Rect(917,0,3,285,0x3f7679);
            P.Rect(887,282,48,25,0x183850);
            for(int I=0;I<5;++I) P.Rect(893+8*float(I),288,3,12,0x33656e);
            for(int I=0;I<5*Layout.Flow;++I)
            {
                const float N=float(I);
                const float Phase=std::fmod(Time*float(2+Layout.Flow)/12.f+N*.331f,1.f);
                const float U=902+15*std::sin(6*A+N)+7*std::sin(N*13);
                const float V=279-265*Phase;
                const float Radius=(2.8f+1.3f*std::cos(N))*std::sin(Phase*3.14159265f);
                if(Radius>.4f)
                {
                    P.Disc(U,V,Radius,Radius,0xb6ecee);
                    P.Disc(U,V+.2f*Radius,.72f*Radius,.72f*Radius,0x4a95ac);
                }
            }
            Swim(P,A,Live);

            // Narrow highlights on the front glass and the supporting rail.
            P.Rect(0,0,960,6,0x102437);
            P.Rect(0,534,960,6,0x102437);
            P.Rect(0,6,6,528,0x18384a);
            P.Rect(954,6,6,528,0x18384a);
            P.Rect(12,14,2,508,0x669caa);
            P.Rect(946,14,2,508,0x608ea0);
            P.Rect(13,14,933,2,ReefArt::Blend(Upper[Light],0xf6fffa,.6f));
        }

        template<class T>
        void Controls(T& P) const
        {
            constexpr unsigned Ink=0x102434,Paper=0xfaffef,Mint=0x7cebc9,Gold=0xffdb85;
            constexpr const char* ToolsText[]={"Kelp","Stone","Wood","Coral","Move","Erase","Fish","Light","Sand","Flow","Undo","Watch"};
            constexpr const char* Lights[]={"Sunny lagoon","Sunset","Moonlight","Mangrove"};
            constexpr const char* Beds[]={"Pale sand","Volcanic gravel","Rose quartz"};
            constexpr const char* Filters[]={"Still water","Gentle flow","Strong current"};
            constexpr const char* Names[]={"Gold butterfly","Blue butterfly","Silver shoal","Ember shoal"};
            P.Rect(0,0,960,60,Ink);
            P.Rect(0,474,960,66,Ink);
            char Caption[96]{};
            if(Mode==EMode::Stock)
            {
                for(int I=0;I<Species;++I)
                {
                    const float X=12+float(I)*236;
                    const unsigned Text=I==Kind ? Ink : Paper;
                    if(I==Kind) P.Rect(X-5,486,232,42,Mint);
                    std::snprintf(Caption,sizeof(Caption),"%s %d",Names[I],Layout.Fish[I]);
                    P.Label(X,494,20,Caption,Text);
                }
                std::snprintf(Caption,sizeof(Caption),"Up add   Down remove    %d / %d    Space done",Layout.Fish[Kind],Capacity(Kind));
            }
            else
            {
                for(int I=0;I<Tools;++I)
                {
                    const float X=float(I)*80;
                    if(I==Tool) P.Rect(X+2,487,76,39,Mode==EMode::Arrange ? Gold : Mint);
                    P.Label(X+8,494,19,ToolsText[I],I==Tool ? Ink : Paper);
                }
                if(Mode==EMode::Arrange)
                {
                    // Render focus above the fish. A marker on the source
                    // remains visible while the destination is being chosen.
                    for(int I=0;I<Cells;++I)
                    {
                        const float X=CellX(I),Y=CellY(I);
                        if(I!=Picked && I!=Cursor)
                        {
                            P.Rect(X-4,Y-2,8,4,Layout.Bed[I] ? Paper : 0x446a70);
                            continue;
                        }
                        const unsigned C=Picked==I ? Gold : Mint;
                        for(int DX=-1;DX<=1;DX+=2)
                        for(int DY=-1;DY<=1;DY+=2)
                        {
                            const float U=X+42*float(DX),V=Y+21*float(DY);
                            P.Line(U,V,U-15*float(DX),V,7,Ink);
                            P.Line(U,V,U,V-11*float(DY),7,Ink);
                            P.Line(U,V,U-15*float(DX),V,4,C);
                            P.Line(U,V,U,V-11*float(DY),4,C);
                        }
                        if(I==Cursor) P.Tri(X-7,Y-7,X+7,Y-7,X,Y+5,C);
                    }
                    const int At=Layout.Bed[Cursor];
                    const char* Verb=Tool==MoveTool ? (Picked<0 ? "Pick up" : Picked==Cursor ? "Put back" : At ? "Swap" : "Place") :
                        Tool==EraseTool ? "Remove" : At ? "Replace" : "Plant";
                    std::snprintf(Caption,sizeof(Caption),"%s   /   %s here     Down past front row for tools",Verb,Item(At));
                }
                else
                {
                    const char* Hint=Tool==LightTool ? Lights[Layout.Light] : Tool==BedTool ? Beds[Layout.Floor] :
                        Tool==FilterTool ? Filters[Layout.Flow] : Tool==FishTool ? "Choose fish" :
                        Tool==MoveTool ? "Move or swap" : Tool==EraseTool ? "Remove one item" :
                        Tool==WatchTool ? "Hide tools" : Tool==UndoTool ? "Undo last edit" : "Place on the bed";
                    std::snprintf(Caption,sizeof(Caption),"Left / right choose    Space   %s",Hint);
                }
            }
            P.Label(22,16,23,Notice>0 ? Message : Caption,Notice>0 ? Gold : Paper);
        }
    };
}
