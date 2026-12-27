// Keep repair marks on the actual pad, including after a large miss. A
// player can lift it from either thermal task without undoing other banks.
if(HandsOn && !GuestMat() && Step>0 && (!bToolHeld || (Step==2 && !ToolDown && !bBenchKeyTool)))
{
    for(int32 Bank39=0;Bank39<ChipCount;++Bank39)
    {
        if(!PlacedPads[Design].Has(Bank39)) continue;
        const FVector2D Offset39=PlacedPadOffset[Design][Bank39];
        const auto Mark39=OnGlass(MemoryPad(Bank39)+FVector(Offset39.X,Offset39.Y,-1.31));
        const bool Weak39=PlacedPadOverhang[Design][Bank39] || PlacedPadCov[Design][Bank39]<95.f;
        const bool Hover39=Over(Mark39.X-15,Mark39.Y-15,30,30);
        if(!Weak39 && !Hover39) continue;
        const auto PadTint39=Weak39 ? WarnAmber : Signal;
        if(Hover39)
        {
            Round(Mark39.X-70,Mark39.Y+18,140,23,5,GlassBase);
            Readout(FString::Printf(TEXT("M%02d   %d%%   LIFT"),Bank39+1,FMath::FloorToInt(PlacedPadCov[Design][Bank39])),
                Mark39.X,Mark39.Y+23,13,PadTint39,.5f);
        }
        else
        {
            Round(Mark39.X-16,Mark39.Y-9,32,18,4,GlassBase);
            Readout(FString::Printf(TEXT("M%02d"),Bank39+1),Mark39.X,Mark39.Y-6,11,PadTint39,.5f);
        }
    }
    // Sample the same active region and deposit threshold as RecomputePasteStats.
    // Only mark dry spots between strokes. Exposed liquid metal gets priority.
    const auto& Film39=AssemblyDefects[Design];
    if(Step==2 && !ToolDown && !bAlcoholEraser && !Film39.bLiquidMetalShort &&
       Film39.ThermalPasteCoverage>.08f && Film39.ThermalPasteCoverage<.90f &&
       PasteMask[Design].Num()==PasteCanvasRes*PasteCanvasRes)
    {
        for(int32 V=54;V<=201;V+=21)
        for(int32 U=54;U<=201;U+=21)
        {
            if(PasteMask[Design][V*PasteCanvasRes+U]>=48) continue;
            const auto Dry39=FilmPoint(FVector2D(U+.5,V+.5)/double(PasteCanvasRes));
            Round(Dry39.X-1.65,Dry39.Y-1.65,3.3f,3.3f,1.65f,WarnAmber.CopyWithNewOpacity(.82f));
        }
    }
}
