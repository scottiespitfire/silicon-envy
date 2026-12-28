// Draw in desktop coordinates, including through the 3D monitor render target.
const auto& Ledger=Sim.Foundry();
const auto& Draft=Sim.BuildSpec();
const int32 JobNo=Sim.JobIndex(), Finished=Sim.ApprovedCount();
const bool Frozen=Purchased || Paid;
const TCHAR* Tabs33[]={TEXT("Buyers"),TEXT("Blueprint"),TEXT("Research"),TEXT("Collection")};
const FKey TabKeys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four};
const auto Client33=[&](int32 JobId,int32 Who)->FString {
    return FString(UTF8_TO_TCHAR(Sim.BuyerName(JobId,Who)));
};
const auto Pick33=[&](float X,float Y,float W,float H,const FString& Label,bool On,bool Enabled=true)->bool {
    const bool Hot=Enabled && Over(X,Y,W,H);
    Round(X,Y,W,H,5,Hot ? Bright : On ? Signal : Enabled ? Raised : Panel);
    Text(Label,X+W*.5f,Y+(H-23)*.5f,21,(Hot || On) ? Graphite : Enabled ? White : MutedUI,.5f,true,W-14);
    return Hot && Click;
};
const auto Commit33=[&](bool OK,const FString& Success,Vectra::EStudioCue Sound33) {
    VentureNote=OK ? Success : FString(TEXT("Keep a viable margin and enough cash for your next build."));
    Cue(OK ? Sound33 : Vectra::UiMiss);
    if(OK) SaveProgress(true);
};
// Resolve tabs before painting. Apply all other changes after the full page is
// drawn so a click cannot erase the remaining rows or the quote for one frame.
for(int32 N=0;N<4;++N)
{
    if(!((Click && Over(365+188*N,64,175,64)) || Pressed(TabKeys[N]))) continue;
    VenturePage=N; VentureRow=N==0 ? Draft.Buyer : N==3 ? FMath::Max(0,Finished-1) : 0;
    VentureNote.Reset(); Cue(Vectra::UiNavigate); break;
}
FString Hint40;
int32 BuyerPick40=-1, Bid40=0, EditRow40=-1, EditValue40=0, Study40=-1;
bool Decline40=false;
Box(80,45,1440,810,Graphite);
Text(TEXT("FOUNDRY"),118,77,32,Signal,0,true);
Text(MakerName,1484,81,23,White,1,true,310);
for(int32 N=0;N<4;++N)
{
    const float X=365+188*N;
    const bool Active=VenturePage==N, Hot=Over(X,64,175,64);
    Text(Tabs33[N],X+87,83,22,Active ? Signal : Hot ? White : MutedUI,.5f,true);
    if(Active || Hot) Box(X+20,124,135,3,Active ? Signal : White);
}
Box(116,131,1368,1,Rule);
const int32 Rows33=VenturePage==0 ? Vectra::FEdition::BuyerCount(JobNo) : VenturePage==1 ? 7 : VenturePage==2 ? 10 : FMath::Max(1,Finished);
if(VenturePage==0 && VentureRow==Vectra::FEdition::Jules47) VentureRow=0;
VentureRow=FMath::Clamp(VentureRow,0,Rows33-1);
if(Pressed(EKeys::Up) || Pressed(EKeys::Down)) {
    VentureRow=(VentureRow+Rows33+(Pressed(EKeys::Up)?-1:1))%Rows33;
    VentureNote.Reset(); Cue(Vectra::UiNavigate);
}
const bool Return33=Pressed(EKeys::Enter);
const auto Overview33=[&](){
    Round(1090,164,395,547,8,Panel);
    Text(FString(Paid ? TEXT("SOLD") : Frozen ? TEXT("COMMITTED") : TEXT("DRAFT"))+TEXT("   /   ")+GB(Sim.Capacity(JobNo))+TEXT("   /   ")+Digits(Sim.RequiredScore())+TEXT(" pts"),1120,193,20,Signal,0,true,335);
    Text(CurrentModel,1120,235,34,White,0,true,335);
    const TCHAR* Metrics33[]={TEXT("Customer"),Frozen ? TEXT("Agreed price") : TEXT("Quote"),TEXT("Parts"),Paid ? TEXT("Awards paid") : TEXT("Test awards")};
    const int32 Award40=Paid ? Sim.CraftPremium(JobNo) : Sim.CertifiedPremium();
    const FString Values33[]={DeskRecipient,Money(Sim.PriceFor(JobNo)),Money(Sim.PartsCost()),Money(Award40)};
    for(int32 I=0;I<4;++I) {
        Text(Metrics33[I],1120,309+I*47,20,MutedUI);
        Text(Values33[I],1454,309+I*47,21,White,1,true,153);
    }
    Box(1120,509,334,1,Rule);
    Text(Paid ? TEXT("Earned margin") : TEXT("Projected margin"),1120,538,21,BodyText);
    Text(Money(Sim.PriceFor(JobNo)+Award40-Sim.PartsCost()),1454,530,32,Signal,1,true,115);
    const bool Reviewed39=(Sim.MeetsSpec() && Lab.Selection()==Sim.Tier()) || Paid;
    FString Terms39;
    if(Reviewed39)
    {
        const int Turn50=Runs37.PreviewTurn50(Sim);
        Terms39=Digits(Sim.RatingFor(JobNo,Turn50))+(Sim.AtDestination() ? TEXT("/5 review") : TEXT("/5 estimate"));
        if(Draft.Buyer==1 && Sim.CustomerScore(JobNo)>0)
            Terms39+=Turn50>0 ? FString::Printf(TEXT("   Turn %d / %d FPS"),Turn50,Sim.TurnGoal41(JobNo)) :
                FString(TEXT("   No turn recorded"));
        else if(Draft.Buyer==5) Terms39+=TEXT("   ")+Money(Sim.ResaleMargin(JobNo))+TEXT(" resale");
        else Terms39+=Sim.PriorityMet(JobNo) ? TEXT("   Goal met") : TEXT("   Goal missed");
    }
    else switch(Draft.Buyer)
    {
    case 1:
        Terms39=FString::Printf(TEXT("Certified + %d FPS low for a star"),Sim.TurnGoal41(JobNo));
        if(!Frozen && Sim.JobBoard(JobNo).MemoryGB==4)
        {
            const auto Four50=Vectra::FRunBook37::JaeDraft50(Sim,false);
            const auto Eight50=Vectra::FRunBook37::JaeDraft50(Sim,true);
            Terms39=TEXT("Stock estimate   /   Goal 35 FPS low");
            Text(FString::Printf(TEXT("4 GB   %.1f FPS   $%d     /     8 GB   %.1f FPS   $%d"),
                Four50.TurnLow,Four50.BaseNet,Eight50.TurnLow,Eight50.BaseNet),1120,601,16,MutedUI,0,false,335);
        }
        break;
    case 2: Terms39=Sim.JobBoard(JobNo).ChipsRequired()>6 ? TEXT("32 GB  /  Check pads") :
        Sim.JobBoard(JobNo).PackageGB==2 ? TEXT("+$42 for extra memory") : TEXT("+$58 for extra memory"); break;
    case 3: Terms39=TEXT("+$11 for triple + efficient"); break;
    case 4: Terms39=TEXT("+$19 for +40 MHz margin"); break;
    case 5: Terms39=TEXT("+$16 for stock fit"); break;
    case Vectra::FEdition::Jules47: Terms39=FString::Printf(TEXT("Stable + Quiet   /   Finish under %d RPM"),Sim.JulesLimit47(JobNo)); break;
    default: Terms39=EliJob ? TEXT("Keep 4 GB at $189 for Eli") : TEXT("Cooling award +$8"); break;
    }
    Text(Terms39,1120,581,18,BodyText,0,false,336);
    if(Pick33(1119,621,336,58,Sim.CanBeginNextOrder() ? TEXT("Next draft in Mail") : Frozen ? TEXT("View order") : TEXT("Shop this build"),true) || Pressed(EKeys::K)){
        VenturePage=-1;
        if(Sim.CanBeginNextOrder()) { OpenPage(1); InboxRow=3; bMailOpen=true; AllowClickAt=Clock+.52; }
        else OpenPage(Frozen ? 3 : 2);
    }
};
if(VenturePage==0)
{
    Text(Frozen ? TEXT("Customer on file") : TEXT("Draft a quote"),116,166,31,White,0,true);
    Text(Finished ? Digits(Sim.Reputation(Finished))+TEXT(" / 5 reputation") : FString(TEXT("New business")),1057,175,20,Signal,1,true);
    int32 Group39=VentureRow/3;
    Text(Frozen ? (Sim.CanBeginNextOrder() ? TEXT("Approved. Start the next draft in Mail.") : TEXT("Checkout locked this buyer and the parts.")) :
        Draft.Buyer==Vectra::FEdition::Jules47 ? TEXT("Jules is your draft. Choose below to switch buyers.") :
        Sim.JulesAvailable47() ? TEXT("Six buyers here. Jules has a studio commission in Mail.") :
        JobNo ? TEXT("Pick one of six buyers. Checkout locks the deal.") :
        TEXT("Checkout locks one buyer. Approval opens six choices."),117,216,20,MutedUI,0,false,621);
    if(JobNo)
    {
        const bool Other39=Pick33(747,202,307,43,Group39 ? TEXT("Tab   1-3  /  Original") : TEXT("Tab   4-6  /  Specialists"),false);
        if(Other39 || Pressed(EKeys::Tab)) {
            Group39=1-Group39; VentureRow=Group39*3; VentureNote.Reset(); Cue(Vectra::UiNavigate);
        }
    }

    for(int32 I=Group39*3;I<Group39*3+3;++I)
    {
        const float Y=263+(I%3)*147;
        const bool Active=Draft.Buyer==I, Closed=(Draft.Declined&(1<<I))!=0;
        const bool Enabled=!Frozen && !Closed;
        const int32 Bid33=Active ? Draft.Bid : 0;
        const int32 Limit33=Sim.PriceLimit(I);
        Round(116,Y,938,132,7,Active ? Focus : Panel);
        if(VentureRow==I) Box(116,Y+12,4,108,Signal);
        const int32 Quote33=Sim.QuoteFor(JobNo,I,Bid33);
        Text(Client33(JobNo,I),143,Y+15,25,Active ? Signal : White,0,true,227);
        Text(Closed ? FString(TEXT("Declined")) : Money(Quote33),141,Y+65,27,Closed ? MutedUI : White,0,true);
        const bool Repeat39=Sim.RepeatBuyer(JobNo,I), Referral39=Sim.ReferredBuyer(JobNo,I);
        if(!Closed && (Repeat39 || Referral39))
            Text(Repeat39 ? TEXT("Repeat   +$5 limit") : TEXT("Referral  +$5 limit"),143,Y+103,16,Signal,0,true,217);
        Text(UTF8_TO_TCHAR(Sim.BuyerBrief(JobNo,I)),383,Y+18,21,White,0,true,375);
        const FString Goal39=I==3 ? FString::Printf(TEXT("Quiet  /  below %d W"),Sim.JobBoard(JobNo).PowerWatts) :
            FString(UTF8_TO_TCHAR(Sim.BuyerGoal(JobNo,I)));
        Text(Goal39,383,Y+56,19,BodyText,0,false,365);
        Text(Closed ? FString(TEXT("No longer available")) : TEXT("Quote +")+Money(Bid33)+TEXT("  /  limit +")+Money(Limit33),383,Y+91,18,MutedUI);
        const int32 NextLead40=Draft.AfterDecline(JobNo,I);
        const bool Use=Pick33(773,Y+17,124,42,Active ? (Frozen ? TEXT("Locked") : TEXT("Draft")) : TEXT("Select"),Active,Enabled && !Active);
        const bool Pass=Pick33(905,Y+17,127,42,TEXT("Decline"),false,Enabled && NextLead40>=0);
        if(Enabled && (Over(116,Y,938,132) || (VentureRow==I && !Over(116,263,938,426) && VentureNote.IsEmpty())))
        {
            if(Over(905,Y+17,127,42) || (!Over(116,Y,938,132) && Active))
                Hint40=NextLead40<0 ? FString(TEXT("Last offer. Keep one buyer open.")) :
                    TEXT("X   Decline ")+Client33(JobNo,I)+TEXT(" for this job. ")+Client33(JobNo,NextLead40)+
                    (Active ? TEXT(" becomes your draft at the base quote.") : TEXT(" stays selected."));
            else if(Sim.RadioReferral47(JobNo,I))
                Hint40=TEXT("Night Drive referral. You can quote up to $5 more. Use left / right to adjust the price.");
            else if(Repeat39 || Referral39)
                Hint40=Client33(JobNo-1,Ledger.Cards[JobNo-1].Buyer)+
                    (Referral39 ? TEXT(" referred this buyer after a 5-star review.") : TEXT(" came back after rating you 4 stars or better."))+
                    TEXT(" +$5 raises the limit only.");
            else Hint40=TEXT("Selecting ")+Client33(JobNo,I)+TEXT(" changes the draft. Left / right adjust price. Checkout confirms.");
        }
        const bool Less=Pick33(773,Y+72,124,42,TEXT("- $5"),false,Enabled && Active && Bid33>0);
        const bool More=Pick33(905,Y+72,127,42,TEXT("+ $5"),false,Enabled && Active && Bid33<Limit33);
        const bool Key33=Enabled && VentureRow==I;
        const bool Drop33=Pass || (Key33 && Pressed(EKeys::X));
        const int32 Step33=More || (Key33 && Pressed(EKeys::Right)) ? 5 : Less || (Key33 && Pressed(EKeys::Left)) ? -5 : 0;
        if(Use || Drop33 || Step33 || (Key33 && Return33 && !Active)){
            BuyerPick40=I; Bid40=Bid33+Step33; Decline40=Drop33;
        }
    }
    Overview33();
}
else if(VenturePage==1)
{
    Text(TEXT("Board specification"),116,166,31,White,0,true);
    const FString Contact40(UTF8_TO_TCHAR(Vectra::FEdition::Compound(Draft.Interface)));
    Text(Frozen ? DeskRecipient+TEXT("   /   ")+Contact40+(Stage==EDispatch::Bench ? TEXT(" kit locked. Clean and reapply at the bench.") : TEXT(" kit locked at checkout.")) :
        DeskRecipient+TEXT("   /   ")+FString(UTF8_TO_TCHAR(Sim.BuyerGoal(JobNo,Draft.Buyer)))+TEXT("   /   Checkout locks parts."),
        117,216,20,MutedUI,0,false,932);
    const TCHAR* Lines33[]={TEXT("Board"),TEXT("Silicon"),TEXT("Memory"),TEXT("Shroud"),TEXT("Contact"),TEXT("Power"),TEXT("Capacity")};
    const TCHAR* Specs33[][3]={
        {TEXT("Reference"),TEXT("Lite PCB"),TEXT("Reinforced")},
        {TEXT("Standard"),TEXT("Value bin"),TEXT("Selected bin")},
        {TEXT("Vale 14 Gb/s"),TEXT("Orb 12 Gb/s"),TEXT("Lynx 16 Gb/s")},
        {TEXT("Dual fan"),TEXT("Single fan"),TEXT("Triple fan")},
        {TEXT("Paste"),TEXT("Pro paste  +$4"),TEXT("Liquid metal  +$7")},
        {TEXT("Reference"),TEXT("Economy"),TEXT("Efficient")}};
    for(int32 I=0;I<7;++I){
        const float Y=258+I*57;
        Text(Lines33[I],135,Y+12,21,VentureRow==I ? Signal : White,0,true);
        if(VentureRow==I) Box(116,Y+7,4,32,Signal);
        const int32 Options=I==6 ? 2 : 3, Old=I==6 ? Draft.Extra : Draft.Pick(I);
        const bool CanExpand=Sim.JobBoard(JobNo).ChipsRequired()<=6;
        for(int32 J=0;J<Options;++J) {
            const bool CanEdit=!Frozen && (I!=6 || !J || CanExpand);
            FString Label33;
            if(I==6) Label33=!J || CanExpand ? GB(Sim.JobBoard(JobNo).MemoryGB+J*2*Target.PackageGB) : FString(TEXT("Board full"));
            else Label33=Specs33[I][J];
            const bool Hot40=Over(313+J*248,Y,236,45);
            if(Hot40 || (I==VentureRow && J==Old && !Over(313,258,732,387) && VentureNote.IsEmpty()))
            {
                static const TCHAR* const Details40[][3]={
                    {TEXT("Reference board. Required for Dev's stock layout."),TEXT("Save $3. Load +2%, core margin -25 MHz."),TEXT("Add $7. Load -2%, core margin +25 MHz.")},
                    {TEXT("Standard silicon. Test the actual chip in Relay."),TEXT("Save $5. Score -2%, core margin -15 MHz."),TEXT("Add $12. Score +4%, core margin +25 MHz.")},
                    {TEXT("Reference memory speed and price."),TEXT("Save $1 per chip. Score -1%, load -2%."),TEXT("Add $2 per chip. Score +2%, load +2%.")},
                    {TEXT("Two fans. Required for Dev's stock layout."),TEXT("Save $3. Cooling runs 4 C warmer."),TEXT("Add $9. Cooling runs 4 C cooler.")},
                    {TEXT("Standard paste included. Choose liquid metal here before checkout."),TEXT("Pro paste adds $4. Up to 5.5 C cooler at full coverage."),
                     TEXT("Liquid metal adds $7. Up to 8.5 C cooler. Tape the edges to prevent shorts.")},
                    {TEXT("Reference power. Required for Dev's stock layout."),TEXT("Save $2. Load +4%, core margin -15 MHz."),TEXT("Add $6. Load -5%, core margin +15 MHz.")},
                    {TEXT("Standard memory capacity."),TEXT("Two extra chips. Sam pays more for the added memory."),TEXT("")}};
                Hint40=!CanEdit ? (Frozen ? (I==4 && Draft.Interface==2 ?
                    TEXT("Liquid metal ordered. Tape the edges before applying. Paste is still available.") :
                    TEXT("Parts are locked. Change the next build before checkout.")) : TEXT("All eight memory positions are in use.")) :
                    I==6 && Draft.Buyer==1 && Sim.JobBoard(JobNo).MemoryGB==4 ?
                        TEXT("Jae's turn can stall at 4 GB. Extra memory costs margin but helps hold 35 FPS.") : Details40[I][J];
            }
            if(Pick33(313+J*248,Y,236,45,Label33,J==Old,CanEdit) && J!=Old)
                { EditRow40=I; EditValue40=J; }
        }
        if(!Frozen && I==VentureRow && (Pressed(EKeys::Left) || Pressed(EKeys::Right))) {
            const int32 J=(Old+Options+(Pressed(EKeys::Left)?-1:1))%Options;
            EditRow40=I; EditValue40=J;
        }
    }
    Text(TEXT("vs. reference"),821,615,18,MutedUI);
    Text(FString::Printf(TEXT("Score %+d%%    Load %+d%%    Cooling %+d C    Core margin %+d MHz"),
        Draft.GainPct(),Draft.WattsPct(),Draft.CoolingC(),Draft.Headroom()),117,672,20,Signal,0,true,929);
    Overview33();
}
else if(VenturePage==2)
{
    Text(TEXT("Research lab"),116,166,31,White,0,true);
    Text(Digits(Sim.Credits())+TEXT(" research points   /   +2 per approval"),1483,176,21,Signal,1,true);
    Text(Frozen ? TEXT("One point per study. Changes apply to future orders. Develop the top row first in each branch.") : TEXT("One point per study. Affects this draft. Develop the top row first in each branch."),117,215,20,MutedUI);
    const TCHAR* Branches[]={TEXT("Engineering"),TEXT("Thermal"),TEXT("Manufacturing"),TEXT("Business"),TEXT("Software")};
    const TCHAR* Studies[]={TEXT("Power routing"),TEXT("Cold plate"),TEXT("Fin tooling"),TEXT("Supply terms"),TEXT("Driver tuning"),
        TEXT("Clock recovery"),TEXT("Blade profile"),TEXT("Tray sorting"),TEXT("Direct sales"),TEXT("Memory training")};
    const TCHAR* Effects[]={TEXT("Load power  -2%"),TEXT("Core  -2 C"),TEXT("Sink  -$2"),TEXT("Silicon  -$2"),TEXT("Score  +2%"),
        TEXT("Stable core  +15 MHz"),TEXT("Fan speed  -8%"),TEXT("Each chip  -$1"),TEXT("Quote limit  +$5"),TEXT("Stable RAM  +65 MHz")};
    for(int32 I=0;I<10;++I) {
        const float X=117+(I%5)*275,Y=311+197*(I/5);
        if(I<5) Text(Branches[I],X,264,23,White,0,true,258);
        const bool Known=(Ledger.Research&(1<<I))!=0, Locked=I>=5 && !(Ledger.Research&(1<<(I-5)));
        const bool Available=!Known && !Locked && Sim.Credits()>0;
        const bool Hot=Over(X,Y,260,177);
        Round(X,Y,260,177,6,Known ? Focus : Hot ? Raised : Panel);
        if(VentureRow==I || Hot) Box(X,Y,260,3,Signal);
        Text(Studies[I],X+15,Y+19,22,White,0,true,230);
        Text(Effects[I],X+15,Y+64,19,BodyText,0,false,230);
        Text(Known ? TEXT("Developed") : Locked ? TEXT("Requires tier 1") : Available ? TEXT("Research  /  1 pt") : TEXT("Need 1 point"),
            X+15,Y+125,19,Known || Available ? Signal : MutedUI,0,true,230);
        if((Click && Hot) || (Return33 && VentureRow==I)){
            VentureRow=I;
            if(Available) { Study40=I; VentureNote=FString(Studies[I])+TEXT(" developed. ")+Effects[I]; }
            else { VentureNote=Known ? TEXT("Already in your technology library.") : Locked ? TEXT("Develop the first project above this one.") : TEXT("Earn 2 points when a buyer approves your card."); Cue(Vectra::UiNavigate); }
        }
    }
}
else
{
    Text(TEXT("Product collection"),116,166,31,White,0,true);
    int32 Sold33=0;
    for(int32 I=0;I<Finished;++I) Sold33+=Sim.PriceFor(I)+Sim.CraftPremium(I);
    Text(Digits(Finished)+TEXT(" approved   /   ")+Money(Sold33)+TEXT(" in sales"),1483,176,22,Signal,1,true);
    const int32 Cut33=Sim.JobCount()-Vectra::BoardCount;
    for(int32 I=0;I<Sim.JobCount();++I) {
        const float Y=238+I*90;
        const bool Owned=I<Finished;
        const auto& Family=I<Cut33 ? Sim.FirstEdition() : Sim.Brand();
        const int32 Local33=I<Cut33 ? I : I-Cut33;
        const FString Model33(UTF8_TO_TCHAR(Family.Models[Local33]));
        const bool Hot=Over(116,Y,530,79);
        Round(116,Y,530,79,5,Owned && I==VentureRow ? Focus : Hot ? Raised : Panel);
        Text(Digits(I+1),136,Y+27,22,Owned ? Signal : MutedUI);
        Text(I>JobNo ? FString(TEXT("Future edition")) : Model33,189,Y+12,22,White,0,true,319);
        Text(Owned ? Client33(I,Ledger.Cards[I].Buyer) : I==JobNo ? FString(Purchased ? TEXT("Awaiting approval") : TEXT("Draft")) : FString(TEXT("Opens after approval")),189,Y+44,18,MutedUI);
        Text(GB(Sim.Capacity(I)),624,Y+27,21,Owned ? Signal : MutedUI,1,true);
        if(Owned && Hot && Click){VentureRow=I;Cue(Vectra::UiReview);}
    }
    if(!Finished) {
        Text(TEXT("Your first customer setup"),712,326,31,White,0,true);
        Text(TEXT("Ship a tested card and wait for the buyer's reply."),713,386,22,BodyText);
        Text(TEXT("Each approval adds a review, test record and sales entry."),713,430,20,MutedUI,0,false,735);
    } else {
        const auto& Record33=Ledger.Cards[VentureRow];
        if(UTexture2D* Shot33=VectraUI::CustomerSnapshot(Vectra::Keepsake39::Photo(Sim,VentureRow)); Shot33 && Shot33->GetResource()){
            FCanvasTileItem Snap33(FVector2D(Left+687*Scale,Top+238*Scale),Shot33->GetResource(),FVector2D(512*Scale,288*Scale),FLinearColor::White);
            Snap33.BlendMode=SE_BLEND_Opaque; Canvas->DrawItem(Snap33);
        }
        Text(TEXT("CUSTOMER SETUP"),688,542,17,MutedUI,0,true);
        Text(VentureRow==0 ? TEXT("FIRST SALE") : VentureRow==Sim.JobCount()-1 ? TEXT("LINE COMPLETE") :
             VentureRow==Cut33 ? TEXT("RETAIL DEBUT") : TEXT("GEN ")+Digits(VentureRow+1),1482,542,18,Signal,1,true,231);
        const TCHAR* Units33[]={TEXT("Score"),TEXT("Watts"),TEXT("Peak C"),TEXT("Fan RPM"),TEXT("Net")};
        const int32 Data33[]={Record33.Score,Record33.Watts,Record33.Temp,Record33.RPM,Sim.DealNet(VentureRow)};
        for(int32 I=0;I<5;++I){
            Text(Units33[I],1225,251+I*55,19,MutedUI);
            Text(I==4 ? Money(Data33[I]) : Data33[I] ? Digits(Data33[I]) : FString(TEXT("--")),1482,248+I*55,23,I==4 ? Signal : White,1,true,142);
        }
        const int32 Stars33=Sim.RatingFor(VentureRow);
        Text(Client33(VentureRow,Record33.Buyer)+TEXT("   /   ")+Digits(Stars33)+TEXT(" of 5"),687,591,25,Signal,0,true);
        Text(UTF8_TO_TCHAR(Sim.CustomerReview(VentureRow)),687,639,20,BodyText,0,false,786);
        const int32 Referral39=Sim.ReferralFor(VentureRow);
        const bool Repeat39=Sim.RepeatBuyer(VentureRow+1,Record33.Buyer);
        const FString Follow39=Sim.JulesHit47(VentureRow) ? FString(TEXT("Night Drive   /   Sam and Hana   /   +$5 limit each")) :
            Referral39>0 ? (Repeat39 ? TEXT("Repeat + referral to ") : TEXT("Referral to "))+Client33(VentureRow+1,Referral39)+TEXT("   /   +$5 limit") :
            Repeat39 ? FString(TEXT("Repeat offer  /  +$5 limit")) : FString(TEXT("Approval recorded  /  +2 research points"));
        Text(Follow39,687,692,19,Signal,0,true,497);
        if(Pick33(1200,675,284,50,TEXT("B   Open album"),false) || Pressed(EKeys::B)){
            bAlbum39=true; AlbumJob39=VentureRow; Cue(Vectra::UiReview);
        }
    }
}
Box(116,740,1368,1,Rule);
const FString Footer40=!Hint40.IsEmpty() ? Hint40 : !VentureNote.IsEmpty() ? VentureNote :
    FString(TEXT("1-4   Tabs      Arrows   Select / adjust      Enter   Choose      Esc   Back"));
Text(Footer40,117,779,19,White,0,false,1112);
if(Pick33(1293,763,190,54,TEXT("Back"),false)){VenturePage=-1;Cue(Vectra::UiBack);}

if(BuyerPick40>=0)
{
    const int32 NextLead40=Draft.AfterDecline(JobNo,BuyerPick40);
    if(Decline40 && NextLead40<0) { VentureNote=TEXT("Keep one offer open."); Cue(Vectra::UiMiss); }
    else if(Bid40>Sim.PriceLimit(BuyerPick40) || Bid40<0) { VentureNote=TEXT("That is outside the buyer's budget."); Cue(Vectra::UiMiss); }
    else
    {
        const bool Changed40=Sim.Offer(BuyerPick40,Bid40,Decline40,Revision);
        const FString Who40=Client33(JobNo,Draft.Buyer);
        if(Changed40)
        {
            VentureRow=Draft.Buyer;
            if(Decline40) AllowClickAt=Clock+.35;
        }
        Commit33(Changed40,(Decline40 ? Client33(JobNo,BuyerPick40)+TEXT(" declined. Draft now ") : FString(TEXT("Draft saved for ")))+
            Who40+TEXT(" at ")+Money(Sim.PriceFor(JobNo))+TEXT(". Checkout locks the buyer."),Vectra::UiConfirm);
    }
}
else if(EditRow40>=0)
{
    VentureRow=EditRow40;
    if(EditRow40==6 && !EditValue40 && Sim.CartCount(Vectra::MemoryItem)>Sim.JobBoard(JobNo).ChipsRequired())
        { VentureNote=TEXT("Remove extra memory from the cart before reducing capacity."); Cue(Vectra::UiMiss); }
    else if(EditRow40==6 && EditValue40 && Sim.JobBoard(JobNo).ChipsRequired()>6)
        { VentureNote=TEXT("All eight memory positions are in use."); Cue(Vectra::UiMiss); }
    else Commit33(EditRow40==6 ? Sim.SetCapacity(EditValue40!=0,Revision) : Sim.SetOption(EditRow40,EditValue40,Revision),
        EditRow40==4 && EditValue40==2 ? TEXT("Liquid metal kit selected. Tape the edges at the bench to prevent shorts.") :
        TEXT("Draft updated. Review the margin before checkout."),Vectra::UiAdjust);
}
else if(Study40>=0) Commit33(Sim.Study(Study40,Revision),VentureNote,Vectra::UiResearch);
