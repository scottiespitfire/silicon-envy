// Cecil Pantry uses its own cart and delivery. Inventory counts individual uses.
static_assert(Vectra::GoodCount==5);
const FKey PantryKeys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five};
const auto ItemY=[](int32 I){ return 283.f+94.f*I; };
const auto StepHot=[&](int32 I,int32 Sign){
    return Over(Sign>0 ? 842.f : 725.f,ItemY(I)-22,44,44);
};
const bool BuyHot=Over(1112,521,356,58);
// The outdoor bowl retires after adoption. Keep paid deliveries and stock,
// and let the player remove any unpaid tins from an earlier shopping trip.
const bool PantryAdopted=Neighborhood.Bond().Trust==Vectra::Tabby::ETrust::Adopted;
const auto TinsInCart=[&](){ return PantryAdopted && Sim.GroceryCount(Vectra::GoodCatFood)>0; };
if (!Sim.GroceriesOrdered())
{
    if (Pressed(EKeys::Up)) HouseholdRow=(HouseholdRow+Vectra::GoodCount-1)%Vectra::GoodCount;
    if (Pressed(EKeys::Down)) HouseholdRow=(HouseholdRow+1)%Vectra::GoodCount;
    int32 Change=0;
    for (int32 I=0;I<Vectra::GoodCount;++I)
    {
        if (Click && Over(110,ItemY(I)-44,944,88))
        {
            HouseholdRow=I;
            Change=int32(StepHot(I,1))-int32(StepHot(I,-1));
            break;
        }
        if (Pressed(PantryKeys[I])) { HouseholdRow=I; Change=1; break; }
    }
    if (!Change && Pressed(EKeys::BackSpace)) Change=-1;
    if (Change)
    {
        if ((Change<0 || !PantryAdopted || HouseholdRow!=Vectra::GoodCatFood) &&
            Sim.ChangeGrocery(HouseholdRow,Change,Revision)) Cue(Change>0 ? Vectra::UiAdd : Vectra::UiRemove);
    }
    else if (((Click && BuyHot) || Pressed(EKeys::B)) && !TinsInCart() && Sim.BuyGroceries(Revision))
        Cue(Vectra::UiCheckout);
}

const bool OnOrder=Sim.GroceriesOrdered(), Arrived=Sim.GroceriesAtDoor();
const int32 Reserve=Sim.PartsReserve()+Sim.Equipment().Remaining(), Available=Sim.GroceryBudget();
const int32 DeliveryTime=FMath::RoundToInt(Vectra::FCompanySimulation::DeliverySeconds);
const int32 SecondsLeft=FMath::CeilToInt32(Sim.GrocerySecondsLeft());
const auto PackCount=[&](int32 I){ return OnOrder ? Sim.GroceryPending(I) : Sim.GroceryCount(I); };
const auto Amount=[](int32 N,const TCHAR* Single,const TCHAR* Multiple){
    return Digits(N)+TEXT(" ")+(N==1 ? Single : Multiple);
};
const TCHAR* GoodsNames[]={TEXT("Coffee beans"),TEXT("Ramen"),TEXT("Houseplant"),TEXT("Cat food"),TEXT("Cigarettes")};
const TCHAR* UnitNames[]={TEXT("cup"),TEXT("bowl"),TEXT("spare"),TEXT("serving"),TEXT("cigarette")};
const TCHAR* PluralNames[]={TEXT("cups"),TEXT("bowls"),TEXT("spares"),TEXT("servings"),TEXT("cigarettes")};
const auto Portions=[&](int32 I,int32 N){ return Amount(N,UnitNames[I],PluralNames[I]); };
const auto Moss=VectraUI::Swatch(0x1E2C29), Fern=VectraUI::Swatch(0x31473E);
const auto Spring=VectraUI::Swatch(0xC0ED9A), Linen=VectraUI::Swatch(0xF7EDD9);
const auto Note=VectraUI::Swatch(0xBCCDC5), Apricot=VectraUI::Swatch(0xF8B873);
const auto Clay=VectraUI::Swatch(0xCB6542), Coffee=VectraUI::Swatch(0x482E25);
const auto Leaf=VectraUI::Swatch(0x6FAD71), Pine=VectraUI::Swatch(0x245844);
const auto ShopInk=VectraUI::Swatch(0x101A18), Porcelain=VectraUI::Swatch(0xE6E3CB);

// Studio product thumbnails with procedural fallback if any texture is absent.
const auto DrawGood=[&](int32 I,float X,float Y)
{
    Round(X-35,Y-35,70,70,6,Fern.CopyWithNewOpacity(.85f));
    Round(X-34,Y-34,68,68,5,Moss);
    if (UTexture2D* Art=VectraUI::StudioPantryArt(I); Art && Art->GetResource() && Art->GetSizeX()>0)
    {
        const FVector2D P0(Left+(X-32.f)*Scale,Top+(Y-32.f)*Scale);
        const FVector2D Sz(64.f*Scale,64.f*Scale);
        FCanvasTileItem ArtTile(P0,Art->GetResource(),Sz,FLinearColor::White);
        ArtTile.BlendMode=SE_BLEND_Translucent;
        Canvas->DrawItem(ArtTile);
        return;
    }
    Round(X-21,Y+20,42,5,2,VectraUI::Swatch(0xBEBCA9));
    if (I==Vectra::GoodCoffee)
    {
        Round(X-16,Y-22,32,45,3,Coffee);
        Box(X-14,Y-19,28,2,Apricot);
        Box(X-16,Y-11,32,25,Apricot);
        Round(X-7,Y-7,14,17,7,Coffee);
        Stroke(X-2,Y-6,X+2,Y+8,Apricot,1.5f);
    }
    else if (I==Vectra::GoodRamen)
    {
        Stroke(X+1,Y-2,X+20,Y-24,Coffee,3);
        Stroke(X-5,Y-1,X+8,Y-25,Coffee,3);
        Round(X-22,Y-10,44,31,12,Clay);
        Box(X-24,Y-10,48,6,Coffee);
        Box(X-20,Y-9,40,3,Apricot);
        Round(X-8,Y-1,16,16,8,Linen);
        Round(X-4,Y+3,8,8,4,Apricot);
    }
    else if (I==Vectra::GoodHouseplant)
    {
        Box(X-1,Y-13,3,24,Pine);
        Round(X-6,Y-26,13,19,6,Leaf);
        Round(X-19,Y-14,20,12,6,Pine);
        Round(X+1,Y-9,19,12,6,Leaf);
        Round(X-11,Y+6,22,17,3,Clay);
        Box(X-14,Y+4,28,6,Apricot);
    }
    else if (I==Vectra::GoodCatFood)
    {
        Round(X-20,Y-12,40,34,4,Hairline);
        Box(X-19,Y-8,38,26,Pine);
        Box(X-16,Y-11,32,2,White);
        Round(X-7,Y+4,14,10,5,Linen);
        for (int J=-1;J<=1;++J) Round(X-2+J*7,Y-4+2*FMath::Abs(J),5,6,2,Linen);
    }
    else
    {
        Round(X-15,Y-22,30,44,2,VectraUI::Swatch(0x605C4E));
        Box(X-15,Y-10,30,1,Graphite);
        Box(X-13,Y+6,26,14,Linen);
        for (int J=0;J<3;++J) Box(X-10,Y+9+3*J,20,1,Hairline);
    }
};

{
    FCanvasFill ShopChrome(160);
    ShopChrome.SoftRect(Left+79.f*Scale,Top+108.f*Scale,1442.f*Scale,687.f*Scale,10.f*Scale,Fern.CopyWithNewOpacity(.92f));
    ShopChrome.SoftRect(Left+80.f*Scale,Top+109.f*Scale,1440.f*Scale,685.f*Scale,9.f*Scale,ShopInk);
    ShopChrome.SoftRect(Left+104.f*Scale,Top+109.5f*Scale,1392.f*Scale,1.5f*Scale,.75f*Scale,Linen.CopyWithNewOpacity(.14f));
    ShopChrome.Flush(Canvas);
}
Round(111,136,56,56,8,Spring);
Round(130,148,18,15,7,ShopInk);
Round(133,151,12,10,4,Spring);
Round(123,157,32,23,4,ShopInk);
Stroke(133,165,139,171,Spring,2.5f);
Stroke(139,171,146,163,Spring,2.5f);
Text(TEXT("Cecil Pantry"),186,131,35,Linen,0,true);
Text(TEXT("Groceries and plants delivered separately from GPU parts"),187,174,20,Note,0,false,630);
Text(TEXT("Product"),121,210,19,Note,0,true);
Text(TEXT("At home"),511,210,19,Note,.5f,true);
Text(TEXT("Per pack"),650,210,19,Note,.5f,true);
Text(OnOrder ? TEXT("Ordered") : TEXT("Packs in cart"),805,210,19,Note,.5f,true);
Text(TEXT("Total"),1030,210,19,Note,1,true);
int32 Packs=0, Bill=0;
for (int32 I=0;I<Vectra::GoodCount;++I)
{
    const auto& Good=Vectra::Goods[I];
    const int32 Qty=PackCount(I);
    const bool AdoptedRow=PantryAdopted && I==Vectra::GoodCatFood;
    Packs+=Qty;
    Bill+=Good.Price*Qty;
    const float Y=ItemY(I);
    const bool Selected=!OnOrder && HouseholdRow==I;
    const bool Hot=!OnOrder && Over(110,Y-44,944,88);
    Round(110,Y-44,944,88,5,Selected || Hot ? Fern : Moss);
    if (Selected) Box(110,Y-27,3,54,Spring);
    if (!OnOrder && !AdoptedRow) Readout(Digits(I+1),133,Y-10,19,Selected ? Spring : Note,.5f);
    DrawGood(I,188,Y);
    Text(GoodsNames[I],241,Y-27,24,Linen,0,true,181);
    Text(AdoptedRow ? FString(Qty ? TEXT("No more tins needed") : TEXT("Cat adopted")) :
        I==Vectra::GoodHouseplant ? FString(TEXT("One potted plant")) :
        I==Vectra::GoodCigarettes ? FString(TEXT("10/pack (1 click = 10 cigs)")) :
        Portions(I,Good.Portions)+TEXT(" per pack"),241,Y+6,19,I==Vectra::GoodCigarettes ? Apricot : Note,0,false,245);
    const int32 IncomingQty=OnOrder ? Sim.GroceryPending(I)*Good.Portions : 0;
    Text(Portions(I,Sim.Stock(I)),511,IncomingQty>0 ? Y-20 : Y-11,21,AdoptedRow ? Note : Sim.Stock(I)>0 ? Linen : Apricot,.5f,true,138);
    if (IncomingQty>0)
        Text(FString(TEXT("+"))+Digits(IncomingQty)+(Arrived ? TEXT(" at door") : TEXT(" coming")),511,Y+7,17,Arrived ? Apricot : Spring,.5f,true,138);
    if (AdoptedRow && !Qty)
    {
        Text(TEXT("Your cat no longer needs tins."),824,Y-11,21,Note,.5f,false,410);
        continue;
    }
    Text(Money(Good.Price),650,Y-11,22,Linen,.5f,true,94);
    if (OnOrder) Text(Amount(Qty,TEXT("pack"),TEXT("packs")),805,Y-11,21,Qty ? Spring : Note,.5f,true);
    else
    {
        for (int D : {-1,1})
        {
            if (AdoptedRow && D>0) continue;
            const bool AvailableStep=D>0 ? Qty<Vectra::MaxGroceryPacks : Qty>0;
            const bool StepOver=AvailableStep && StepHot(I,D);
            const float X=D>0 ? 864.f : 747.f;
            const auto Mark=StepOver ? ShopInk : AvailableStep ? Linen : MutedUI;
            Round(X-22,Y-22,44,44,5,StepOver ? Spring : AvailableStep ? ShopInk : Graphite);
            Box(X-8,Y-1,16,2,Mark);
            if (D>0) Box(X-1,Y-8,2,16,Mark);
        }
        Readout(Digits(Qty),805,Y-13,25,Qty ? Spring : Linen,.5f);
    }
    Text(Money(Qty*Good.Price),1030,Y-12,23,Qty ? Linen : Note,1,true,103);
}
if (OnOrder)
    Text(TEXT("Collect the bag to restock your home and start a new cart."),113,715,20,Note,0,false,940);
else
{
    auto InlineKey=[&](float KX,const TCHAR* K,float KW)
    {
        Round(KX,711,KW,27,4,Fern.CopyWithNewOpacity(.95f));
        Readout(K,KX+KW*.5f,715,15,Spring,.5f);
    };
    InlineKey(113,PantryAdopted ? TEXT("1,2,3,5") : TEXT("1-5"),PantryAdopted ? 84.f : 56.f);
    Text(TEXT("Add a pack"),PantryAdopted ? 207.f : 179.f,715,19,Note);
    InlineKey(352,TEXT("Up/Down"),96.f);
    Text(TEXT("Select"),458,715,19,Note);
    InlineKey(556,TEXT("Backspace"),114.f);
    Text(TEXT("Remove a pack"),680,715,19,Note);
}
Text(TEXT("Fridge    /    ")+Amount(Neighborhood.SnacksLeft(false),TEXT("apple"),TEXT("apples"))+
    TEXT("    /    ")+Amount(Neighborhood.SnacksLeft(true),TEXT("juice"),TEXT("juices")),113,749,20,Linen,0,true,287);
Text(TEXT("Unpack a bag to add 1 apple and 1 juice if there's room."),418,749,20,Note,0,false,635);

// Cash already reflects a paid order. Keep the protected GPU budget visible.
Round(1084,137,412,460,6,Moss);
Text(OnOrder ? TEXT("Your delivery") : TEXT("Your cart"),1112,162,29,Linen,0,true,225);
Text(Amount(Packs,TEXT("pack"),TEXT("packs")),1468,168,20,Spring,1,true,113);
const auto ReceiptLine=[&](float Y,const TCHAR* Label,int32 Cost,FLinearColor Tint)
{
    Text(Label,1112,Y,21,Tint,0,false,237);
    Text(Money(Cost),1468,Y,22,Tint,1,true,108);
};
ReceiptLine(219,TEXT("Cash"),Sim.Cash(),Note);
ReceiptLine(255,Sim.Equipment().Complete() ? TEXT("Reserved for GPU parts") : TEXT("Parts and equipment"),Reserve,Note);
ReceiptLine(296,TEXT("Available for home"),Available,Linen);
Box(1112,339,356,1,Fern);
Text(OnOrder ? TEXT("Paid") : TEXT("Total"),1112,361,25,Linen,0,true);
Text(Money(Bill),1468,354,35,Linen,1,true,160);
if (OnOrder)
{
    Text(Arrived ? FString(TEXT("At your front door")) : TEXT("Arriving in ")+Digits(SecondsLeft)+TEXT(" s"),
        1112,418,26,Spring,0,true,356);
    const float Progress=FMath::Clamp(1.f-float(Sim.GrocerySecondsLeft())/Vectra::FCompanySimulation::DeliverySeconds,0.f,1.f);
    Round(1112,465,356,6,3,Fern);
    if (Progress>0.f) Round(1112,465,356*Progress,6,3,Spring);
    Text(Arrived ? TEXT("Stand up and go to the front door.") : TEXT("Your bag is on its way."),1112,503,21,Linen,0,true,356);
    Text(Arrived ? TEXT("Press ")+Walker->Bindings.Label(EKeys::E)+TEXT(" at the bag to unpack it.") : TEXT("Pick it up at the front door."),
        1112,540,20,Note,0,false,356);
}
else
{
    const bool CanOrder=!TinsInCart() && Sim.GroceryReady();
    const int32 CigPacks=Sim.GroceryCount(Vectra::GoodCigarettes);
    Text(TEXT("Free delivery in ")+Digits(DeliveryTime)+TEXT(" seconds"),1112,403,20,Note);
    if (CigPacks>=2 && !TinsInCart())
        Text(FString::Printf(TEXT("Heads up: %d cigs ($%d) in cart"),CigPacks*Vectra::Goods[Vectra::GoodCigarettes].Portions,CigPacks*Vectra::Goods[Vectra::GoodCigarettes].Price),
            1112,434,18,Apricot,0,true,356);
    if (TinsInCart())
        Text(TEXT("Select cat food and press Backspace."),1112,465,21,Apricot,0,true,356);
    else if (Bill>Available)
        Text(TEXT("Remove ")+Money(Bill-Available)+TEXT(" or more to order."),1112,465,21,Apricot,0,true,356);
    else ReceiptLine(465,TEXT("Left for home after order"),Available-Bill,Note);
    Round(1112,521,356,58,5,CanOrder ? (BuyHot ? Linen : Spring) : Fern);
    if (CanOrder)
    {
        Round(1129,535,30,30,4,ShopInk);
        Readout(TEXT("B"),1144,540,19,Linen,.5f);
    }
    Text(CanOrder ? TEXT("Place household order") : TinsInCart() ? TEXT("Remove cat food first") :
        Packs ? TEXT("Over household budget") : TEXT("Your cart is empty"),
        1290,538,23,CanOrder ? ShopInk : Note,.5f,true,258);
}

Round(1084,613,412,154,6,Moss);
const auto PlantLine=[&](float Y,bool DeskPot)
{
    const auto Condition=Sim.PlantState(DeskPot);
    const bool Dead=Condition==Vectra::EPlant::Dead;
    const bool Thirsty=Condition==Vectra::EPlant::Wilting;
    Text(FString(DeskPot ? TEXT("Succulent / ") : TEXT("Basil / "))+Home.PlantName(DeskPot),
        1112,Y,19,Linen,0,true,186);
    const int32 Days=FMath::FloorToInt32(Sim.PlantAgeDays(DeskPot));
    FString State=Dead ? TEXT("Dead") : Thirsty ? TEXT("Wilting") : TEXT("Healthy");
    if (!Dead) State+=(Days ? TEXT(" / ")+Amount(Days,TEXT("day"),TEXT("days")) : FString(TEXT(" / <1 day")));
    Text(State,1468,Y,19,Dead || Thirsty ? Apricot : Spring,1,true,161);
};
PlantLine(622,true);
PlantLine(647,false);
Box(1112,673,356,1,Fern);
if (Sim.PlantState()==Vectra::EPlant::Dead || Sim.PlantState(true)==Vectra::EPlant::Dead)
{
    FString NextAction=TEXT("Order a houseplant for a replacement.");
    if (Sim.Stock(Vectra::GoodHouseplant)>0) NextAction=TEXT("Use ")+Walker->Bindings.Label(EKeys::E)+TEXT(" at the plant to replace it.");
    else if (Sim.GroceryPending(Vectra::GoodHouseplant)>0)
        NextAction=Arrived ? TEXT("Collect your spare at the front door.") : TEXT("Your spare is on its way.");
    else if (OnOrder) NextAction=TEXT("Collect your order before buying a spare.");
    else if (Sim.GroceryCount(Vectra::GoodHouseplant)>0) NextAction=TEXT("A spare is in your cart.");
    Text(TEXT("Replace dead plants one at a time."),1112,695,20,Linen,0,false,356);
    Text(NextAction,1112,727,19,Note,0,false,356);
}
else if (Sim.PlantState()==Vectra::EPlant::Healthy)
{
    Text(TEXT("Carry ramen to healthy basil before your first bite."),1112,684,19,Linen,0,false,356);
    Text(Home.Harvested(Sim.ElapsedSeconds()) ? FString(TEXT("Basil regrows one day after picking.")) :
        TEXT("Aim at the plant. Press ")+Walker->Bindings.Label(EKeys::E)+TEXT(" to pick once a day."),
        1112,711,19,Note,0,false,356);
    Text(Sim.PlantState(true)==Vectra::EPlant::Wilting ? TEXT("Water the succulent with the can.") :
        TEXT("Fill the watering can at the tap."),1112,738,19,Note,0,false,356);
}
else
{
    Text(TEXT("Fill the watering can at the tap."),1112,699,20,Linen,0,false,356);
    Text(TEXT("Plants wilt after 3 dry days and die at 6."),1112,730,19,Note,0,false,356);
}
