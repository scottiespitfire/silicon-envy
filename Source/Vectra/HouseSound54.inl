// Included inside Vectra::Acoustics after FPointVoice and FNeighborhoodVoice.
// The private room and Airwaves originals remain immutable. Assemble short
// grouped movements once at warmup so a three-part action uses a single voice.
struct FHouseLibrary54
{
    using FClip=TArray<int16>;
    FClip Return[2],Bird[2],Washer,Engine;

    static void Add(FClip& Clip,const TCHAR* Name,float Delay,float Weight)
    {
        TArray<float> Take;
        if(!CopyRecording(Name,Take)) return;
        const int32 Offset=FMath::RoundToInt(Delay*Rate);
        if(Offset+Take.Num()>Clip.Num()) Clip.SetNumZeroed(Offset+Take.Num());
        for(int32 I=0;I<Take.Num();++I)
        {
            auto& Value=Clip[Offset+I];
            Value=int16(FMath::Clamp(Value+32767.f*Weight*Take[I],-31000.f,31000.f));
        }
    }

    // Two short irregular calls, each with a rising whistle, a broken
    // descending answer and a quieter final chirp. Only on the rail.
    static void Call(FClip& Clip,float At,float Seconds,float First,float Last,float Strength)
    {
        const int32 Start=FMath::RoundToInt(At*Rate),Length=FMath::RoundToInt(Seconds*Rate);
        Clip.SetNumZeroed(Start+Length);
        float Phase=0.f;
        for(int32 I=0;I<Length;++I)
        {
            const float T=float(I)/Length;
            const float Bend=FMath::Sin(UE_PI*T);
            const float Hz=FMath::Lerp(First,Last,T)+360.f*Bend+72.f*FMath::Sin(17.f*T)*T;
            Phase+=2.f*UE_PI*Hz/Rate;
            if(Phase>2.f*UE_PI) Phase-=2.f*UE_PI;
            const float Air=.84f+.16f*FMath::Sin(27.f*T);
            Clip[Start+I]=int16(Strength*Bend*Bend*Air*(FMath::Sin(Phase)+.086f*FMath::Sin(Phase*2.f)));
        }
    }

    FHouseLibrary54()
    {
        for(int32 I=0;I<2;++I)
        {
            auto& Steps=Return[I];
            Add(Steps,I ? TEXT("HardHD1") : TEXT("HardHD5"),0.f,5.7f);
            Add(Steps,I ? TEXT("HardHD6") : TEXT("HardHD2"),.46f+.06f*I,6.f);
            Add(Steps,I ? TEXT("KeyLift1") : TEXT("KeyLift0"),.84f+.1f*I,1.25f);
            Add(Steps,TEXT("Latch"),1.59f+.23f*I,.86f);
            Add(Steps,TEXT("Hinge"),2.18f+.23f*I,.77f);
            Add(Steps,I ? TEXT("CabinetHD1") : TEXT("CabinetHD0"),3.54f+.41f*I,.7f);
            if(!Steps.ContainsByPredicate([](int16 Value){return Value!=0;})) Steps.Reset();
            Call(Bird[I],0.f,.164f,1730.f,2570.f+I*145.f,8200.f);
            Call(Bird[I],.231f+.06f*I,.135f,2830.f,1780.f,6800.f);
            Call(Bird[I],.56f+.14f*I,.119f,1840.f,2140.f+I*440.f,5200.f);
        }
        // A short fill and an uneven spin upstairs. The slow settling
        // thuds are the cabinet take heard through the floor.
        Add(Washer,TEXT("Tap"),0.f,.62f);
        Add(Washer,TEXT("DeskFan"),1.48f,.50f);
        Add(Washer,TEXT("Upstairs1"),2.75f,.64f);

        // Offscreen startup: weight of the door, starter, engine picking up.
        Add(Engine,TEXT("WoodSettle0"),0.f,.61f);
        Add(Engine,TEXT("PumpHD0"),.82f,.38f);
        Add(Engine,TEXT("Traffic1"),1.1f,.76f);
        for(int32 I=0;I<Engine.Num();++I)
        {
            const float T=I/float(Rate);
            const float Rev=FMath::SmoothStep(1.42f,2.26f,T);
            const float Amp=FMath::SmoothStep(1.06f,1.5f,T)*(1.f-FMath::SmoothStep(2.2f,5.4f,T));
            if(Amp<=0.f) continue;
            // Integrate the slope of the climb through the first gear.
            const float X=T-1.06f;
            const float Phase=2.f*UE_PI*(45.f*X+5.7f*X*X);
            const float Cylinder=FMath::Sin(Phase)+.42f*FMath::Sin(2.f*Phase+.45f);
            Engine[I]=int16(FMath::Clamp(Engine[I]+Amp*(840.f+654.f*Rev)*Cylinder,-31000.f,31000.f));
        }
    }

    const FClip* Take(EHouse54 Event,int Variant) const
    {
        using E=EHouse54;
        switch(Event)
        {
            case E::Key: return &Return[Variant];
            case E::Laundry: return &Washer;
            case E::TV: return StudioMaster(Variant ? TEXT("Report9") : TEXT("Report6"));
            case E::Hall: return StudioMaster(TEXT("Party"));
            case E::Dog: return StudioMaster(Variant ? TEXT("Bark1") : TEXT("Bark0"));
            case E::Van: return StudioMaster(TEXT("Truck"));
            case E::Ignition: return &Engine;
            case E::Robin: return &Bird[Variant];
            default: return nullptr;
        }
    }
};

static const FHouseLibrary54& HouseLibrary54()
{
    static const FHouseLibrary54 Library;
    return Library;
}

struct FHouse54
{
    FPointVoice Source;
    FHouseSchedule54 Schedule;
    EHouse54 Active=EHouse54::Quiet;
    int Route=0;

    void Update(UWorld* World,const FInWorldTime& Time,const FVector& Origin,float Outside,float Workshop,
                float Open,float Front,double Departure,float Level,bool Garage,bool Speech,
                const FNeighborhoodVoice& Street)
    {
        using E=EHouse54;
        const double Now=Time.Seconds;
        const bool Skip=Now<Schedule.Prior || Now-Schedule.Prior>2.;
        if(Skip || Level<=0.f) Source.Stop();
        Source.Advance(World->GetDeltaSeconds());
        const bool Clear=Level>0.f && !Street.Sound.Voice.IsValid() && !Source.Voice.IsValid() && !Speech;
        const auto Start=Schedule.Poll(Now,Time.Hour,Time.Day,Departure,Garage,
                                       Time.Rain<.5f && Time.Snow<.1f,Clear);
        const TArray<int16>* Clip=nullptr;
        if(Start!=E::Quiet)
        {
            Active=Start;
            Route=int(FMath::Fmod(Now,102.)/34.);
            Clip=HouseLibrary54().Take(Start,Schedule.Variant);
            if(!Clip || Clip->IsEmpty()) return;
        }
        else if(!Source.Voice.IsValid()) return;

        const double Side=Schedule.Variant ? 1. : -1.;
        const float Hall=Front*(1.f-Workshop);
        const float Aperture=Garage ? Open : FMath::Lerp(Open,1.f,Outside);
        const float Inside=(1.f-Outside)*(1.f-.48f*Workshop);
        FVector Point;
        float Volume=0.f,Hz=0.f,Range=1300.f;
        switch(Active)
        {
            case E::Hall:
            case E::Key:
            case E::Dog:
                Point=FVector(-219.+(76.+132.*Hall)*Side,-277.-59.*Hall,Active==E::Dog ? 62. : 124.);
                Volume=(Active==E::Hall ? .042f : Active==E::Key ? .065f : .026f)*Inside*(.46f+.54f*Hall);
                Hz=Active==E::Hall ? 410.f+240.f*Hall : 830.f+2990.f*Hall;
                break;
            case E::Laundry:
            case E::TV:
                Point=FVector(-369.,Active==E::Laundry ? 161. : -18.,Active==E::Laundry ? 342. : 114.);
                Volume=(Active==E::Laundry ? .033f : .016f)*Inside;
                Hz=Active==E::Laundry ? 540.f : 370.f;
                break;
            case E::Robin:
                Point=FVector(322.,Route==0 ? 318. : Route==1 ? 356. : 302.,112.);
                Volume=.021f*(.13f+.87f*Aperture)*(Time.Season==3 ? .57f : 1.f);
                Hz=1390.f+4620.f*Aperture;
                break;
            default:
            {
                const float Progress=Clip ? 0.f : FMath::SmoothStep(1.5f,Source.Length,Source.Age);
                Point=Garage ? FVector(-140.+Side*Progress*620.,-481.,66.) :
                    FMath::Lerp(FVector(68.,-121.,143.),FVector(310.+Side*Progress*770.,-993.,57.),double(Outside));
                Range=2680.f;
                Volume=(Active==E::Van ? .049f : .040f)*(.42f+.58f*Aperture);
                Hz=720.f+2350.f*Aperture;
                break;
            }
        }
        const float Priority=Speech ? .18f : Street.Sound.Voice.IsValid() ? .37f : 1.f;
        Source.Place(World,Clip,Origin+Point,Level*Volume*Priority,Hz,
                     (Active==E::TV ? 1.f : Active==E::Laundry ? .82f : .992f+.029f*Schedule.Variant),Range);
        if(Clip && Source.Voice.IsValid())
            UE_LOG(LogTemp,Display,TEXT("ENV_AUDIO house=%d variant=%d"),int(Active),Schedule.Variant);
    }
};
