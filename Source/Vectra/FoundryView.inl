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
Box(80,45,1440,810,Graphite);
Text(TEXT("FOUNDRY"),118,77,32,Signal,0,true);
Text(MakerName,1484,81,23,White,1,true,310);
for(int32 N=0;N<4;++N)
{
    const float X=365+188*N;
    const bool Active=VenturePage==N, Hot=Over(X,64,175,64);
    Text(Tabs33[N],X+87,83,22,Active ? Signal : Hot ? White : MutedUI,.5f,true);
    if(Active || Hot) Box(X+20,124,135,3,Active ? Signal : White);
    if((Hot && Click) || Pressed(TabKeys[N])) {
        VenturePage=N; VentureRow=N==0 ? Draft.Buyer : N==3 ? FMath::Max(0,Finished-1) : 0;
        VentureNote.Reset();Cue(Vectra::UiNavigate);return;
    }
}
Box(116,131,1368,1,Rule);
const int32 Rows33=VenturePage==0 ? Vectra::FEdition::BuyerCount(JobNo) : VenturePage==1 ? 7 : VenturePage==2 ? 10 : FMath::Max(1,Finished);
VentureRow=FMath::Clamp(VentureRow,0,Rows33-1);
if(Pressed(EKeys::Up) || Pressed(EKeys::Down)) {
    VentureRow=(VentureRow+Rows33+(Pressed(EKeys::Up)?-1:1))%Rows33;
    VentureNote.Reset(); Cue(Vectra::UiNavigate);
}
const bool Return33=Pressed(EKeys::Enter);
const auto Overview33=[&](){
    Round(1090,164,395,547,8,Panel);
    Text(TEXT("GEN ")+Digits(Ledger.Generation)+TEXT("   /   ")+GB(Sim.Capacity(JobNo)),1120,193,20,Signal,0,true);
    Text(CurrentModel,1120,235,34,White,0,true,335);
    const TCHAR* Metrics33[]={TEXT("Buyer"),Frozen ? TEXT("Agreed price") : TEXT("Base quote"),TEXT("Parts"),TEXT("Certified bonus")};
    const FString Values33[]={DeskBuyer,Money(Sim.PriceFor(JobNo)),Money(Sim.PartsCost()),Money(Sim.CraftPremium(JobNo))};
    for(int32 I=0;I<4;++I) {
        Text(Metrics33[I],1120,309+I*47,20,MutedUI);
        Text(Values33[I],1454,309+I*47,21,White,1,true,153);
    }
    Box(1120,509,334,1,Rule);
    Text(Paid ? TEXT("Earned margin") : TEXT("Projected margin"),1120,538,21,BodyText);
    Text(Money(Sim.DealNet(JobNo)),1454,530,32,Signal,1,true,115);
    const bool Reviewed39=Sim.HasResult() || Paid;
    FString Terms39;
    if(Reviewed39)
    {
        Terms39=Digits(Sim.RatingFor(JobNo))+(Sim.AtDestination() ? TEXT("/5 review") : TEXT("/5 estimate"));
        if(Draft.Buyer==1 && Sim.CustomerScore(JobNo)>0)
            Terms39+=FString::Printf(TEXT("  ~%.0f FPS / %.1f ms"),Sim.CustomerScore(JobNo)/140.,140000./Sim.CustomerScore(JobNo));
        else if(Draft.Buyer==5) Terms39+=TEXT("   ")+Money(Sim.ResaleMargin(JobNo))+TEXT(" resale");
        else Terms39+=Sim.PriorityMet(JobNo) ? TEXT("   Goal met") : TEXT("   Goal missed");
    }
    else switch(Draft.Buyer)
    {
    case 1: Terms39=Sim.Capacity(JobNo)<8 ? TEXT("8 GB unlocks fast awards") : TEXT("Fast test earns +$12"); break;
    case 2: Terms39=Sim.JobBoard(JobNo).ChipsRequired()>6 ? TEXT("32 GB  /  Check pads") :
        Sim.JobBoard(JobNo).PackageGB==2 ? TEXT("+$42 for extra memory") : TEXT("+$58 for extra memory"); break;
    case 3: Terms39=TEXT("+$11 for triple + efficient"); break;
    case 4: Terms39=TEXT("+$19 for +40 MHz margin"); break;
    case 5: Terms39=TEXT("+$16 for stock fit"); break;
    default: Terms39=EliJob ? TEXT("5 stars refer Hana") : TEXT("Cooling award +$8"); break;
    }
    Text(Terms39,1120,581,18,BodyText,0,false,336);
    if(Pick33(1119,621,336,58,Frozen ? TEXT("View order") : TEXT("Shop this build"),true) || Pressed(EKeys::K)){
        VenturePage=-1; OpenPage(Frozen ? 3 : 2);
    }
};
if(VenturePage==0)
{
    Text(TEXT("Choose your customer"),116,166,31,White,0,true);
    Text(Finished ? Digits(Sim.Reputation(Finished))+TEXT(" / 5 reputation") : FString(TEXT("New business")),1057,175,20,Signal,1,true);
    const int32 Group39=VentureRow/3;
    Text(Frozen ? TEXT("Locked at checkout. New offers follow approval.") :
        JobNo ? TEXT("4 stars for repeat work. 5 unlocks a referral.") :
        TEXT("First approval opens three specialist buyers."),117,216,20,MutedUI,0,false,621);
    if(JobNo)
    {
        const bool Other39=Pick33(747,202,307,43,Group39 ? TEXT("Tab   1-3  /  Original") : TEXT("Tab   4-6  /  Specialists"),false);
        if(Other39 || Pressed(EKeys::Tab)) {
            VentureRow=(1-Group39)*3; VentureNote.Reset(); Cue(Vectra::UiNavigate); return;
        }
    }
    const int32 ClosedMask39=Vectra::FEdition::OfferMask(JobNo);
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
        const bool Use=Pick33(773,Y+17,124,42,Active ? TEXT("Selected") : TEXT("Select"),Active,Enabled && !Active);
        const bool Pass=Pick33(905,Y+17,127,42,TEXT("Decline"),false,Enabled && (Draft.Declined|(1<<I))!=ClosedMask39);
        const bool Less=Pick33(773,Y+72,124,42,TEXT("- $5"),false,Enabled && Active && Bid33>0);
        const bool More=Pick33(905,Y+72,127,42,TEXT("+ $5"),false,Enabled && Active && Bid33<Limit33);
        const bool Key33=Enabled && VentureRow==I;
        const bool Drop33=Pass || (Key33 && Pressed(EKeys::X));
        const int32 Step33=More || (Key33 && Pressed(EKeys::Right)) ? 5 : Less || (Key33 && Pressed(EKeys::Left)) ? -5 : 0;
        if(Use || Drop33 || Step33 || (Key33 && Return33 && !Active)){
            VentureRow=I;
            if(Bid33+Step33>Limit33 || Bid33+Step33<0 || (Drop33 && (Draft.Declined|(1<<I))==ClosedMask39)) {
                VentureNote=Drop33 ? TEXT("Keep one offer open.") : TEXT("That is outside the buyer's budget."); Cue(Vectra::UiMiss);return;
            }
            Commit33(Sim.Offer(I,Bid33+Step33,Drop33,Revision),Drop33 ? TEXT("Offer declined.") : TEXT("Quote accepted. Review the blueprint before ordering."),Vectra::UiConfirm);return;
        }
    }
    Overview33();
}
else if(VenturePage==1)
{
    Text(TEXT("Board specification"),116,166,31,White,0,true);
    Text(Frozen ? FString(TEXT("Your supplier has this order. Changes open on the next job.")) :
        Draft.Buyer==5 ? FString(TEXT("Use reference PCB and power, dual fans and base memory for the stock fit.")) :
        DeskBuyer+TEXT("   /   ")+FString(UTF8_TO_TCHAR(Sim.BuyerGoal(JobNo,Draft.Buyer))),117,216,20,MutedUI,0,false,932);
    const TCHAR* Lines33[]={TEXT("Board"),TEXT("Silicon"),TEXT("Memory"),TEXT("Shroud"),TEXT("Contact"),TEXT("Power"),TEXT("Capacity")};
    const TCHAR* Specs33[][3]={
        {TEXT("Reference"),TEXT("Lite PCB"),TEXT("Reinforced")},
        {TEXT("Standard"),TEXT("Value bin"),TEXT("Selected bin")},
        {TEXT("Vale 14 Gb/s"),TEXT("Orb 12 Gb/s"),TEXT("Lynx 16 Gb/s")},
        {TEXT("Dual fan"),TEXT("Single fan"),TEXT("Triple fan")},
        {TEXT("Paste"),TEXT("Pro paste"),TEXT("Liquid metal")},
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
            if(Pick33(313+J*248,Y,236,45,Label33,J==Old,CanEdit) && J!=Old) {
                VentureRow=I;
                Commit33(I==6 ? Sim.SetCapacity(J!=0,Revision) : Sim.SetOption(I,J,Revision),TEXT("Blueprint saved. Review the new margin."),Vectra::UiAdjust);return;
            }
        }
        if(!Frozen && I==VentureRow && (Pressed(EKeys::Left) || Pressed(EKeys::Right))) {
            const int32 J=(Old+Options+(Pressed(EKeys::Left)?-1:1))%Options;
            Commit33(I==6 ? Sim.SetCapacity(J!=0,Revision) : Sim.SetOption(I,J,Revision),TEXT("Blueprint saved."),Vectra::UiAdjust);return;
        }
    }
    Text(FString::Printf(TEXT("Score %+d%%    Load %+d%%    Cooling %+d C    Core margin %+d MHz"),
        Draft.GainPct(),Draft.WattsPct(),Draft.CoolingC(),Draft.Headroom()),117,672,20,Signal,0,true,929);
    Overview33();
}
else if(VenturePage==2)
{
    Text(TEXT("Research lab"),116,166,31,White,0,true);
    Text(Digits(Sim.Credits())+TEXT(" available   /   2 per customer approval"),1483,176,21,Signal,1,true);
    Text(Frozen ? TEXT("Findings carry forward to the next order.") : TEXT("Each project costs 1 point. Advances in a branch require its first project."),117,215,20,MutedUI);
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
            if(Available) Commit33(Sim.Study(I,Revision),FString(Studies[I])+TEXT(" developed. ")+Effects[I],Vectra::UiResearch);
            else { VentureNote=Known ? TEXT("Already in your technology library.") : Locked ? TEXT("Develop the first project above this one.") : TEXT("Complete an order to earn research points."); Cue(Vectra::UiNavigate); }
            return;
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
        Text(Owned ? Client33(I,Ledger.Cards[I].Buyer) : I==JobNo ? FString(TEXT("Awaiting approval")) : FString(TEXT("Unlock with a referral")),189,Y+44,18,MutedUI);
        Text(GB(Sim.Capacity(I)),624,Y+27,21,Owned ? Signal : MutedUI,1,true);
        if(Owned && Hot && Click){VentureRow=I;Cue(Vectra::UiReview);return;}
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
        const FString Follow39=Referral39>0 ? TEXT("Referred ")+Client33(VentureRow+1,Referral39)+TEXT("  /  +$5 limit") :
            Repeat39 ? FString(TEXT("Repeat offer  /  +$5 limit")) : FString(TEXT("Approval recorded"));
        Text(Follow39,687,692,19,Signal,0,true,497);
        if(Pick33(1200,675,284,50,TEXT("B   Open album"),false) || Pressed(EKeys::B)){
            bAlbum39=true; AlbumJob39=VentureRow; Cue(Vectra::UiReview); return;
        }
    }
}
Box(116,740,1368,1,Rule);
Text(VentureNote.IsEmpty() ? FString(TEXT("1-4  Tabs     Arrows  Select / adjust     Enter  Confirm     Esc  Back")) : VentureNote,117,779,19,VentureNote.IsEmpty() ? MutedUI : White,0,false,1112);
if(Pick33(1293,763,190,54,TEXT("Back"),false)){VenturePage=-1;Cue(Vectra::UiBack);}
