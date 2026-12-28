// Two existing footer lines. Read current work after disassembly, since
// lifting the shroud can clear the Relay fault before the joint is fixed.
{
    const auto& Damage37=AssemblyDefects[Design];
    const bool Joint37=Damage37.ColdMask || Damage37.bColdSolderJoint || Damage37.bBoardScorch;
    const FString UndoLabel37=BenchBindings.BenchLabel(EKeys::U);
    FString Service37=UndoLabel37+TEXT("  /  Unplug first. Back out the screws, then lift the shroud and cooler.");
    FString Tip37=QuickFit ? BenchBindings.BenchLabel(EKeys::F)+TEXT("  /  Quick fit available") :
        TEXT("Quick fit unlocks on the second job, whichever buyer you choose.");
    if(Fitted<2)
        Service37=NeedsStencil() ? TEXT("Move all the way between the two stops. Holding still prints nothing.") :
            ToolCaption+TEXT("   Align, then press again to fit.   /   ")+CancelCaption+TEXT("   Put down.");
    else if(Preparing && Prep[Design]==0)
        Service37=TEXT("Manual   /   Hold over each chip. Release in green. Above 250 C damages the board.");
    else if(Preparing)
        Service37=TEXT("Center each pad. Leave no bare patches on the die. Right click and hold to zoom.");
    if(NeedsStencil() || (Preparing && Prep[Design]==0 && HandsOn))
        Tip37=TEXT("Assisted sweep   /   Hold ")+ToolCaption+TEXT(" to move the tool for you.");
    if (Testing)
    {
        Service37=TEXT("Relay is running. Wait for the result before unplugging.");
        Tip37=TEXT("The test continues when you stand up.");
    }
    else if (bVrmScorched[Design])
        Tip37=TEXT("Lift the cooler to service the power stage. Refit it and test again at stock settings.");
    else if (Damage37.bLiquidMetalShort)
        Tip37=TEXT("Swab the spill around the die. Check the rim before applying fresh compound.");
    else if (BenchRepairSlot[Design] && Fitted==2 && Prep[Design]==0)
    {
        Service37=TEXT("Heat the marked joint to 215-235 \u00B0C and release. Leave the other joints alone.");
        Tip37=TEXT("Replace any lifted pad and refresh the paste before refitting the cooler.");
    }
    else if (Joint37 && (Fitted>2 || Prep[Design]>0))
    {
        if (Fitted==2) Service37=TEXT("Select ! to reheat one joint. The other joints stay intact.");
        Tip37=BenchBindings.BenchLabel(EKeys::J)+TEXT("  /  Rework all marked joints with the cooler off. Silicon wear remains.");
    }
    else if (Fitted>=2 && (Damage37.MissingVramPads || Damage37.MisalignedVramPads))
        Tip37=TEXT("Check each memory pad. Center it on the chip so the cooler can sit flat.");
    else if (Fitted>2 && !Damage37.bCoolerFilmRemoved)
        Tip37=TEXT("Check the cooler underside. Peel off the clear film before refitting it.");
    else if (Fitted>2 && Damage37.ThermalPasteCoverage<.8f)
        Tip37=TEXT("Check the die imprint for bare areas. Spread fresh compound across the whole die.");
    Text(Service37,288,668,20,White,0,false,1024);
    Text(Tip37,288,704,19,Signal,0,false,1024);
}
