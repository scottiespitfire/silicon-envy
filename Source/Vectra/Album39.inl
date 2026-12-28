// One approved customer, their installed card and a research decision.
const int32 Total39=Sim.ApprovedCount();
if(Total39<=0) {if(bInteractive) bAlbum39=false; return;}
const int32 J39=FMath::Clamp(AlbumJob39,0,Total39-1);
const auto& Card39=Sim.Foundry().Cards[J39];
const auto& Run39=Runs37.Shipped[J39];
const int32 Who39=Card39.Buyer;
const FString Name39(UTF8_TO_TCHAR(Sim.BuyerName(J39,Who39)));
const FString Model39=Vectra::Keepsake39::Model(Sim,J39);
const int32 Stars39=Sim.RatingFor(J39);
const int32 Ref39=Sim.ReferralFor(J39);
const int32 Rep39=Sim.Reputation(J39+1);
const FString Line39=Stars39==5 && !Who39 && Sim.JobBoard(J39).MemoryGB==4 ?
    TEXT("We played until two. First time in months I was on the team instead of watching.") :
    FString(UTF8_TO_TCHAR(Sim.CustomerReview(J39)));
const auto Button39=[&](float X,float Y,float W,const FString& Label,bool Important=false,bool Enabled=true)
{
    const bool Hot39=Enabled && Over(X,Y,W,48);
    Round(X,Y,W,48,4,Important && Enabled ? (Hot39 ? Bright : StudioLime) : Hot39 ? StudioRule : StudioPanel);
    Text(Label,X+W*.5f,Y+14,20,!Enabled ? StudioMuted : Important ? Ink : White,.5f,true,W-24);
    return Hot39 && Click;
};
Box(78,43,1444,814,StudioInk);
Text(TEXT("COLLECTION    /    CUSTOMER BUILDS"),123,79,19,StudioLime,0,true);
Text(FString::Printf(TEXT("%02d   /   %02d"),J39+1,Total39),123,115,25,StudioMuted,0,true);
Text(Name39+TEXT("   /   ")+Model39,308,110,34,White,0,true,670);
if(Button39(1282,86,189,TEXT("Esc   Back")) || Pressed(EKeys::BackSpace))
{ bAlbum39=false; Cue(Vectra::UiBack); return; }
const bool Prev39=Button39(1116,86,68,TEXT("<"),false,Total39>1);
const bool Next39=Button39(1196,86,68,TEXT(">"),false,Total39>1);
if(Total39>1 && (Prev39 || Next39 || Pressed(EKeys::Left) || Pressed(EKeys::Right)))
{
    AlbumJob39=(J39+Total39+(Prev39 || Pressed(EKeys::Left)?-1:1))%Total39;
    Cue(Vectra::UiNavigate);
    return;
}
auto* Photo39=VectraUI::CustomerSnapshot(Vectra::Keepsake39::Photo(Sim,J39));
if(Photo39 && Photo39->GetResource())
{
    FCanvasTileItem Shot39(FVector2D(Left+124*Scale,Top+172*Scale),Photo39->GetResource(),
        FVector2D(768*Scale,432*Scale),FLinearColor::White);
    Shot39.BlendMode=SE_BLEND_Opaque;
    Canvas->DrawItem(Shot39);
}
else Text(TEXT("Waiting for photo"),508,370,25,StudioMuted,.5f);
Text(TEXT("From ")+Name39,124,624,23,White,0,true,459);
for(int32 N39=0;N39<5;++N39) Box(692+41*N39,631,34,10,N39<Stars39 ? StudioLime : StudioRule);
Text(Line39,124,662,21,StudioBody,0,false,770);
const bool Pinned39=Entertainment.CameraRoll && Entertainment.CameraRoll->Award39==J39+1;
const bool ArtReady46=(MoveInBits&32)!=0;
const bool Show39=ArtReady46 && ((Photo39 && Photo39->GetResource()) || Pinned39);
const bool Replace39=Entertainment.CameraRoll && (Entertainment.CameraRoll->Lens.Framed>=0 || Entertainment.CameraRoll->Award39);
const uint8 Extras46=Pinned39 ? Entertainment.CameraRoll->AwardExtras46 : 0;
const bool Frame46=Button39(124,721,326,Pinned39 ? TEXT("W   Restore original art") :
    !ArtReady46 ? TEXT("Unpack the art carton first") : !Show39 ? TEXT("Waiting for photo") :
    Replace39 ? TEXT("W   Replace wall print") : TEXT("W   Frame photo on wall"),false,Show39) ||
    (Show39 && Pressed(EKeys::W));
uint8 Toggle46=0;
if(Pinned39)
{
    const auto AddOn46=[&](float X,uint8 Bit,const TCHAR* Label,const FKey& Key){
        const bool On=(Extras46&Bit)!=0;
        const bool Pick=Button39(X,721,206,FString(Label)+(On ? TEXT("  On") : TEXT("  Off")),false,Show39);
        if(On) Box(X+9,766,188,3,StudioLime);
        return Pick || (Show39 && Pressed(Key));
    };
    const bool Archive46=AddOn46(468,1,TEXT("A  Archive"),EKeys::A);
    const bool Score46=AddOn46(686,2,TEXT("S  Score"),EKeys::S);
    if(Archive46!=Score46) Toggle46=Archive46 ? 1 : 2;
}
else Text(TEXT("Living room photo. Add panels after framing."),468,734,19,StudioMuted,0,false,424);
if((Frame46 || Toggle46) && bAcceptKeys && Clock>=AllowClickAt)
{
    if(!Entertainment.CameraRoll) Entertainment.CameraRoll=MakeShared<Vectra::AfterHours::FPhotoStudio>();
    auto& Studio39=*Entertainment.CameraRoll;
    Studio39.Slot=ActiveSlot;
    if(Frame46 && Pinned39)
    {
        Studio39.Wall.Clear();
        Studio39.Award39=Studio39.AwardExtras46=0;
    }
    else
    {
        const uint8 OldExtras46=Studio39.AwardExtras46;
        Studio39.AwardExtras46=Pinned39 ? uint8(Extras46^Toggle46) : 0;
        if(!Studio39.Develop39(Office.Get(),Sim,J39))
        {
            Studio39.AwardExtras46=OldExtras46;
            Cue(Vectra::UiMiss);
            return;
        }
    }
    AllowClickAt=Clock+.28;
    Cue(SaveProgress(true) ? Vectra::UiReview : Vectra::UiMiss);
    return;
}
const FString RepText39=J39 ? FString::Printf(TEXT("Reputation  %d > %d / 5"),Sim.Reputation(J39),Rep39) :
    FString::Printf(TEXT("First rating  %d / 5"),Rep39);
Text(RepText39,124,797,18,StudioLime,0,true,317);
const bool Repeat40=Sim.RepeatBuyer(J39+1,Who39);
Text(Sim.JulesHit47(J39) ? FString(TEXT("Night Drive   /   Sam and Hana   /   +$5 limit each")) :
    Ref39>=0 ? FString(Repeat40 ? TEXT("Repeat + referral to ") : TEXT("Referral to "))+FString(UTF8_TO_TCHAR(Sim.BuyerName(J39+1,Ref39)))+TEXT("   /   +$5 limit") :
    Repeat40 ? FString(TEXT("Repeat earned at 4 stars   /   +$5 limit")) :
    J39+1<Sim.JobCount() ? FString(TEXT("Five stars earn a specialist referral.")) : FString(TEXT("Series complete.")),
    462,797,17,StudioMuted,0,false,430);

const float X39=937;
Text(TEXT("SHIPMENT"),X39,175,18,StudioMuted,0,true);
Readout(FString::Printf(TEXT("%d GB    %d pts"),Sim.Capacity(J39),Sim.CustomerScore(J39)),X39,212,26,White);
Readout(Money(Sim.DealNet(J39))+TEXT(" net"),1472,212,23,StudioLime,1);
const int Watts39=Card39.Watts ? Card39.Watts : FMath::RoundToInt(Run39.PeakWatts);
Text(FString::Printf(TEXT("Peak   %d W    /    %d C    /    %d RPM"),Watts39,Card39.Temp,Card39.RPM),X39,260,20,StudioBody,0,false,529);
Box(X39,303,534,1,Rule);
Text(TEXT("PERSONAL RECORDS    /    RELAY"),X39,329,18,StudioMuted,0,true);
const auto& R39=PersonalRecords;
const TCHAR* const RecordNames39[]={TEXT("Peak frame rate"),TEXT("Efficiency"),TEXT("Lowest noise"),TEXT("Best margin")};
const FString Values39[]={FString::Printf(TEXT("%.1f FPS"),R39.FastestFPS),FString::Printf(TEXT("%.3f FPS/W"),R39.BestEfficiency),
    FString::Printf(TEXT("%.1f dBA"),R39.QuietestDBA),Money(R39.BestProfitUSD)};
const uint8 Holders39[]={R39.FastestJob,R39.EfficiencyJob,R39.QuietestJob,R39.ProfitJob};
for(int32 K39=0;K39<4;++K39)
{
    const int Holder39=Holders39[K39];
    const float Y39=371+42*K39;
    Text(RecordNames39[K39],X39,Y39,20,White);
    if(Holder39>=0 && Holder39<Sim.JobCount())
    {
        Text(FString::Printf(TEXT("#%02d"),Holder39+1),1161,Y39,18,StudioMuted);
        Readout(Values39[K39],1472,Y39,20,Holder39==J39?StudioLime:White,1);
    }
    else Text(TEXT("No run"),1472,Y39,19,StudioMuted,1);
}
Box(X39,549,534,1,Rule);
// Translate the customer's bottleneck into an actual study on their branch.
const int Base39=Who39==1 ? 4 : Who39==2 ? 4 : (Who39==3 || Who39==Vectra::FEdition::Jules47) ? 1 : Who39==4 ? 0 :
    Who39==5 ? 2 : Sim.JobBoard(J39).MemoryGB==4 ? 3 : Sim.JobBoard(J39).MemoryGB==8 ? 0 : 1;
const int Node39=Base39+((Sim.Foundry().Research&(1<<Base39)) ? 5 : 0);
const bool Known39=(Sim.Foundry().Research&(1<<Node39))!=0;
const TCHAR* const Studies39[]={TEXT("Power routing"),TEXT("Cold plate"),TEXT("Fin tooling"),TEXT("Supply terms"),TEXT("Driver tuning"),
    TEXT("Clock recovery"),TEXT("Blade profile"),TEXT("Tray sorting"),TEXT("Direct sales"),TEXT("Memory training")};
const TCHAR* const Effects39[]={TEXT("2% less load power"),TEXT("2 C lower core temperature"),TEXT("$2 less per heatsink"),TEXT("$2 less per processor"),
    TEXT("2% higher score"),TEXT("15 MHz more stable core margin"),TEXT("8% slower fans"),TEXT("$1 less per memory chip"),
    TEXT("$5 more quote room"),TEXT("65 MHz more stable memory margin")};
Text(TEXT("APPROVAL  +2 POINTS    /    ")+Digits(Sim.Credits())+TEXT(" AVAILABLE"),X39,573,18,StudioLime,0,true,529);
Text(Studies39[Node39],X39,608,28,White,0,true);
Text(Effects39[Node39],X39,652,21,StudioBody);
Text(Known39 ? TEXT("Both studies in this branch are complete.") :
    Sim.Kit()==EKit::Empty ? TEXT("Applies to your next purchase.") : TEXT("Takes effect on the next order."),X39,689,18,StudioMuted);
const bool CanStudy39=!Known39 && Sim.Credits()>0;
if(Button39(X39,741,531,Known39 ? TEXT("Branch mastered") : CanStudy39 ? TEXT("R   Research   /   1 point") :
   TEXT("Next approval unlocks two points"),true,CanStudy39) || (CanStudy39 && Pressed(EKeys::R)))
{
    if(Sim.Study(Node39,Sim.Revision()))
    {
        Cue(SaveProgress(true) ? Vectra::UiResearch : Vectra::UiMiss);
        AllowClickAt=Clock+.28;
    }
    return;
}
