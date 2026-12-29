// Relay desktop and taskbar. App shortcuts only consume digits on the desktop,
// leaving all five number keys available to the parts catalogue.
const bool AfterHoursOpen=Entertainment.Console.IsOpen();
const int32 Page = AfterHoursOpen ? 6+Entertainment.Game : bSpinApp ? 9 : bWorkshopApp ? 8 : bDesktop ? 0 : bSupplierTab ? 2 : bOrdersTab ? 3 : bMarketTab ? 4 : Entertainment.Site==1 ? 5 : Entertainment.Site==2 ? 6+Entertainment.Game : 1;
const TCHAR* AppNames[] = {TEXT("Desktop"),TEXT("Mail"),TEXT("Browser"),TEXT("Orders"),TEXT("Market"),TEXT("Drift TV"),TEXT("Power Path"),TEXT("Cloud Courier"),TEXT("Workshop"),TEXT("SecondSpin")};
const FLinearColor Sky=StudioLime, Mint=StudioLime, Amber=WarnAmber;
const bool HasReply=Sim.AtDestination();
const uint8 CustomerBit=HasReply ? 8 : 1;
const int32 Unread = 3 - ((ReadMail&CustomerBit)!=0) - ((ReadMail&2)!=0) - ((ReadMail&4)!=0);
// Use one source for both the desktop notification and the taskbar link.
const bool Inbound = Kit==EKit::Ordered || Kit==EKit::Delivered;
const bool CanBook = Stage==EDispatch::Staged;
FString OrderNotice;
if (Kit==EKit::Ordered)
    OrderNotice=TEXT("Parts arriving in ")+Digits(FMath::CeilToInt(Sim.DeliverySecondsLeft()))+TEXT(" s");
else if (Kit==EKit::Delivered) OrderNotice=TEXT("Parts delivered to your door");
else if (Stage==EDispatch::Packed) OrderNotice=!Sim.Equipment().Has(Vectra::EquipPrinter) ? TEXT("Buy the printer in Workshop") :
        WaitingEquipment.Has(Vectra::EquipPrinter) ? TEXT("Install the label printer") : TEXT("Box packed. Print a label");
else if (Stage==EDispatch::Printed) OrderNotice=PrintProgress()<1.f ? TEXT("Printing shipping label") : TEXT("Take the label from the printer");
else if (Stage==EDispatch::LabelInHand) OrderNotice=TEXT("Attach the label to the box");
else if (Stage==EDispatch::Sealed) OrderNotice=TEXT("Pick up the labelled parcel");
else if (Stage==EDispatch::Labelled) OrderNotice=TEXT("Take the box to the front door");
else if (CanBook) OrderNotice=TEXT("Pickup not booked");
else if (Stage==EDispatch::Scheduled)
    OrderNotice=DeskPlatform+TEXT(" pickup in ")+Digits(FMath::CeilToInt(Sim.PickupSecondsLeft()))+TEXT(" s");
else if (Sim.BuyerTesting()) OrderNotice=DeskBuyer+TEXT(" is testing your card");
else if (Paid) OrderNotice=HasReply ?
    (Sim.CanBeginNextOrder() ? DeskRecipient+TEXT(" approved   /   ")+GB(Sim.Capacity(Sim.JobIndex()+1))+TEXT(" open") : DeskRecipient+TEXT(" reviewed your card")) :
    TEXT("Delivery in ")+Digits(FMath::CeilToInt32(Sim.CourierSeconds()-Sim.TransitSeconds()))+TEXT(" s    /    ")+DeskBuyer;
const bool HasOffers=Sim.PairUnlocked();
if (HasOffers)
    OrderNotice=Sim.Pairs().Active>=0 ? (Sim.Pairs().Ready(Sim.ElapsedSeconds()) ?
        TEXT("Confirm pickup for two cards") : TEXT("Your pair is in production")) :
        Sim.Pairs().Completed() ? TEXT("Review your next pair") : TEXT("Two new buyers available");
const auto OpenPage = [&](int32 Index,Vectra::EStudioCue ActionCue=Vectra::UiOpen)
{
    Action45=INDEX_NONE; LineNote45.Reset(); Order45=0; Quantity45=1;
    Confirm44=INDEX_NONE; Note44.Reset(); CompanyPage42=INDEX_NONE; bServiceDesk41=false;
    Entertainment.Console.Close();
    bCalendar=false;
    bHouseholdShop=false;
    bPairView=true;
    PairChoice=INDEX_NONE;
    SpinQuote=0;
    bSpinApp=Index==9;
    bWorkshopApp=Index==8;
    if (bWorkshopApp)
    {
        GearRow=0;
        while (GearRow+1<Vectra::EquipmentCount && Sim.Equipment().Has(GearRow)) ++GearRow;
    }
    bDesktop = Index==0;
    bSupplierTab = Index==2;
    bOrdersTab = Index==3;
    bMarketTab = Index==4;
    bMailOpen = false;
    if (Index==1) InboxRow=0;
    Entertainment.Site=Index==5 ? 1 : Index>=6 && Index<=7 ? 2 : 0;
    if (Index>=6 && Index<=7) Entertainment.Game=Index-6;
    // A second click on an app link must never print, schedule or buy.
    const bool SameTarget=Click && ((Index==3 && Over(1089,636,340,60)) ||
        (Index==2 && Sim.CartReady() && Over(1143,686,282,53)));
    AllowClickAt = Clock + (SameTarget ? .52 : .16);
    Cue(Index==0 ? Vectra::UiBack : ActionCue);
};
const auto DeskTime=Vectra::WorldTime(Sim.ElapsedSeconds());
const auto Icon = [&](int32 Index,float X,float Y,float W)
{
    VectraUI::DrawAppIcon(Canvas,Index,Left+X*Scale,Top+Y*Scale,W,Scale);
};

if(CompanyPage42>=0)
{
#include "CompanyDesk42.inl"
    return;
}
if(bServiceDesk41)
{
#include "ServiceDesk41.inl"
    return;
}
if(VenturePage>=0)
{
    const auto DrawFoundry=[&](){
#include "FoundryView.inl"
    };
    DrawFoundry();return;
}
#include "DeskObjective46.inl"
if (Page==0)
{
    // Original vector wallpaper. The lake, reflections and headlands draw in
    // a single batch, independent of the scene exposure or screen resolution.
    TArray<FCanvasUVTri> Print;
    Print.Reserve(3800);
    const auto Point=[&](float X,float Y)
    {
        return FVector2D(Left+Scale*FMath::Clamp(X,80.f,1520.f), Top+Scale*FMath::Clamp(Y,45.f,794.f));
    };
    const auto Tri=[&](FVector2D A,FVector2D B,FVector2D C,FLinearColor A0,FLinearColor B0,FLinearColor C0)
    {
        auto& Face=Print.AddDefaulted_GetRef();
        Face.V0_Pos=A; Face.V1_Pos=B; Face.V2_Pos=C;
        Face.V0_Color=A0; Face.V1_Color=B0; Face.V2_Color=C0;
    };
    const auto Band=[&](float X,float Y,float EndX,float EndY,FLinearColor A,FLinearColor B)
    {
        const auto P=Point(X,Y), Q=Point(EndX,Y), R=Point(EndX,EndY), T=Point(X,EndY);
        Tri(P,Q,R,A,A,B); Tri(P,R,T,A,B,B);
    };
    // The printed skyline stays fixed while the palette follows local dusk.
    const float Dusk=FMath::SmoothStep(5.f,7.5f,FMath::Abs(float(DeskTime.Hour)-12.5f));
    const auto Tone=[&](FLinearColor Daylight,FLinearColor Moonlight){ return FMath::Lerp(Daylight,Moonlight,Dusk); };
    const auto Peach=Tone({1.f,.57f,.31f},{.045f,.085f,.18f});
    const auto Coral=Tone({.85f,.30f,.18f},{.13f,.10f,.20f});
    const auto Cream=Tone({1.f,.93f,.67f},{.69f,.77f,.93f});
    const auto Lake=Tone({.028f,.15f,.20f},{.004f,.015f,.036f});
    const auto Pine=Tone({.006f,.033f,.053f},{.002f,.006f,.013f});
    Band(80,45,1520,318,Tone({.039f,.13f,.24f},{.002f,.005f,.016f}),Peach);
    Band(80,318,1520,508,Peach,Coral);
    FRandomStream Seeds(702);
    for(int32 J=0;J<33;++J)
    {
        const float X=Seeds.FRandRange(380,1520), Y=Seeds.FRandRange(180,370);
        const auto Shade=Peach.CopyWithNewOpacity(.21f);
        Band(X-120,Y,X+Seeds.FRandRange(18,155),Y+Seeds.FRandRange(1,4),Shade,Shade);
    }
    for (int32 J=0;J<96;++J)
    {
        const float A=J*PI/48.f, B=(J+1)*PI/48.f;
        Tri(Point(1030,309),Point(1030+77*FMath::Cos(A),309+77*FMath::Sin(A)),
            Point(1030+77*FMath::Cos(B),309+77*FMath::Sin(B)),Cream,Cream,Cream);
    }
    const auto Ridge=[&](float X,int32 Layer)
    {
        // Hazy mountain passes leave a gap just below the sun.
        const float Gap=FMath::Abs(X-1030.f);
        return 373.f+Layer*54.f-FMath::Min(280.f,Gap*.42f) +
            33.f*FMath::Sin(X*.012f+Layer*2.3f)+14.f*FMath::Cos(.032f*X+Layer*3.f)+
            4.f*FMath::Sin(.081f*X)+1.8f*FMath::Cos(.38f*X);
    };
    const FLinearColor Mountains[]={{.46f,.21f,.19f},{.21f,.115f,.15f},{.062f,.077f,.121f}};
    for(int32 J=0;J<3;++J)
    {
        const auto Tint=Tone(Mountains[J],Mountains[J]*.105f), Fog=FMath::Lerp(Tint,Peach,.24f);
        for(float X=80;X<1520;X+=6)
        {
            const auto A=Point(X,Ridge(X,J)), B=Point(X+6,Ridge(X+6,J));
            const auto C=Point(X+6,546), D=Point(X,546);
            Tri(A,B,C,Tint,Tint,Fog); Tri(A,C,D,Tint,Fog,Fog);
        }
    }
    const auto Water=Tone({.49f,.38f,.36f},{.043f,.076f,.127f});
    Band(80,520,1520,794,Water,Lake);
    for(int32 J=0;J<310;++J)
    {
        const float Y=Seeds.FRandRange(522,794), T=(Y-520)/274.f;
        const float X=J<200 ? 1030.f+Seeds.FRandRange(-1,1)*(39+T*148) : Seeds.FRandRange(80,1520);
        const auto Tint=FMath::Lerp(FMath::Lerp(Water,Lake,T),J<200 ? Cream : Lake,
            (1.f-.65f*T)*Seeds.FRandRange(.2f,.85f));
        Band(X,Y,X+Seeds.FRandRange(7,57),Y+1+2*T,Tint,Tint);
    }
    for(float X=80; X<1520; X+=6)
    {
        const float Coast=820.f-FMath::Abs(971.f-X)*.51f+22*FMath::Sin(.012f*X);
        if (Coast>792.f) continue;
        const float H=Seeds.FRandRange(8,147)*FMath::Clamp((794-Coast)/240,0.f,1.f);
        for (int32 Tier=0; Tier<3; ++Tier)
        {
            const float Tip=Coast-H+Tier*H*.22f, Width=H*(.095f+.043f*Tier);
            const float Base=Tip+H*.60f+2;
            Tri(Point(X,Tip),Point(X+Width,Base),Point(X-Width,Base),Pine,Pine,Pine);
        }
        Band(X,Coast,X+7,794,Pine,Graphite);
    }
    {
        // Use the white tile texture with translucent blending so clouds and water
        // glints actually preserve their alpha instead of drawing opaque strips.
        const FVector2D Zero=FVector2D::ZeroVector;
        const FCanvasTileItem WhiteTile(Zero,FVector2D(1.,1.),FLinearColor::White);
        FCanvasTriangleItem WallBatch(Zero,Zero,Zero,WhiteTile.Texture);
        WallBatch.BlendMode=SE_BLEND_Translucent;
        WallBatch.TriangleList=MoveTemp(Print);
        Canvas->DrawItem(WallBatch);
    }
    // Smooth vertex-colored falloff behind the white shortcut names (no strip banding).
    {
        VectraUI::FCanvasFill WallFade(16);
        const double Y0=Top+45.*Scale, Y1=Top+794.*Scale;
        for(int32 S=0; S<4; ++S)
        {
            const float T0=S/4.f, T1=(S+1)/4.f;
            const float F0=1.f-T0, F1=1.f-T1;
            WallFade.HGradient(Left+(80.+480.*T0)*Scale,Y0,Left+(80.+480.*T1)*Scale,Y1,
                Graphite.CopyWithNewOpacity(.66f*F0*F0),
                Graphite.CopyWithNewOpacity(.66f*F1*F1));
        }
        WallFade.Flush(Canvas);
    }

    const FKey Shortcuts[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven};
    // Keep all apps and shortcuts available even on the first evening.
    // The first grid is a view filter, never an unlock or a save field.
    const bool Intro50=Sim.Starter() && Sim.ApprovedCount()==0;
    if (Intro50)
    {
        const float Strip50=bAllApps50 ? 858.f : 116.f;
        const bool More50=Over(Strip50,596,326,56);
        Round(Strip50,596,326,56,6,More50 ? Raised : Graphite.CopyWithNewOpacity(.92f));
        for(int32 Dot50=0;Dot50<4;++Dot50)
            Round(Strip50+22+(Dot50%2)*12,614+(Dot50/2)*12,8,8,2,Signal);
        Text(bAllApps50 ? TEXT("First order apps") : TEXT("All apps"),Strip50+63,612,22,White,0,true,211);
        Text(TEXT(">"),Strip50+297,612,22,Signal,.5f,true);
        if(More50 && Click) { bAllApps50=!bAllApps50; Cue(Vectra::UiOpen); AllowClickAt=Clock+.16; return; }
    }
    const bool Direct50=DeskPress46(EKeys::F)||DeskPress46(EKeys::R)||DeskPress46(EKeys::Y)||
        DeskPress46(EKeys::S)||DeskPress46(EKeys::P)||DeskPress46(EKeys::I)||
        DeskPress46(EKeys::Four)||DeskPress46(EKeys::Five)||DeskPress46(EKeys::Six)||DeskPress46(EKeys::Seven);
    if(Intro50 && !bAllApps50 && !Direct50)
    {
        constexpr int32 FirstApps50[]={1,2,3,8,11,9};
        const TCHAR* Names50[]={TEXT("Mail"),TEXT("Browser"),TEXT("Orders"),TEXT("Workshop"),TEXT("Cecil Pantry"),TEXT("After Hours")};
        const FKey Keys50[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::W,EKeys::G,EKeys::A};
        for(int32 Item50=0;Item50<6;++Item50)
        {
            const float X=193.f+172.f*(Item50/3), Y=165.f+161.f*(Item50%3);
            const bool Hot=Over(X-77,Y-64,154,136);
            Round(X-77,Y-64,154,136,6,Graphite.CopyWithNewOpacity(Hot?.68f:.3f));
            Icon(FirstApps50[Item50],X-36,Y-50,72);
            Text(Names50[Item50],X,Y+35,22,White,.5f,true,150);
            if((Item50==0 && Unread)||(Item50==4 && Sim.GroceriesAtDoor())||
               (Item50==3 && WaitingEquipment.Count())) Round(X+27,Y-54,16,16,8,WarnAmber);
            if((Hot && Click)||DeskPress46(Keys50[Item50]))
            {
                if(Item50==4) { OpenPage(2); bHouseholdShop=true; }
                else if(Item50==5) { OpenPage(6); Entertainment.Console.Open(); }
                else OpenPage(FirstApps50[Item50]);
                return;
            }
        }
    }
    else
    {
    for(int32 I=1;I<=7;++I)
    {
        const float X=I<=4 ? 193.f : 365.f;
        const float Y=165.f+((I-1)%4)*161;
        const bool Hot=Over(X-77,Y-64,154,136);
        if(Hot) Round(X-77,Y-64,154,136,6,Graphite.CopyWithNewOpacity(.44f));
        Icon(I,X-36,Y-50,72);
        Text(AppNames[I],X+.6f,Y+36.3f,22,Graphite.CopyWithNewOpacity(.78f),.5f,true,150);
        Text(AppNames[I],X,Y+35,22,White,.5f,true,150);
        if(I==1 && Unread)
        {
            Round(214,Y-57,22,22,11,Graphite);
            Round(217,Y-54,16,16,8,WarnAmber);
        }
        if ((Hot && Click) || DeskPress46(Shortcuts[I-1])) { OpenPage(I); return; }
    }
    const bool WorkshopHot=Over(461,101,154,136);
    Round(461,101,154,136,6,Graphite.CopyWithNewOpacity(WorkshopHot ? .44f : .18f));
    Icon(8,502,115,72);
    Text(TEXT("Workshop"),539.2f,201.5f,22,Graphite.CopyWithNewOpacity(.88f),.5f,true,150);
    Text(TEXT("Workshop"),538,200,22,White,.5f,true,150);
    const int32 PendingGearCount=WaitingEquipment.Count();
    const bool SetupIncomplete=!Sim.Equipment().BuildReady() || PendingGearCount>0 || (Stage==EDispatch::Packed && !Sim.Equipment().Complete());
    if (SetupIncomplete) Round(563,109,16,16,8,PendingGearCount>0?Amber:Signal);
    if ((Click && WorkshopHot) || DeskPress46(EKeys::W)) { OpenPage(8); return; }
    const bool AfterHoursHot=Over(461,262,154,136);
    Round(461,262,154,136,6,Graphite.CopyWithNewOpacity(AfterHoursHot ? .44f : .18f));
    Icon(9,502,276,72);
    Text(TEXT("After Hours"),538.6f,362.3f,22,Graphite.CopyWithNewOpacity(.78f),.5f,true,150);
    Text(TEXT("After Hours"),538,361,22,White,.5f,true,150);
    if ((Click && AfterHoursHot) || DeskPress46(EKeys::A)) { OpenPage(6); Entertainment.Console.Open(); return; }
    const bool FoundryHot=Over(633,262,154,136);
    Round(633,262,154,136,6,Graphite.CopyWithNewOpacity(FoundryHot ? .48f : .18f));
    Round(677,278,66,66,13,Graphite);
    for(int32 N=0;N<3;++N) Box(691+N*15,315-N*9,10,14+N*9,FoundryHot ? Bright : Signal);
    Text(TEXT("Foundry"),710,361,21,White,.5f,true,150);
    if(Sim.Credits()>0)
    {
        Round(735,268,45,25,4,Signal);
        Text(Digits(Sim.Credits())+TEXT(" pt"),757,272,15,Ink,.5f,true,39);
    }
    if((Click && FoundryHot) || DeskPress46(EKeys::F)){
        VenturePage=0; VentureRow=Sim.BuildSpec().Buyer; VentureNote.Reset(); Cue(Vectra::UiOpen);return;
    }
    int32 WaitingJob=INDEX_NONE;
    for(int32 J=0;J<Sim.ApprovedCount();++J)
        if(Sim.ServiceStage41(J)==Vectra::EService41::Claim || Sim.ServiceStage41(J)==Vectra::EService41::Inspected) {WaitingJob=J;break;}
    const bool ServiceHot=Over(633,423,154,136);
    Round(633,423,154,136,6,Graphite.CopyWithNewOpacity(ServiceHot?.48f:.18f));
    Round(677,439,66,66,13,Graphite);
    const auto Pulse41=WaitingJob>=0?Amber:ServiceHot?Bright:Signal;
    Stroke(688,474,699,474,Pulse41,3); Stroke(699,474,705,456,Pulse41,3);
    Stroke(705,456,714,489,Pulse41,3); Stroke(714,489,720,474,Pulse41,3); Stroke(720,474,732,474,Pulse41,3);
    if(WaitingJob>=0) Round(734,434,16,16,8,Amber);
    Text(WaitingJob>=0?TEXT("Claim open"):TEXT("Service"),710,522,21,White,.5f,true,150);
    if ((Click && ServiceHot) || DeskPress46(EKeys::R)) {
        OpenPage(0); bServiceDesk41=true; bDesktop=false;
        ServiceJob41=FMath::Max(0,WaitingJob); ServiceChoice41=0; return;
    }
    const bool WorksHot42=Over(633,584,154,136);
    Round(633,584,154,136,6,Graphite.CopyWithNewOpacity(WorksHot42?.48f:.18f));
    Round(677,599,66,66,13,Graphite);
    for(int32 N42=0;N42<3;++N42)
    {
        const float Y42=612+N42*11.f;
        const auto Tint42=N42==0?Signal:White.CopyWithNewOpacity(.82f-N42*.19f);
        Stroke(689,Y42+10,710,Y42,Tint42,4); Stroke(710,Y42,731,Y42+10,Tint42,4);
    }
    Text(TEXT("Company"),710,683,21,White,.5f,true,150);
    if((Click && WorksHot42) || DeskPress46(EKeys::Y))
    {
        OpenPage(0); bDesktop=false; CompanyPage42=0;
        const auto& R42=Sim.Research42();
        Study42=R42.Draft?R42.Draft:1; Trial42=R42.Proofs==1;
        StudyNote42.Reset(); StudyAt42=-1.; Asset43=0; Quote43=INDEX_NONE; AssetNote43.Reset();
        return;
    }
    const bool PantryHot=Over(633,101,154,136);
    Round(633,101,154,136,6,Graphite.CopyWithNewOpacity(PantryHot ? .44f : .18f));
    Icon(11,674,115,72);
    Text(TEXT("Cecil Pantry"),711.2f,201.5f,21,Graphite.CopyWithNewOpacity(.88f),.5f,true,150);
    Text(TEXT("Cecil Pantry"),710,200,21,White,.5f,true,150);
    if (Sim.GroceriesAtDoor() || Sim.GroceriesOrdered())
        Round(735,109,16,16,8,Sim.GroceriesAtDoor() ? Amber : Signal);
    if ((Click && PantryHot) || DeskPress46(EKeys::G)) { OpenPage(2); bHouseholdShop=true; return; }
    const bool SpinHot=Over(461,423,154,136);
    if(SpinHot) Round(461,423,154,136,6,Graphite.CopyWithNewOpacity(.44f));
    Icon(10,502,437,72);
    Text(TEXT("SecondSpin"),539.4f,523.5f,22,Graphite.CopyWithNewOpacity(.92f),.5f,true,150);
    Text(TEXT("SecondSpin"),538,522,22,White,.5f,true,150);
    if((Click && SpinHot) || DeskPress46(EKeys::S)) {OpenPage(9); return;}
    // The fifth approval opens pair contracts. These nodes use actual
    // customer receipts, never the contents of a pending order or cart.
    const bool JourneyHot=Over(461,584,154,136);
    if(JourneyHot) Round(461,584,154,136,6,Graphite.CopyWithNewOpacity(.44f));
    Round(502,598,72,72,14,Swatch(0x253651));
    const int32 Approvals=Sim.JobIndex()+int32(Sim.AtDestination());
    for(int32 Node=0;Node<Sim.JobCount();++Node)
    {
        const float Px=514.f+48.f*Node/FMath::Max(1,Sim.JobCount()-1);
        const float Py=Node%2 ? 624.f : 645.f;
        if(Node) Stroke(Px-48.f/FMath::Max(1,Sim.JobCount()-1),1269.f-Py,Px,Py,
            Node<=Approvals ? Signal : Swatch(0x829ABB),2.5f);
        Round(Px-5,Py-5,10,10,5,Node<Approvals ? Signal : Node==Approvals ? White : Swatch(0x829ABB));
    }
    Text(TEXT("Roadmap"),539.2f,684.5f,20,Graphite.CopyWithNewOpacity(.88f),.5f,true,151);
    Text(TEXT("Roadmap"),538,683,20,White,.5f,true,151);
    if((Click && JourneyHot) || DeskPress46(EKeys::P))
    {
        OpenPage(4);
        bCashStatement=false;
        VisualStudy=4;
        return;
    }
    const bool StudioHot=Over(288,584,154,136);
    if (StudioHot) Round(288,584,154,136,6,Graphite.CopyWithNewOpacity(.44f));
    Round(329,598,72,72,14,Swatch(0x22292D));
    for (int32 IconBand=0;IconBand<3;++IconBand)
        Stroke(343+12*IconBand,649,362+12*IconBand,619,IconBand==1?White:Swatch(StripeColors[Sim.Brand().Stripe[Sim.Tier()]]),7);
    Text(TEXT("Studio"),366.2f,684.5f,22,Graphite.CopyWithNewOpacity(.88f),.5f,true);
    Text(TEXT("Studio"),365,683,22,White,.5f,true);
    if ((Click && StudioHot) || DeskPress46(EKeys::I))
    {
        BrandDraft=Sim.Brand(); BrandError.Reset(); BrandField=0;
        const auto& Style=Sim.Foundry();
        const int NextLook=Stage>=EDispatch::Packed && Sim.JobIndex()+1<Sim.JobCount() ? Style.PendingLook : -1;
        LogoDraft=NextLook<0 ? Style.Logo : NextLook%3;
        CaseDraft=NextLook<0 ? Style.CaseFinish : (NextLook/3)%3;
        BoxDraft=NextLook<0 ? Style.BoxStyle : NextLook/9;
        FinishFocus=0;
        FMemory::Memcpy(CatNameDraft,Neighborhood.Bond().Name.data(),sizeof(CatNameDraft));
        if (Stage>=EDispatch::Packed && Sim.JobIndex()+1<Sim.JobCount())
        {
            // Keep the next model on the editor's scratch copy only. The
            // original identity still belongs to the packed card.
            const int Slot=Sim.Tier();
            if (PendingModel[0])
            {
                FMemory::Memcpy(BrandDraft.Models[Slot],PendingModel,sizeof(PendingModel));
                BrandDraft.Stripe[Slot]=PendingFinish;
            }
            else
            {
                // Nora's successor opens the retail family at tier zero.
                const bool NewFamily=Slot+1==Sim.FamilySize();
                const Vectra::FProductIdentity RetailDefaults;
                const auto& Initial=NewFamily ? RetailDefaults : Sim.Brand();
                const int NextSlot=NewFamily ? 0 : Slot+1;
                FMemory::Memcpy(BrandDraft.Models[Slot],Initial.Models[NextSlot],sizeof(PendingModel));
                BrandDraft.Stripe[Slot]=Initial.Stripe[NextSlot];
            }
            BrandField=1;
        }
        bBrandSelect=true; bBrandView=true; bCalendar=false;
        AllowClickAt=Clock+.16; Cue(Vectra::UiOpen); return;
    }
    }
    if (bGuided36 || Setup46 || Invite46 || !OrderNotice.IsEmpty())
    {
        // Stay below the window-close target and above all checkout actions.
        const bool Hot=Over(1034,108,450,100);
        Round(1033,107,452,102,8.5f,Hot ? Signal.CopyWithNewOpacity(.85f) : Rule.CopyWithNewOpacity(.95f));
        Round(1034,108,450,100,8,Hot?Raised:Graphite.CopyWithNewOpacity(.96f));
        Round(1041,122,3,72,1.5f,CanBook ? Amber : Signal);
        Icon(GoalPage46,1055,136,44);
        Text(bGuided36 || Invite46 ? Goal46 : FString(AppNames[GoalPage46]),1119,127,22,CanBook ? Amber : White,0,true,316);
        Text(!bGuided36 && Setup46 && !Invite46 ? Name46 : Detail46,1119,161,20,BodyText,0,false,316);
        Stroke(1450,151,1457,158,Hot?White:MutedUI);
        Stroke(1457,158,1450,165,Hot?White:MutedUI);
        if (Hot && Click) { OpenGoal46(); return; }
    }
}
else
{
    Box(80,45,1440,749,Panel);
    Box(80,45,1440,64,Graphite);
    const bool PantryPage=Page==2 && bHouseholdShop;
    Icon(AfterHoursOpen ? 9 : PantryPage ? 11 : Page==9 ? 10 : Page,107,60,34);
    Text(AfterHoursOpen ? TEXT("After Hours") : PantryPage ? TEXT("Cecil Pantry") : AppNames[Page],156,65,23,White,0,true,165);
    if (Page==2)
    {
#include "BrowserTabs.inl"
    }
    else Text(MakerName,335,67,19,MutedUI,0,false,185);
    Text(TEXT("Cash"),1228,67,19,MutedUI);
    Readout(Money(Sim.Cash()),1365,64,24,White,1);
    const bool CloseHot=Over(1398,54,106,46);
    Round(1397,53,108,48,5.5f,CloseHot ? Signal.CopyWithNewOpacity(.75f) : Rule.CopyWithNewOpacity(.85f));
    Round(1398,54,106,46,5,CloseHot ? Raised : SurfaceUI);
    Text(TEXT("Close"),1411,67,19,CloseHot?White:MutedUI);
    Stroke(1470,70,1484,84,White); Stroke(1470,84,1484,70,White);
    if (CloseHot && Click) { OpenPage(0); return; }
}

Box(80,794,1440,61,Graphite);
Box(80,794,1440,1,Hairline);
for(int32 I=0;I<=4;++I)
{
    const float X=160.f+I*153.f;
    const bool Hot=Over(X-73,799,146,51);
    if (Hot || Page==I) Round(X-73,799,146,51,4,Hot?Raised:SurfaceUI);
    if (I==0)
    {
        for (int J=0;J<3;++J) Stroke(X-59+J*8,833,X-49+J*8,816,J==1?White:Signal,5);
    }
    else Icon(I,X-58,810,28);
    if (I==1 && Unread) { Round(X-38,806,12,12,6,Graphite); Round(X-36,808,8,8,4,WarnAmber); }
    Text(AppNames[I],X-17,814,20,Page==I||Hot?White:MutedUI,0,Page==I,87);
    if (Page==I) Box(X-32,848,64,2,Signal);
    if (Hot && Click) { OpenPage(I); return; }
}
// The unbooked parcel stays visible on the desktop, even with the calendar open.
// In Orders the booking button itself owns the action.
if (bGuided36 && !Purchased && (Page==1 || Page==8))
{
    const bool InLetter46=Page==1 && bMailOpen && InboxRow==0;
    const bool InWorkshop46=Page==8 && Setup46;
    const bool ReadFirst46=!InWorkshop46 && !InLetter46 && !(ReadMail&1);
    const int32 Link46=ReadFirst46 ? 1 : Setup46 ? 8 : 2;
    const FString Hint46=ReadFirst46 ? TEXT("Open ")+DeskRecipient+TEXT("'s request") :
        InWorkshop46 ? Detail46 : InLetter46 ? FString(Setup46 ? TEXT("Enter   Open Workshop") : TEXT("Enter   Browse parts")) :
        Setup46 ? FString(TEXT("Open Workshop")) : FString(TEXT("Open Browser for parts"));
    const bool HintHot46=!InWorkshop46 && Over(886,802,452,45);
    Round(886,802,452,45,5,HintHot46 ? Raised : SurfaceUI);
    Box(886,809,3,31,Signal);
    Text(TEXT("NEXT"),901,816,16,Signal,0,true,52);
    Text(Hint46,967,814,19,White,0,false,333);
    if (!InWorkshop46)
    {
        Stroke(1313,819,1319,825,MutedUI);
        Stroke(1319,825,1313,831,MutedUI);
    }
    if (HintHot46 && Click)
    {
        OpenPage(Link46);
        if(Link46==1) { InboxRow=0; bMailOpen=true; ReadMail|=CustomerBit; }
        return;
    }
}
else if (Page!=3 && (Page!=0 || CanBook) && !OrderNotice.IsEmpty())
{
    const bool Hot=Over(895,802,443,45);
    if (Hot) Round(895,802,443,45,4,Raised);
    Icon(HasReply && !HasOffers ? 1 : 3,908,811,26);
    Text(OrderNotice,948,814,20,CanBook ? Amber : Hot ? White : BodyText,0,true,351);
    Stroke(1313,819,1319,825,MutedUI);
    Stroke(1319,825,1313,831,MutedUI);
    if (Hot && Click)
    {
        OpenPage(HasReply && !HasOffers?1:3);
        if (HasReply && !HasOffers) { InboxRow=0; bMailOpen=true; ReadMail|=CustomerBit; }
        return;
    }
}
const bool ClockHot=Page==0 && Over(1352,798,153,53);
if (Page==0)
{
    // Leave this space to the parcel reminder until collection is booked.
    if (!CanBook) Text(FString::Printf(TEXT("Cherry Hill    /    %d\u00B0F"),DeskTime.TemperatureF()),
        1327,814,19,MutedUI,1,false,282);
    if (ClockHot && Click) { bCalendar=!bCalendar; Cue(bCalendar ? Vectra::UiOpen : Vectra::UiBack); }
    if (ClockHot || bCalendar) Round(1352,798,153,53,4,Raised);
    const float TiltY=bCalendar ? 3.5f : -3.5f;
    Stroke(1368,824-TiltY,1374,824+TiltY,MutedUI);
    Stroke(1374,824+TiltY,1380,824-TiltY,MutedUI);
}
Readout(DeskTime.ClockText(),1485,803,19,White,1);
Text(DeskTime.CalendarDate(),1485,827,17,MutedUI,1,false,136);
if (!AfterHoursOpen && DeskPress46(EKeys::Home)) { OpenPage(0); return; }
if (!AfterHoursOpen && (DeskPress46(EKeys::Left) || DeskPress46(EKeys::Right)))
{
    OpenPage(Page==0 ? (DeskPress46(EKeys::Right)?1:4) : 1+(Page-1+(DeskPress46(EKeys::Right)?1:3))%4);
    return;
}
if (Page==0 && bCalendar)
{
    // The forecast occupies the open space between the shortcuts and the
    // calendar. It never owns an advance button or changes simulation time.
    Round(641,217,370,548,4,Hairline);
    Round(642,218,368,546,3,Graphite);
    Text(TEXT("Cecil Weather"),666,239,26,White,0,true,316);
    Text(TEXT("Cherry Hill   /   Next 6 hours"),667,280,18,MutedUI,0,false,319);
    for(int32 ForecastIndex=0; ForecastIndex<=6; ++ForecastIndex)
    {
        const auto Prediction=Vectra::LocalNews::Outlook(DeskTime,ForecastIndex);
        const float RowY=322.f+52.f*ForecastIndex;
        const bool Wet=Prediction.Rain>.05f || Prediction.Snow>.05f;
        const FLinearColor Hue=Wet ? Sky : ForecastIndex ? BodyText : Signal;
        Box(666,RowY-5,318,1,Hairline);
        if(Wet) Box(655,RowY+4,3,25,Sky);
        Text(ForecastIndex ? Prediction.ClockText() : FString(TEXT("Now")),668,RowY+7,20,Hue,0,true,89);
        Text(Vectra::LocalNews::Conditions(Prediction),765,RowY+7,19,Hue,0,false,126);
        Readout(FString::Printf(TEXT("%d F"),Prediction.TemperatureF()),982,RowY+7,20,White,1);
    }
    Box(666,686,318,1,Hairline);
    Text(Vectra::LocalNews::SkyGuide(DeskTime),666,699,17,White,0,true,319);
    const bool WaitOffered=DeskTime.Hour>=5. && DeskTime.Hour<21.;
    const bool WaitHot=WaitOffered && Over(660,723,327,36);
    if(WaitOffered)
    {
        Round(660,723,327,36,3,WaitHot ? HoverLime : SurfaceUI);
        Text(TEXT("Wait until 21:00 for telescope"),823,730,17,WaitHot ? Graphite : White,.5f,true,311);
    }
    else Text(TEXT("Balcony telescope open until 05:00"),666,731,16,MutedUI,0,false,319);
    // Four weeks per season. Company age continues across years.
    const FLinearColor DateWell=Graphite, Forecast=SurfaceUI;
    Round(1021,218,470,555,4,FLinearColor(0,0,0,.17f));
    Round(1026,217,460,548,4,Hairline);
    Round(1027,218,458,546,3,DateWell);
    Text(DeskTime.CalendarDate(),1056,229,32,White,0,true,254);
    Readout(DeskTime.ClockText(),1454,230,30,White,1);
    Text(TEXT("Week ")+Digits(DeskTime.SeasonWeek())+TEXT(" of ")+Digits(Vectra::WeeksPerSeason),
        1057,268,19,MutedUI);
    Text(TEXT("Company day ")+Digits(DeskTime.Day),1454,268,19,MutedUI,1,false,233);
    for (int32 I=0; I<Vectra::DaysPerSeason; ++I)
    {
        const float X=1056.f+58.f*(I%Vectra::DaysPerWeek);
        const float Y=298.f+40.f*(I/Vectra::DaysPerWeek);
        const bool Current=I+1==DeskTime.SeasonDay();
        Round(X,Y,50,34,3,Current ? Signal : Forecast);
        Text(Digits(I+1),X+25,Y+6,21,Current ? DateWell : MutedUI,.5f,Current);
    }
    Round(1056,469,398,106,4,Forecast);
    const bool Rainy=DeskTime.Rain>.05f;
    const bool Snowy=DeskTime.Snow>.05f;
    const bool Cloudy=DeskTime.Overcast>.4f;
    const bool Night=DeskTime.Hour<6. || DeskTime.Hour>=19.;
    if (Snowy)
    {
        for (int32 I=0;I<6;++I)
        {
            const float X=FMath::Cos(I*PI/3), Y=FMath::Sin(I*PI/3);
            Stroke(1110,522,1110+X*28,522+Y*28,White,2.5f);
            for (float Side : {-1.f,1.f})
                Stroke(1110+X*16,522+Y*16,1110+X*23-Y*7*Side,522+Y*23+X*7*Side,White,2.5f);
        }
    }
    else if (Rainy || Cloudy)
    {
        const auto CloudColor=Rainy ? Sky : MutedUI;
        Round(1082,506,56,21,10,CloudColor);
        Round(1094,492,29,30,14,CloudColor);
        if (Rainy)
            for (int32 I=0; I<3; ++I)
                Stroke(1097+15*I,534,1093+15*I,545,Sky,3);
    }
    else if (Night)
    {
        Round(1086,500,44,44,22,White);
        Round(1098,494,39,39,19,Forecast);
        Box(1133,511,4,4,Sky);
    }
    else
    {
        Round(1095,507,30,30,15,Amber);
        for (int32 I=0; I<8; ++I)
        {
            const float X=FMath::Cos(I*PI/4), Y=FMath::Sin(I*PI/4);
            Stroke(1110+X*21,522+Y*21,1110+X*28,522+Y*28,Amber,3);
        }
    }
    Text(TEXT("Cherry Hill near Elkton, MD"),1161,487,20,MutedUI,0,false,270);
    Text(Snowy ? TEXT("Snow") : Rainy ? TEXT("Rain") : Cloudy ? TEXT("Cloudy") : DeskTime.Heat>.1f ? TEXT("Hot") : Night ? TEXT("Clear night") : TEXT("Clear"),
        1161,523,24,White,0,true);
    Text(FString::Printf(TEXT("%d\u00B0F"),DeskTime.TemperatureF()),1431,518,30,White,1,true,105);
    Text(TEXT("Advance time"),1056,603,25,White,0,true);
    Text(TEXT("Tests and deliveries keep running."),1057,640,20,MutedUI);
    const auto AdvanceButton=[&](float X,const TCHAR* Label)
    {
        const bool Hot=Over(X,685,192,52);
        Round(X,685,192,52,4,Hot ? HoverLime : Forecast);
        Text(Label,X+96,699,22,Hot ? Graphite : White,.5f,true,174);
        return Hot && Click;
    };
    const bool HourPressed=AdvanceButton(1056,TEXT("Advance 1 hour"));
    const bool DayPressed=AdvanceButton(1262,TEXT("Next morning"));
    if (HourPressed || DayPressed || (WaitHot && Click))
    {
        bAdvanceHour=HourPressed;
        bAdvanceDay=DayPressed;
        bWaitForDusk=WaitHot && Click;
        AllowClickAt=Clock+.45;
        Cue(Vectra::UiConfirm);
    }
    else if (Click && !ClockHot && !Over(641,217,845,548)) bCalendar=false;
}
if (!Page) return;
