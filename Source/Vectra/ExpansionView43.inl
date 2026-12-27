// Company desk, Expansion. The illustration previews a line at the garage.
// Only the simulation can reserve cash or change the equipment manifest.
const auto& Plant43=Sim.Expansion43();
const bool Garage43=Sim.InGarage43();
const TCHAR* const Names43[]={TEXT("Reflow station"),TEXT("Qualification rig"),TEXT("Automatic placer")};
const auto RowY43=[](int I){ return 240.f+114.f*I; };
const auto RowHot43=[&](int I){ return Over(104,RowY43(I),390,104); };
const auto BayX43=[](int I){ return 592.f+304.f*((I+1)%3); }; // Place, solder, test.
const auto BayHot43=[&](int I){ return Over(BayX43(I)-12,257,272,197); };
const bool ActionHot43=Over(1130,751,350,62);
int A43=FMath::Clamp(Asset43,0,2);
if(bAcceptKeys)
{
    const FKey Keys43[]={EKeys::One,EKeys::Two,EKeys::Three};
    const FKey Pad43[]={EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree};
    int Pick43=INDEX_NONE;
    for(int I=0;I<3;++I)
        if((Click && (RowHot43(I) || BayHot43(I))) || Pressed(Keys43[I]) || Pressed(Pad43[I]))
        { Pick43=I; break; }
    if(Pick43==INDEX_NONE)
    {
        if(Pressed(EKeys::Up) || Pressed(EKeys::Left)) Pick43=(A43+2)%3;
        else if(Pressed(EKeys::Down) || Pressed(EKeys::Right)) Pick43=(A43+1)%3;
    }
    // Never let navigation or an expired quote double as confirmation.
    if(Pick43!=INDEX_NONE)
    {
        A43=Asset43=Pick43;
        Quote43=INDEX_NONE;
        AssetNote43.Reset();
        Cue(Vectra::UiNavigate);
    }
    else if(Quote43!=INDEX_NONE && (PriceRev43!=Sim.Revision() || Quote43!=A43 || !Sim.CanBuy43(A43)))
    {
        Quote43=INDEX_NONE;
        AssetNote43=TEXT("Company records changed. Review the price again.");
    }
    else if(Clock>=AllowClickAt && ((Click && ActionHot43) || Pressed(EKeys::Enter)) && Sim.CanBuy43(A43))
    {
        AllowClickAt=Clock+.48;
        if(Quote43!=A43)
        {
            Quote43=A43;
            PriceRev43=Sim.Revision();
            AssetNote43.Reset();
            Cue(Vectra::UiCompare);
        }
        else
        {
            Quote43=INDEX_NONE;
            const bool Bought43=Sim.Buy43(A43,PriceRev43);
            const bool Saved43=Bought43 && SaveProgress(true);
            AssetNote43=!Bought43 ? TEXT("Purchase declined. Review the price again.") :
                !Saved43 ? TEXT("Purchase recorded. Retry saving before leaving.") :
                Money(Sim.EquipmentCost43(A43))+TEXT(" paid. ")+(Garage43 ? TEXT("Installed in the garage.") : TEXT("Crated offsite until move-in."));
            Cue(Saved43 ? Vectra::UiCheckout : Vectra::UiMiss);
        }
    }
}
const int Approved43=Sim.ApprovedCount();
const int Available43=Sim.GroceryBudget();
const int Cost43=Sim.EquipmentCost43(A43);
const bool Owned43=Plant43.Has(A43);
const bool Can43=Sim.CanBuy43(A43);
const bool Confirm43=Can43 && Quote43==A43 && PriceRev43==Sim.Revision();
const auto Amber43=Swatch(0xFFC37A);
const auto Select43=Swatch(0x243622);
const auto Ready43=[&](int I){
    return I==0 ? Approved43>=2 : I==1 ? Sim.PairUnlocked() :
        Plant43.Has(0) && Plant43.Has(1) && Sim.Pairs().Completed()>0;
};
const auto Need43=[&](int I)->FString {
    if(Plant43.Has(I)) return Garage43 ? TEXT("Installed in garage") : TEXT("Crated offsite");
    if(!Ready43(I))
    {
        if(!I) return Digits(Approved43)+TEXT(" / 2 buyer approvals");
        if(I==1) return TEXT("Needs final buyer approval");
        if(!Plant43.Has(0) || !Plant43.Has(1)) return TEXT("Needs both stations and a paid pair");
        return TEXT("Collect payment on one pair");
    }
    const int Gap43=Sim.EquipmentCost43(I)-Available43;
    return Gap43>0 ? Money(Gap43)+TEXT(" short after reserves") : FString(TEXT("Available"));
};
Co42.Rect(80,140,438,715,StudioPanel);
Co42.Type(TEXT("Commercial equipment"),124,186,28,StudioWhite,700,0,370);
for(int I=0;I<3;++I)
{
    const float Y43=RowY43(I);
    const bool On43=I==A43;
    Co42.Chip(104,Y43,390,104,On43 ? Select43 : RowHot43(I) || BayHot43(I) ? StudioRule : StudioInk,7);
    if(On43) Co42.Rect(104,Y43+8,4,88,StudioLime);
    Co42.Type(Digits(I+1),127,Y43+32,19,On43 ? StudioLime : StudioMuted);
    Co42.Type(Names43[I],161,Y43+32,23,On43 ? StudioLime : StudioWhite,700,0,219);
    Co42.Type(Plant43.Has(I) ? FString(TEXT("PAID")) : Money(Sim.EquipmentCost43(I)),472,Y43+32,21,
        Plant43.Has(I) ? StudioLime : StudioBody,600,1,85);
    Co42.Body(Need43(I),161,Y43+72,20,Ready43(I) && !Plant43.Has(I) && !Sim.CanBuy43(I) ? Amber43 : StudioMuted,0,311);
}
Co42.Type(TEXT("GARAGE LEASE"),126,622,17,StudioMuted);
Co42.Type(Garage43 ? TEXT("ACTIVE") : Plant43.Has(1) && Sim.PairUnlocked() ? TEXT("ELIGIBLE") : TEXT("LOCKED"),
    474,622,18,Plant43.Has(1) ? StudioLime : StudioMuted,600,1,130);
for(int I=0;I<2;++I)
{
    const bool Done43=I ? Plant43.Has(1) : Sim.PairUnlocked();
    const float Y43=664+36.f*I;
    Co42.Body(I ? TEXT("Own a qualification rig") : TEXT("Final customer approval"),126,Y43,20,StudioBody,0,253);
    Co42.Type(Done43 ? TEXT("Met") : TEXT("Pending"),474,Y43,19,Done43 ? StudioLime : StudioMuted,600,1);
}
Co42.Rect(124,730,350,1,StudioRule);
Co42.Type(TEXT("1 / 2 / 3    or arrows to inspect"),126,768,18,StudioMuted,500,0,350);
Co42.Body(TEXT("Reselect a station to cancel review."),126,804,19,StudioMuted,0,350);

// Copy the plan to estimate the bottleneck. A rig by itself unlocks the
// property but cannot increase throughput without a reflow station.
auto Plan43=Plant43;
Plan43.Mask|=uint8(1u<<A43);
const int Before43=Plant43.Capacity(), After43=Plan43.Capacity();
Co42.Type(Garage43 ? TEXT("Garage production line") : TEXT("Garage preview"),560,174,27,StudioWhite,700,0,428);
Co42.Body(Garage43 ? TEXT("Purchased stations install here.") : TEXT("Equipment stays crated offsite until you move in."),
    560,208,20,StudioMuted,0,535);
Co42.Type(Owned43 ? TEXT("LINE CAPACITY") : TEXT("PLANNED CAPACITY"),1480,170,17,StudioMuted,600,1,329);
Co42.Type((Before43==After43 ? FString() : Digits(Before43)+TEXT(" to "))+Digits(After43)+
    (After43==1 ? TEXT(" card") : TEXT(" cards")),1480,206,25,StudioLime,700,1,310);

// One elevation drawing. The three distinct silhouettes double as selectors.
FCanvasFill Line43(960);
const auto Slab43=[&](float X,float Y,float W,float H,FLinearColor C,FLinearColor End){
    Line43.Gradient(Left+X*Scale,Top+Y*Scale,Left+(X+W)*Scale,Top+(Y+H)*Scale,C,End);
};
const auto Metal43=Swatch(0x789091), Rail43=Swatch(0x456064), Dark43=Swatch(0x223538);
Slab43(560,238,920,234,StudioPanel,Swatch(0x132023));
for(int I=0;I<3;++I)
{
    const float X43=BayX43(I);
    const bool Focus43=I==A43;
    const auto Lit43=Focus43 ? StudioLime : Plant43.Has(I) ? Swatch(0x85D2C5) : Metal43;
    const auto Steel43=Focus43 ? Swatch(0xC4D3CA) : Metal43;
    const auto Part43=[&](float X,float Y,float W,float H,FLinearColor C){
        Slab43(X43+X,Y,W,H,C,C);
    };
    if(Focus43 || BayHot43(I)) Part43(-12,257,272,197,Focus43 ? Select43 : Dark43);
    Part43(-12,257,272,3,Lit43);
    Part43(3,410,242,4,StudioInk);
    for(int F=0;F<2;++F) Part43(32+F*168,400,16,11,Rail43);
    Slab43(X43+23,367,202,36,Rail43,Dark43);
    Part43(121,371,2,30,StudioInk);
    for(int K=0;K<5;++K) Part43(37,376+4*K,37,2,StudioInk);
    Part43(188,378,21,4,Lit43);
    Part43(0,354,248,13,Steel43);
    Part43(0,357,248,4,Dark43);
    if(I==2)
    {
        // Feeder cassettes and a moving head on its linear guide.
        for(int F=0;F<2;++F) Part43(22+194*F,301,10,53,Rail43);
        Part43(20,294,208,12,Steel43);
        Part43(92,289,36,32,Lit43);
        Part43(103,321,14,12,Metal43);
        Part43(108,333,4,9,Steel43);
        for(int K=0;K<6;++K) Part43(137+K*11,326,8,28,K%2 ? Steel43 : Metal43);
        Part43(64,347,66,7,Lit43);
    }
    else if(!I)
    {
        // Exhaust duct, insulated tunnel and three heater zones.
        Part43(110,279,28,28,Rail43);
        Slab43(X43+24,299,200,55,Steel43,Rail43);
        Part43(39,314,170,35,StudioInk);
        for(int K=0;K<3;++K)
        {
            Part43(44+55*K,319,50,25,Dark43);
            Part43(49+55*K,324,40,4,Lit43);
            Part43(49+55*K,337,40,2,Amber43);
        }
    }
    else
    {
        // Instrument stack, display trace and two shielded test slots.
        Part43(29,283,99,59,Steel43);
        Part43(35,289,87,46,StudioInk);
        for(int K=0;K<12;++K)
        {
            const int H43=6+(K*7)%23;
            Part43(43+6*K,327-H43,4,H43,Lit43);
        }
        Part43(71,342,14,12,Metal43);
        for(int K=0;K<2;++K)
        {
            Part43(142,290+33*K,77,31,Steel43);
            Part43(148,296+33*K,65,19,StudioInk);
            Part43(153,303+33*K,43,5,Metal43);
            Part43(203,303+33*K,5,5,Lit43);
        }
    }
}
Line43.Flush(Canvas);
const TCHAR* const Labels43[]={TEXT("02   Solder joints"),TEXT("03   Test cards"),TEXT("01   Place chips")};
for(int I=0;I<3;++I)
    Co42.Type(Labels43[I],BayX43(I)+124,436,19,I==A43 ? StudioLime : StudioBody,600,.5f,244);

Co42.Type(Names43[A43],560,512,27,StudioWhite,700,0,464);
Co42.Type(Money(Cost43),1018,512,27,Owned43 ? StudioMuted : StudioWhite,600,1,135);
const TCHAR* Effects43[]={TEXT("Solder two boards in one pass."),TEXT("Save $50 per future pair after move-in."),TEXT("Place chips for eight boards per run.")};
Co42.Body(Effects43[A43],560,554,21,StudioBody,0,480);
int Net43=0;
for(int I=0;I<Approved43;++I) Net43+=Sim.DealNet(I);
FString Recovery43=TEXT("Approve a sale to estimate the cost in cards.");
if(A43==1) Recovery43=Digits((Cost43+49)/50)+TEXT(" pairs repay the rig through savings.");
else if(Approved43 && Net43>0)
    Recovery43=Digits((Cost43*Approved43+Net43-1)/Net43)+TEXT(" sales at your average margin of ")+
        Money(FMath::RoundToInt(float(Net43)/Approved43))+TEXT(" per card.");
Co42.Type(A43==1 ? TEXT("BREAK-EVEN") : TEXT("PRICE IN PAST SALES"),560,624,17,StudioMuted);
Co42.Body(Recovery43,560,665,21,StudioBody,0,481);
Co42.Rect(1063,498,1,190,StudioRule);
const int Left43=Available43-(Owned43 ? 0 : Cost43);
const auto Ledger43=[&](float Y,const TCHAR* Caption,int Value,FLinearColor Tone){
    Co42.Body(Caption,1092,Y,20,StudioMuted,0,224);
    Co42.Type(Money(Value),1480,Y,22,Tone,600,1,154);
};
Ledger43(515,TEXT("Cash"),Sim.Cash(),StudioBody);
Ledger43(554,TEXT("Reserved"),Sim.Cash()-Available43,StudioBody);
Ledger43(593,TEXT("Available"),Available43,StudioWhite);
Co42.Rect(1092,623,388,1,StudioRule);
Ledger43(663,Owned43 ? TEXT("Equipment owned") : Left43<0 ? TEXT("Still needed") : TEXT("Free after purchase"),
    Owned43 ? Plant43.Cost() : FMath::Abs(Left43),Left43<0 ? Amber43 : StudioLime);
Co42.Rect(560,715,920,1,StudioRule);
const FString Heading43=Confirm43 ? TEXT("Pay ")+Money(Cost43)+TEXT(" for the ")+FString(Names43[A43]).ToLower()+TEXT("?") :
    Can43 ? FString(TEXT("Review this purchase before paying.")) : Need43(A43);
const FString Detail43=Garage43 ? TEXT("The station operates in your garage.") :
    TEXT("The lease is separate. Storage is offsite.");
Co42.Type(Heading43,560,761,22,Confirm43 ? Amber43 : StudioWhite,600,0,541);
Co42.Body(AssetNote43.IsEmpty() ? Detail43 : AssetNote43,560,803,20,bSaveFailed ? Amber43 : StudioMuted,0,541);
const FString Button43=Confirm43 ? TEXT("Enter   Pay ")+Money(Cost43) : Can43 ? FString(TEXT("Enter   Review purchase")) :
    Owned43 ? FString(TEXT("Already purchased")) : Ready43(A43) ? FString(TEXT("Insufficient cash")) : FString(TEXT("Locked"));
Co42.Chip(1130,751,350,62,!Can43 ? StudioRule : ActionHot43 ? Bright : Confirm43 ? Amber43 : StudioLime,8);
Co42.Type(Button43,1305,782,21,Can43 ? StudioInk : StudioMuted,700,.5f,326);
