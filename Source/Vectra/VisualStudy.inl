// A signed study index selects the finished or baseline frame. These are
// company samples, independent of how the player renders the apartment.
const int32 StudyLimit=FMath::Min(3,ResearchTier+1);
const TCHAR* ResearchNames[]={TEXT("SURFACE DETAIL"),TEXT("SOFT SHADOWS"),TEXT("REFLECTIONS")};
const FKey StudyKeys[]={EKeys::One,EKeys::Two,EKeys::Three};
ResearchUI.Rect(80,109,1440,685,StudioInk);
ResearchUI.Type(TEXT("GRAPHICS RESEARCH"),122,151,29,StudioWhite,700);
ResearchUI.Type(Graphics.bEvolution ? TEXT("EVOLUTION") : TEXT("FULL FIDELITY"),1472,151,21,StudioMuted,600,1);
const bool PathHotkey=Over(664,121,285,52);
bool OnPath=FMath::Abs(VisualStudy)>3;
ResearchUI.Chip(664,121,285,52,PathHotkey || OnPath ? StudioLime : StudioPanel);
ResearchUI.Type(OnPath ? TEXT("P   BACK TO STUDY") : TEXT("P   COMPANY PATH"),806,147,20,
    PathHotkey || OnPath ? StudioInk : StudioWhite,600,.5f);
if(Pressed(EKeys::P) || (Click && PathHotkey))
{
    VisualStudy+= (VisualStudy>0 ? 1 : -1)*(OnPath ? -3 : 3);
    OnPath=!OnPath;
    Cue(Vectra::UiNavigate);
}
int32 ResearchFocus=FMath::Clamp(FMath::Abs(VisualStudy)-(OnPath ? 3 : 0),1,StudyLimit);
if (Pressed(EKeys::Down)) ResearchFocus=ResearchFocus%StudyLimit+1;
if (Pressed(EKeys::Up)) ResearchFocus=(ResearchFocus+StudyLimit-2)%StudyLimit+1;
for(int K=0;K<StudyLimit;++K)
    if (Pressed(StudyKeys[K]) || (Click && Over(116+K*458,186,446,56))) ResearchFocus=K+1;
if (OnPath && !Pressed(EKeys::Down) && !Pressed(EKeys::Up))
{
    bool LeavePath=false;
    for(int K=0;K<StudyLimit;++K)
        LeavePath|=Pressed(StudyKeys[K]) || (Click && Over(116+K*458,186,446,56));
    if(!LeavePath) ResearchFocus=0;
}
if (ResearchFocus && ResearchFocus!=FMath::Abs(VisualStudy)) { VisualStudy=ResearchFocus; Cue(Vectra::UiNavigate); }
for(int K=0;K<3;++K)
{
    const float X=116+K*458;
    const bool Selected=K+1==ResearchFocus, Enabled=K<StudyLimit;
    const bool Hover=Enabled && Over(X,186,446,56);
    ResearchUI.Rect(X,186,446,56,Hover ? StudioRule : StudioPanel);
    if (Selected) ResearchUI.Rect(X,239,446,3,StudioLime);
    ResearchUI.Type(Digits(K+1)+TEXT("  ")+ResearchNames[K],X+17,213,22,
        Selected ? StudioLime : Enabled ? StudioWhite : StudioMuted);
    ResearchUI.Type(K<ResearchTier ? TEXT("PROVEN") : Enabled ? TEXT("PREVIEW") : TEXT("LOCKED"),
        X+426,213,17,K<ResearchTier ? StudioLime : StudioMuted,600,1);
}
if(!ResearchFocus)
{
#include "CompanyPath.inl"
}
const bool PhotoHot=Over(116,264,870,412);
const bool CompareHot=Over(116,698,344,56);
if (Pressed(EKeys::SpaceBar) || (Click && (PhotoHot || CompareHot)))
{
    VisualStudy=-VisualStudy;
    Cue(Vectra::UiCompare);
}
const bool ShowAdvance=VisualStudy>0;
const int32 RenderStage=ResearchFocus-(ShowAdvance ? 0 : 1);

// Original optical test scene. The same light, camera and two machined
// samples are used for every pass. Cache geometry on change, never a canvas.
struct FOpticalStudy
{
    TArray<FCanvasUVTri> Faces;
    float X0=0,Y0=0,Zoom=0;
    int Pass=-1;

    FVector2D At(float X,float Y) const { return FVector2D(X0+X*Zoom,Y0+Y*Zoom); }
    void Tri(FVector2D A,FVector2D B,FVector2D C,FLinearColor CA,FLinearColor CB,FLinearColor CC)
    {
        auto& Face=Faces.AddDefaulted_GetRef();
        Face.V0_Pos=A; Face.V1_Pos=B; Face.V2_Pos=C;
        Face.V0_UV=Face.V1_UV=Face.V2_UV=FVector2D::ZeroVector;
        Face.V0_Color=CA; Face.V1_Color=CB; Face.V2_Color=CC;
    }
    void Band(float X,float Y,float W,float H,FLinearColor A,FLinearColor B)
    {
        Tri(At(X,Y),At(X+W,Y),At(X+W,Y+H),A,A,B);
        Tri(At(X,Y),At(X+W,Y+H),At(X,Y+H),A,B,B);
    }
    void Shadow(float X,float Y,float R)
    {
        const FLinearColor Dark(0.002f,.004f,.008f,.85f);
        const auto Rim=Dark.CopyWithNewOpacity(Pass>=2 ? 0.f : .85f);
        const float Width=R*(Pass>=2 ? 1.66f : 1.19f);
        const float Depth=R*(Pass>=2 ? .30f : .14f);
        for(int I=0;I<48;++I)
        {
            const float A=I*(PI/24),B=(I+1)*(PI/24);
            Tri(At(X,Y),At(X+Width*FMath::Cos(A),Y+Depth*FMath::Sin(A)),
                At(X+Width*FMath::Cos(B),Y+Depth*FMath::Sin(B)),Dark,Rim,Rim);
        }
    }
    void Orb(float X,float Y,float R,FLinearColor Metal,bool Mirror)
    {
        // Sample a rotated hemisphere. Changing the surface normal along
        // the grooves changes both the highlight and the reflected panel.
        struct FVertex { FVector2D Pt; FLinearColor Tint; };
        constexpr int Columns=36,Rows=48;
        FVertex Prior[Columns+1]{}, Row[Columns+1]{};
        for(int I=0;I<=Rows;++I)
        {
            const float A=(float(I)/Rows-.5f)*PI;
            const float Tilt=Pass>=1 ? ((I%4)-1.5f)*.13f : 0.f;
            const float V=FMath::Sin(A), Ring=FMath::Cos(A);
            const float NY=FMath::Sin(A+Tilt), NR=FMath::Cos(A+Tilt);
            for(int J=0;J<=Columns;++J)
            {
                const float B=(float(J)/Columns-.5f)*PI;
                const float S=FMath::Sin(B), C=FMath::Cos(B);
                const float DX=.96f*Ring*S-.28f*V,DY=.28f*Ring*S+.96f*V;
                const float NX=.96f*NR*S-.28f*NY, YN=.28f*NR*S+.96f*NY, NZ=NR*C;
                const float Key=FMath::Max(0.f,-.62f*NX-.66f*YN+.43f*NZ);
                const float Highlight=FMath::Max(0.f,-.36f*NX-.38f*YN+.852f*NZ);
                const float Rim=FMath::Square(1.f-Ring*C);
                const float Window=FMath::Max(0.f,1.f-FMath::Abs(NX-.68f)*8.f)*FMath::Max(0.f,1.f-FMath::Abs(YN+.14f));
                auto Tint=Metal*(.038f+.89f*Key+.105f*FMath::Max(0.f,YN))+
                    FLinearColor(.23f,.46f,.56f)*(Rim+.92f*Window)+
                    FLinearColor(1.f,.91f,.76f)*FMath::Pow(Highlight,42.f);
                if(Pass>=1 && I%4==0) Tint*=.52f;
                const float Ripple=Mirror ? 4.f*FMath::Sin(DY*51.f) : 0.f;
                Row[J].Pt=At(X+R*DX+Ripple,Mirror ? Y+R+(1.f-DY)*R*.32f : Y+R*DY);
                Row[J].Tint=Tint.CopyWithNewOpacity(Mirror ? .48f+.22f*DY : 1.f);
                if(I && J)
                {
                    const auto &P0=Prior[J-1], &P1=Prior[J], &P2=Row[J], &P3=Row[J-1];
                    Tri(P0.Pt,P1.Pt,P2.Pt,P0.Tint,P1.Tint,P2.Tint);
                    Tri(P0.Pt,P2.Pt,P3.Pt,P0.Tint,P2.Tint,P3.Tint);
                }
            }
            for(int J=0;J<=Columns;++J) Prior[J]=Row[J];
        }
    }
    void Paint(UCanvas* Screen,float X,float Y,float Size,int StageIndex)
    {
        if(StageIndex!=Pass || X0!=X || Y0!=Y || Zoom!=Size)
        {
            Faces.Reset(14600);
            X0=X; Y0=Y; Zoom=Size; Pass=StageIndex;
            Band(0,0,870,260,Swatch(0x142530),Swatch(0x759BA4));
            for(int K=0;K<7;++K)
            {
                const auto Glow=Swatch(0xC2E9E9);
                Band(52+K*66,0,42,260,Glow.CopyWithNewOpacity(.18f),Glow.CopyWithNewOpacity(.02f));
            }
            Band(0,260,870,152,Swatch(0x43636B),Swatch(0x112534));
            const auto Copper=Swatch(0xFC9C54), Jade=Swatch(0x63D6BC);
            Shadow(412,309,148);
            Shadow(691,324,89);
            if(Pass>=3)
            {
                Orb(321,159,148,Copper,true);
                Orb(628,235,89,Jade,true);
                FRandomStream Water(42);
                for(int K=0;K<220;++K)
                {
                    const auto Wave=Swatch(0xC3EEF2).CopyWithNewOpacity(Water.FRandRange(.04f,.32f));
                    Band(Water.FRandRange(3,808),Water.FRandRange(270,409),Water.FRandRange(5,58),1.25f,Wave,Wave);
                }
            }
            Orb(321,159,148,Copper,false);
            Orb(628,235,89,Jade,false);
        }
        const auto Zero=FVector2D::ZeroVector;
        FCanvasTriangleItem Batch(Zero,Zero,Zero,FCanvasTileItem(Zero,FVector2D(1.,1.),FLinearColor::White).Texture);
        Batch.BlendMode=SE_BLEND_Translucent;
        Swap(Batch.TriangleList,Faces);
        Screen->DrawItem(Batch);
        Swap(Batch.TriangleList,Faces);
    }
};
static FOpticalStudy ResearchFrame;
ResearchFrame.Paint(Canvas,Left+116*Scale,Top+264*Scale,Scale,RenderStage);
ResearchUI.Chip(133,282,112,36,StudioInk,6);
ResearchUI.Type(ShowAdvance ? TEXT("AFTER") : TEXT("BEFORE"),189,300,21,StudioWhite,600,.5f);
ResearchUI.Chip(116,698,344,56,CompareHot || PhotoHot ? StudioWhite : StudioLime);
ResearchUI.Type(ShowAdvance ? TEXT("SPACE   SHOW BEFORE") : TEXT("SPACE   SHOW AFTER"),288,725,22,StudioInk,700,.5f);
const TCHAR* InspectText[]={TEXT("Watch the light catch the copper grooves."),
    TEXT("Compare the shadow edges on the water."),TEXT("Follow the reflected color across the ripples.")};
ResearchUI.Body(InspectText[ResearchFocus-1],486,725,23,StudioBody,0,493);

const int32 DeliveryJob=ResearchFocus==3 ? Sim.JobCount()-1 : ResearchFocus-1;
const auto& StudyBoard=Sim.JobBoard(DeliveryJob);
const bool Proven=ResearchFocus<=ResearchTier;
ResearchUI.Rect(1010,264,468,490,StudioPanel);
ResearchUI.Type(Proven ? TEXT("RESEARCH COMPLETE") : TEXT("RESEARCH PREVIEW"),1040,300,20,StudioLime);
ResearchUI.Type((Proven ? TEXT("Delivered ") : TEXT("Deliver "))+GB(Sim.Capacity(DeliveryJob))+
    TEXT(" to ")+(Sim.Foundry().Cards[DeliveryJob].Buyer==1 ? TEXT("Jae") : Sim.Foundry().Cards[DeliveryJob].Buyer==2 ? TEXT("Sam") : StudyBoard.MemoryGB==4 ? TEXT("Eli") : StudyBoard.MemoryGB==8 ? TEXT("Nora") : TEXT("Northline")),
    1040,343,27,StudioWhite,700,0,407);
const TCHAR* Techniques[]={TEXT("Fine grooves break up a smooth highlight."),
    TEXT("A broad light softens the edge of a shadow."),TEXT("Waves shift the image of each object.")};
ResearchUI.Body(Techniques[ResearchFocus-1],1040,383,22,StudioBody,0,408);
ResearchUI.Body(Graphics.bEvolution ? TEXT("Deliveries improve your surroundings.") :
    TEXT("Your full visual settings apply from day one."),1040,416,21,StudioMuted,0,408);
ResearchUI.Rect(1040,452,408,1,StudioRule);
ResearchUI.Type(Proven ? TEXT("EARNED") : TEXT("UNLOCKS"),1040,480,20,Proven ? StudioLime : StudioMuted);
if(ResearchFocus<3)
{
    const auto& NewBoard=Sim.JobBoard(DeliveryJob+1);
    ResearchUI.Type((NewBoard.MemoryGB==8 ? TEXT("Nora   /   ") : TEXT("Northline   /   "))+GB(NewBoard.MemoryGB),
        1040,518,27,StudioWhite,700);
    ResearchUI.Body(Money(FTerms::UnitPrice(NewBoard.Score))+TEXT(" at pickup   /   ")+Money(NewBoard.CostUSD)+
        TEXT(" parts   /   ")+Money(FTerms::Profit(NewBoard))+TEXT(" net"),1040,555,21,StudioBody,0,408);
}
else
{
    ResearchUI.Type(TEXT("Partner production"),1040,518,27,StudioWhite,700);
    ResearchUI.Body(TEXT("One slot for Cedar or Drift orders."),1040,555,21,StudioBody,0,408);
}
// Previewing reflections must not send a founder past the 16 and 24 GB
// orders. Keep the live job independent of the selected research sample.
const bool StudyOffer=Sim.CanBeginNextOrder();
const int32 StudyJob=Sim.JobIndex()+(StudyOffer ? 1 : 0);
const auto StudyRequest=[&](int32 Job)->FString
{
    const int32 Size=Sim.JobBoard(Job).MemoryGB;
    return FString(Sim.Foundry().Cards[Job].Buyer==1 ? TEXT("Jae") : Sim.Foundry().Cards[Job].Buyer==2 ? TEXT("Sam") : Size==4 ? TEXT("Eli") : Size==8 ? TEXT("Nora") : TEXT("Maya"))+TEXT(" ")+GB(Sim.Capacity(Job));
};
ResearchUI.Rect(1040,579,408,1,StudioRule);
if (HasOffers)
{
    const auto& Contracts=Sim.Pairs();
    ResearchUI.Body(Contracts.Completed()>=Contracts.MaxOrders ? TEXT("All pair contracts complete") :
        Contracts.Active==INDEX_NONE ? TEXT("Choose a buyer for the next pair.") :
        Contracts.Ready(Sim.ElapsedSeconds()) ? TEXT("Your pair is ready for pickup.") :
        TEXT("Your partner is building the current pair."),1040,615,21,StudioWhite,0,408);
}
else
{
    const FString Coming=StudyJob+1<Sim.JobCount() ? StudyRequest(StudyJob+1) : FString(TEXT("Pairs"));
    ResearchUI.Body((StudyOffer ? TEXT("Offer   ") : TEXT("Now   "))+StudyRequest(StudyJob)+
        TEXT("    /    Next   ")+Coming,1040,615,21,StudioWhite,0,408);
}
const bool StudyMail=!HasOffers && (!Purchased || HasReply);
const bool StudyLink=Over(1040,652,408,62);
ResearchUI.Field(1040,652,408,62,StudyLink ? StudioLime : StudioRule,StudioInk,StudyLink);
ResearchUI.Type(HasOffers ? TEXT("ENTER   PAIR CONTRACTS") : StudyOffer ? TEXT("ENTER   REVIEW NEW OFFER") :
    StudyMail ? TEXT("ENTER   OPEN CURRENT REQUEST") : TEXT("ENTER   OPEN CURRENT ORDER"),
    1064,683,21,StudioWhite,600,0,324);
ResearchUI.Arrow(1415,683,StudioLime,9);
if((Click && StudyLink) || Pressed(EKeys::Enter))
{
    OpenPage(StudyMail ? 1 : 3);
    if(StudyMail) { InboxRow=0; bMailOpen=true; ReadMail|=CustomerBit; }
    if(HasOffers) bPairView=true;
    VisualStudy=0;
    AllowClickAt=Clock+.52;
}
