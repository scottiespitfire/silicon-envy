// Two storefronts share the browser, but payment belongs to the active site only.
const bool PartsTabHot=Over(513,54,224,46);
const bool PantryTabHot=Over(746,54,316,46);
const bool TabHintHot=Over(1069,54,65,46);
const bool SwapSite=Pressed(EKeys::Tab) || (Click && (TabHintHot || (bHouseholdShop ? PartsTabHot : PantryTabHot)));
if (SwapSite)
{
    bHouseholdShop=!bHouseholdShop;
    Click=false;
    bAcceptKeys=false;
    Cue(Vectra::UiNavigate);
}
Round(264,58,237,38,6,SurfaceUI);
Box(281,76,11,9,Mint);
for (int J : {-1,1}) Box(285.5f+J*3,70,2,7,Mint);
Box(283,69,7,2,Mint);
Text(bHouseholdShop ? TEXT("cecilpantry.example") : TEXT("circuitsupply.example"),
    304,67,19,BodyText,0,false,185);
const auto ShopTab=[&](float X,float W,const TCHAR* Label,const FString& Detail,bool Active,bool Hot)
{
    Round(X,54,W,46,5,Active ? Focus : Hot ? Raised : SurfaceUI);
    if (Active) Box(X+13,97,W-26,3,Mint);
    Text(Label,X+15,66,21,Active || Hot ? White : BodyText,0,true,W-114);
    Text(Detail,X+W-14,68,18,Active ? Mint : BodyText,1,true,86);
};
ShopTab(513,224,TEXT("GPU parts"),TEXT("Order ")+Digits(Sim.JobIndex()+1)+TEXT(" / ")+Digits(Sim.JobCount()),
    !bHouseholdShop,PartsTabHot);
const FString BagStatus=Sim.GroceriesAtDoor() ? FString(TEXT("At door")) :
    Sim.GroceriesOrdered() ? Digits(FMath::CeilToInt32(Sim.GrocerySecondsLeft()))+TEXT(" s") :
    Sim.GroceryTotal()>0 ? Money(Sim.GroceryTotal()) : FString();
ShopTab(746,316,TEXT("Groceries & plants"),BagStatus,bHouseholdShop,PantryTabHot);
Round(1075,62,53,30,4,TabHintHot ? Hairline : SurfaceUI);
Text(TEXT("Tab"),1101,67,18,TabHintHot ? White : MutedUI,.5f,true);
