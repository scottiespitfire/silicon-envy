// Standalone apps share the desktop window controls and taskbar.
if (Entertainment.Console.IsOpen())
{
#include "AfterHoursView.inl"
    return;
}
auto& Leisure=Entertainment;
const auto CoralTV=VectraUI::Swatch(0xFF7A66);
const auto ArcadeInk=VectraUI::Swatch(0xB296FF);
const auto Shell=VectraUI::Swatch(0x101315);
Box(80,109,1440,685,Shell);
Box(1098,109,422,685,Panel);
Box(1098,109,1,685,Rule);

// Opaque illustrations share one triangle list. Each frame has its own local
// 960 x 540 canvas, including the smaller stills in the playlist.
TArray<FCanvasUVTri> Frames;
Frames.Reserve(3900);
struct FPicture
{
    TArray<FCanvasUVTri>& Faces;
    float OffsetX,OffsetY,Zoom;
    FVector2D Point(float U,float V) const
    {
        return FVector2D(OffsetX+Zoom*FMath::Clamp(U,0.f,960.f),OffsetY+Zoom*FMath::Clamp(V,0.f,540.f));
    }
    void Face(FVector2D A,FVector2D B,FVector2D C,FLinearColor TintA,FLinearColor TintB,FLinearColor TintC) const
    {
        auto& F=Faces.AddDefaulted_GetRef();
        F.V0_Pos=A; F.V1_Pos=B; F.V2_Pos=C;
        F.V0_Color=TintA; F.V1_Color=TintB; F.V2_Color=TintC;
    }
    void Tri(float X1,float Y1,float X2,float Y2,float X3,float Y3,FLinearColor Tone) const
    {
        Face(Point(X1,Y1),Point(X2,Y2),Point(X3,Y3),Tone,Tone,Tone);
    }
    void Band(float X,float Y,float W,float H,FLinearColor A,FLinearColor B) const
    {
        if (X>=960.f || X+W<=0.f || Y>=540.f || Y+H<=0.f) return;
        const auto P=Point(X,Y), Q=Point(X+W,Y), R=Point(X+W,Y+H), S=Point(X,Y+H);
        Face(P,Q,R,A,A,B); Face(P,R,S,A,B,B);
    }
    void Rect(float X,float Y,float W,float H,FLinearColor Tint) const
    {
        Band(X,Y,W,H,Tint,Tint);
    }
    void Disc(float X,float Y,float RX,float RY,FLinearColor Tint,int Sides=20) const
    {
        if (X-RX>=960.f || X+RX<=0.f || Y-RY>=540.f || Y+RY<=0.f) return;
        for (int I=0;I<Sides;++I)
        {
            const float A=I*2.f*PI/Sides, B=(I+1)*2.f*PI/Sides;
            Tri(X,Y,X+RX*FMath::Cos(A),Y+RY*FMath::Sin(A),X+RX*FMath::Cos(B),Y+RY*FMath::Sin(B),Tint);
        }
    }
    void Rail(float X,float Y,float X1,float Y1,float W,FLinearColor Tint) const
    {
        const float U=X1-X,V=Y1-Y,D=.5f*W/FMath::Max(1.f,FMath::Sqrt(U*U+V*V));
        const float A=V*D,B=-U*D;
        Tri(X+A,Y+B,X1+A,Y1+B,X1-A,Y1-B,Tint);
        Tri(X+A,Y+B,X1-A,Y1-B,X-A,Y-B,Tint);
    }
    void Cloud(float X,float Y,float Size,FLinearColor Tint) const
    {
        Disc(X,Y,Size,Size*.19f,Tint,12);
        Disc(X-Size*.22f,Y-Size*.16f,Size*.43f,Size*.35f,Tint,12);
        Disc(X+Size*.28f,Y-Size*.11f,Size*.37f,Size*.25f,Tint,12);
    }
};
const auto FrameAt=[&](float X,float Y,float Width){
    return FPicture{Frames,Left+X*Scale,Top+Y*Scale,Width*Scale/960.f};
};
const auto FlushArt=[&](){ if (!Frames.IsEmpty()) Canvas->K2_DrawTriangle(nullptr,MoveTemp(Frames)); };
const auto ToneAt=[](uint32 RGB){ return VectraUI::Swatch(RGB); };
const auto Button=[&](float X,float Y,float W,const TCHAR* Label,bool Action)
{
    const bool Hot=Over(X,Y,W,46);
    Round(X,Y,W,46,5,Action ? (Hot?HoverLime:Signal) : (Hot?Raised:Graphite));
    Text(Label,X+W*.5f,Y+12,21,Action ? Graphite : White,.5f,true,W-18);
    return Hot && Click;
};
if (Leisure.Site==1)
{
    if (Leisure.bBroadcast)
#include "AfterHoursTV.inl"
    const TCHAR* Titles[]={TEXT("Last Ferry"),TEXT("High Crossing"),TEXT("Quiet Orbit")};
    const TCHAR* Channels[]={TEXT("Cherry Hill, MD"),TEXT("North Line"),TEXT("Apogee Studio")};
    const auto StampTime=[](float Seconds){
        return FString::Printf(TEXT("%d:%02d"),int(Seconds)/60,int(Seconds)%60);
    };
    const auto ShortFilm=[&](const FPicture& Pic,int Film,float Time,bool Small)
    {
        const float Progress=Time/Vectra::FEntertainment::Duration(Film);
        const auto Shade=[&](uint32 A,uint32 B){return FMath::Lerp(ToneAt(A),ToneAt(B),Progress);};
        const auto Light=ToneAt(0xFFE7A8), Snow=ToneAt(0xFFF6E4);
        if (Film==0)
        {
            // The lights come on a block at a time while the last ferry
            // crosses the channel and the camera tracks past the wharf.
            const auto Sunset=Shade(0xFF8B54,0x905D91), Deep=ToneAt(0x0F1938);
            Pic.Band(0,0,960,302,Shade(0x425C9D,0x0C163B),Sunset);
            const float SunX=650.f-Progress*115.f,SunY=134.f+Progress*193.f;
            Pic.Disc(SunX,SunY,68,68,Light,56);
            for (int I=0;I<11;++I)
                Pic.Rect(FMath::Fmod(171.f*I+Time*6.f,1150.f)-140,76.f+I*17,50.f+13*(I%6),3,
                    FMath::Lerp(Sunset,Light,.14f));
            for (int Layer=0; Layer<2; ++Layer)
            {
                FRandomStream City(901+Layer);
                for (int I=0;I<26;++I)
                {
                    const float X=I*43.f-Progress*(18+37*Layer);
                    const float H=City.FRandRange(32.f,169.f)*(1.f-.28f*Layer)*(.46f+.64f*FMath::Abs(X-603.f)/522.f);
                    const auto Wall=Layer ? ToneAt(0x302944) : Shade(0x75405A,0x392E59);
                    Pic.Rect(X,304-H,44,H,Wall);
                    if (I%3==0) Pic.Rect(X+12,291-H,19,14,Wall);
                    if (I%7==0) Pic.Rect(X+15,255-H,2,42,Wall);
                    if (!Small) for (int J=0;J<10;++J)
                    {
                        const float Y=City.FRandRange(11.f,H-3.f);
                        if (City.FRand()<.18f+.65f*Progress)
                            Pic.Rect(X+6+8*(J%4),301-Y,4,3,J%3 ? Light : ToneAt(0xF88858));
                    }
                }
            }
            Pic.Band(0,302,960,238,Shade(0xB8514F,0x624677),Deep);
            FRandomStream Water(617);
            for (int I=0; I<(Small ? 36 : 188); ++I)
            {
                const float Y=Water.FRandRange(305.f,539.f);
                const float X=(I%3 ? Water.FRandRange(0.f,960.f) : SunX+Water.FRandRange(-65.f,65.f))
                    +FMath::Sin(Time*1.9f+I*7.f)*8.f;
                Pic.Rect(X,Y,Water.FRandRange(8.f,48.f),1.7f,
                    FMath::Lerp(Deep,I%3 ? Sunset : Light,(.44f+.32f*FMath::Sin(I+Time))*(1.f-.6f*Progress)));
            }
            const float X=36.f+Progress*768.f, Y=386.f+3.f*FMath::Sin(Time*2.3f);
            for (int I=0;I<12;++I)
                Pic.Rect(X-11*I,Y+25.f+I*.8f,32.f+13*FMath::Sin(I*3.f+Time*6.f),2,Light);
            Pic.Rect(X+28,Y-58,216,58,Deep);
            Pic.Rect(X+60,Y-87,98,33,Deep);
            Pic.Rect(X+77,Y-117,6,35,Deep);
            Pic.Rect(X+83,Y-113,24,11,ToneAt(0xEF5640));
            Pic.Rect(X+144,Y-76,2,26,Snow);
            for (int I=0;I<8;++I) Pic.Rect(X+36+25*I,Y-48,17,19,Light);
            for (int I=0;I<3;++I) Pic.Rect(X+69+24*I,Y-81,17,16,Light);
            Pic.Rect(X+22,Y-19,233,9,Snow);
            Pic.Rect(X,Y-10,252,34,Deep);
            Pic.Tri(X+250,Y-10,X+295,Y-10,X+252,Y+24,Deep);
            Pic.Rect(X+2,Y+14,252,6,ToneAt(0xE25847));
            Pic.Disc(X+257,Y-14,4,4,Light);
            for (int I=0;I<5;++I)
            {
                const float U=I*420.f-Progress*915.f;
                Pic.Rect(U,418,32,122,Deep);
                Pic.Rect(U-5,418,42,11,Deep);
                Pic.Rect(U,440,32,6,ToneAt(0x765046));
            }
            return;
        }
        if (Film==1)
        {
            // Forward motion comes from the different speeds of the ridges,
            // train, bridge spans and trees. All layers share one time base.
            Pic.Band(0,0,960,540,ToneAt(0x287AA0),ToneAt(0xFFE7AE));
            Pic.Disc(268,125,60,60,Light,46);
            for (int I=0;I<5;++I)
                Pic.Cloud(112.f+I*211-Time*3,86.f+(I%3)*54,64.f+I*4,ToneAt(0xE3F1DF));
            for (int Layer=0;Layer<2;++Layer)
                for (int I=0;I<7;++I)
                {
                    const float X=I*242.f-Layer*75-Time*(2+Layer*5);
                    const float Y=122.f+Layer*126+59.f*FMath::Sin(I*7.f+4*Layer);
                    Pic.Tri(X-280,540,X,Y,X+280,540,ToneAt(Layer ? 0x287672 : 0x608B9A));
                    Pic.Tri(X-92,540,X,Y,X+280,540,ToneAt(Layer ? 0x194E5B : 0x426885));
                    if (Layer==0)
                    {
                        Pic.Tri(X-56,Y+(540-Y)*.2f,X,Y,X+56,Y+(540-Y)*.2f,Snow);
                        Pic.Tri(X-14,Y+(540-Y)*.15f,X,Y,X+56,Y+(540-Y)*.2f,ToneAt(0xB2D5E0));
                    }
                }
            const auto Bridge=ToneAt(0x113747), Metal=ToneAt(0x295168);
            for (int I=0;I<13;++I)
            {
                const float X=I*160.f-Progress*760.f;
                Pic.Rect(X,334,20,206,Bridge);
                Pic.Rail(X,350,X+160,471,9,Bridge);
                Pic.Rail(X,471,X+160,350,9,Bridge);
            }
            Pic.Rect(0,334,960,16,Bridge);
            Pic.Rect(0,350,960,4,Metal);
            const float Head=272.f+Progress*1090.f;
            for (int I=0;I<4;++I)
            {
                const float X=Head-203-I*210;
                Pic.Rect(X+8,315,188,19,Bridge);
                Pic.Rect(X,257,203,61,Snow);
                Pic.Rect(X,299,203,19,ToneAt(0xED5837));
                if (I==0)
                {
                    Pic.Tri(X+203,257,X+238,318,X+203,318,Snow);
                    Pic.Tri(X+203,318,X+238,318,X+203,301,ToneAt(0xED5837));
                }
                for (int J=0;J<7;++J) Pic.Rect(X+10+27*J,268,21,23,J==6 ? Metal : Bridge);
            }
            for (int I=0;I<26;++I)
            {
                const float X=I*108.f-FMath::Fmod(Time*114.f,1536.f);
                for (int K=0;K<3;++K)
                    Pic.Tri(X-70,580.f-K*45,X,424.f-K*45+66*FMath::Sin(float(I)),X+70,580.f-K*45,ToneAt(0x092F34));
            }
            return;
        }
        // Orbital sunrise. The array slews slowly through the light.
        Pic.Band(0,0,960,540,ToneAt(0x090F27),ToneAt(0x432C6A));
        FRandomStream Stars(76);
        for (int I=0;I<(Small?45:160);++I)
        {
            const float X=Stars.FRandRange(0.f,990.f)-Time;
            const float Y=Stars.FRandRange(1.f,540.f);
            Pic.Rect(X,Y,I%7 ? 1.5f : 3.f,2,FMath::Lerp(ToneAt(0x6374A5),Snow,.5f+.5f*FMath::Sin(I+Time)));
        }
        const float Planet=225.f+Progress*154.f;
        Pic.Disc(Planet,534,339,339,ToneAt(0x698CDD),84);
        Pic.Disc(Planet,534,329,329,ToneAt(0xB4F5FB),84);
        Pic.Disc(Planet,534,324,324,ToneAt(0x4088D6),84);
        for (int I=0;I<21;++I)
        {
            const float A=.73f+I*.084f;
            const float D=292.f-(I%4)*26;
            Pic.Disc(Planet+D*FMath::Cos(A),534-D*FMath::Sin(A),32,7,ToneAt(0x83CDF0),12);
        }
        Pic.Disc(Planet-84.f,646.f,333,348,ToneAt(0x232957),84);
        Pic.Disc(775,103,35,35,ToneAt(0xF4BCAA),40);
        Pic.Disc(791,97,30,30,ToneAt(0xA9749A),36);
        const float X=540.f+209.f*FMath::Sin(Time*.19f),Y=241.f+90.f*FMath::Cos(Time*.21f);
        const float A=.42f*FMath::Sin(Time*.36f);
        const float U=FMath::Cos(A), V=FMath::Sin(A);
        const auto Rod=[&](float From,float To,float D,float W,FLinearColor Tint){
            Pic.Rail(X+From*U-D*V,Y+From*V+D*U,X+To*U-D*V,Y+To*V+D*U,W,Tint);
        };
        Rod(-169,169,0,8,Snow);
        for (float Sign : {-1.f,1.f})
        {
            Rod(54*Sign,173*Sign,0,71,ToneAt(0xC1C9ED));
            for (int I=0;I<5;++I)
                for (int J=-1;J<=1;++J)
                    Rod((57+I*23)*Sign,(78+I*23)*Sign,J*22.f,20,ToneAt(J==1 ? 0x293D80 : 0x435CAC));
        }
        Rod(-37,37,0,62,Light);
        Rod(-37,37,15,30,ToneAt(0xCC7142));
        Rod(-20,20,-37,13,Snow);
        Pic.Disc(X,Y,20,20,ToneAt(0x172042));
        Pic.Disc(X-4,Y-5,8,8,ToneAt(0x77ECFB));
    };

    const FKey FilmKeys[]={EKeys::One,EKeys::Two,EKeys::Three};
    for (int I=0;I<3;++I)
        if (Pressed(FilmKeys[I]) || (Click && Over(1118,199+I*160,382,138)))
        {
            Leisure.PlayClip(I);
            Cue(Vectra::UiOpen);
        }
    const int FilmID=Leisure.ClipIndex;
    const float Length=float(Leisure.Duration(FilmID));
    const bool Seek=Over(274,731,603,44);
    if (Click && Seek)
    {
        Leisure.ClipTime=Length*FMath::Clamp((MX-274.f)/603.f,0.f,1.f);
        if (Leisure.ClipTime>=Length) Leisure.bPlaying=false;
    }
    if (Pressed(EKeys::SpaceBar) || (Click && (Over(120,178,960,540) || Over(120,731,133,46))))
    {
        Leisure.ToggleClip();
        Cue(Leisure.bPlaying ? Vectra::UiOpen : Vectra::UiBack);
    }
    Leisure.Watch(Dt);
    ShortFilm(FrameAt(120,178,960),FilmID,Leisure.ClipTime,false);
    Text(Titles[FilmID],121,124,32,White,0,true,480);
    Text(Channels[FilmID],1078,131,21,MutedUI,1);
    Text(TEXT("Drift TV"),1126,132,29,CoralTV,0,true);
    Text(TEXT("Short films"),1484,138,20,MutedUI,1);
    for (int I=0;I<3;++I)
    {
        const float Y=199.f+I*160;
        const bool Hot=Over(1118,Y,382,138);
        Round(1118,Y,382,138,6,Hot ? Raised : Graphite);
        if (I==FilmID) Box(1118,Y,4,138,CoralTV);
        ShortFilm(FrameAt(1133,Y+24,160),I,Leisure.Duration(I)*.32f,true);
        Text(Titles[I],1309,Y+27,23,I==FilmID?CoralTV:White,0,true,177);
        Text(Channels[I],1309,Y+60,19,BodyText,0,false,174);
        Readout(StampTime(float(Leisure.Duration(I))),1309,Y+90,17,MutedUI);
    }
    FlushArt();
    Button(120,731,133,Leisure.bPlaying ? TEXT("Pause") : Leisure.ClipTime>=Length ? TEXT("Replay") : TEXT("Play"),true);
    const float Thumb=603.f*Leisure.ClipTime/Length;
    Box(274,751,603,6,Seek?MutedUI:Rule);
    Box(274,751,Thumb,6,CoralTV);
    Round(267+Thumb,747,14,14,7,White);
    Readout(StampTime(Leisure.ClipTime)+TEXT(" / ")+StampTime(Length),1078,742,21,White,1);
    if(Button(1118,731,382,TEXT("L    Live channels"),true) || Pressed(EKeys::L))
    {
        Leisure.bBroadcast=true;
        Cue(Vectra::UiOpen);
    }
    return;
}

const TCHAR* Games[]={TEXT("Power Path"),TEXT("Cloud Courier")};
Text(TEXT("How to play"),1125,139,25,White,0,true);
if (Button(1290,125,199,TEXT("After Hours   /   C"),false) || Pressed(EKeys::C))
{
    Leisure.Console.Open();
    AllowClickAt=Clock+.14;
    Cue(Vectra::UiOpen);
    return;
}
const bool Circuit=Leisure.Game==0;
const TCHAR* PuzzleNotes[]={TEXT("Connect IN to OUT through all"),TEXT("12 tiles. Click to turn clockwise."),
    TEXT("Meet the turn target for gold."),TEXT("Go over and you can still finish."),TEXT("U takes back your last turn.")};
const TCHAR* FlightNotes[]={TEXT("Storm clouds cost one life."),TEXT("Chain rings for up to 3x points."),
    TEXT("Three in a row charge Rush."),TEXT("Rush doubles points for 3 rings."),TEXT("A miss ends your streak and Rush.")};
for(int32 I=0;I<5;++I)
    Text(Circuit ? PuzzleNotes[I] : FlightNotes[I],1126,192+I*39,21,BodyText,0,false,355);
Text(Games[Leisure.Game],121,124,32,White,0,true);
Box(1125,389,359,1,Rule);
if (Leisure.Game==0)
{
    const int32 OldCursor=Leisure.Cursor;
    if (Pressed(EKeys::W) && OldCursor>=4) Leisure.Cursor-=4;
    if (Pressed(EKeys::S) && OldCursor<8) Leisure.Cursor+=4;
    if (Pressed(EKeys::A) && OldCursor%4>0) --Leisure.Cursor;
    if (Pressed(EKeys::D) && OldCursor%4<3) ++Leisure.Cursor;
    int32 HoverTile=INDEX_NONE;
    for (int I=0;I<12;++I)
        if (Over(297+(I%4)*142,215+(I/4)*142,134,134)) HoverTile=I;
    if (!Leisure.bSolved && (Pressed(EKeys::SpaceBar) || (Click && HoverTile!=INDEX_NONE)))
    {
        Leisure.Rotate(Click ? HoverTile : Leisure.Cursor);
        Cue(Leisure.bSolved ? Vectra::UiReward : Vectra::UiTile);
    }
    if (!Leisure.bSolved && Leisure.LastTurn>=0)
    {
        if ((Button(1126,635,356,TEXT("Undo last turn   /   U"),false) || Pressed(EKeys::U)) && Leisure.UndoTurn())
            Cue(Vectra::UiBack);
    }
    else if (Leisure.bSolved && !Leisure.GoldCircuit() && Button(1126,635,356,TEXT("Retry for gold"),false))
    {
        Leisure.NewBoard(Leisure.Board);
        Cue(Vectra::UiOpen);
    }
    if (Button(1126,701,356,Leisure.bSolved ? TEXT("Next circuit") : TEXT("Restart circuit"),Leisure.bSolved)
        || Pressed(EKeys::R) || (Leisure.bSolved && Pressed(EKeys::Enter)))
    {
        Leisure.NewBoard(Leisure.Board+(Leisure.bSolved ? 1 : 0));
        Cue(Vectra::UiOpen);
    }
    Readout(TEXT("BOARD ")+Digits(Leisure.Board+1),1070,132,21,ArcadeInk,1);
    const bool Gold=Leisure.GoldCircuit();
    const auto LiveWire=Gold ? ToneAt(0xFFD36B) : HoverLime;
    const auto OffPad=ToneAt(0x26303B), OnPad=ToneAt(Gold ? 0x41311A : 0x193923);
    const auto Conduit=ToneAt(0x728699), Contact=ToneAt(Gold ? 0xFFF7CF : 0xCBF998);
    Round(120,178,960,540,8,ToneAt(0x0B151D));
    for (int I=0;I<12;++I)
    {
        const float CX=364.f+I%4*142,CY=282.f+I/4*142;
        const bool Active=Leisure.Lit[I];
        const bool Marked=!Leisure.bSolved && (HoverTile==I || (HoverTile<0 && Leisure.Cursor==I));
        const FLinearColor Plate=Active ? OnPad : OffPad;
        const FLinearColor Trace=Active ? LiveWire : Conduit;
        Round(CX-67,CY-67,134,134,10,Marked?ArcadeInk:Plate);
        if (Marked) Round(CX-64,CY-64,128,128,8,Plate);
        for (int J=0;J<4;++J)
        {
            if ((Leisure.Ports[I]&(1<<J))==0) continue;
            const float DX=J==1?1.f:J==3?-1.f:0.f;
            const float DY=J==0?-1.f:J==2?1.f:0.f;
            Stroke(CX,CY,CX+DX*71,CY+DY*71,Graphite,29);
            Stroke(CX,CY,CX+DX*71,CY+DY*71,Trace,17);
            if (Active && !bReducedMotion)
            {
                const float Dist=FMath::Fmod(float(Clock)*53.f+I*13.f,64.f);
                Stroke(CX+DX*Dist,CY+DY*Dist,CX+DX*(Dist+7),CY+DY*(Dist+7),Contact,7);
            }
        }
        Round(CX-17,CY-17,34,34,17,Trace);
        Round(CX-8,CY-8,16,16,8,Active?Contact:Graphite);
    }
    for (int Side=0;Side<2;++Side)
    {
        const float CX=Side ? 956.f : 198.f;
        const float CY=282.f+142*((Side ? Leisure.Sink : Leisure.Source)/4);
        const auto Tint=Side && !Leisure.bSolved ? Conduit : LiveWire;
        Box(Side?861:198,CY-8,95,16,Tint);
        Round(CX-32,CY-32,64,64,12,Tint);
        Round(CX-25,CY-25,50,50,8,Graphite);
        if (Side) Round(CX-12,CY-12,24,24,12,Tint);
        else
        {
            Stroke(CX-10,CY,CX+10,CY,Tint,4);
            Stroke(CX,CY-10,CX,CY+10,Tint,4);
        }
        Readout(Side ? TEXT("OUT") : TEXT("IN"),CX,CY+43,18,Tint,.5f);
    }
    Text(Gold ? TEXT("Gold circuit") : Leisure.bSolved ? TEXT("Circuit live") : TEXT("Connect all 12 tiles"),
        1126,419,26,Leisure.bSolved ? LiveWire : White,0,true);
    Text(TEXT("Powered"),1126,476,21,MutedUI);
    Readout(Digits(Leisure.Powered)+TEXT(" / 12"),1481,475,22,LiveWire,1);
    Text(TEXT("Gold target"),1126,526,21,MutedUI);
    Readout(Digits(Leisure.GoldTarget)+TEXT(" turns"),1481,525,22,WarnAmber,1);
    Text(TEXT("Turns used"),1126,576,21,MutedUI);
    Readout(Digits(Leisure.Moves),1481,575,22,Leisure.Moves>Leisure.GoldTarget ? WarnAmber : LiveWire,1);
    Text(TEXT("Click to rotate    /    WASD to select    /    Space to rotate"),599,745,20,MutedUI,.5f);
    return;
}

// A mouse click selects a lane. Keep the desktop navigation keys free.
const bool RunEnded=Leisure.Hearts==0;
const TCHAR* PlayAction=RunEnded ? TEXT("Play again") : Leisure.bRunning ? TEXT("Pause") :
    Leisure.Travel>0.f ? TEXT("Resume") : TEXT("Start flight");
if (Button(1126,701,356,PlayAction,true) || Pressed(EKeys::SpaceBar))
{
    Leisure.ToggleRun();
    Cue(Leisure.bRunning ? Vectra::UiOpen : Vectra::UiBack);
}
if (Leisure.bRunning)
{
    if ((Pressed(EKeys::F) || (Click && Over(1126,480,356,46))) && Leisure.StartRush()) Cue(Vectra::UiBoost);
    if (Pressed(EKeys::W)) Leisure.Lane=FMath::Max(0,Leisure.Lane-1);
    if (Pressed(EKeys::S)) Leisure.Lane=FMath::Min(2,Leisure.Lane+1);
    if (Click && Over(120,178,960,540))
        Leisure.Lane=FMath::Clamp(FMath::FloorToInt((MY-220.f)/150.f),0,2);
    const int PreviousWave=Leisure.Wave;
    Leisure.Fly(FMath::Min(Dt,.1f));
    if (PreviousWave!=Leisure.Wave && Leisure.Flash>0.f) Cue(Leisure.bHit ? Vectra::UiMiss : Vectra::UiReward);
}
const auto FlightFrame=FrameAt(120,178,960);
const auto Horizon=ToneAt(0xFFCB9A), Mist=ToneAt(0xD0DDF1), CloudInk=ToneAt(0x31355F);
const auto Air=ToneAt(0x343380), GoldRing=ToneAt(0xFFB331);
const auto Ice=ToneAt(0x65F9EC);
const bool Rushing=Leisure.RushLeft>0;
const bool Charged=Leisure.Charge==Leisure.RushLength;
const float Scroll=bReducedMotion ? 0.f : Leisure.Travel;
const auto SkyTop=Rushing ? ToneAt(0x092856) : Air;
FlightFrame.Band(0,0,960,540,SkyTop,Horizon);
// A charged engine lights the sky. Draw the ribbon behind all playable lanes.
if (Charged || Rushing)
{
    const auto RibbonY=[Scroll](float X){ return 42.f+21.f*FMath::Sin(X*.013f+Scroll*.002f)+13.f*FMath::Cos(X*.026f); };
    for (int I=0;I<60;++I)
    {
        const float X=I*16.f,Y=RibbonY(X),Y1=RibbonY(X+16);
        const auto TL=FlightFrame.Point(X,0),TR=FlightFrame.Point(X+16,0);
        const auto ML=FlightFrame.Point(X,Y),MR=FlightFrame.Point(X+16,Y1);
        const auto BL=FlightFrame.Point(X,Y+38),BR=FlightFrame.Point(X+16,Y1+38);
        const auto FadeL=FMath::Lerp(SkyTop,Horizon,(Y+38)/540.f),FadeR=FMath::Lerp(SkyTop,Horizon,(Y1+38)/540.f);
        FlightFrame.Face(TL,TR,MR,SkyTop,SkyTop,Ice);
        FlightFrame.Face(TL,MR,ML,SkyTop,Ice,Ice);
        FlightFrame.Face(ML,MR,BR,Ice,Ice,FadeR);
        FlightFrame.Face(ML,BR,BL,Ice,FadeR,FadeL);
    }
}
FlightFrame.Disc(679,341,130,130,ToneAt(0xFFF1C6),56);
for (int I=0;I<12;++I)
{
    const float X=FMath::Fmod(I*203.f-Scroll*.06f,1190.f);
    FlightFrame.Cloud(X< -110.f ? X+1190.f : X,53.f+I%5*87,56.f+I%3*20,ToneAt(0xB6A9D8));
}
for (int I=0;I<12;++I)
{
    const float X=I*94.f-FMath::Fmod(Scroll*.2f,94.f);
    FlightFrame.Tri(X-149,540,X+82,432.f+I%3*24,X+241,540,ToneAt(0x69537E));
}
for (int I=0; I<3; ++I)
{
    const float Y=117.f+I*150;
    for (int J=0;J<24;++J)
        FlightFrame.Rect(J*44.f-FMath::Fmod(Scroll,44.f),Y-1,17,2,Mist);
    if (I==Leisure.Lane)
        FlightFrame.Tri(19,Y-12,37,Y,19,Y+12,White);
}
for (int I=Leisure.Wave;I<Leisure.Wave+3;++I)
{
    const float X=159.f+Leisure.First+I*Leisure.Spacing-Leisure.Travel;
    if (X>1020.f) continue;
    const float RingY=117.f+150*Leisure.RingLane(I);
    const float StormY=117.f+150*Leisure.StormLane(I);
    for (int J=0;J<32;++J)
    {
        const float A=J*PI/16.f,B=(J+1)*PI/16.f;
        FlightFrame.Rail(X+29*FMath::Cos(A),RingY+43*FMath::Sin(A),
            X+29*FMath::Cos(B),RingY+43*FMath::Sin(B),10,J<17 ? GoldRing : ToneAt(0xFFED84));
        if (I-Leisure.Wave<Leisure.RushLeft)
            FlightFrame.Rail(X+39*FMath::Cos(A),RingY+53*FMath::Sin(A),
                X+39*FMath::Cos(B),RingY+53*FMath::Sin(B),4,Ice);
    }
    FlightFrame.Cloud(X,StormY+6,64,CloudInk);
    FlightFrame.Tri(X+2,StormY-8,X-13,StormY+22,X+4,StormY+22,GoldRing);
    FlightFrame.Tri(X-3,StormY+16,X+14,StormY+16,X-8,StormY+46,GoldRing);
}
const float JetY=117.f+150*Leisure.Flight;
const auto Tail=Leisure.Flash>0.f ? (Leisure.bHit?FaultRed:GoldRing) : Rushing ? Ice : CoralTV;
const auto Plane=ToneAt(0xFDF3E0);
if (Rushing)
{
    FlightFrame.Tri(0,JetY,123,JetY-16,123,JetY+16,Ice);
    FlightFrame.Tri(47,JetY,116,JetY-8,116,JetY+8,White);
}
if (Leisure.LastPoints && Leisure.Flash>0.f && !bReducedMotion)
{
    const float Radius=48.f+(.32f-Leisure.Flash)*135.f;
    for (int I=0;I<12;++I)
    {
        const float DX=FMath::Cos(I*PI/6), DY=FMath::Sin(I*PI/6);
        FlightFrame.Rail(159+DX*Radius,JetY+DY*Radius,159+DX*(Radius+11),JetY+DY*(Radius+11),4,
            Leisure.LastPoints>300 ? Ice : GoldRing);
    }
}
for (int I=0;I<4;++I)
    FlightFrame.Rect(33+12*I,JetY-9+6*I,67-7*I,3,Mist);
FlightFrame.Tri(118,JetY+2,100,JetY-37,126,JetY-37,Tail);
FlightFrame.Tri(132,JetY-5,109,JetY-44,135,JetY-44,Plane);
FlightFrame.Disc(157,JetY,57,15,Plane);
FlightFrame.Disc(173,JetY-11,18,11,Air);
FlightFrame.Rect(110,JetY+2,95,5,Tail);
FlightFrame.Tri(138,JetY+7,184,JetY+7,111,JetY+47,Tail);
FlightFrame.Rect(210,JetY-20,5,40,CloudInk);
FlightFrame.Disc(212,JetY,7,7,GoldRing);
FlushArt();
if (Leisure.bRunning && Leisure.LastPoints && Leisure.Flash>0.f)
{
    Round(235,JetY+90,88,30,5,CloudInk);
    Readout(TEXT("+")+Digits(Leisure.LastPoints),279,JetY+95,20,White,.5f);
}
if (!Leisure.bRunning)
{
    const TCHAR* Message=Leisure.Hearts==0 ? TEXT("Flight over") :
        Leisure.Travel>0.f ? TEXT("Flight paused") : TEXT("Ready to fly");
    Round(430,406,340,84,10,Graphite);
    Text(Message,600,430,31,White,.5f,true);
}
Readout(TEXT("RINGS  ")+Digits(Leisure.Rings),564,130,21,WarnAmber,1);
Readout(TEXT("STREAK  ")+Digits(Leisure.Streak),793,130,21,Ice,1);
Readout(TEXT("SCORE  ")+Digits(Leisure.Points),1075,130,21,White,1);
Text(Rushing ? TEXT("Rush active") : Charged ? TEXT("Rush ready") : TEXT("Rush charge"),1126,411,23,
    Charged || Rushing ? Ice : White,0,true);
Readout(Digits(Rushing ? Leisure.RushLeft : Leisure.Charge)+TEXT(" / 3"),1481,412,21,BodyText,1);
for (int I=0;I<3;++I) Round(1126+I*121,451,113,8,3,I<(Rushing?Leisure.RushLeft:Leisure.Charge) ? Ice : Raised);
const TCHAR* RushAction=TEXT("Rush   +40% speed   /   F");
if (Charged && Leisure.bRunning) Button(1126,480,356,RushAction,true);
else
{
    Round(1126,480,356,46,5,Graphite);
    Text(Rushing ? TEXT("Double points") : RushAction,1304,492,21,Rushing ? Ice : MutedUI,.5f,true);
}
Text(TEXT("Lives"),1126,555,21,MutedUI);
Readout(Digits(Leisure.Hearts)+TEXT(" / 3"),1366,555,19,Leisure.Hearts==1 ? FaultRed : White,1);
for (int I=0;I<3;++I) Round(1384+I*35,558,27,14,4,I<Leisure.Hearts ? (Leisure.Hearts==1 ? FaultRed : Signal) : Raised);
Text(TEXT("Next ring"),1126,601,21,MutedUI);
Readout(TEXT("+")+Digits(Leisure.NextPoints()),1481,600,22,Rushing?Ice:WarnAmber,1);
Text(TEXT("Best score"),1126,646,21,MutedUI);
Readout(Digits(Leisure.BestPoints),1481,645,22,White,1);
Text(TEXT("W / S or click a lane      F to start Rush      Space to fly or pause"),600,743,20,MutedUI,.5f);
