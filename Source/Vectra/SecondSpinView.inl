// SecondSpin owns the listing and receipt in Relay. The apartment handles the parcel.
const VectraUI::FStudioUI SpinUI(Canvas,Left,Top,Scale);
const int32 DailyPrice=Sim.SecondSpinPrice();
const int32 PaidPrice=Sim.SecondSpinSpent();
const int32 ListingPrice=PaidPrice ? PaidPrice : DailyPrice;
const int32 Spendable=Sim.GroceryBudget();
const bool CanOrder=PaidPrice==0 && DailyPrice<=Spendable;
if (!CanOrder || SpinQuote!=DailyPrice) SpinQuote=0;
const bool Reviewing=SpinQuote!=0;
const bool Banker=ListingPrice==12;
const bool Mushroom=ListingPrice==15;
const TCHAR* ListingName=Banker ? TEXT("Brass banker lamp") :
    Mushroom ? TEXT("Amber mushroom lamp") : TEXT("Avocado pleated lamp");
const TCHAR* ListingMaterial=Banker ? TEXT("Green glass shade and brass stem") :
    Mushroom ? TEXT("Amber glass dome and matching base") : TEXT("Olive fabric shade and glazed ceramic base");
const TCHAR* ListingWear=Banker ? TEXT("Patina around the foot. Glass is intact.") :
    Mushroom ? TEXT("One scuff near the foot. Glass is intact.") : TEXT("Faded folds and a small chip in the glaze.");
const FLinearColor SpinCream=Swatch(0xF7E7CD);
const FLinearColor SpinAmber=Swatch(0xF1BD80);
const FLinearColor SpinMuted=VectraUI::StudioMuted;
const FLinearColor SpinLine=VectraUI::StudioRule;

Box(80,109,1440,685,Graphite);
Box(118,145,680,610,Swatch(0x34271F));
Box(843,145,639,610,VectraUI::StudioPanel);

// Draw the product plate in one canvas batch, at the same scale as the listing.
TArray<FCanvasUVTri> LampPlate;
LampPlate.Reserve(1100);
const auto PlateTriangle=[&](FVector2D A,FVector2D B,FVector2D C,FLinearColor CA,FLinearColor CB,FLinearColor CC)
{
    const auto ToCanvas=[&](FVector2D P){ return FVector2D(Left+P.X*Scale,Top+P.Y*Scale); };
    auto& Face=LampPlate.AddDefaulted_GetRef();
    Face.V0_Pos=ToCanvas(A); Face.V1_Pos=ToCanvas(B); Face.V2_Pos=ToCanvas(C);
    Face.V0_Color=CA; Face.V1_Color=CB; Face.V2_Color=CC;
};
const auto PlateQuad=[&](FVector2D A,FVector2D B,FVector2D C,FVector2D D,FLinearColor CA,FLinearColor CB,FLinearColor CC,FLinearColor CD)
{
    PlateTriangle(A,B,C,CA,CB,CC);
    PlateTriangle(A,C,D,CA,CC,CD);
};
const auto PlateStrip=[&](float X,float Y,float W,float H,FLinearColor Upper,FLinearColor Lower)
{
    PlateQuad({X,Y},{X+W,Y},{X+W,Y+H},{X,Y+H},Upper,Upper,Lower,Lower);
};
const auto PlateOval=[&](float X,float Y,float RX,float RY,FLinearColor Center,FLinearColor Edge)
{
    for (int32 Segment=0;Segment<48;++Segment)
    {
        const float A=Segment*PI/24.f, B=(Segment+1)*PI/24.f;
        PlateTriangle({X,Y},{X+RX*FMath::Cos(A),Y+RY*FMath::Sin(A)},
            {X+RX*FMath::Cos(B),Y+RY*FMath::Sin(B)},Center,Edge,Edge);
    }
};
const auto WallDark=Swatch(0x382B23), WallLight=Swatch(0xA47250);
const auto FloorBack=Swatch(0x503625), FloorFront=Swatch(0x806049);
PlateStrip(118,145,680,455,WallDark,WallDark);
PlateOval(458,377,333,213,WallLight,WallDark);
PlateStrip(118,600,680,155,FloorBack,FloorFront);
PlateStrip(118,600,680,2,Swatch(0x987356),FloorBack);
PlateOval(499,653,235,42,Swatch(0x251D17),FMath::Lerp(FloorBack,FloorFront,53.f/155.f));
PlateOval(452,648,133,19,Swatch(0x1B1711),FMath::Lerp(FloorBack,FloorFront,48.f/155.f));

struct FSpinProfileRow { float Y,Radius; };
const auto LampProfile=[&](const FSpinProfileRow* Rows,int32 Count,FLinearColor Dark,FLinearColor Lit,int32 Pleats=0)
{
    constexpr float Center=451.f;
    const int32 Segments=Pleats ? Pleats*2 : 24;
    const auto Tone=[&](int32 Edge)
    {
        const float T=2.f*Edge/Segments-1.f;
        const float Light=FMath::Max(0.f,1.f-FMath::Square((T+.31f)*.79f));
        const float Fold=Pleats && Edge%2!=0 ? .60f : 1.f;
        return FMath::Lerp(Dark,Lit,Light*Fold);
    };
    for (int32 Row=0;Row+1<Count;++Row)
    {
        const auto A=Rows[Row], B=Rows[Row+1];
        for (int32 J=0;J<Segments;++J)
        {
            const float L=2.f*J/Segments-1.f, R=2.f*(J+1)/Segments-1.f;
            const auto LC=Tone(J), RC=Tone(J+1);
            PlateQuad({Center+A.Radius*L,A.Y},{Center+A.Radius*R,A.Y},
                {Center+B.Radius*R,B.Y},{Center+B.Radius*L,B.Y},LC,RC,RC,LC);
        }
    }
};

if (Banker)
{
    const auto BrassDark=Swatch(0x5F3C24), BrassLight=Swatch(0xE8BD77);
    const FSpinProfileRow Foot[]={{612,43},{616,72},{625,106},{635,113},{646,108}};
    const FSpinProfileRow Stem[]={{349,11},{370,12},{595,12},{609,22},{620,37}};
    const FSpinProfileRow Glass[]={{305,103},{312,126},{328,140},{351,151},{380,166},{394,170}};
    LampProfile(Foot,UE_ARRAY_COUNT(Foot),BrassDark,BrassLight);
    LampProfile(Stem,UE_ARRAY_COUNT(Stem),BrassDark,BrassLight);
    PlateOval(451,394,170,18,Swatch(0xCDDE98),Swatch(0x234A39));
    LampProfile(Glass,UE_ARRAY_COUNT(Glass),Swatch(0x10352B),Swatch(0x62A776));
    PlateOval(402,324,81,3,Swatch(0xBDE6A6),Swatch(0x5C976F));
}
else if (Mushroom)
{
    const FSpinProfileRow Pedestal[]={{420,29},{475,34},{535,41},{576,53},{610,70},{632,76},{648,71}};
    const FSpinProfileRow Dome[]={{269,3},{271,26},{276,53},{285,77},{298,100},{315,121},
        {335,138},{359,151},{381,160},{399,164},{414,159}};
    LampProfile(Pedestal,UE_ARRAY_COUNT(Pedestal),Swatch(0x73341B),Swatch(0xDE8945));
    PlateOval(451,414,160,15,Swatch(0xFFE2A0),Swatch(0xA65D31));
    LampProfile(Dome,UE_ARRAY_COUNT(Dome),Swatch(0x964321),Swatch(0xF6B458));
    PlateOval(397,327,48,6,Swatch(0xFFD892),Swatch(0xF3AE57));
}
else
{
    const FSpinProfileRow Ceramic[]={{415,20},{478,23},{490,33},{506,48},{531,61},{560,70},
        {597,72},{625,62},{648,45}};
    const FSpinProfileRow Fabric[]={{274,65},{281,70},{430,142},{441,145}};
    const FSpinProfileRow Hem[]={{435,144},{442,146},{446,143}};
    LampProfile(Ceramic,UE_ARRAY_COUNT(Ceramic),Swatch(0x363B25),Swatch(0x899B54));
    PlateOval(451,441,146,18,Swatch(0xD3B76D),Swatch(0x565734));
    LampProfile(Fabric,UE_ARRAY_COUNT(Fabric),Swatch(0x6C673D),Swatch(0xC8C282),18);
    LampProfile(Hem,UE_ARRAY_COUNT(Hem),Swatch(0x514E2C),Swatch(0x9B945A));
    PlateOval(451,276,65,6,Swatch(0x5C5734),Swatch(0xA49B60));
}
Canvas->K2_DrawTriangle(nullptr,MoveTemp(LampPlate));
if (Banker)
{
    // Pull chain and the rubbed edge of the brass foot.
    SpinUI.Line(565,386,565,489,Swatch(0xC6A673),2);
    for (int32 Bead=0;Bead<14;++Bead) Box(564,389+Bead*7,3,3,SpinCream);
    Round(560,485,10,17,5,Swatch(0xDEB270));
    SpinUI.Line(368,636,401,639,Swatch(0xA07A4F),2);
}
else if (Mushroom)
{
    SpinUI.Line(489,626,503,620,Swatch(0xF1AE72),1);
    SpinUI.Line(494,629,504,625,Swatch(0xBC6338),2);
}
else
{
    SpinUI.Line(511,596,516,591,Swatch(0xC3A779),3);
    SpinUI.Line(511,596,513,600,Swatch(0xAC9062),2);
}
SpinUI.Type(TEXT("SECONDHAND  /  CHERRY HILL"),147,179,19,SpinCream,600);
SpinUI.Type(TEXT("ITEM ILLUSTRATION"),147,724,17,SpinCream,600);

const double SecondsLeft=SpinDue-Sim.ElapsedSeconds();
const bool InTransit=PaidPrice && SpinPlace==0 && SecondsLeft>0.;
FString Status, NextAction, ActionLabel;
FLinearColor StatusTint=SpinAmber;
if (!PaidPrice)
{
    Status=TEXT("LAMP OF THE DAY");
    ActionLabel=Reviewing ? TEXT("Pay ")+Money(ListingPrice) : TEXT("Buy  ")+Money(ListingPrice);
    NextAction=Reviewing ? TEXT("One payment. Delivery to your front door.") :
        TEXT("One listing per day. One lamp per company.");
}
else
{
    ActionLabel=TEXT("Back to desktop");
    const FString UseKey=Walker->Bindings.Label(EKeys::E);
    if (InTransit)
    {
        Status=TEXT("IN TRANSIT  /  ")+Digits(FMath::CeilToInt32(SecondsLeft))+TEXT(" s");
        NextAction=TEXT("Esc twice to stand. Delivery is to the front door.");
    }
    else if (SpinPlace==0)
    {
        Status=TEXT("AT YOUR FRONT DOOR");
        NextAction=TEXT("Esc twice to stand. Press ")+UseKey+TEXT(" at the carton to unpack.");
    }
    else if (SpinPlace==1)
    {
        Status=TEXT("READY TO PLACE");
        NextAction=TEXT("Aim along the TV stand. ")+UseKey+TEXT(" to place.");
    }
    else
    {
        Status=TEXT("INSTALLED");
        NextAction=TEXT("Aim at the lamp. ")+UseKey+TEXT(" to switch, Shift+")+UseKey+TEXT(" to move.");
        StatusTint=Signal;
    }
}

constexpr float DetailX=881.f, DetailRight=1444.f;
if (!Status.IsEmpty())
{
    SpinUI.Chip(DetailX,165,240,32,Swatch(0x26201B),6.f);
    SpinUI.Type(Status,DetailX+12,181,17,StatusTint,600,0,216);
}
SpinUI.Type(ListingName,DetailX,239,49,White,700,0,DetailRight-DetailX);
SpinUI.Body(ListingMaterial,DetailX,296,24,White,0,DetailRight-DetailX);
SpinUI.Rect(DetailX,329,DetailRight-DetailX,1,SpinLine);
SpinUI.Type(TEXT("CONDITION"),DetailX,357,17,SpinMuted,600);
SpinUI.Body(ListingWear,DetailX,388,22,White,0,DetailRight-DetailX);
SpinUI.Rect(DetailX,421,DetailRight-DetailX,1,SpinLine);
SpinUI.Type(PaidPrice ? TEXT("Paid") : TEXT("Listing price"),DetailX,464,24,White,600);
SpinUI.Type(Money(ListingPrice),DetailRight,464,46,SpinCream,700,1);
SpinUI.Body(TEXT("Parts and equipment reserved"),DetailX,511,20,SpinMuted);
SpinUI.Type(Money(Sim.PartsReserve()+Sim.Equipment().Remaining()),DetailRight,511,22,White,500,1);
SpinUI.Body(TEXT("Spendable cash"),DetailX,543,20,SpinMuted);
SpinUI.Type(Money(Spendable),DetailRight,543,22,White,500,1);
if (Reviewing)
{
    SpinUI.Body(TEXT("Spendable after purchase"),DetailX,575,20,White);
    SpinUI.Type(Money(Spendable-ListingPrice),DetailRight,575,22,Signal,500,1);
}
SpinUI.Rect(DetailX,600,DetailRight-DetailX,1,SpinLine);
SpinUI.Body(NextAction,DetailX,630,21,White,0,DetailRight-DetailX);

constexpr float ButtonY=665.f, ButtonH=56.f;
const float ButtonW=Reviewing ? 363.f : (DetailRight-DetailX);
const bool ActionEnabled=CanOrder || PaidPrice!=0;
const bool ActionHot=ActionEnabled && Over(DetailX,ButtonY,ButtonW,ButtonH);
const bool CancelHot=Reviewing && Over(1263,ButtonY,181,ButtonH);
SpinUI.Field(DetailX,ButtonY,ButtonW,ButtonH,ActionEnabled ? Signal : SpinLine,
    ActionEnabled ? (ActionHot ? HoverLime : Signal) : SurfaceUI,ActionEnabled);
SpinUI.Type(ActionEnabled ? ActionLabel : FString(TEXT("Insufficient spendable cash")),DetailX+18,693,
    22,ActionEnabled ? Graphite : SpinMuted,600,0,ButtonW-119.f);
if (ActionEnabled) SpinUI.Type(TEXT("Enter"),DetailX+ButtonW-17,693,17,Graphite,600,1);
if (Reviewing)
{
    SpinUI.Field(1263,ButtonY,181,ButtonH,CancelHot ? White : SpinLine,
        CancelHot ? SurfaceUI : VectraUI::StudioPanel,CancelHot);
    SpinUI.Type(TEXT("Cancel"),1281,693,19,White,600,0,88);
    SpinUI.Type(TEXT("Bksp"),1428,693,16,SpinMuted,500,1,66);
}
if (Reviewing && ((Click && CancelHot) || Pressed(EKeys::BackSpace)))
{
    SpinQuote=0;
    AllowClickAt=Clock+.52;
    Cue(Vectra::UiBack);
    return;
}
// The same guard covers a double-click and switching immediately from mouse to Enter.
if (ActionEnabled && Clock>=AllowClickAt && ((Click && ActionHot) || Pressed(EKeys::Enter)))
{
    if (PaidPrice)
    {
        OpenPage(0);
    }
    else if (!Reviewing)
    {
        SpinQuote=DailyPrice;
        Cue(Vectra::UiOpen);
    }
    else
    {
        SpinQuote=0;
        BuySpinLamp(DailyPrice);
    }
    AllowClickAt=Clock+.52;
}
