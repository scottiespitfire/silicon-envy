// Three small equipment diagrams on the same drafting surface. These are
// examples, independent of the player's installed furniture and finishes.
{
    const auto CutFace=Swatch(0x405356);
    const auto RimFace=Swatch(0x88A2A1);
    const auto MatFace=Swatch(0x21433E);
    const auto MetalFace=Swatch(0xC1D3CE);
    const auto DeskWood=Swatch(0xB18155);
    const auto DarkWood=Swatch(0x82593B);
    const auto WireGold=Swatch(0xD8AC73);
    const float DiagramTop=267.f;
    WorkUI.Chip(116,DiagramTop,414,161,StudioInk,9);
    for (int32 J=0;J<6;++J)
        for (int32 I=0;I<16;++I)
            WorkUI.Rect(135.f+25.f*I,284.f+25.f*J,1.5f,1.5f,DimLine);
    if (GearRow==Vectra::EquipBench)
    {
        // Show only the rail, work surface and frame this line actually buys.
        WorkUI.Type(TEXT("TABLE ONLY"),151,295,16,ShopLime,600);
        WorkUI.Body(TEXT("Test PC sold separately"),495,295,16,ShopSoft,1,218);
        for (float X : {167.f,462.f})
        {
            WorkUI.Rect(X,332,14,80,CutFace);
            WorkUI.Rect(X,352,4,60,RimFace);
            WorkUI.Rect(X-3,410,20,4,MetalFace);
            WorkUI.Rect(X+3,320,7,14,RimFace);
        }
        WorkUI.Rect(166,318,311,6,MetalFace);
        WorkUI.Rect(170,386,298,6,CutFace);
        WorkUI.Rect(151,332,344,17,DeskWood);
        WorkUI.Rect(151,349,344,6,DarkWood);
        WorkUI.Rect(151,332,344,3,ShopLime);
        WorkUI.Rect(191,355,117,20,CutFace);
        WorkUI.Rect(230,361,38,4,RimFace);
        for(int32 Hole53=0;Hole53<9;++Hole53)
            WorkUI.Rect(341.f+13.f*Hole53,340,5,3,DarkWood);
    }
    else if (ShopPhase==0)
    {
        // The tower and Relay screen are the second purchase.
        WorkUI.Rect(170,377,14,40,CutFace);
        WorkUI.Rect(462,377,14,40,CutFace);
        WorkUI.Rect(174,398,298,5,CutFace);
        WorkUI.Rect(151,369,344,13,DarkWood);
        WorkUI.Rect(151,369,344,4,WireGold);
        WorkUI.Rect(187,382,110,11,CutFace);
        WorkUI.Rect(227,384,28,3,RimFace);
        WorkUI.Rect(267,340,10,28,RimFace);
        WorkUI.Rect(234,364,76,5,MetalFace);
        WorkUI.Chip(201,280,142,76,CutFace,5);
        WorkUI.Rect(205,284,134,65,ShopPaper);
        WorkUI.Type(TEXT("RELAY"),215,298,14,MetalFace,600);
        WorkUI.Line(215,335,327,335,DimLine,1.5f);
        const float TraceY[]={330,328,318,324,312,315,301,310,304};
        for(int32 I=1;I<9;++I)
            WorkUI.Line(201.f+14.f*I,TraceY[I-1],215.f+14.f*I,TraceY[I],ShopLime,2.f);
        WorkUI.Rect(366,288,65,81,CutFace);
        WorkUI.Rect(369,292,54,72,ShopPaper);
        WorkUI.Rect(426,288,31,81,RimFace);
        WorkUI.Rect(430,291,24,75,MetalFace);
        WorkUI.Rect(434,295,16,3,CutFace);
        for (int32 I=0;I<6;++I) WorkUI.Rect(434,331.f+5.f*I,16,2,CutFace);
        Round(436,305,8,8,4,GearRow==Vectra::EquipComputer ? ShopLime : CutFace);
        Round(378,300,35,35,17.5f,CutFace);
        Round(382,304,27,27,13.5f,StudioInk);
        Round(390,312,11,11,5.5f,RimFace);
        WorkUI.Rect(373,344,45,6,ShopLime);
    }
    else if (ShopPhase==1)
    {
        // Top-down ESD mat. The selected implement sits beside a bare board.
        WorkUI.Field(145,281,355,133,GearRow==Vectra::EquipMat ? ShopLime : CutFace,MatFace,true);
        for(int32 I=1;I<22;++I) WorkUI.Rect(146.f+16.f*I,283,1,128,CutFace);
        for(int32 I=1;I<8;++I) WorkUI.Rect(147,282.f+16.f*I,351,1,CutFace);
        WorkUI.Chip(171,303,203,80,ShopPaper,6);
        WorkUI.Rect(168,298,5,93,MetalFace);
        WorkUI.Rect(161,296,12,4,MetalFace);
        WorkUI.Rect(159,312,11,18,CutFace);
        WorkUI.Rect(159,349,11,18,CutFace);
        for(int32 I=0;I<31;++I)
            if(I!=7) WorkUI.Rect(192.f+4.f*I,383,3,7,WireGold);
        for(int32 I=0;I<5;++I)
        {
            WorkUI.Rect(183,316.f+11.f*I,22,6,RimFace);
            WorkUI.Line(206,319.f+11.f*I,231,338.f+3.f*I,CutFace,2);
        }
        WorkUI.Rect(229,316,56,56,MatFace);
        WorkUI.Rect(236,323,42,42,StudioInk);
        WorkUI.Rect(244,331,26,26,MetalFace);
        for(int32 I=0;I<4;++I)
        {
            WorkUI.Rect(295,314.f+16.f*I,20,11,CutFace);
            WorkUI.Rect(321,314.f+16.f*I,37,11,StudioInk);
        }
        if(GearRow==Vectra::EquipPaste)
        {
            WorkUI.Rect(425,295,26,5,MetalFace);
            WorkUI.Rect(435,299,6,19,RimFace);
            WorkUI.Rect(423,317,30,5,MetalFace);
            WorkUI.Rect(428,322,20,50,MetalFace);
            WorkUI.Rect(428,329,20,22,CutFace);
            WorkUI.Rect(428,351,20,6,ShopLime);
            WorkUI.Rect(434,372,8,10,RimFace);
            WorkUI.Rect(436,382,4,14,MetalFace);
        }
        else if(GearRow==Vectra::EquipHeatGun)
        {
            WorkUI.Chip(431,333,21,61,StudioInk,5);
            WorkUI.Rect(426,346,8,12,ShopLime);
            WorkUI.Rect(390,317,30,14,MetalFace);
            WorkUI.Rect(402,312,17,24,RimFace);
            WorkUI.Chip(413,305,66,38,StudioInk,9);
            WorkUI.Rect(413,313,7,30,ShopLime);
            for(int32 I=0;I<4;++I) WorkUI.Rect(451.f+5.f*I,315,2,17,CutFace);
        }
        else
        {
            const bool ShowIron=GearRow==Vectra::EquipIron;
            WorkUI.Rect(435,337,6,54,MetalFace);
            WorkUI.Rect(436,391,4,7,ShowIron ? WireGold : RimFace);
            WorkUI.Chip(425,295,26,58,StudioInk,6);
            WorkUI.Rect(425,338,26,7,ShopLime);
            for(int32 I=0;I<4;++I) WorkUI.Rect(431,304.f+7.f*I,14,3,CutFace);
            if(ShowIron)
            {
                WorkUI.Rect(427,354,22,7,RimFace);
                WorkUI.Line(438,295,445,277,CutFace,4);
            }
        }
    }
    else
    {
        // Label coming off the thermal roll beside the sealed parcel.
        WorkUI.Rect(159,397,319,5,CutFace);
        WorkUI.Rect(176,294,138,93,DeskWood);
        WorkUI.Rect(176,313,138,82,DarkWood);
        WorkUI.Rect(232,294,24,44,WireGold);
        WorkUI.Rect(190,345,62,35,StudioWhite);
        for (int32 I=0;I<13;++I)
            WorkUI.Rect(195.f+4.f*I,359,I%3 ? 2.f : 3.f,15,Graphite);
        WorkUI.Rect(195,350,26,3,CutFace);
        WorkUI.Chip(336,303,128,92,CutFace,10);
        WorkUI.Rect(341,329,119,59,RimFace);
        WorkUI.Rect(350,308,98,16,Graphite);
        WorkUI.Rect(352,338,100,10,Graphite);
        WorkUI.Rect(434,313,12,5,ShopLime);
        WorkUI.Rect(362,344,81,59,StudioWhite);
        WorkUI.Rect(368,350,42,3,Graphite);
        WorkUI.Rect(368,357,27,2,CutFace);
        WorkUI.Rect(368,363,64,2,CutFace);
        for(int32 I=0;I<17;++I)
            WorkUI.Rect(369.f+4.f*I,374,1.f+I%3,20,Graphite);
    }
}
