// Film coordinates match the live mask. Display the deposited mix separately
// from the two selectors, which control only the next stroke.
if(DieCovPct>0)
{
    const int32 Silver=FMath::RoundToInt(FMath::Clamp(Def.AppliedMetalFraction,0.f,1.f)*100.f);
    const FString Mix=Silver==100 ? TEXT("LIQUID METAL") : Silver==0 ? TEXT("PASTE") :
        FString::Printf(TEXT("%d%% METAL   %d%% PASTE"),Silver,100-Silver);
    MicroLabel(Mix,1522,WY+46,GlassMicro,1.f,11.f);
}
for(double Sign:{-1.,1.})
{
    for(bool Vertical:{true,false})
    {
        const auto Mark=[&](double U,double V)
        {
            return FilmPoint(Vertical ? FVector2D(.5+Sign*V,.5+U) : FVector2D(.5+U,.5+Sign*V));
        };
        const auto Edge=[&](double Extent,double Offset,FLinearColor Tint,float Width)
        {
            const auto A=Mark(-Extent,Offset),B=Mark(Extent,Offset);
            StrokeBench(A.X,A.Y,B.X,B.Y,Tint,Width);
        };
        if(Def.bBarrierTapeApplied)
        {
            const float TapeWidth=float((Mark(0.,.454)-Mark(0.,.349)).Size());
            Edge(.445,.4015,FLinearColor(.69f,.36f,.036f,.51f),TapeWidth);
            Edge(.446,.435,FLinearColor(.96f,.65f,.13f,.62f),1.3f);
        }
        Edge(.321,.321,Signal.CopyWithNewOpacity(.33f),1.1f);
    }
}
if((Def.bLiquidMetalShort || (Def.bBarrierTapeApplied && Def.bThermalPasteApplied)) &&
    PasteMask[Design].Num()==PasteCanvasRes*PasteCanvasRes && PasteKindMask[Design].Num()==PasteMask[Design].Num())
{
    const uint8* Deposit=PasteMask[Design].GetData();
    const uint8* FilmKinds=PasteKindMask[Design].GetData();
    int32 Thickest=63,Site=INDEX_NONE;
    // Search the collar only. Prefer the thickest drop, avoid pointing between
    // two separate spills, and follow the next remaining drop while swabbing.
    for(int32 Row=0;Row<PasteCanvasRes && Thickest<245;++Row)
    {
        const bool Outer=Row<40 || Row>215;
        for(int32 Col=0;Col<PasteCanvasRes;++Col)
        {
            if(!Outer && Col==40) Col=216;
            const int32 At=Row*PasteCanvasRes+Col;
            if(Deposit[At]>Thickest && FilmKinds[At]==2)
            {
                Site=At;
                Thickest=Deposit[At];
            }
        }
    }
    if(Site!=INDEX_NONE)
    {
        SpillUV=FVector2D(Site%PasteCanvasRes,Site/PasteCanvasRes)/double(PasteCanvasRes);
        HasSpillSite=true;
        const FVector2D P=FilmPoint(SpillUV);
        const FVector2D Outward=(P-FilmPoint(FVector2D(.5,.5))).GetSafeNormal();
        const FVector2D Lateral(-Outward.Y,Outward.X);
        const FLinearColor Accent=Def.bLiquidMetalShort ? FaultRed : WarnAmber;
        const FVector2D Tip=P+Outward*5.;
        for(double Side:{-1.,1.})
        {
            const FVector2D Back=Tip+Outward*8.+Lateral*(Side*5.);
            StrokeBench(Tip.X,Tip.Y,Back.X,Back.Y,Accent,2.f);
        }
        const FVector2D Tail=Tip+Outward*21.;
        StrokeBench(Tip.X,Tip.Y,Tail.X,Tail.Y,Accent,2.f);
        if(!Def.bLiquidMetalShort) MicroLabel(TEXT("TAPED SPILL"),1522,WY+12,Accent,1.f,11.5f);
    }
}
