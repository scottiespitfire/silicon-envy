if (bHouseholdShop)
{
#include "HouseholdView.inl"
    return;
}

// Circuit Supply. The five lines use the same prices, counts and order as the carton.
// Each catalogue illustration reuses a cached set of display-scale triangles.
static_assert(Vectra::PartCount==5);
const bool BlueprintHot=Over(108,729,251,51);
const bool ClientHot46=!Purchased && Over(105,152,258,62);
if ((Click && (BlueprintHot || ClientHot46)) || Pressed(Walker->Bindings.AppKey(EKeys::F)))
{
    const bool Choose46=Click && ClientHot46;
    VenturePage=Choose46 ? 0 : 1;
    VentureRow=Choose46 ? CustomBuyer : 4;
    VentureNote.Reset(); Cue(Vectra::UiOpen);
    AllowClickAt=Clock+.22;
    return;
}
const auto& SupplySpec=Sim.BuildSpec();
const int32 FanCount=Sim.Foundry().Fans(Sim.JobIndex());
const int32 SupplyCapacity=Sim.Capacity(Sim.JobIndex());
const FKey AddKeys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five};
const bool FillLine=PlayerOwner->IsInputKeyDown(EKeys::LeftShift) || PlayerOwner->IsInputKeyDown(EKeys::RightShift);
const bool Guided=StarterJob || !Vectra::BulkAddUnlocked(Sim.Tier());
const auto NextMissing=[&]()->int32{
    for (int32 I=0; I<Vectra::PartCount; ++I)
        if (Sim.CartCount(I)<Sim.Required(I)) return I;
    return INDEX_NONE;
};
const auto ChangeLine=[&](int32 Item,int32 Delta){
    ShopRow=Item;
    if (Sim.ChangeCart(Item,Delta,Revision)) Cue(Delta>0 ? Vectra::UiAdd : Vectra::UiRemove);
};
const auto CardX=[](int32 I){ return 420.f+(I%3)*351.f; };
const auto CardY=[](int32 I){ return 211.f+(I/3)*282.f; };
const auto AdjustHot=[&](int32 I,int32 Sign){
    return Over(CardX(I)+(Sign>0 ? 267.f : 159.f),CardY(I)+206,44,44);
};
// All five products stay visible. The category index focuses a component
// without changing the basket. Cooling has a sink and a separate shroud.
const auto CategoryY=[](int32 I){return 276.f+54.f*I;};
for (int32 I=0; I<4; ++I)
{
    if (!Click || !Over(103,CategoryY(I),263,48)) continue;
    if (I<3) ShopRow=I;
    else if (ShopRow==3) ShopRow=4;
    else if (ShopRow==4) ShopRow=3;
    else ShopRow=Sim.CartCount(3)==1 && !Sim.CartCount(4) ? 4 : 3;
    Cue(Vectra::UiNavigate);
}
const bool FillHot=Over(1143,615,282,50);
// Resolve a single target before the input. A click on the highlighted product
// must never cascade to another line, even when it completes the order.
const int32 Suggested=NextMissing();
const bool ProductHot=Guided && Suggested!=INDEX_NONE &&
    Over(CardX(Suggested),CardY(Suggested),326,205);
const bool FillRequest=!Purchased && Suggested!=INDEX_NONE &&
    ((Click && (FillHot || ProductHot)) || Pressed(Walker->Bindings.AppKey(EKeys::A)));
if (FillRequest)
{
    if (Guided) ChangeLine(Suggested,Sim.Required(Suggested)-Sim.CartCount(Suggested));
    else
    {
        // Each successful change advances the revision. Preserve existing quantities.
        bool Changed=false;
        for(int32 I=Suggested; I<Vectra::PartCount; ++I)
        {
            const int32 Missing=Sim.Required(I)-Sim.CartCount(I);
            if (Missing>0 && Sim.ChangeCart(I,Missing,Sim.Revision())) Changed=true;
        }
        if (Changed) Cue(Vectra::UiAdd);
    }
}
else
{
    // Let keyboard users select any line to remove a part without adding one first.
    if (Pressed(EKeys::Up)) ShopRow=(ShopRow+Vectra::PartCount-1)%Vectra::PartCount;
    if (Pressed(EKeys::Down)) ShopRow=(ShopRow+1)%Vectra::PartCount;
    if (!Purchased && Pressed(Walker->Bindings.AppKey(EKeys::BackSpace))) ChangeLine(ShopRow,-1);
    for(int32 I=0;I<Vectra::PartCount;++I)
    {
        if (Click && Over(CardX(I),CardY(I),326,265)) ShopRow=I;
        if (Purchased) continue;
        const int32 Missing=Sim.Required(I)-Sim.CartCount(I);
        if (Pressed(AddKeys[I])) ChangeLine(I,FillLine?Missing:1);
        else if (Click && AdjustHot(I,1)) ChangeLine(I,1);
        else if (Click && AdjustHot(I,-1)) ChangeLine(I,-1);
        else if (Click && Missing>0 && Over(CardX(I)+12,CardY(I)+208,110,40)) ChangeLine(I,Missing);
    }
}

// The selected part stays put while the player reads the guide, including
// when navigating with the keyboard and the pointer rests over another card.
const int32 PreviewLine=ShopRow;
const int32 NextLine=NextMissing();
const int32 GuidedLine=Guided && !Purchased ? NextLine : INDEX_NONE;
const FLinearColor Stone=VectraUI::Swatch(0x3C4854), CardBase=VectraUI::Swatch(0x22282E);
const FLinearColor Granite=VectraUI::Swatch(0x526273), ProductDetail=VectraUI::Swatch(0xBAC4CC);
const FLinearColor Guide=VectraUI::Swatch(0xB6E972);
const int32 Subtotal=Sim.CartTotal();
int32 Count=0;
for (int32 I=0; I<Vectra::PartCount;++I) Count+=Sim.CartCount(I);
const int32 Needed=Sim.Pieces();
const bool Full=Count==Needed;
const bool CanPay=Sim.CartReady();
const int32 GearDue=Sim.Equipment().Remaining();
const bool SetupNeeded=!Purchased && !Sim.Equipment().BuildReady();
// A partial cart cannot be purchased. Project the entire required kit and
// only unbought equipment. A receipt shows today's balance without a debit.
const int32 StoreBalance=Purchased ? Sim.Cash() : Sim.Cash()-Sim.PartsCost()-GearDue;
const bool StoreShort=!Purchased && StoreBalance<0;
const FString SupplyID=FString::Printf(TEXT("CS-%04d"),Sim.JobIndex()+1);
const FString MemoryLine=Digits(Sim.Required(Vectra::MemoryItem))+TEXT(" x ")+GB(Target.PackageGB);
// Qualification describes new stock, never the measured state of an old or repaired card.
const bool NoraQuote=StarterJob && !EliJob && !CustomBuyer && !Purchased;
const FString SupplyPower=Digits(Target.PowerWatts)+(Target.PowerWatts<=75 ?
    TEXT(" W  /  Slot power only") : TEXT(" W  /  Riser + auxiliary lead"));
const auto StoreCheck=[&](float X,float Y,FLinearColor Color){
    Stroke(X,Y,X+5,Y+5,Color,2.5); Stroke(X+5,Y+5,X+15,Y-7,Color,2.5);
};
// A company pin independent of the vendor. Reading an offer, changing the
// buyer or completing the checklist never spends cash.
Box(80,109,307,685,Graphite);
Box(384,109,3,685,Hairline);
Box(80,109,304,3,Mint);
Box(109,128,15,3,Guide);
Box(112,131,9,8,Guide);
Box(107,139,19,3,Guide);
Box(115,142,3,6,Guide);
Text(TEXT("PINNED JOB"),137,126,18,Guide,0,true,131);
Text(HasReply ? TEXT("APPROVED") : Paid ? TEXT("PAID") : Purchased ? TEXT("LOCKED") : TEXT("DRAFT"),
    359,126,17,Purchased ? Guide : WarnAmber,1,true,94);
Round(105,152,258,62,5,ClientHot46 ? Raised : SurfaceUI);
Text(DeskRecipient,114,156,22,White,0,true,155);
Text(GB(SupplyCapacity),354,157,21,Guide,1,true,73);
Text(CurrentModel,114,185,18,ProductDetail,0,false,142);
Text(Purchased ? TEXT("Agreed") : TEXT("Edit buyer"),354,185,17,ClientHot46 ? White : Purchased ? ProductDetail : Guide,1,true,90);
Text(Money(Sim.PriceFor(Sim.JobIndex()))+TEXT(" base   /   ")+Digits(Sim.RequiredScore())+TEXT(" pts"),
    109,219,18,White,0,true,251);
Text(Purchased ? TEXT("Buyer and parts locked") : TEXT("Parts checkout locks the buyer"),109,244,17,ProductDetail,0,false,251);
const TCHAR* Groups[]={TEXT("PCB"),TEXT("GPU"),TEXT("Memory"),TEXT("Heatsink"),TEXT("Fan shroud")};
for (int32 I=0; I<4; ++I)
{
    const float Y=CategoryY(I);
    const bool Active=I==FMath::Min(PreviewLine,3);
    const bool Hot=Over(108,Y,251,48);
    if (Active || Hot) Round(108,Y,251,48,4,Active ? Focus : Raised);
    if (Active) Box(108,Y+9,3,30,Mint);
    // Preserve the cooling group's click-to-cycle target while showing both parts.
    for (int32 Part46=I; Part46<=(I==3 ? 4 : I); ++Part46)
    {
        const int32 Have=Sim.CartCount(Part46), Need=Sim.Required(Part46);
        const float Row46=Y+(I<3 ? 13.f : Part46==3 ? 2.f : 25.f);
        const bool Focus46=PreviewLine==Part46;
        Text(Groups[Part46],122,Row46,I<3 ? 22 : 18,Focus46 ? Guide : White,0,Focus46,99);
        if (Have==Need) StoreCheck(256,Row46+12,Guide);
        else if (Part46==GuidedLine) Text(TEXT("Next"),262,Row46+2,17,Guide,1,true);
        Readout(Digits(Have)+TEXT(" / ")+Digits(Need),344,Row46+1,19,Have==Need ? Guide : ProductDetail,1);
    }
}

// Footprint layout follows the mat. Four pads run along the upper and lower
// edges. Additional pairs flank the processor on the larger contracts.
const FLinearColor Track=VectraUI::Swatch(0x687F8D);
Round(108,510,251,107,4,SurfaceUI);
const auto Outline=[&](float X,float Y,float W,float H,FLinearColor Color)
{
    Round(X,Y,W,H,3,Color);
    Round(X+1.5f,Y+1.5f,W-3,H-3,2,SurfaceUI);
};
const FLinearColor BoardTint=PreviewLine==0 ? Guide : Track;
Outline(128,523,212,80,BoardTint);
for (int32 I=0;I<17;++I) Box(156+I*4,603,2.5f,5,BoardTint);
for (int32 I=0;I<5;++I)
{
    Box(140,535+I*12,11,7,BoardTint);
    Box(312,535+I*12,16,7,BoardTint);
    Box(154,537+I*12,26,1.6f,BoardTint);
    Box(288,537+I*12,21,1.6f,BoardTint);
}
Outline(214,543,40,40,PreviewLine==1 ? Guide : Track);
Round(219,548,30,30,2,PreviewLine==1 ? Guide : Track);
for (int32 I=0;I<FMath::Max(Sim.Catalog(Vectra::MemoryItem).Required,Sim.Required(Vectra::MemoryItem));++I)
{
    const bool Side=I>=4;
    const float X=Side ? (I%2 ? 260.f : 194.f) : (I%2 ? 236.f : 215.f);
    const float Y=Side ? (I<6 ? 545.f : 565.f) : (I<2 ? 527.f : 586.f);
    const bool RequiredPad=I<Sim.Required(Vectra::MemoryItem);
    const bool InCart=I<Sim.CartCount(Vectra::MemoryItem);
    const float W=Side?14.f:17.f, H=Side?16.f:12.f;
    Round(X,Y,W,H,2,!RequiredPad ? Hairline : PreviewLine==2 ? Guide : Track);
    if (RequiredPad && !InCart && PreviewLine==2) Box(X+2,Y+2,W-4,H-4,SurfaceUI);
}
if (PreviewLine==3)
{
    Outline(145,533,178,60,Guide);
    for (int32 J=0;J<32;++J) Box(151+5.35f*J,538,2,50,Guide);
}
if (PreviewLine==4)
{
    Outline(138,529,192,68,Guide);
    for (int32 Fan=0;Fan<FanCount;++Fan)
    {
        const float U=234.f+(Fan-(FanCount-1)*.5f)*(FanCount==3 ? 62.f : 94.f);
        Round(U-28,535,56,56,28,Guide);
        Round(U-26,537,52,52,26,SurfaceUI);
        for (int32 J=0;J<7;++J)
        {
            const float Angle=2*PI*J/7;
            Stroke(U,563,U+20*FMath::Cos(Angle),563+20*FMath::Sin(Angle),Guide,4);
        }
        Round(U-6,557,12,12,6,Guide);
    }
}
const TCHAR* PartUse[]={TEXT("Prepared board"),TEXT("GPU package"),TEXT("Memory modules"),
    TEXT("Heatsink"),FanCount==1 ? TEXT("Single fan") : FanCount==3 ? TEXT("Triple fan") : TEXT("Dual-fan shroud")};
const FString Purpose[]={DeskPlatform+TEXT(" routes power"),TEXT("The GPU draws each"),
    TEXT("Each module holds ")+GB(Target.PackageGB),SupplySpec.Interface==2 ? TEXT("Liquid metal moves heat") : TEXT("Paste transfers heat"),FanCount==1 ? TEXT("The fan moves air") : TEXT("The fans move air")};
const TCHAR* PurposeEnd[]={TEXT("and data to the chips."),TEXT("frame of the city test."),
    TEXT("of textures and frames."),TEXT("from the chip to the fins."),TEXT("through the metal fins.")};
Text(NoraQuote && Full ? TEXT("Optional Relay  /  +$25") : PartUse[PreviewLine],113,635,23,White,0,true,246);
if (NoraQuote && Full)
{
    Text(SupplyCapacity==8 ? TEXT("Pass at 60+ FPS in turn") : TEXT("Requires an 8 GB card."),113,670,20,ProductDetail,0,false,246);
    Text(SupplyCapacity==8 ? TEXT("and 115 W peak or less.") : TEXT("Regular sale still valid."),113,697,20,ProductDetail,0,false,246);
}
else if (PreviewLine==3)
{
    Text(Purchased ? TEXT("Kit locked at checkout.") : Walker->Bindings.AppLabel(EKeys::F)+TEXT("   Blueprint  /  Contact"),113,670,20,ProductDetail,0,false,246);
    Text(SupplySpec.Interface==2 ? TEXT("Tape before applying.") : Purchased ? TEXT("Clean and reapply paste.") :
        TEXT("Liquid metal adds $7."),113,697,20,ProductDetail,0,false,246);
}
else if (NoraQuote && PreviewLine==1)
{
    Text(TEXT("Grade 1.00+ at delivery."),113,670,20,ProductDetail,0,false,246);
    Text(TEXT("Test any tune in Relay."),113,697,20,ProductDetail,0,false,246);
}
else
{
    Text(Purpose[PreviewLine],113,670,20,ProductDetail,0,false,246);
    Text(PurposeEnd[PreviewLine],113,697,20,ProductDetail,0,false,246);
}
Round(108,729,251,51,5,BlueprintHot ? Bright : Raised);
Text(Walker->Bindings.AppLabel(EKeys::F)+TEXT("   Blueprint / Contact"),233,743,21,BlueprintHot ? Ink : Guide,.5f,true,224);

Round(420,132,36,36,6,Mint);
for(int32 I=0;I<3;++I) Stroke(428,145+I*6,448,140+I*6,Ink,3);
Text(TEXT("Circuit Supply"),469,132,31,White,0,true,407);
const FString SupplyBrief=MemoryLine+TEXT("    /    ")+SupplyPower;
Text(SupplyBrief+TEXT("    /    ")+Money(Sim.PartsCost())+(Purchased ? TEXT(" paid") : TEXT(" kit total")),
    420,173,21,ProductDetail,0,false,714);
Text(Purchased ? TEXT("Paid in full") : TEXT("Free delivery"),1446,136,22,Guide,1,true);
Text(Purchased ? SupplyID :
    Digits(FMath::RoundToInt(Vectra::FCompanySimulation::DeliverySeconds))+TEXT(" seconds to your door"),
    1446,170,19,ProductDetail,1);
if (Sim.JobIndex()>=1)
{
    const auto TrendNow=Vectra::CurrentMarketTrend(Sim.ElapsedSeconds());
    Round(888,132,316,28,5,FLinearColor(.08f,.16f,.12f,1.f));
    Text(Vectra::TrendBadge(TrendNow),1046,138,13,Guide,.5f,true,302.f);
}

// Power is bundled into the PCB price. These are deltas against the
// reference option, not a second checkout charge or a guaranteed pass.
const TCHAR* PowerChoice=SupplySpec.Power==2 ? TEXT("Efficient    +$6 / -5% load") :
    SupplySpec.Power==1 ? TEXT("Economy    -$2 / +4% load") : TEXT("Efficient option   +$6 / -5% load");
const FString PartDetails[]={
    NoraQuote ? FString(PowerChoice) : Digits(Target.PowerWatts)+(Target.PowerWatts<=75 ? TEXT(" W fits the 75 W PCIe slot") : TEXT(" W needs an extra power lead")),
    NoraQuote ? FString(TEXT("Qualified core grade 1.00+")) : DeskPlatform+TEXT(" only   /   Renders each frame"),
    MemoryLine+TEXT(" = ")+GB(SupplyCapacity)+TEXT("    /    ")+
        Money(Sim.Catalog(Vectra::MemoryItem).Price*Sim.Required(Vectra::MemoryItem))+TEXT(" total"),
    SupplySpec.Interface==2 ? TEXT("Liquid metal interface") : SupplySpec.Interface==1 ? TEXT("Premium thermal paste") : Purchased ? TEXT("Standard paste   /   Locked") : TEXT("Paste   /   F to change contact"),
    Digits(FanCount)+(FanCount==1 ? TEXT(" fan over the heatsink") : TEXT(" fans over the heatsink"))
};
for(int32 I=0;I<Vectra::PartCount;++I)
{
    const float X=CardX(I), Y=CardY(I);
    const auto& Part=Sim.Catalog(I);
    const int32 Qty=Sim.CartCount(I);
    const int32 RequiredQty=Sim.Required(I);
    const bool Done=Qty==RequiredQty;
    const bool Hover=Over(X,Y,326,265);
    const bool Marked=PreviewLine==I;
    const bool SuggestedPart=GuidedLine==I;
    const float Edge=SuggestedPart ? 3.f : 2.f;
    const bool Highlight=SuggestedPart || (GuidedLine==INDEX_NONE && Marked);
    Round(X,Y,326,265,6,Highlight ? Mint : (Marked || Hover) ? Granite : Rule);
    Round(X+Edge,Y+Edge,326-2*Edge,265-2*Edge,4,Hover?Raised:CardBase);
    const FLinearColor Studio=Hover?Granite:Stone;
    Round(X+4,Y+4,318,128,3,Studio);
    if (I==4 && FanCount!=2)
    {
        Round(X+34,Y+22,258,92,11,Graphite);
        for (int32 Fan=0;Fan<FanCount;++Fan)
        {
            const float U=X+163+(Fan-(FanCount-1)*.5f)*83.f;
            Round(U-38,Y+30,76,76,38,Hairline);
            Round(U-35,Y+33,70,70,35,SurfaceUI);
            for (int32 Blade=0;Blade<9;++Blade)
            {
                const float Angle=2*PI*Blade/9;
                Stroke(U+9*FMath::Cos(Angle),Y+68+9*FMath::Sin(Angle),
                    U+31*FMath::Cos(Angle+.38f),Y+68+31*FMath::Sin(Angle+.38f),Track,6);
            }
            Round(U-9,Y+59,18,18,9,Guide);
        }
    }
    else if (UTexture2D* PartTex=VectraUI::StudioPartArt(I); PartTex && PartTex->GetResource() && PartTex->GetSizeX()>0)
    {
        const FVector2D P0(Left+(X+5)*Scale,Top+(Y+5)*Scale);
        const FVector2D Sz(316.f*Scale,126.f*Scale);
        FCanvasTileItem ArtTile(P0,PartTex->GetResource(),Sz,FLinearColor::White);
        ArtTile.BlendMode=SE_BLEND_Opaque;
        Canvas->DrawItem(ArtTile);
        // Subtle bevel inset highlight on hover / focus.
        Box(X+5,Y+5,316,1,Hover ? Mint.CopyWithNewOpacity(.55f) : White.CopyWithNewOpacity(.14f));
    }
    else
    {
        VectraUI::DrawRetailPart(Canvas,I,Left+(X+163)*Scale,Top+(Y+68)*Scale,Scale,Target.PackageGB,EliJob);
    }
    Text(FString(ANSI_TO_TCHAR(Part.Name)),X+16,Y+145,22,White,0,true,194);
    Text(Money(Part.Price)+(RequiredQty>1?TEXT(" ea."):TEXT("")),X+308,Y+145,22,White,1,true,94);
    Text(PartDetails[I],X+16,Y+175,19,ProductDetail,0,false,293);
    if (Purchased)
    {
        Text(Digits(Qty)+TEXT(" purchased"),X+16,Y+219,21,Mint,0,true);
        Text(Money(Qty*Part.Price),X+308,Y+219,21,BodyText,1);
        continue;
    }
    if (!Done)
    {
        const bool AddHot=Over(X+12,Y+208,110,40) || (SuggestedPart && ProductHot && Suggested==I);
        Round(X+12,Y+208,110,40,6,AddHot ? Bright : SuggestedPart ? Mint : Focus);
        Text(TEXT("Add ")+Digits(RequiredQty-Qty),X+67,Y+217,21,AddHot || SuggestedPart ? Ink : Guide,.5f,true);
    }
    else
    {
        Text(TEXT("In cart"),X+16,Y+217,21,Mint,0,true);
    }
    for (int32 D : {-1,1})
    {
        // A completed line has a check in place of a dead plus button.
        if (D>0 && Done) { StoreCheck(X+281,Y+229,Mint); continue; }
        const bool Enabled=D>0 || Qty>0;
        const bool Hot=Enabled && AdjustHot(I,D);
        const float KeyX=X+(D>0?289.f:181.f), KeyY=Y+228;
        const FLinearColor KeyColor=Hot?Ink:Enabled?White:MutedUI;
        Round(KeyX-21,KeyY-21,42,42,6,Hot?Bright:Enabled?Granite:Panel);
        Box(KeyX-8,KeyY-1,16,2,KeyColor);
        if (D>0) Box(KeyX-1,KeyY-8,2,16,KeyColor);
    }
    Readout(Digits(Qty)+TEXT("/")+Digits(RequiredQty),X+235,Y+217,21,Done?Guide:White,.5f);
}

// Keep payment separate from choosing a component, including the last one.
Round(1122,493,326,265,6,Graphite);
const VectraUI::FStudioUI CheckoutUI(Canvas,Left,Top,Scale);
CheckoutUI.Type(Purchased?TEXT("Receipt"):TEXT("Your cart"),1144,515,23,White,700,0,142);
CheckoutUI.Type(Digits(Count)+TEXT(" / ")+Digits(Needed)+TEXT(" parts"),1425,515,18,Full?Guide:ProductDetail,500,1,132);
const float SegmentW=281.f/Needed;
for(int32 I=0;I<Needed;++I)
    Box(1144+I*SegmentW,534,SegmentW-3,4,I<Count ? Mint:Hairline);
// Fixed column budgets keep the longest label clear of the amount. The
// preview ends above the existing fill target, including at 1280 x 720.
const auto StoreMoney=[&](float Y,const TCHAR* Label,int32 Amount,FLinearColor Tone)
{
    CheckoutUI.Body(Label,1144,Y,19,Tone,0,166);
    CheckoutUI.Type(Money(Amount),1424,Y,20,Tone,500,1,106);
};
if (SetupNeeded && !Full)
{
    CheckoutUI.Body(TEXT("Cart / full kit"),1144,549,19,BodyText,0,126);
    CheckoutUI.Type(Money(Subtotal)+TEXT(" / ")+Money(Sim.PartsCost()),1424,549,20,BodyText,500,1,146);
}
else StoreMoney(549,Purchased ? TEXT("Parts paid") : TEXT("Cart subtotal"),Subtotal,BodyText);
if (GearDue && !Purchased) StoreMoney(574,SetupNeeded ? TEXT("Workshop setup") : TEXT("Printer reserve"),GearDue,WarnAmber);
else if (!Purchased && !Full) StoreMoney(574,TEXT("Left to add"),Sim.PartsCost()-Subtotal,BodyText);
else if (!Purchased) StoreMoney(574,TEXT("Cash"),Sim.Cash(),BodyText);
StoreMoney(599,Purchased ? TEXT("Cash") : StoreShort ? TEXT("Short by") : TEXT("Balance after"),
    FMath::Abs(StoreBalance),StoreShort ? WarnAmber : Guide);
if (Purchased)
{
    CheckoutUI.Body(TEXT("Order"),1144,574,19,ProductDetail);
    CheckoutUI.Type(SupplyID,1424,574,20,BodyText,500,1,106);
    StoreCheck(1147,639,Mint);
    Text(TEXT("Paid in full"),1178,628,21,Mint,0,true,244);
}
else if (Full)
{
    CheckoutUI.Type(TEXT("All five items included"),1144,631,19,Guide,600,0,281);
    CheckoutUI.Body(FString(UTF8_TO_TCHAR(Vectra::FEdition::Compound(SupplySpec.Interface)))+
        TEXT("   /   ")+Digits(FanCount)+(FanCount==1 ? TEXT(" fan") : TEXT(" fans")),1144,658,18,BodyText,0,281);
}
else if (NextLine!=INDEX_NONE)
{
    const int32 Missing=Sim.Required(NextLine)-Sim.CartCount(NextLine);
    const TCHAR* Labels[]={TEXT("PCB"),TEXT("GPU package"),Missing==1 ? TEXT("module") : TEXT("modules"),
        TEXT("heatsink"),TEXT("fan shroud")};
    FString Action=TEXT("Add missing parts");
    if (Guided)
    {
        Action=TEXT("Add ")+Digits(Missing);
        if (NextLine==Vectra::MemoryItem) Action+=TEXT(" x ")+GB(Target.PackageGB);
        Action+=TEXT(" ");
        Action+=Labels[NextLine];
    }
    const FLinearColor ButtonText=Guided && !FillHot ? Guide : Ink;
    Round(1143,615,282,50,7,FillHot ? Bright : Guided ? Focus : Mint);
    Round(1155,626,29,28,4,ButtonText);
    Text(Walker->Bindings.AppLabel(EKeys::A),1169,630,18,Guided && !FillHot ? Ink : White,.5f,true);
    Text(Action,1299,629,21,ButtonText,.5f,true,213);
}
if (!Purchased)
{
    Text(StoreShort ? (SetupNeeded ? TEXT("Not enough cash for setup + full kit.") :
        TEXT("Not enough cash for this kit.")) :
        Full ? (SetupNeeded ? TEXT("Finish Workshop setup first (items stay in cart).") :
        TEXT("Check the draft. B confirms the buyer and parts.")) :
        CustomBuyer==Vectra::FEdition::Jules47 ? Walker->Bindings.AppLabel(EKeys::F)+TEXT("   Blueprint   /   Try a triple fan shroud for the studio PC.") :
        Guided ? Walker->Bindings.AppLabel(EKeys::A)+TEXT("   Add a line     /     ")+Walker->Bindings.AppLabel(EKeys::F)+TEXT(" then 1   Choose a different buyer") :
        TEXT("Press A to fill remaining parts."),
        420,765,18,StoreShort ? WarnAmber : ProductDetail,0,false,625);
    Text(Count>0 ? TEXT("Up / Down to select. Backspace removes one.") :
        Guided ? TEXT("Bulk add unlocks on the 32 GB build.") : TEXT("Use + or - to adjust each quantity."),
        1446,765,18,ProductDetail,1,false,394);
    if (bGuided36)
    {
        const FString Step46=SetupNeeded ? FString(Walker->Bindings.AppLabel(EKeys::B)+TEXT("   Open Workshop for equipment")) :
            Full || NextLine==INDEX_NONE ? (CanPay ? Walker->Bindings.AppLabel(EKeys::B)+TEXT("   Pay for parts and confirm ")+DeskRecipient : FString(TEXT("Review the parts budget"))) :
            Guided ? Walker->Bindings.AppLabel(EKeys::A)+TEXT("   Add ")+FString(UTF8_TO_TCHAR(Sim.Catalog(NextLine).Name)) :
            FString(Walker->Bindings.AppLabel(EKeys::A)+TEXT("   Add remaining parts"));
        Round(886,802,452,45,5,SurfaceUI);
        Box(886,809,3,31,Signal);
        Text(TEXT("NEXT"),901,816,16,Signal,0,true,52);
        Text(Step46,967,814,19,White,0,false,355);
    }
}
const bool PayHot=Over(1143,686,282,53);
const bool ActivePay=Purchased || CanPay || SetupNeeded;
Round(1143,686,282,53,6,ActivePay?(PayHot?Bright:Mint):Raised);
Text(SetupNeeded ? Walker->Bindings.AppLabel(EKeys::B)+TEXT("    Set up workshop") : Purchased ? TEXT("Enter    View tracking") : Full && !CanPay ? TEXT("Insufficient funds") : CanPay ? Walker->Bindings.AppLabel(EKeys::B)+TEXT("   Pay ")+Money(Subtotal)+TEXT(" & confirm") : FString(TEXT("Place order")),
    1284,701,22,ActivePay?Ink:MutedUI,.5f,true,266);
if (Purchased)
{
    if ((Click && PayHot) || Pressed(EKeys::Enter)) OpenPage(3);
}
else if (!FillRequest && SetupNeeded && ((Click && PayHot) || Pressed(Walker->Bindings.AppKey(EKeys::B)))) OpenPage(8);
else if (!FillRequest && CanPay && ((Click && PayHot) || Pressed(Walker->Bindings.AppKey(EKeys::B))) && Sim.Checkout(Revision))
{
    OpenPage(3,Vectra::UiCheckout);
}
