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
       Film39.ThermalPasteCoverage>.005f && Film39.ThermalPasteCoverage<.9999f &&
       PasteMask[Design].Num()==PasteCanvasRes*PasteCanvasRes)
    {
        // Include the real perimeter and all four corners. Sampling only
        // centres left a dry edge invisible when the meter rounded to 99%.
        for(int32 Row40=0;Row40<=9;++Row40)
        for(int32 Col40=0;Col40<=9;++Col40)
        {
            const int32 V=46+Row40*163/9,U=46+Col40*163/9;
            if(PasteMask[Design][V*PasteCanvasRes+U]>=48) continue;
            const auto Dry39=FilmPoint(FVector2D(U+.5,V+.5)/double(PasteCanvasRes));
            Round(Dry39.X-1.85,Dry39.Y-1.85,3.7f,3.7f,1.85f,WarnAmber.CopyWithNewOpacity(.88f));
        }
    }
}
