// The same job is pinned to the desktop and the taskbar. A shortcut here
// can only open a page. No cart edit, order or booking is performed.
const auto& Tools46=Sim.Equipment();
const bool PendingTools46=(WaitingEquipment.Mask&((1<<Vectra::EquipPrinter)-1))!=0;
const bool NeedsPrinter46=Stage==EDispatch::Packed && !Tools46.Has(Vectra::EquipPrinter);
const bool Setup46=!Tools46.BuildReady() || PendingTools46 || NeedsPrinter46 ||
    (Stage==EDispatch::Packed && WaitingEquipment.Has(Vectra::EquipPrinter));
const bool Invite46=(HasReply && !HasOffers) || (!Purchased && !(ReadMail&1));
const int32 GoalPage46=Invite46 ? 1 : Setup46 ? 8 : Purchased ? 3 : 2;
const auto OpenGoal46=[&](){
    OpenPage(GoalPage46);
    if(GoalPage46==1) { InboxRow=0; bMailOpen=true; ReadMail|=CustomerBit; }
};
const FString Name46=DeskRecipient+TEXT("   /   ")+GB(Sim.Capacity(Sim.JobIndex()));
FString Goal46, Detail46;
if(Invite46)
{
    Goal46=HasReply ? TEXT("Open Mail for feedback") : TEXT("Open Mail for the request");
    Detail46=HasReply ? OrderNotice : Name46+TEXT("   /   Draft");
    if(HasReply && Sim.CanBeginNextOrder())
    {
        const int32 Offers51=1+int32(Sim.JulesAvailable47())+int32(Sim.JulesLead47(2))+int32(Sim.JulesLead47(3));
        if(Offers51>1)
        {
            Goal46=TEXT("Compare ")+Digits(Offers51)+TEXT(" offers in Mail");
            Detail46=DeskRecipient+TEXT(" approved   /   ")+GB(Sim.Capacity(Sim.JobIndex()+1))+TEXT(" next");
        }
    }
}
if(Setup46 && (!Invite46 || Page==8))
{
    Goal46=TEXT("Open Workshop");
    if(!Tools46.Has(Vectra::EquipBench)) Detail46=TEXT("Order the test bench first.");
    else if(!Tools46.BuildReady()) Detail46=TEXT("Order the test PC and tools.");
    else if(NeedsPrinter46) Detail46=TEXT("Order the label printer.");
    else if(WaitingEquipment.Held) Detail46=TEXT("Stand up to place the equipment.");
    else if(WaitingEquipment.Ready(Sim.ElapsedSeconds())) Detail46=TEXT("Collect equipment at the front door.");
    else Detail46=TEXT("Equipment is on its way.");
}
else if(!Invite46 && !Purchased)
{
    Goal46=Sim.CartReady() ? TEXT("Review checkout in Browser") : TEXT("Open Browser for parts");
    Detail46=Name46+TEXT("   /   Draft");
}
else if(!Invite46)
{
    Goal46=CanBook ? TEXT("Book pickup in Orders") : HasOffers ? TEXT("Review pair orders") : TEXT("Open Orders");
    Detail46=OrderNotice;
    if(Detail46.IsEmpty())
    {
        if(Stage==EDispatch::Carrying) Detail46=TEXT("Pack the card beside your PC.");
        else if(Kit==EKit::Stored) Detail46=TEXT("Take the kit from the shelf.");
        else if(Kit==EKit::Carried) Detail46=TEXT("Put the kit on your bench.");
        else if(Sim.IsRunning()) Detail46=TEXT("Check Relay on the test PC.");
        else if(Sim.MeetsSpec()) Detail46=TEXT("Review the test before packing.");
        else Detail46=TEXT("Build and test at the bench.");
    }
}
// Only fresh presses after sitting down belong to an app. A held or
// remapped movement key carried through the camera blend is not a shortcut.
const auto DeskPress46=[&](const FKey& Key46){
    const FKey& Shortcut54=Walker ? Walker->Bindings.Desk(Key46) : Key46;
    if(!Pressed(Shortcut54)) return false;
    const double Seated46=Clock-StationReadyAt;
    if(Seated46<0.) return false;
    if(Seated46<.09 && Walker)
        for(const auto& Default46 : {EKeys::W,EKeys::A,EKeys::S,EKeys::D,EKeys::E,EKeys::Left,EKeys::Right})
            if(Shortcut54==Walker->Bindings.Key(Default46)) return false;
    return PlayerOwner->GetInputKeyTimeDown(Shortcut54)<=Seated46+.01;
};
