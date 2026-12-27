// The draft never touches the save until explicitly applied.
const int Edition=Sim.Tier();
const bool PackedEdition=Stage>=EDispatch::Packed;
const bool FutureEdit=PackedEdition && Sim.JobIndex()+1<Sim.JobCount();
const bool Locked=PackedEdition && !FutureEdit;
const bool HasCat=Neighborhood.Bond().Trust==Vectra::Tabby::ETrust::Adopted;
const int BrandJob=Sim.JobIndex()+(FutureEdit ? 1 : 0);
const auto& BrandBoard=Sim.JobBoard(BrandJob);
const auto& ProductLine=Sim.Foundry();
const int RotorCount=ProductLine.Fans(BrandJob);
const int PrintSeries=FutureEdit ? BrandJob+1 : ProductLine.Generation;
const FString SeriesCode=FString::Printf(TEXT("G%02d"),PrintSeries);
const auto FieldY=[HasCat](int Which){return HasCat ? 176.f+91.f*Which : 235.f+125.f*Which;};
const float FieldHeight=HasCat ? 53.f : 64.f;
const FString BrandPlatform=BrandBoard.PackageGB==2 ? TEXT("VX 10") : TEXT("VX 90");
const bool CancelHot=Over(120,789,172,51) || Over(1414,64,68,42);
if (CancelHot && Click)
{
    bBrandView=false;
    AllowClickAt=Clock+.16;
    Cue(Vectra::UiBack);
    return;
}
const auto FocusBrand=[&](int Which)
{
    BrandField=Which;
    FinishFocus=0;
    bBrandSelect=true;
    BrandError.Reset();
};
if ((Locked && BrandField==1) || (!HasCat && BrandField==2)) FocusBrand(0);
if (Click)
    for(int Which=0;Which<(HasCat ? 3 : 2);++Which)
        if(!(Which==1 && Locked) && Over(922,FieldY(Which)-35,500,FieldHeight+35))
            FocusBrand(Which);
if ((!Locked || HasCat) && Pressed(EKeys::Tab))
    FocusBrand(Locked ? 2-BrandField : (BrandField+1)%(HasCat ? 3 : 2));
const bool EditingCat=BrandField==2;
char* Entry=EditingCat ? CatNameDraft : BrandField ? BrandDraft.Models[Edition] : BrandDraft.Company;
const bool Caps=PlayerOwner->IsInputKeyDown(EKeys::LeftShift) || PlayerOwner->IsInputKeyDown(EKeys::RightShift);
const auto TypeChar=[&](char C)
{
    if (bBrandSelect) { FMemory::Memzero(Entry,21); bBrandSelect=false; }
    const int Len=int(FCStringAnsi::Strlen(Entry));
    if (C=='\b')
    {
        if (Len>0) Entry[Len-1]=0;
    }
    else if (Len<20)
    {
        if (C>='a' && C<='z' && (Caps || !Len || Entry[Len-1]==' ')) C-=32;
        if (Len || C!=' ') Entry[Len]=C;
    }
    BrandError.Reset();
};
static const FKey Letters[]={EKeys::A,EKeys::B,EKeys::C,EKeys::D,EKeys::E,EKeys::F,EKeys::G,EKeys::H,EKeys::I,EKeys::J,EKeys::K,EKeys::L,EKeys::M,EKeys::N,EKeys::O,EKeys::P,EKeys::Q,EKeys::R,EKeys::S,EKeys::T,EKeys::U,EKeys::V,EKeys::W,EKeys::X,EKeys::Y,EKeys::Z};
static const FKey Numerals[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
for(int K=0;K<26;++K) if(Pressed(Letters[K])) TypeChar(char('a'+K));
for(int K=0;K<10;++K) if(Pressed(Numerals[K]) && !(EditingCat && Caps)) TypeChar(Caps && K==7 ? '&' : char('0'+K));
if(Pressed(EKeys::BackSpace)) TypeChar('\b');
if(Pressed(EKeys::SpaceBar)) TypeChar(' ');
if(!EditingCat && Pressed(EKeys::Period)) TypeChar('.');
if(EditingCat && Pressed(EKeys::Apostrophe)) TypeChar('\'');
if(Pressed(EKeys::Hyphen)) TypeChar('-');
if (!Locked)
{
    if(!EditingCat)
    {
        if(Pressed(EKeys::Down)) FinishFocus=(FinishFocus+1)%4;
        if(Pressed(EKeys::Up)) FinishFocus=(FinishFocus+3)%4;
    }
    int PickedOption=INDEX_NONE;
    if (Click)
    {
        for (int K=0;K<6;++K)
            if (Over(922+86*K,483,68,54)) { FinishFocus=0; PickedOption=K; }
        for(int Row=0;Row<3;++Row)
            for(int K=0;K<3;++K)
                if(Over(1026+134*K,554+68*Row,126,46)) { FinishFocus=Row+1; PickedOption=K; }
    }
    const int Step=EditingCat ? 0 : Pressed(EKeys::Left) ? -1 : Pressed(EKeys::Right) ? 1 : 0;
    int& Option=FinishFocus==0 ? BrandDraft.Stripe[Edition] :
        FinishFocus==1 ? LogoDraft : FinishFocus==2 ? CaseDraft : BoxDraft;
    const int Choices=FinishFocus ? 3 : 6;
    const int Choice=PickedOption!=INDEX_NONE ? PickedOption : (Option+Step+Choices)%Choices;
    if (Option!=Choice)
    {
        Option=Choice;
        Cue(Vectra::UiAdjust);
    }
}
const bool ApplyHot=Over(1126,788,344,55);
if (Pressed(EKeys::Enter) || (ApplyHot && Click))
{
    // Validate all fields before changing the company, next job or adopted cat.
    const bool RenameCat=HasCat && FCStringAnsi::Strcmp(CatNameDraft,Neighborhood.Bond().Name.data())!=0;
    auto CurrentIdentity=FutureEdit ? Sim.Brand() : BrandDraft;
    if (FutureEdit)
        FMemory::Memcpy(CurrentIdentity.Company,BrandDraft.Company,sizeof(CurrentIdentity.Company));
    if (RenameCat && !Vectra::Tabby::FBond::GoodName(CatNameDraft))
    {
        FocusBrand(2);
        BrandError=TEXT("Cat name needs a letter and no trailing spaces.");
    }
    else if (BrandDraft.Valid() && ((RenameCat && CurrentIdentity==Sim.Brand()) || Sim.SetBrand(CurrentIdentity,Revision)) &&
        (!RenameCat || Neighborhood.RenameCat(CatNameDraft)))
    {
        // Opening a packed card seeds a proposed model. A cat-only rename
        // must not turn that preview into a pending order customization.
        bool SaveNext=FutureEdit;
        if (FutureEdit && RenameCat && !PendingModel[0])
        {
            const bool NewFamily=Edition+1==Sim.FamilySize();
            const Vectra::FProductIdentity RetailDefaults;
            const auto& Initial=NewFamily ? RetailDefaults : Sim.Brand();
            const int NextSlot=NewFamily ? 0 : Edition+1;
            SaveNext=BrandDraft.Stripe[Edition]!=Initial.Stripe[NextSlot] ||
                FCStringAnsi::Strcmp(BrandDraft.Models[Edition],Initial.Models[NextSlot])!=0;
        }
        if (SaveNext)
        {
            FMemory::Memcpy(PendingModel,BrandDraft.Models[Edition],sizeof(PendingModel));
            PendingFinish=uint8(BrandDraft.Stripe[Edition]);
        }
        const int DraftLook=LogoDraft+3*CaseDraft+9*BoxDraft;
        const int PriorLook=FutureEdit && ProductLine.PendingLook>=0 ?
            ProductLine.PendingLook : ProductLine.CurrentLook();
        if(!Locked && DraftLook!=PriorLook) Sim.SetLook(DraftLook,FutureEdit);
        UpdateBrandStripe();
        if (ActiveSlot>=0) SaveProgress(true);
        bBrandView=false;
        AllowClickAt=Clock+.2;
        if (!bMuted) Vectra::PlayStudioCue(GetWorld(),true);
        return;
    }
    else BrandError=TEXT("Use a letter or number. Remove trailing spaces.");
}

const FStudioUI U(Canvas,Left,Top,Scale);
const FString CompanyDraft(UTF8_TO_TCHAR(BrandDraft.Company));
const FString ModelDraft(UTF8_TO_TCHAR(BrandDraft.Models[Edition]));
const FString CatDraft(UTF8_TO_TCHAR(CatNameDraft));
const FString LabelSeller=Locked ? FString(UTF8_TO_TCHAR(Sim.EditionSeller(Edition))) : CompanyDraft;
const TCHAR* FinalStatus=Paid ? TEXT("SOLD") : TEXT("PACKED");
const auto BrandBar=Swatch(0x0C1214);
U.Rect(80,45,1440,810,StudioInk);
U.Rect(80,45,1440,80,BrandBar);
U.Logo(122,62,46,true);
U.Type(HasCat ? TEXT("STUDIO") : TEXT("PRODUCT IDENTITY"),189,84,31,StudioWhite,700);
U.Rect(500,67,2,35,StudioRule);
U.Type(CompanyDraft.ToUpper()+(FutureEdit ? TEXT("  /  NEXT JOB DRAFT 0") : TEXT("  /  BUILD 0"))+
    Digits(BrandJob+1),534,84,22,FutureEdit?StudioLime:StudioMuted,600,0,820);
Round(1414,64,68,42,4,CancelHot?StudioRule:StudioPanel);
U.Type(TEXT("ESC"),1448,85,21,StudioWhite,600,.5f);

for(int K=0;K<(HasCat ? 3 : 2);++K)
{
    const float Y=FieldY(K);
    const bool Selected=BrandField==K;
    const bool Fixed=K==1 && Locked;
    const FString& Label=K==2 ? CatDraft : K ? ModelDraft : CompanyDraft;
    U.Type(K==2 ? TEXT("CAT NAME") : K ? (FutureEdit ? TEXT("NEXT MODEL NAME") : TEXT("MODEL NAME")) : TEXT("COMPANY NAME"),
        922,Y-22,21,Selected?StudioLime:StudioMuted);
    U.Type(Fixed?FString(FinalStatus):Digits(Label.Len())+TEXT(" / 20"),1420,Y-22,19,StudioMuted,500,1);
    U.Field(922,Y,500,FieldHeight,Selected?StudioLime:(!Fixed && Over(922,Y,500,FieldHeight)?StudioMuted:StudioRule),
            Selected?Swatch(0x202F32):StudioPanel,Selected);
    if (Selected && bBrandSelect && !Label.IsEmpty())
    {
        const float SelectedW=float(Measure->Measure(Label,StudioFace(Scale,29,600)).X)/Scale;
        U.Rect(938,Y+FieldHeight*.5f-19,FMath::Min(468.f,SelectedW+8),38,Swatch(0x3B5141));
    }
    U.Type(Label+(Selected && !bBrandSelect?TEXT("|"):TEXT("")),942,Y+FieldHeight*.5f,29,Fixed?StudioMuted:StudioWhite,600,0,460);
}
U.Type(TEXT("ACCENT STRIPE"),922,459,21,!Locked && !FinishFocus ? StudioLime : StudioMuted);
const TCHAR* Finishes[]={TEXT("CITRON"),TEXT("GLACIER"),TEXT("COPPER"),TEXT("IRIS"),TEXT("VERMILION"),TEXT("FROST")};
const auto BrandInk=Swatch(StripeColors[BrandDraft.Stripe[Edition]]);
if (Locked)
{
    U.Rect(922,483,500,54,StudioPanel);
    U.Rect(922,483,6,54,BrandInk);
    U.Body(TEXT("This edition is locked."),944,510,20,StudioMuted,0,463);
}
for(int K=0;!Locked && K<6;++K)
{
    const float X=922+86*K;
    const bool Hot=Over(X,483,68,54);
    const bool Picked=BrandDraft.Stripe[Edition]==K;
    if (Picked || Hot) Round(X,483,68,54,5,Picked?StudioLime:StudioMuted);
    Round(X+2,485,64,50,4,StudioInk);
    Round(X+6,489,56,42,2,Swatch(StripeColors[K]));
    if (Picked)
    {
        U.Line(X+23,510,X+31,518,StudioInk,3);
        U.Line(X+31,518,X+46,502,StudioInk,3);
    }
}
U.Type(Finishes[BrandDraft.Stripe[Edition]],1420,459,19,StudioBody,500,1);

const TCHAR* StyleRows[]={TEXT("LOGO"),TEXT("CASING"),TEXT("BOX")};
const TCHAR* Styles[][3]={
    {TEXT("Sweep"),TEXT("Summit"),TEXT("Prism")},
    {TEXT("Graphite"),TEXT("Pearl"),TEXT("Marine")},
    {TEXT("Kraft"),TEXT("Carbon"),TEXT("Ivory")}};
const int Picks[]={LogoDraft,CaseDraft,BoxDraft};
for(int Row=0;Row<3;++Row)
{
    const float Y=554.f+68*Row;
    const bool Selecting=!Locked && !EditingCat && FinishFocus==Row+1;
    U.Type(StyleRows[Row],922,Y+23,20,Selecting?StudioLime:StudioMuted);
    for(int K=0;K<3;++K)
    {
        const float X=1026.f+134*K;
        const bool Hot=!Locked && Over(X,Y,126,46);
        const bool Current=Picks[Row]==K;
        U.Field(X,Y,126,46,Current ? (Locked ? StudioMuted : StudioLime) : Hot ? StudioMuted : StudioRule,
            Current ? Swatch(0x253832) : StudioPanel,Current && Selecting);
        U.Type(Styles[Row][K],X+63,Y+22,20,Current ? StudioWhite : StudioMuted,Current?700:500,.5f,116);
        if(Current) U.Rect(X+47,Y+40,32,2,Locked ? StudioMuted : StudioLime);
    }
}

// Draw the grid and tilted card in one canvas batch. The card's origin is
// midway between the two fan hubs.
TArray<FCanvasUVTri> Proof;
Proof.Reserve(3100);
const auto Facet=[&](FVector2D A,FVector2D B,FVector2D C,FLinearColor C0,FLinearColor C1,FLinearColor C2)
{
    auto& F=Proof.AddDefaulted_GetRef();
    F.V0_Pos=A; F.V1_Pos=B; F.V2_Pos=C;
    F.V0_UV=F.V1_UV=F.V2_UV=FVector2D::ZeroVector;
    F.V0_Color=C0; F.V1_Color=C1; F.V2_Color=C2;
};
const auto Plate=[&](FVector2D A,FVector2D B,FVector2D C,FVector2D D,FLinearColor Upper,FLinearColor Lower)
{
    Facet(A,B,C,Upper,Upper,Lower);
    Facet(A,C,D,Upper,Lower,Lower);
};
const auto Sheet=[&](float X,float Y){return FVector2D(Left+X*Scale,Top+Y*Scale);};
Plate(Sheet(80,125),Sheet(876,125),Sheet(876,774),Sheet(80,774),Swatch(0x253439),Swatch(0x131C1F));
for(int Y=146;Y<774;Y+=30)
{
    const auto Dot=FMath::Lerp(Swatch(0x46575A),Swatch(0x344043),(Y-146)/630.f);
    for(int X=103;X<876;X+=30) Plate(Sheet(X,Y),Sheet(X+1.5f,Y),Sheet(X+1.5f,Y+1.5f),Sheet(X,Y+1.5f),Dot,Dot);
}
const auto P=[&](float X,float Y){return Sheet(489+.9863f*X+.165f*Y,379-.165f*X+.9863f*Y);};
const auto Strip=[&](float X,float Y,float W,float H,FLinearColor C)
{
    Plate(P(X,Y),P(X+W,Y),P(X+W,Y+H),P(X,Y+H),C,C);
};
const auto Housing=[&](float X,float Y,float W,float H,FLinearColor Hi,FLinearColor Lo)
{
    Plate(P(X,Y),P(X+W-22,Y),P(X+W,Y+22),P(X,Y+22),Hi,Hi);
    Plate(P(X,Y+22),P(X+W,Y+22),P(X+W,Y+H-22),P(X,Y+H-22),Hi,Lo);
    Plate(P(X,Y+H-22),P(X+W,Y+H-22),P(X+W,Y+H),P(X+22,Y+H),Lo,Lo);
};
const auto Alloy=Swatch(0x859398), DarkSteel=Swatch(0x303D42), Recess=Swatch(0x080D10);
Housing(-297,-103,623,272,Swatch(0x111B1E),Swatch(0x0C1214));
Strip(-323,-113,30,246,Alloy);
Strip(-334,-117,35,10,Swatch(0xC5CFCD));
Strip(-325,106,8,53,Swatch(0xB1BDC0));
for(int K=0;K<3;++K) Strip(-328,-65+49*K,27,34,DarkSteel);
Strip(-267,129,413,22,Swatch(0x143830));
for(int K=0;K<58;++K) if (K!=8) Strip(-262+7*K,134,5,16,Swatch(0xDBB975));
Housing(-308,-126,617,263,Alloy,Swatch(0x556368));
Housing(-307,-128,613,258,Swatch(0xC0CCCE),Swatch(0x58686C));
const uint32 ShellLight[]={0x3B494F,0xF2F0E7,0x396689},ShellDark[]={0x182226,0xA29F94,0x0C2B47};
Housing(-305,-126,609,254,Swatch(ShellLight[CaseDraft]),Swatch(ShellDark[CaseDraft]));
const bool ThreeFans=RotorCount==3;
if(!ThreeFans)
{
    for(int K=-8;K<=8;++K) Strip(K*7,-49+FMath::Abs(K)*3,4,98-FMath::Abs(K)*6,Swatch(0x192226));
    Strip(-36,-30,72,60,Recess);
}
const float MarkY=ThreeFans ? -103.f : 0.f;
if(ThreeFans) Strip(-39,-125,78,39,Recess);
Vectra::MakerGlyphs::Logo(LogoDraft,[&](double X,double Y,double EndX,double EndY,double Width)
{
    const float Height=ThreeFans ? 30.f : 48.f;
    const auto MarkA=P(X*Height,Y*Height+MarkY),MarkB=P(EndX*Height,EndY*Height+MarkY);
    const auto D=(MarkB-MarkA).GetSafeNormal();
    const FVector2D HalfLine(-D.Y*Scale*Height*Width*.5,D.X*Scale*Height*Width*.5);
    Plate(MarkA-HalfLine,MarkB-HalfLine,MarkB+HalfLine,MarkA+HalfLine,BrandInk,BrandInk);
});
for(int Side=-1;Side<=1;Side+=2)
{
    Strip(Side<0?-274:51,-117,223,5,BrandInk);
    Plate(P(51*Side,-117),P(14*Side,-84),P(14*Side,-78),P(51*Side,-112),BrandInk,BrandInk);
    Strip(Side<0?-274:51,112,223,2,Alloy);
    Plate(P(51*Side,112),P(17*Side,86),P(17*Side,89),P(51*Side,114),Alloy,Alloy);
}
Strip(-14,-84,28,6,BrandInk);
Strip(-17,86,34,3,Alloy);
const auto Circle=[&](float X,float Y,float R,FLinearColor Tone,int Sides)
{
    FVector2D Prev=P(X+R,Y);
    for(int K=1;K<=Sides;++K)
    {
        const float A=2.f*PI*K/Sides;
        const auto Next=P(X+R*FMath::Cos(A),Y+R*FMath::Sin(A));
        Facet(P(X,Y),Prev,Next,Tone,Tone,Tone);
        Prev=Next;
    }
};
if(RotorCount==1)
{
    Strip(42,-93,226,186,Recess);
    for(int K=0;K<17;++K)
    {
        const float X=43.f+K*12.4f;
        Plate(P(X,-93),P(X+6,-93),P(X+25,93),P(X+19,93),
            Swatch(ShellLight[CaseDraft]),Swatch(ShellDark[CaseDraft]));
    }
}
const auto HubPosition=[RotorCount](int Index){return RotorCount==3 ? (Index-1)*187.f : Index*296.f-148.f;};
const float DiscScale=ThreeFans ? .738f : 1.f;
for(int HubIndex=0;HubIndex<RotorCount;++HubIndex)
{
    const float HubX=HubPosition(HubIndex);
    Circle(HubX,0,121*DiscScale,Alloy,72);
    Circle(HubX,0,120*DiscScale,Recess,72);
    for(int K=0;K<25;++K)
    {
        const float DX=9.f*(K-12);
        const float DY=FMath::Sqrt(115.f*115.f-DX*DX);
        Strip(HubX+DX*DiscScale,-DY*DiscScale,1.5f,2*DY*DiscScale,Swatch(0x263135));
    }
    const auto Radial=[&](float A,float R){return P(HubX+R*DiscScale*FMath::Cos(A),R*DiscScale*FMath::Sin(A));};
    for(int Blade=0;Blade<11;++Blade)
    {
        const float A=Blade*2.f*PI/11.f;
        const auto Root=Radial(A,32),Heel=Radial(A+.48f,36),Bend=Radial(A-.11f,80);
        const auto Tip=Radial(A+.17f,113),Edge=Radial(A+.52f,113),Fold=Radial(A+.48f,73);
        Plate(Root,Bend,Fold,Heel,Swatch(0x516065),DarkSteel);
        Plate(Bend,Tip,Edge,Fold,Swatch(0x344145),Swatch(0x243136));
        Plate(Bend,Tip,Radial(A+.18f,112),Radial(A-.09f,80),Alloy,DarkSteel);
        Plate(Tip,Edge,Radial(A+.52f,112),Radial(A+.17f,112),Alloy,DarkSteel);
    }
    Circle(HubX,0,40*DiscScale,Alloy,48);
    Circle(HubX,0,39*DiscScale,DarkSteel,48);
    Circle(HubX,0,35*DiscScale,Recess,48);
}
for (int Side : {-1,1})
{
    for(int Bolt=-1;Bolt<=1;Bolt+=2)
    {
        const float X=Side*285.f,Y=Bolt*98.f;
        Circle(X,Y,6,Alloy,16);
        Circle(X,Y,5,Recess,16);
        Strip(X-3,Y-1,6,2,Alloy);
        Strip(X-1,Y-3,2,6,Alloy);
    }
}
{
    const FVector2D Zero(0.,0.);
    const FCanvasTileItem WhiteTile(Zero,FVector2D(1.,1.),FLinearColor::White);
    FCanvasTriangleItem ProofItem(Zero,Zero,Zero,WhiteTile.Texture);
    ProofItem.BlendMode=SE_BLEND_Translucent;
    ProofItem.TriangleList=MoveTemp(Proof);
    Canvas->DrawItem(ProofItem);
}
// Use the same original processor PNG as the header. Project it with the
// card so both cap prints follow the tilt and stay independent of the finish.
if (auto* HubIcon=VectraUI::StudioLogo(true); HubIcon && HubIcon->GetResource())
{
    FCanvasTriangleItem CapPrints(P(0,0),P(1,0),P(1,1),HubIcon->GetResource());
    CapPrints.BlendMode=SE_BLEND_Translucent;
    CapPrints.TriangleList.Reset(2*RotorCount);
    for(int HubIndex=0;HubIndex<RotorCount;++HubIndex)
    {
        const float CenterX=HubPosition(HubIndex);
        const FVector2D UVs[]={{0,0},{1,0},{1,1},{0,1}};
        const auto HubPoint=[&](FVector2D UV)
        {
            return P(CenterX+float(UV.X-.5)*55.f*DiscScale,float(UV.Y-.5)*55.f*DiscScale);
        };
        for (int J=1;J<3;++J)
        {
            auto& CapFace=CapPrints.TriangleList.AddDefaulted_GetRef();
            CapFace.V0_Pos=HubPoint(UVs[0]); CapFace.V0_UV=UVs[0];
            CapFace.V1_Pos=HubPoint(UVs[J]); CapFace.V1_UV=UVs[J];
            CapFace.V2_Pos=HubPoint(UVs[J+1]); CapFace.V2_UV=UVs[J+1];
            CapFace.V0_Color=CapFace.V1_Color=CapFace.V2_Color=FLinearColor::White;
        }
    }
    Canvas->DrawItem(CapPrints);
}
for(int K=0;K<4;++K)
{
    const float X=K%2?827:130,Y=K<2?170:730;
    U.Line(X-9,Y,X+9,Y,Swatch(0x84989A));
    U.Line(X,Y-9,X,Y+9,Swatch(0x84989A));
}
U.Type(FutureEdit ? TEXT("NEXT CARD   /   DRAFT") : Locked ? FinalStatus : TEXT("CARD PREVIEW"),
    153,170,21,FutureEdit?StudioLime:StudioMuted);
U.Type(BrandPlatform+TEXT("  /  ")+GB(BrandBoard.MemoryGB)+TEXT("  /  ")+Digits(RotorCount)+
    (RotorCount==1 ? TEXT(" FAN") : TEXT(" FANS")),803,170,21,StudioMuted,600,1,364);

// The box proof uses the same dark maker panel, ink and edition sticker as
// the sealed order. Keep the courier barcode entirely separate from this art.
const uint32 PaperTone[]={0xB98861,0x253442,0xDDDCD3};
U.Rect(157,620,648,106,Swatch(0x0E1415));
Round(153,611,648,106,5,Swatch(PaperTone[BoxDraft]));
U.Rect(173,611,14,106,BrandInk);
U.Rect(767,611,14,106,BrandInk);
U.Rect(206,626,183,76,StudioInk);
U.Rect(213,634,3,60,BrandInk);
U.Rect(292,636,1,56,BrandInk);
Vectra::MakerGlyphs::Logo(LogoDraft,[&](double X,double Y,double EndX,double EndY,double Width)
{
    U.Line(255+X*53,664+Y*53,255+EndX*53,664+EndY*53,BrandInk,Width*53);
});
U.Type(SeriesCode,339,664,34,BrandInk,700,.5f,78);
U.Rect(404,626,342,76,Swatch(0xF5F3E9));
U.Type(LabelSeller.ToUpper(),416,645,21,StudioInk,600,0,314);
U.Rect(416,661,316,1,Swatch(0x89918D));
U.Type(ModelDraft.ToUpper(),416,681,25,StudioInk,700,0,228);
U.Type(GB(BrandBoard.MemoryGB),732,681,19,StudioInk,600,1,81);
U.Type(FutureEdit ? TEXT("Applies when you accept the next order") :
    FString::Printf(TEXT("GEN %02d   /   %s   /   %s"),PrintSeries,Styles[1][CaseDraft],Styles[2][BoxDraft]),
    153,742,18,StudioBody,500,0,547);
U.Type(Digits(BrandBoard.PowerWatts)+TEXT(" W"),803,742,19,StudioMuted,500,1);

U.Rect(876,125,1,649,StudioRule);
U.Rect(80,124,1440,1,StudioRule);
U.Rect(80,774,1440,81,BrandBar);
U.Rect(80,774,1440,1,StudioRule);
Round(124,798,56,34,4,CancelHot?StudioRule:StudioPanel);
U.Type(TEXT("ESC"),152,814,20,StudioLime,600,.5f);
U.Type(TEXT("CANCEL"),199,814,21,CancelHot?StudioLime:StudioBody);
if (!BrandError.IsEmpty()) U.Body(BrandError,335,814,22,WarnAmber,0,740);
else if (HasCat && (EditingCat || Locked))
{
    U.Type(TEXT("TAB"),335,814,20,StudioLime);
    U.Body(TEXT("Switch fields"),386,814,21,StudioBody);
    U.Body(EditingCat ? TEXT("Your cat's name stays off the box.") : TEXT("The original box label stays unchanged."),
        587,814,21,StudioMuted,0,510);
}
else if (Locked) U.Body(Paid ? TEXT("Sold. Renaming the company keeps the original seller on the label.") :
    TEXT("Packed. Renaming the company keeps the original label."),335,814,22,StudioMuted,0,740);
else
{
    U.Type(TEXT("TAB"),335,814,20,StudioLime);
    U.Body(TEXT("Switch fields"),386,814,21,StudioBody);
    U.Type(TEXT("UP / DOWN"),567,814,18,StudioLime);
    U.Body(TEXT("Row"),676,814,20,StudioBody);
    U.Type(TEXT("LEFT / RIGHT"),761,814,18,StudioLime);
    U.Body(TEXT("Change finish"),915,814,20,StudioBody,0,191);
}
U.Chip(1126,788,344,55,ApplyHot?StudioWhite:StudioLime,12);
U.Type(HasCat ? TEXT("APPLY") : FutureEdit ? TEXT("SAVE DRAFT") : Locked ? TEXT("SAVE NAME") : TEXT("SAVE DESIGN"),1150,814,24,StudioInk,700);
U.Type(TEXT("ENTER"),1392,814,18,StudioInk,600,1);
U.Arrow(1431,815,StudioInk,10);
