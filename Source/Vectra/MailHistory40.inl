// Read-only threads from the approved editions. The mailbox uses 0..3 for
// regular rows, 4+job for this view and 9..11 for optional radio offers.
const VectraUI::FStudioUI HistoryUI40(Canvas,Left,Top,Scale);
const auto HistoryHit40=[&](float X40,float Y40,float Width40,const FString& Label40)
{
    const bool Hover40=Over(X40,Y40,Width40,51);
    Round(X40,Y40,Width40,51,5,Hover40 ? Raised : Panel);
    HistoryUI40.Type(Label40,X40+Width40*.5f,Y40+25,20,Sage,600,.5f,Width40-24);
    return Hover40 && Click;
};
HistoryUI40.Rect(80,109,1440,685,MailWell);
HistoryUI40.Rect(80,109,416,685,Graphite);
HistoryUI40.Type(TEXT("Buyer history"),110,160,25,White,700,0,203);
const bool Exit40=HistoryHit40(331,134,138,TEXT("H   Inbox")) || Pressed(EKeys::BackSpace);
if(Pressed(EKeys::Up) || Pressed(EKeys::Down))
{
    InboxRow=4+(InboxRow-4+ArchiveCount40+(Pressed(EKeys::Down)?1:-1))%ArchiveCount40;
    Cue(Vectra::UiNavigate);
}
for(int32 Thread40=0;Thread40<ArchiveCount40;++Thread40)
{
    const float Top40=214+103.f*Thread40;
    const bool Hot40=Over(103,Top40,370,95);
    if(Hot40 && Click) { InboxRow=4+Thread40; Cue(Vectra::UiNavigate); }
    const bool Chosen40=InboxRow==4+Thread40;
    const int32 Customer40=Sim.Foundry().Cards[Thread40].Buyer;
    Round(103,Top40,370,95,5,Hot40 ? Raised : Chosen40 ? Paper : Graphite);
    if(Chosen40) HistoryUI40.Rect(103,Top40+10,3,75,Sage);
    HistoryUI40.Type(UTF8_TO_TCHAR(Sim.BuyerName(Thread40,Customer40)),123,Top40+28,23,Chosen40 ? Sage : White,600,0,241);
    HistoryUI40.Type(GB(Sim.Capacity(Thread40)),452,Top40+28,19,Type,500,1,85);
    HistoryUI40.Body(EditionForJob(Thread40),123,Top40+64,20,Type,0,328);
}
HistoryUI40.Body(TEXT("Up / down   Change conversation"),122,758,18,MutedUI);
const int32 ThreadJob40=InboxRow-4;
const auto& Record40=Sim.Foundry().Cards[ThreadJob40];
const FString Author40(UTF8_TO_TCHAR(Sim.BuyerName(ThreadJob40,Record40.Buyer)));
const FString Seller40(UTF8_TO_TCHAR(Sim.SaleIssuer(ThreadJob40)));
const int32 Total40=Sim.PriceFor(ThreadJob40)+Sim.CraftPremium(ThreadJob40);
HistoryUI40.Type(TEXT("From   ")+Author40+TEXT("   /   ")+EditionForJob(ThreadJob40),552,164,31,White,700,0,845);
HistoryUI40.Body(Seller40.IsEmpty() ? FString(TEXT("Approved order")) : TEXT("To ")+Seller40,552,209,21,Type,0,480);
HistoryUI40.Type(TEXT("ORDER  ")+Digits(ThreadJob40+1)+TEXT("   /   APPROVED"),1458,209,18,Sage,600,1,340);
HistoryUI40.Line(552,243,1458,243,Rule);
HistoryUI40.Type(TEXT("REQUEST    /    ")+FString(UTF8_TO_TCHAR(Sim.BuyerBrief(ThreadJob40,Record40.Buyer))),552,283,20,Sage,600,0,890);
HistoryUI40.Body(FString(UTF8_TO_TCHAR(Sim.BuyerGoal(ThreadJob40,Record40.Buyer))),552,324,22,White,0,890);
HistoryUI40.Body(GB(Sim.Capacity(ThreadJob40))+TEXT("   /   ")+FString(UTF8_TO_TCHAR(Vectra::FEdition::Compound(Record40.Interface)))+
    TEXT(" kit   /   ")+Money(Sim.PriceFor(ThreadJob40))+TEXT(" agreed before awards"),552,364,21,Type,0,890);
HistoryUI40.Line(552,401,1458,401,Rule);
HistoryUI40.Type(TEXT("REPLY   /   ")+Digits(Sim.RatingFor(ThreadJob40))+TEXT(" OF 5"),552,442,20,Sage);
HistoryUI40.Body(Result40(ThreadJob40),552,486,22,White,0,890);
HistoryUI40.Body(Follow40(ThreadJob40),552,530,20,Type,0,890);
HistoryUI40.Line(552,570,1458,570,Rule);
HistoryUI40.Type(Record40.Score ? Digits(Record40.Score)+TEXT(" pts") : FString(TEXT("Score unrecorded")),552,617,23,White,600,0,214);
HistoryUI40.Body(Money(Total40)+TEXT(" paid at pickup, including ")+Money(Sim.CraftPremium(ThreadJob40))+
    TEXT(" in awards"),790,617,20,Type,0,475);
HistoryUI40.Type(Money(Sim.DealNet(ThreadJob40))+TEXT(" net"),1458,617,22,Sage,600,1,168);
if(Sim.JulesHit47(ThreadJob40))
{
    HistoryUI40.Body(TEXT("Night Drive   /   Day ")+Digits(Vectra::WorldTime(Sim.JulesApprovedAt47()).Day+1)+
        TEXT(" at 18:00, 20:00 or 22:00   /   Stable + Quiet"),552,661,19,Sage,0,894);
    HistoryUI40.Body(TEXT("Replay after airplay in Q > Messages > C."),552,715,21,Type,0,515);
}
else
{
    HistoryUI40.Body(StabilityMail46(ThreadJob40),552,661,19,Type,0,894);
    HistoryUI40.Body(TEXT("This order earned 2 research points."),552,715,21,Type);
}
if(HistoryHit40(1096,688,362,TEXT("P   Open setup photo")) || Pressed(EKeys::P))
{
    AlbumJob39=ThreadJob40; bAlbum39=true; Cue(Vectra::UiReview);
}
if(Exit40) { InboxRow=0; bMailOpen=false; Cue(Vectra::UiBack); }
