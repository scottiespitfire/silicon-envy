// The PC and sofa share a single cartridge set. All pointer targets use desktop
// logical coordinates. Artwork is batched, then labels are drawn at native scale.
{
    using namespace VectraUI;
    auto& Arcade=Entertainment.Console;
    const FStudioUI CabinetUI(Canvas,Left,Top,Scale);
    struct FCartArt
    {
        struct FCaption { float X,Y,Size; FString Words; uint32 Ink; };
        TArray<FCanvasUVTri> Geometry;
        TArray<FCaption> Captions;
        float X0=0.f,Y0=0.f,S=1.f;
        bool Small=false;

        FVector2D At(float X,float Y) const
        {
            return FVector2D(X0+S*FMath::Clamp(X,0.f,960.f),Y0+S*FMath::Clamp(Y,0.f,540.f));
        }
        void Tri(float X,float Y,float U,float V,float A,float B,uint32 RGB)
        {
            auto& Face=Geometry.AddDefaulted_GetRef();
            Face.V0_Pos=At(X,Y); Face.V1_Pos=At(U,V); Face.V2_Pos=At(A,B);
            Face.V0_Color=Face.V1_Color=Face.V2_Color=VectraUI::Swatch(RGB);
        }
        void Rect(float X,float Y,float W,float H,uint32 RGB)
        {
            if (X>=960 || Y>=540 || X+W<=0 || Y+H<=0) return;
            Tri(X,Y,X+W,Y,X+W,Y+H,RGB); Tri(X,Y,X+W,Y+H,X,Y+H,RGB);
        }
        void Disc(float X,float Y,float RX,float RY,uint32 RGB)
        {
            if (X-RX>=960 || Y-RY>=540 || X+RX<=0 || Y+RY<=0) return;
            const int Segments=Small ? 8 : RX+RY>75.f ? 32 : 14;
            const float Arc=2.f*PI/Segments;
            const float C=FMath::Cos(Arc), D=FMath::Sin(Arc);
            float U=1.f, V=0.f;
            for(int I=0;I<Segments;++I)
            {
                const float A=U*C-V*D,B=V*C+U*D;
                Tri(X,Y,X+RX*U,Y+RY*V,X+RX*A,Y+RY*B,RGB);
                U=A; V=B;
            }
        }
        void Line(float X,float Y,float U,float V,float W,uint32 RGB)
        {
            const float DX=U-X,DY=V-Y;
            const float Factor=W*.5f/FMath::Max(.001f,FMath::Sqrt(DX*DX+DY*DY));
            const float A=DY*Factor,B=-DX*Factor;
            Tri(X+A,Y+B,U+A,V+B,U-A,V-B,RGB);
            Tri(X+A,Y+B,U-A,V-B,X-A,Y-B,RGB);
        }
        void Label(float X,float Y,float H,const char* Words,uint32 RGB)
        {
            if (!Small && X>=0.f && Y>=0.f && X<960.f && Y<540.f)
                Captions.Add(FCaption{X,Y,H,FString(UTF8_TO_TCHAR(Words)),RGB});
        }
    };
    FCartArt CartArt;
    const auto PresentGame=[&](int Which,float X,float Y,float Width)
    {
        CartArt.X0=Left+X*Scale; CartArt.Y0=Top+Y*Scale;
        CartArt.S=Width*Scale/960.f; CartArt.Small=Width<600.f;
        Arcade.Draw(Which,CartArt);
    };
    const auto PresentArt=[&]()
    {
        if(CartArt.Geometry.Num()) Canvas->K2_DrawTriangle(nullptr,MoveTemp(CartArt.Geometry));
    };
    struct FCartInfo { const TCHAR *Name,*Genre,*Goal1,*Goal2,*Pad1,*Pad2,*Pad3; uint32 Color; };
    static const FCartInfo Carts[]={
        {TEXT("Turbo County"),TEXT("RACING"),TEXT("Pass traffic before"),TEXT("the clock runs out."),
            TEXT("A / D    Steer"),TEXT("W / S    Gas / brake"),TEXT("Space    Drift, let go to boost"),0xFF966A},
        {TEXT("Deep Descent"),TEXT("DIVING"),TEXT("Find gems and surface"),TEXT("before you run out of air."),
            TEXT("WASD     Swim"),TEXT("Space    Stun jellyfish"),TEXT("Surface to bank gems"),0x4FDCDC},
        {TEXT("Pocket Kingdoms"),TEXT("TACTICS"),TEXT("Claim land next to blue."),TEXT("Beat Red in 12 rounds."),
            TEXT("WASD     Move cursor"),TEXT("Space    Claim a tile"),TEXT("Cut off Red's best route"),0xF5CA5E},
        {TEXT("Neon Outlaw"),TEXT("ACTION"),TEXT("Collect stars and blast"),TEXT("the rooftop patrol."),
            TEXT("A / D    Move"),TEXT("W / S    Double jump / slide"),TEXT("Space    Hold to fire"),0xFD8BCC},
        {TEXT("Bass Lake"),TEXT("FISHING"),TEXT("Watch the float dive."),TEXT("Hook and reel in a fish."),
            TEXT("A / D    Aim at ripples"),TEXT("Space    Cast, tap to hook"),TEXT("Hold or release to reel"),0x98EBA7},
        {TEXT("Orbital Defense"),TEXT("ARCADE"),TEXT("Protect the shield"),TEXT("through six waves."),
            TEXT("WASD     Fly"),TEXT("Space    Hold to fire"),TEXT("Release for a charged shot"),0xAAB5FF},
        {TEXT("Nine Darts"),TEXT("AIM"),TEXT("Make nine throws."),TEXT("Aim for the triple ring."),
            TEXT("WASD     Aim"),TEXT("Space    Hold to draw"),TEXT("Release in the green"),0xFF9377},
        {TEXT("Six Ball"),TEXT("POOL"),TEXT("Sink six balls in 12 shots."),TEXT("Keep the cue ball out."),
            TEXT("A / D    Aim the cue"),TEXT("W / S    Fine adjustment"),TEXT("Space    Hold, release to hit"),0x83E0BC},
        {TEXT("Chess"),TEXT("CPU"),TEXT("Play White against"),TEXT("the computer."),
            TEXT("WASD     Choose square"),TEXT("Space    Select / move"),TEXT("Select again to cancel"),0xEBC183},
        {TEXT("Dominoes"),TEXT("CPU"),TEXT("Match either end."),TEXT("Empty your hand first."),
            TEXT("A / D    Choose tile"),TEXT("W / S    Left / right end"),TEXT("Space    Play, draw or pass"),0xACCAFF},
        {TEXT("Golf Solitaire"),TEXT("CARDS"),TEXT("Play one rank up or down."),TEXT("Ace connects to King."),
            TEXT("A / D    Choose column"),TEXT("Space    Play     S    Draw"),TEXT("W    Change opening deal"),0x93EB93},
        {TEXT("Lighthouse Jigsaw"),TEXT("PUZZLE"),TEXT("Rebuild the lighthouse"),TEXT("to match the picture."),
            TEXT("WASD     Choose piece"),TEXT("Space    Pick up / swap"),TEXT("Select again to cancel"),0xF499C3},
        {TEXT("High Wire"),TEXT("CARDS"),TEXT("Start with 15. Ace high."),TEXT("Win/lose Risk; ties push."),
            TEXT("W / S    Higher / lower"),TEXT("A / D    Risk 1 to 3 chips"),TEXT("Space    Reveal / continue"),0xFFCE78},
        {TEXT("Tide Pool"),TEXT("REEF"),TEXT("Build your aquarium."),TEXT("Watch the school feed."),
            TEXT("Space    Edit / apply"),TEXT("WASD     Move / pick tool"),TEXT("Watch    S feed, W light"),0x4BD5CC},
        {TEXT("Pocket Studio"),TEXT("MUSIC"),TEXT("Record a 16-note loop."),TEXT("Play along over it."),
            TEXT("1 to 8    Play a key"),TEXT("W   Tone      S   Play / stop"),TEXT("A / D   Pick    Space   Play"),0xDBA2FA},
        {TEXT("Fan Flight"),TEXT("FLIGHT"),TEXT("Ride the fan and land"),TEXT("inside the carton."),
            TEXT("A / D    Select a fold"),TEXT("W / S    Pitch in flight"),TEXT("Space    Hold, then launch"),0x8BC7FF},
        {TEXT("Bin Shot"),TEXT("SKILL"),TEXT("Sink the longest shot."),TEXT("Watch for the chair."),
            TEXT("A / D    Aim left / right"),TEXT("W / S    Change distance"),TEXT("Space    Hold, then throw"),0xF69971},
        {TEXT("House of Cards"),TEXT("SKILL"),TEXT("Balance three floors"),TEXT("of playing cards."),
            TEXT("A / D    Align the cards"),TEXT("W / S    Adjust the lean"),TEXT("Space    Place / retry"),0x89D896}
    };
    static_assert(UE_ARRAY_COUNT(Carts)==Vectra::AfterHours::FConsole::GameCount);
    const auto& CabinetKeys54=Walker->Bindings;
    const auto CabinetPress54=[&](const FKey& K){return Pressed(CabinetKeys54.ArcadeKey(K));};
    const auto CartButton=[&](float X,float Y,float W,const TCHAR* Title,bool Main)
    {
        const bool Hot=Over(X,Y,W,46.f);
        CabinetUI.Chip(X,Y,W,46,Main ? (Hot?StudioWhite:StudioLime) : (Hot?StudioRule:StudioPanel),5.f);
        CabinetUI.Type(CabinetKeys54.ArcadeHint(Title),X+W*.5f,Y+23.f,19,Main?StudioInk:StudioWhite,600,.5f,W-20);
        return Click && Hot;
    };
    const auto CartKey=[&](const FKey& Key){return Down54(CabinetKeys54.ArcadeKey(Key));};
    const bool BackButton=Pressed(EKeys::BackSpace) || CabinetPress54(EKeys::B) || Pressed(EKeys::Escape);
    CabinetUI.Rect(80,109,1440,685,StudioInk);
    const bool bReturnedToShelf=Arcade.Active>=0 && (BackButton || (Click && Over(1126,727,362,46)));
    if (bReturnedToShelf)
    {
        Arcade.Back(); AllowClickAt=Clock+.16; Cue(Vectra::UiBack);
    }
    if (Arcade.Active<0)
    {
        if(!bReturnedToShelf && (BackButton || CartButton(1326,120,166,TEXT("B   Close"),false)))
        {
            Arcade.Close(); if(!bOnSofa) CloseArcade(); AllowClickAt=Clock+.16; Cue(Vectra::UiBack); return;
        }
        const bool SwitchShelf=CartButton(965,120,342,Arcade.Selected<6 ? TEXT("T   Table games") :
            Arcade.Selected<12 ? TEXT("T   Hobbies") : TEXT("T   Cartridges"),false);
        if (SwitchShelf || CabinetPress54(EKeys::T)) { Arcade.NextPage(); Cue(Vectra::UiNavigate); }
        const bool HobbyButton=CartButton(732,120,215,TEXT("H   Hobbies"),false);
        if(HobbyButton || CabinetPress54(EKeys::H)) { Arcade.Hobbies(); Cue(Vectra::UiNavigate); }
        const int Bank=Arcade.Selected/6;
        const int HX=(CabinetPress54(EKeys::D)||Pressed(EKeys::Right))-(CabinetPress54(EKeys::A)||Pressed(EKeys::Left));
        const int HY=(CabinetPress54(EKeys::S)||Pressed(EKeys::Down))-(CabinetPress54(EKeys::W)||Pressed(EKeys::Up));
        if (HX || HY) { Arcade.Move(HX,HY); Cue(Vectra::UiNavigate); }
        int LaunchIndex=(!bReturnedToShelf && (Pressed(EKeys::Enter)||CabinetPress54(EKeys::SpaceBar))) ? Arcade.Selected : -1;
        CabinetUI.Type(TEXT("AFTER HOURS"),112,145,31,StudioWhite,700);
        CabinetUI.Body(Bank==2?TEXT("Choose a hobby"):Bank==1?TEXT("Choose a table game"):TEXT("Choose a cartridge"),385,146,22,StudioMuted);
        CartArt.Geometry.Reserve(8800);
        for(int TileIndex=0; TileIndex<6; ++TileIndex)
        {
            const int I=TileIndex+Bank*6;
            const float X=112.f+(TileIndex%3)*465.f,Y=184.f+(TileIndex/3)*274.f;
            const auto& Info=Carts[I];
            const bool Hot=Over(X,Y,446,258), Picked=Arcade.Selected==I;
            if(!bReturnedToShelf && Click && Hot) LaunchIndex=I;
            const auto Badge=Swatch(Info.Color);
            CabinetUI.Chip(X,Y,446,258,Picked?StudioLime:Hot?StudioWhite:StudioRule,12.f);
            CabinetUI.Chip(X+3,Y+3,440,252,Hot?Swatch(0x233539):StudioPanel,10.f);
            CabinetUI.Rect(X+15,Y+12,336,189,StudioInk);
            PresentGame(I,X+15,Y+12,336.f);
            CabinetUI.Rect(X+364,Y+13,66,4,Badge);
            CabinetUI.Type(FString::Printf(TEXT("%02d"),I+1),X+397,Y+51,39,Badge,700,.5f,66);
            CabinetUI.Type(Info.Genre,X+397,Y+85,15,StudioWhite,600,.5f,70);
            for(int J=0;J<5;++J) CabinetUI.Rect(X+369,Y+105+J*8,56,3,StudioRule);
            const bool ContinueCart=Arcade.Started[I]&&!Arcade.Finished(I);
            CabinetUI.Type(ContinueCart?TEXT("RESUME"):TEXT("PLAY"),X+397,Y+181,16,
                Picked?StudioLime:StudioWhite,700,.5f,70);
            CabinetUI.Type(Info.Name,X+16,Y+229,22,StudioWhite,700,0,239);
            CabinetUI.Type(I==13?FString(TEXT("AQUARIUM")):I==14?FString(TEXT("16 STEPS")):
                I==12?(Arcade.Best[12]>0?FString::Printf(TEXT("BEST %d"),Arcade.Best[12]):FString(TEXT("FREE PLAY"))):
                FString::Printf(TEXT("BEST %d"),Arcade.Best[I]),X+428,Y+229,17,StudioMuted,600,1,167);
        }
        PresentArt();
        CabinetUI.Type(CabinetKeys54.ArcadeHint(bOnSofa ? TEXT("WASD  Select    Enter  Play    B / Esc  Close    More games on Desktop")
            : TEXT("WASD  Select    Enter  Play    B / Esc  Close    Desktop: 6 Power Path / 7 Cloud Courier")),112,758,18,StudioMuted);
        CabinetUI.Body(Bank==2?TEXT("Hobbies last this session."):Bank==1?TEXT("Table scores last this session."):TEXT("Best scores stay with your company."),1485,758,19,StudioBody,1,510);
        if (LaunchIndex>=0)
        {
            Arcade.Launch(LaunchIndex); AllowClickAt=Clock+.14; Cue(Vectra::UiOpen);
        }
        return;
    }

    const int PlayingIndex=Arcade.Active;
    const auto& Info=Carts[PlayingIndex];
    const auto InkColor=Swatch(Info.Color);
    CartButton(1126,727,362,TEXT("B   All games"),false);
    const bool Finished=Arcade.Finished(PlayingIndex);
    const bool Stopped=Arcade.Paused || Finished;
    const bool Restart=Stopped && (CabinetPress54(EKeys::R) ||
        (Finished && Pressed(EKeys::Enter)) || CartButton(1126,611,362,TEXT("R   New round"),false));
    const bool Toggle=!Finished && (CabinetPress54(EKeys::P) ||
        CartButton(1126,669,362,Arcade.Paused?TEXT("P   Resume"):TEXT("P   Pause"),Arcade.Paused));
    if(Restart || Toggle)
    {
        if(Restart) Arcade.Restart(); else Arcade.Pause();
        Cue(Arcade.Paused?Vectra::UiBack:Vectra::UiOpen);
        AllowClickAt=Clock+.12;
    }
    CabinetUI.Type(Info.Name,112,145,30,StudioWhite,700);
    if(PlayingIndex==13 || PlayingIndex==14)
        CabinetUI.Type(TEXT("THIS SESSION"),1072,145,19,StudioMuted,600,1);
    else
    {
        const TCHAR* Unit=PlayingIndex==12 ? TEXT("CHIPS") : PlayingIndex==16 ? TEXT("CM") : TEXT("SCORE");
        CabinetUI.Type(FString::Printf(TEXT("%s  %d"),Unit,Arcade.Score(PlayingIndex)),812,145,21,InkColor,600,1,250);
        CabinetUI.Type(FString::Printf(TEXT("BEST  %d"),Arcade.Best[PlayingIndex]),1072,145,20,StudioMuted,600,1,236);
    }
    CabinetUI.Type(Info.Genre,1126,145,20,InkColor,700);
    CabinetUI.Body(Info.Goal1,1126,207,25,StudioWhite,0,362);
    CabinetUI.Body(Info.Goal2,1126,241,25,StudioWhite,0,362);
    CabinetUI.Rect(1126,282,362,1,StudioRule);
    CabinetUI.Type(CabinetKeys54.ArcadeHint(Info.Pad1),1126,317,19,StudioBody,600,0,362);
    CabinetUI.Type(CabinetKeys54.ArcadeHint(Info.Pad2),1126,354,19,StudioBody,600,0,362);
    CabinetUI.Type(CabinetKeys54.ArcadeHint(Info.Pad3),1126,391,19,StudioBody,600,0,362);

    int HeldBits=0, PressBits=0;
    const auto Pad=[&](int Bit,const FKey& Key,const FKey& Alt,float X,float Y,float W,const TCHAR* Caption)
    {
        const bool Hit=Over(X,Y,W,54.f);
        const bool Holding=CartKey(Key) || CartKey(Alt) || (Hit && CartKey(EKeys::LeftMouseButton) && Clock>=AllowClickAt);
        if(Holding) HeldBits|=Bit;
        if(CabinetPress54(Key) || Pressed(Alt) || (Hit && Click)) PressBits|=Bit;
        CabinetUI.Chip(X,Y,W,54,Holding?InkColor:Hit?StudioRule:StudioPanel,7);
        CabinetUI.Type(CabinetKeys54.ArcadeLabel(Key),X+W*.5f,Y+27,19,Holding?StudioInk:StudioWhite,700,.5f,W-12);
    };
    Pad(1,EKeys::A,EKeys::Left,1126,512,57,TEXT("A"));
    Pad(2,EKeys::D,EKeys::Right,1254,512,57,TEXT("D"));
    Pad(4,EKeys::W,EKeys::Up,1190,451,57,TEXT("W"));
    Pad(8,EKeys::S,EKeys::Down,1190,512,57,TEXT("S"));
    Pad(16,EKeys::SpaceBar,EKeys::Gamepad_FaceButton_Bottom,1330,512,158,TEXT("SPACE"));
    if(!Toggle && !Restart && !Stopped)
    {
        if(PlayingIndex==14)
        {
            const FKey Notes[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight};
            for(int K=0;K<8;++K)
                if(Pressed(Notes[K]) || (Click && Over(176+105.f*K,445,99,220))) Arcade.Strike(K);
        }
        Arcade.Tick(Dt,HeldBits,PressBits);
        if(PlayingIndex==14)
        {
            const int ToneId=Arcade.TakeSound();
            if(ToneId>=0 && !bMuted) Vectra::AfterHours::PlayKey(GetWorld(),ToneId);
        }
        if (Arcade.Finished(PlayingIndex)) Cue(Vectra::UiConfirm);
    }
    CartArt.Geometry.Reserve(2400);
    PresentGame(PlayingIndex,112,177,960.f);
    PresentArt();
    for(const auto& Caption: CartArt.Captions)
        CabinetUI.Type(Caption.Words,112+Caption.X,177+Caption.Y+.5f*Caption.Size,Caption.Size,
            Swatch(Caption.Ink),700,0,960.f-Caption.X);
    if(Arcade.Paused)
    {
        CabinetUI.Rect(112,177,960,540,StudioInk.CopyWithNewOpacity(.56f));
        CabinetUI.Type(TEXT("PAUSED"),592,447,39,StudioWhite,700,.5f);
    }
    CabinetUI.Type(CabinetKeys54.ArcadeHint(Arcade.Finished(PlayingIndex)?TEXT("Round complete    /    R   Play again"):TEXT("WASD or arrows   Move       Space   Action       P   Pause")),112,757,19,StudioMuted);
    return;
}
