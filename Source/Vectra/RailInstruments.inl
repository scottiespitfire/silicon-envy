// Both rail clamps share a physical lane. The sill display is a fixed repeater.
namespace
{
    int32 RailTarget(const Vectra::FRailSetup& Setup,const FVector& Eye,const FVector& Aim)
    {
        const bool Outside=Eye.X>101. && Eye.X<293.;
        if(!Outside && Eye.X>7.) return 0;
        const auto Good=[&](FVector Center,double Wide,double High)
        {
            const FVector D=Center-Eye;
            const double Along=D.Dot(Aim);
            if(Along<0. || Along>213.) return false;
            const auto Miss=D-Aim*Along;
            return Miss.Size2D()<=Wide && FMath::Abs(Miss.Z)<=High;
        };
        if(!Outside) return (Setup.HasStation() && Good({-267.,687.,130.},14.,9.5)) ? 3 : 0;
        if(Setup.HasScope() && Good({308.,double(Setup.Scope),134.},18.,26.)) return 1;
        if(Setup.HasStation() && Good({315.,double(Setup.Station),132.},18.,38.)) return 2;
        return 0;
    }

    // The simulation's wind has a normalized speed. Calibrate the instrument
    // against that existing gust signal instead of generating independent wind.
    int32 RailWind(const Vectra::FInWorldTime& Time)
    {
        const double Speed=2.+10.*Vectra::Yard::BreezeAt(Time.Seconds)+
            1.6*Vectra::Yard::GustAt(Time.Seconds)+5.*(Time.Rain+Time.Snow);
        return FMath::RoundToInt(FMath::Max(0.,Speed));
    }
}

void AVectraLab::UpdateInstruments()
{
    if(!Office || !Mode) return;
    bool BindRail=!RailParts[0].IsValid() || RailParts[0]->GetOwner()!=Office.Get();
    for(const auto& Part:RailParts) BindRail|=!Part.IsValid();
    if(BindRail)
    {
        static const FName InstrumentTags[]={TEXT("BalconyOptics"),TEXT("WeatherMast"),TEXT("WeatherRotor"),
            TEXT("WeatherIndoor"),TEXT("WeatherOutdoor"),TEXT("WeatherSill")};
        static_assert(UE_ARRAY_COUNT(InstrumentTags)==UE_ARRAY_COUNT(RailParts));
        for(int I=0;I<int(UE_ARRAY_COUNT(InstrumentTags));++I)
            RailParts[I]=Office->FindComponentByTag<USceneComponent>(InstrumentTags[I]);
        RailReadout=INDEX_NONE;
        for(const auto& Part:RailParts) if(!Part.IsValid()) return;
    }
    const bool ScopeOwned=InstrumentSetup.HasScope(), StationOwned=InstrumentSetup.HasStation();
    // Propagate from the mast and sill before checking the cups and LCDs.
    for(int I:{0,1,5,2,3,4})
    {
        auto* Part=RailParts[I].Get();
        const bool Show=I==0 ? ScopeOwned : StationOwned;
        if((BindRail && (I==0 || I==1 || I==5)) || Part->IsVisible()!=Show)
            Part->SetVisibility(Show,true);
    }
    const bool OtherOwned=SlidingRail==1 ? InstrumentSetup.HasStation() : InstrumentSetup.HasScope();
    const int Other=OtherOwned ? (SlidingRail==1 ? InstrumentSetup.Station : InstrumentSetup.Scope) : -2000;
    const bool Preview=SlidingRail && !Vectra::FRailSetup::Obstruction(RailPreview,Other);
    const int ScopeY=Preview && SlidingRail==1 ? RailPreview : InstrumentSetup.Scope;
    const int SensorY=Preview && SlidingRail==2 ? RailPreview : InstrumentSetup.Station;
    const FVector ScopeAt(0.,double(ScopeY-488),0.), SensorAt(317.,double(SensorY),98.);
    if(RailParts[0]->GetRelativeLocation()!=ScopeAt) RailParts[0]->SetRelativeLocation(ScopeAt);
    if(RailParts[1]->GetRelativeLocation()!=SensorAt) RailParts[1]->SetRelativeLocation(SensorAt);
    if(!StationOwned) return;
    const auto T=Vectra::WorldTime(Mode->Simulation.ElapsedSeconds());
    const int Wind=RailWind(T);
    if(!bReducedMotion && !bTitle)
    {
        CupAngle=FMath::Fmod(CupAngle+GetWorld()->GetDeltaSeconds()*Wind*24.,360.);
        RailParts[2]->SetRelativeRotation(FRotator(0.,CupAngle,0.));
    }
    const int Key=(T.TemperatureF()+100)*1000+Wind*10+(T.Snow>.05f ? 3 : T.Rain>.05f ? 2 : T.Overcast>.4f ? 1 : 0);
    if(RailReadout==Key) return;
    RailReadout=Key;
    const FText Digits=FText::FromString(FString::Printf(TEXT("%d F\n%d MPH\n%s"),T.TemperatureF(),Wind,
        Vectra::LocalNews::Conditions(T)));
    for(int I=3;I<=4;++I) CastChecked<UTextRenderComponent>(RailParts[I].Get())->SetText(Digits);
}

bool AVectraLab::HandleInstruments(bool Allowed)
{
    if(!Walker) return false;
    const auto Press=[&](const FKey& K){return Press54(K);};
    const auto& Keys=Walker->Bindings;
    const bool Use=Press(Keys.Key(EKeys::E));
    const bool Back=Press(EKeys::Escape) || Press(EKeys::RightMouseButton);
    const bool Settings=Press(EKeys::F10);
    if((!Allowed || Settings || Back) && (SlidingRail || bInspectWeather))
    {
        SlidingRail=0;
        Walker->bUsingCamera=false;
        bInspectWeather=false;
        Walker->bInAlbum=false;
        UpdateInstruments();
        return !Settings && Allowed;
    }
    if(!Allowed) return false;
    const FVector From=Walker->EyeLocation()-Office->GetActorLocation();
    const FVector Ray=PlayerOwner->GetControlRotation().Vector();
    const auto Tap=[&](int Y)
    {
        if(!bMuted) Vectra::PlayFixture(GetWorld(),TEXT("ClampLock0"),Office->GetActorLocation()+
            FVector(316.,double(Y),112.),.24f);
    };
    const auto Remember=[&](const Vectra::FRailSetup& Change)
    {
        auto Before=InstrumentSetup;
        InstrumentSetup=Change;
        if(!SaveProgress(true)) {InstrumentSetup=Before; return false;}
        PreviousRail=Before;
        bRailUndo=true;
        return true;
    };
    const float Unit=FMath::Min(Canvas->SizeX/1600.f,Canvas->SizeY/900.f);
    const VectraUI::FStudioUI Panel(Canvas,(Canvas->SizeX-1600.f*Unit)*.5f,(Canvas->SizeY-900.f*Unit)*.5f,Unit);
    using namespace VectraUI;
    if(bInspectWeather)
    {
        if(Use) {bInspectWeather=false; Walker->bInAlbum=false; return true;}
        const auto T=Vectra::WorldTime(Mode->Simulation.ElapsedSeconds());
        const auto Next=Vectra::LocalNews::Outlook(T,3);
        const int Wind=RailWind(T);
        Panel.Rect(1062,178,478,488,StudioInk);
        Panel.Rect(1062,178,5,488,StudioLime);
        Panel.Type(TEXT("CHERRY HILL   /   OUTDOORS"),1095,220,21,StudioLime,600);
        Panel.Type(T.ClockText(),1507,220,20,StudioWhite,600,1.f);
        Panel.Type(FString::Printf(TEXT("%d F"),T.TemperatureF()),1094,291,55,StudioWhite,700);
        Panel.Body(Vectra::LocalNews::Conditions(T),1507,292,31,StudioWhite,1.f,195);
        Panel.Type(FString::Printf(TEXT("Wind   %d mph"),Wind),1096,354,23,StudioWhite,600);
        Panel.Body(Vectra::LocalNews::Surface(T),1507,354,22,StudioMuted,1.f,213);
        for(int I=0;I<20;++I) Panel.Rect(1097+I*20.5f,386,17,7,I<Wind ? StudioLime : Swatch(0x324143));
        Panel.Type(Vectra::LocalNews::NextChange(T),1096,432,24,StudioWhite,600);
        Panel.Type(FString::Printf(TEXT("%s    %d F    %s"),*Next.ClockText(),Next.TemperatureF(),
            Vectra::LocalNews::Conditions(Next)),1096,477,22,StudioMuted,500);
        Panel.Rect(1096,519,409,1,Swatch(0x37474A));
        Panel.Body(FString::Printf(TEXT("Workshop window    %d%% open"),FMath::RoundToInt(WindowOpen*100.f)),
            1096,557,22,StudioWhite);
        Panel.Type(Keys.Label(EKeys::E)+TEXT(" / Esc   Close"),1096,621,20,StudioMuted,600);
        return true;
    }
    const int Hit=RailTarget(InstrumentSetup,From,Ray);
    const auto RailAim=[&](){return From.Y+(317.-From.X)*Ray.Y/FMath::Max(.08,Ray.X);};
    if(!SlidingRail)
    {
        if(From.X<=101. || From.X>293.) return false;
        if(bRailUndo && Press(EKeys::Z))
        {
            auto Undo=PreviousRail;
            Undo.Sash=InstrumentSetup.Sash;
            if(Remember(Undo)) {bRailUndo=false; Tap(Undo.Scope);}
            UpdateInstruments();
            return true;
        }
        if((Hit!=1 && Hit!=2) || !Press(Keys.Key(EKeys::R))) return false;
        SlidingRail=Hit;
        Walker->bUsingCamera=true;
        RailPreview=Hit==1 ? InstrumentSetup.Scope : InstrumentSetup.Station;
        LastRailAim=RailAim();
        Tap(RailPreview);
        return true;
    }
    if(From.X<=101. || From.X>293.)
    {
        SlidingRail=0;
        Walker->bUsingCamera=false;
        UpdateInstruments();
        return true;
    }
    const double Y=RailAim();
    const int PrevPreview=RailPreview;
    if(Ray.X>.08 && FMath::Abs(Y-LastRailAim)>.55)
    {
        RailPreview=FMath::Clamp(FMath::RoundToInt(Y),275,735);
        LastRailAim=Y;
    }
    const int Nudge=int(Press(EKeys::MouseScrollUp)||Press(EKeys::Right))-
        int(Press(EKeys::MouseScrollDown)||Press(EKeys::Left));
    const bool Precise=PlayerOwner->IsInputKeyDown(EKeys::LeftShift) || PlayerOwner->IsInputKeyDown(EKeys::RightShift);
    RailPreview=FMath::Clamp(RailPreview+Nudge*(Precise ? 1 : 5),275,735);
    static double LastSlideAt=-10.;
    if(RailPreview!=PrevPreview && !bMuted && GetWorld()->GetTimeSeconds()-LastSlideAt>.22)
    {
        LastSlideAt=GetWorld()->GetTimeSeconds();
        Vectra::PlayFixture(GetWorld(),TEXT("RailSlide0"),Office->GetActorLocation()+FVector(316.,double(RailPreview),112.),.18f);
    }
    const bool OtherOwned=SlidingRail==1 ? InstrumentSetup.HasStation() : InstrumentSetup.HasScope();
    const int Other=OtherOwned ? (SlidingRail==1 ? InstrumentSetup.Station : InstrumentSetup.Scope) : -2000;
    const auto* Block=Vectra::FRailSetup::Obstruction(RailPreview,Other);
    if((Use || Press(EKeys::LeftMouseButton)) && !Block)
    {
        auto Proposal=InstrumentSetup;
        (SlidingRail==1 ? Proposal.Scope : Proposal.Station)=RailPreview;
        if((InstrumentSetup.Scope!=Proposal.Scope || InstrumentSetup.Station!=Proposal.Station) && Remember(Proposal)) Tap(RailPreview);
        SlidingRail=0;
        Walker->bUsingCamera=false;
        UpdateInstruments();
        return true;
    }
    const auto Hue=Block ? Swatch(0xFFBA62) : StudioLime;
    Panel.Rect(390,714,820,142,StudioInk);
    Panel.Type(SlidingRail==1 ? TEXT("TELESCOPE") : TEXT("WEATHER STATION"),414,741,20,StudioWhite,700);
    Panel.Body(Block ? FString(Block) : FString::Printf(TEXT("Ready to clamp   /   %d cm"),RailPreview-275),1186,741,22,Hue,1.f,475);
    for(int I=0;I<230;++I)
    {
        const auto Valid=!Vectra::FRailSetup::Obstruction(275+I*2,Other);
        Panel.Rect(418+I*3.32f,777,3.4f,6,Valid ? Swatch(0x7B9293) : Swatch(0x333D40));
    }
    Panel.Rect(415+(RailPreview-275)*1.66f,768,7,24,Hue);
    Panel.Type(TEXT("Aim   Slide     ")+Keys.PointerLabel()+TEXT("   Nudge     Shift   Fine     ")+Keys.Label(EKeys::LeftMouseButton)+TEXT("   Place     Esc   Cancel"),
        800,822,19,StudioWhite,600,.5f,774);
    Panel.Rect(796,446,8,8,Hue);
    return true;
}
