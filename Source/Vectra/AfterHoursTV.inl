// Drift TV runs all four shorts from the world clock, so channel changes
// and work interruptions preserve a shared broadcast time.
{
    struct FTelecast
    {
        const FPicture& Pic;
        void Rect(float X,float Y,float W,float H,uint32 RGB) const
        {
            if(W>0.f && H>0.f) Pic.Rect(X,Y,W,H,VectraUI::Swatch(RGB));
        }
        void Disc(float X,float Y,float RX,float RY,uint32 RGB) const
        {
            Pic.Disc(X,Y,RX,RY,VectraUI::Swatch(RGB),RX+RY>75.f ? 32 : 14);
        }
        void Tri(float X,float Y,float U,float V,float A,float B,uint32 RGB) const
        {
            Pic.Tri(X,Y,U,V,A,B,VectraUI::Swatch(RGB));
        }
        void Line(float X,float Y,float U,float V,float W,uint32 RGB) const
        {
            Pic.Rail(X,Y,U,V,W,VectraUI::Swatch(RGB));
        }
    };
    const FKey BroadcastKeys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four};
    static const TCHAR* const Networks[]={TEXT("CH 08"),TEXT("CH 10"),TEXT("CH 12"),TEXT("CH 15")};
    static const TCHAR* const Features[]={TEXT("Box Office"),TEXT("Reef Window"),TEXT("County Line Finish"),TEXT("Midnight Market")};
    static const TCHAR* const Listings[]={TEXT("Animated comedy"),TEXT("Nature"),TEXT("Sports replay"),TEXT("Shopping")};
    constexpr uint32 Palettes[]={0xFF9474,0x56DDC2,0xA6BCFF,0xF0C769};
    const auto AirTime=[&](int Station){ return float(std::fmod(Clock+Station*5.,24.)); };
    if (Pressed(EKeys::Up) || Pressed(EKeys::Down))
    {
        Leisure.Station=(Leisure.Station+(Pressed(EKeys::Up) ? 3 : 1))%4;
        Cue(Vectra::UiNavigate);
    }
    for (int I=0; I<4; ++I)
    {
        const float Y=199.f+125.f*I;
        const bool Hot=Over(1118,Y,382,110);
        if (Pressed(BroadcastKeys[I]) || (Hot && Click))
        {
            Leisure.Station=I;
            Cue(Vectra::UiNavigate);
        }
    }
    Text(TEXT("Drift TV"),1126,132,29,CoralTV,0,true);
    Text(TEXT("On air"),1484,138,20,MutedUI,1);
    for (int I=0; I<4; ++I)
    {
        const float Y=199.f+125.f*I;
        const bool Current=I==Leisure.Station;
        const auto Brand=ToneAt(Palettes[I]);
        Round(1118,Y,382,110,6,Current || Over(1118,Y,382,110) ? Raised : Graphite);
        Round(1131,Y+15,89,74,4,Current ? Brand : Shell);
        Text(Networks[I],1175,Y+40,20,Current ? Shell : Brand,.5f,true,83);
        Text(Features[I],1240,Y+20,23,White,0,true,240);
        Text(Listings[I],1240,Y+54,19,BodyText,0,false,240);
        Box(1240,Y+89,239,3,Rule);
        Box(1240,Y+89,239*AirTime(I)/24.f,3,Brand);
    }
    const int Tuned=Leisure.Station;
    const float PositionOnAir=AirTime(Tuned);
    const FPicture BroadcastFrame=FrameAt(120,178,960);
    FTelecast BroadcastArt{BroadcastFrame};
    const char* Subtitle=nullptr;
    switch (Tuned)
    {
        case 0: Subtitle=Vectra::AfterHours::Comedy(BroadcastArt,PositionOnAir); break;
        case 1: Subtitle=Vectra::AfterHours::Reef(BroadcastArt,PositionOnAir); break;
        case 2: Subtitle=Vectra::AfterHours::Sports(BroadcastArt,PositionOnAir); break;
        default: Subtitle=Vectra::AfterHours::Market(BroadcastArt,PositionOnAir); break;
    }
    FlushArt();
    Text(Features[Tuned],121,124,32,White,0,true,660);
    Text(Networks[Tuned],1078,129,26,ToneAt(Palettes[Tuned]),1,true);
    Text(FString(UTF8_TO_TCHAR(Subtitle)),600,741,23,White,.5f,false,948);
    Text(TEXT("Up / Down    Change channel"),1309,698,18,MutedUI,.5f,false,368);
    if (Button(1118,731,382,TEXT("L    Short films"),false) || Pressed(EKeys::L))
    {
        Leisure.bBroadcast=false;
        Cue(Vectra::UiBack);
    }
    return;
}
