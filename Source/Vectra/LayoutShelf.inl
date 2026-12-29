// Inside DrawDecor. This view consumes its input before the rug, Apply and
// other Build shortcuts can see the same click or keystroke.
{
    constexpr int32 ShelfCount=Vectra::FLayoutPresets::Count;
    static_assert(ShelfCount==3);
    const TCHAR* const ShelfNames[]={TEXT("Layout A"),TEXT("Layout B"),TEXT("Layout C")};
    const auto ShelfX=[](int32 I){ return 160.f+432.f*I; };
    const bool ShelfBack=Over(160,702,192,58);
    const bool ShelfSave=Over(881,702,263,58);
    const bool ShelfUse=Over(1160,702,280,58);
    if(LayoutSlot<0 || LayoutSlot>=ShelfCount)
    {
        LayoutSlot=0;
        LayoutOverwrite=INDEX_NONE;
    }
    int32 ShelfPick=LayoutSlot;
    if(Pressed(EKeys::Right) || Pressed(EKeys::Down)) ShelfPick=(LayoutSlot+1)%ShelfCount;
    else if(Pressed(EKeys::Left) || Pressed(EKeys::Up)) ShelfPick=(LayoutSlot+ShelfCount-1)%ShelfCount;
    if(Click)
        for(int32 I=0; I<ShelfCount; ++I)
            if(Over(ShelfX(I),230,416,385)) ShelfPick=I;

    // Move the confirmation to the other button so a double click on Store
    // can't replace an occupied slot. Changing the selection disarms it too.
    const bool ShelfArmed=LayoutOverwrite==LayoutSlot;
    if(Pressed(EKeys::Z) || (Click && ShelfBack))
    {
        bLayoutShelf=false;
        LayoutOverwrite=INDEX_NONE;
        LayoutMessage.Reset();
        Cue(Vectra::UiBack);
        return;
    }
    if(ShelfPick!=LayoutSlot)
    {
        LayoutSlot=ShelfPick;
        LayoutOverwrite=INDEX_NONE;
        LayoutMessage.Reset();
        Cue(Vectra::UiAdjust);
    }
    else if(ShelfArmed && Click && ShelfSave)
    {
        LayoutOverwrite=INDEX_NONE;
        LayoutMessage.Reset();
        Cue(Vectra::UiBack);
    }
    else if(Pressed(EKeys::S) || (Click && (ShelfArmed ? ShelfUse : ShelfSave)))
    {
        LayoutMessage.Reset();
        if(Presets.Slots[LayoutSlot].Used && !ShelfArmed)
        {
            LayoutOverwrite=LayoutSlot;
            Cue(Vectra::UiAdjust);
        }
        else
        {
            LayoutOverwrite=INDEX_NONE;
            const bool Stored=StoreLayout(LayoutSlot);
            Cue(Stored ? Vectra::UiOpen : Vectra::UiBack);
        }
    }
    else if(!ShelfArmed && (Pressed(EKeys::Enter) || (Click && ShelfUse)))
    {
        if(Presets.Slots[LayoutSlot].Used)
        {
            if(RecallLayout(LayoutSlot))
            {
                bLayoutShelf=false;
                LayoutOverwrite=INDEX_NONE;
                Cue(Vectra::UiOpen);
                return;
            }
            Cue(Vectra::UiBack);
        }
        else if(Pressed(EKeys::Enter)) LayoutMessage=TEXT("Store a layout here before previewing it.");
    }

    const FStudioUI ShelfUI(Canvas,Left,Top,Scale);
    ShelfUI.Chip(126,105,1348,688,StudioInk,16);
    ShelfUI.Type(TEXT("Apartment layouts"),160,159,38,StudioWhite,700);
    ShelfUI.Body(TEXT("Store the current design or preview a saved layout before applying it."),
        160,201,21,StudioMuted,0,932);
    ShelfUI.Type(Vectra::PlacementDirections54(Walker->Bindings)+TEXT("   Select"),1440,160,20,StudioMuted,500,1.f,300);
    for(int32 I=0; I<ShelfCount; ++I)
    {
        const auto& SavedPlan=Presets.Slots[I];
        const float SX=ShelfX(I);
        const bool Chosen=I==LayoutSlot;
        const bool Hovering=Over(SX,230,416,385);
        const auto Accent=Chosen ? StudioLime : Hovering ? StudioWhite : StudioMuted;
        ShelfUI.Field(SX,230,416,385,Chosen || Hovering ? Accent : StudioRule,StudioPanel,Chosen);
        ShelfUI.Type(ShelfNames[I],SX+28,267,26,Chosen ? StudioLime : StudioWhite,700);
        if(!SavedPlan.Used)
        {
            ShelfUI.Type(TEXT("Empty"),SX+388,267,19,StudioMuted,500,1.f);
            ShelfUI.Line(SX+192,403,SX+224,403,Accent,2.f);
            ShelfUI.Line(SX+208,387,SX+208,419,Accent,2.f);
            ShelfUI.Body(TEXT("Available for a new layout"),SX+208,457,21,StudioMuted,.5f,356);
            continue;
        }

        // Project apartment-local centimetres with the front room on the left.
        // Use the simulation's turned footprints, including the original rails.
        const auto& Furnishing=SavedPlan.Seats;
        const double RailX=WorkshopMovement::HomeOffset(SavedPlan.Layout&3);
        const auto Table=Furnishing.Desk(RailX);
        const bool HasTable=(SavedPlan.Required & (1<<Vectra::EquipBench))!=0;
        const WorkshopMovement::FTurned Station=SavedPlan.Bay ?
            WorkshopMovement::FTurned(-30.,445.,0.) :
            WorkshopMovement::FTurned(SavedPlan.BayX,SavedPlan.BayY,SavedPlan.BayAngle);
        const int32 PaintChoice=(SavedPlan.Bits>>5)&3u;
        const int32 FloorChoice=(SavedPlan.Layout>>2)&3;
        const int32 RugChoice=(SavedPlan.Bits>>9)&3u;
        ShelfUI.Rect(SX+304,256,26,22,Home.DecorTint(0,PaintChoice));
        ShelfUI.Rect(SX+333,256,26,22,Home.DecorTint(9,FloorChoice));
        ShelfUI.Rect(SX+362,256,26,22,Home.DecorTint(4,RugChoice));
        constexpr float PlanScale=.38f;
        const auto PlanU=[&](double Y){ return SX+33.2f+float(Y+220.)*PlanScale; };
        const auto PlanV=[&](double X){ return 303.f+float(60.-X)*PlanScale; };
        ShelfUI.Field(PlanU(-220.),PlanV(60.),920.f*PlanScale,490.f*PlanScale,StudioRule,StudioInk,false);
        ShelfUI.Rect(PlanU(220.)-1.5f,PlanV(60.),3.f,185.f*PlanScale,StudioRule);
        ShelfUI.Rect(PlanU(220.)-1.5f,PlanV(-350.),3.f,80.f*PlanScale,StudioRule);
        const auto DrawPiece=[&](const WorkshopMovement::FTurned& Pose,FLinearColor Shade)
        {
            // Thick canvas lines extend past both endpoints. Project the four
            // actual corners to preserve the clearance shown on a turned desk.
            const auto CornerAt=[&](double X,double Y)
            {
                const float U=PlanU(Pose.Y+Pose.S*X+Pose.C*Y);
                const float V=PlanV(Pose.X+Pose.C*X-Pose.S*Y);
                return FVector2D(Left+U*Scale,Top+V*Scale);
            };
            const FVector2D A=CornerAt(Pose.HX,-Pose.HY), B=CornerAt(Pose.HX,Pose.HY);
            const FVector2D C=CornerAt(-Pose.HX,Pose.HY), D=CornerAt(-Pose.HX,-Pose.HY);
            FCanvasTriangleItem Piece(A,B,C,FCanvasTileItem(A,FVector2D(1.,1.),Shade).Texture);
            Piece.TriangleList.AddDefaulted();
            for(int32 FaceIndex=0; FaceIndex<2; ++FaceIndex)
            {
                auto& Face=Piece.TriangleList[FaceIndex];
                Face.V0_Pos=A;
                Face.V1_Pos=FaceIndex ? C : B;
                Face.V2_Pos=FaceIndex ? D : C;
                Face.V0_UV=Face.V1_UV=Face.V2_UV=FVector2D::ZeroVector;
                Face.V0_Color=Face.V1_Color=Face.V2_Color=Shade;
            }
            Piece.BlendMode=SE_BLEND_Translucent;
            Canvas->DrawItem(Piece);
        };
        DrawPiece({SavedPlan.RugX,SavedPlan.RugY,SavedPlan.RugYaw,101.,117.12},Home.DecorTint(4,RugChoice));
        DrawPiece(Furnishing.Couch(),StudioMuted);
        DrawPiece(Furnishing.Console(),StudioMuted);
        DrawPiece(Furnishing.CustomChair ? Furnishing.Swivel() :
            WorkshopMovement::FTurned(-80.5+RailX,-131.+((SavedPlan.Layout&64) ?
                WorkshopMovement::ChairTravel : 0.),0.,33.5,33.),StudioMuted);
        DrawPiece(Table,StudioLime);
        if(HasTable) DrawPiece(Station,StudioWhite);
        ShelfUI.Rect(SX+29,516,12,12,StudioLime);
        ShelfUI.Type(Table.Y>220. ? TEXT("Desk in bedroom") : TEXT("Desk in living room"),
            SX+54,522,20,StudioWhite,600,0,334);
        ShelfUI.Rect(SX+29,548,12,12,HasTable ? StudioWhite : StudioRule);
        ShelfUI.Body(!HasTable ? TEXT("No bench saved") : Station.Y>220. ?
            TEXT("Bench in bedroom") : TEXT("Bench in living room"),SX+54,554,19,StudioBody,0,334);
        ShelfUI.Body(FString(Home.DecorName(0,PaintChoice))+TEXT("   /   ")+Home.DecorName(9,FloorChoice),
            SX+28,588,18,StudioMuted,0,360);
    }
    const bool ConfirmSave=LayoutOverwrite==LayoutSlot;
    const bool CanPreview=Presets.Slots[LayoutSlot].Used;
    const FString ShelfHint=ConfirmSave ?
        FString(TEXT("Replace "))+ShelfNames[LayoutSlot]+TEXT(" with the current design?") :
        !LayoutMessage.IsEmpty() ? LayoutMessage :
        FString(TEXT("Layouts belong to this company. Plant care and purchases stay as they are."));
    ShelfUI.Body(ShelfHint,160,654,22,ConfirmSave ? WarnAmber : StudioBody,0,1280);
    ShelfUI.Rect(160,679,1280,1,StudioRule);
    ShelfUI.Field(160,702,192,58,ShelfBack ? StudioWhite : StudioRule,StudioPanel,false);
    ShelfUI.Type(TEXT("Esc   Back"),256,731,21,StudioWhite,600,.5f);
    ShelfUI.Field(881,702,263,58,ShelfSave ? StudioWhite : StudioRule,StudioPanel,false);
    ShelfUI.Type(ConfirmSave ? TEXT("Keep original") : TEXT("S   Store current"),
        1012,731,21,StudioWhite,600,.5f,239);
    ShelfUI.Chip(1160,702,280,58,ConfirmSave ? (ShelfUse ? StudioWhite : WarnAmber) :
        !CanPreview ? StudioRule : ShelfUse ? HoverLime : StudioLime,7);
    ShelfUI.Type(ConfirmSave ? TEXT("S   Replace layout") : Walker->Bindings.BuildLabel(EKeys::Enter)+TEXT("   Preview"),
        1300,731,21,CanPreview ? StudioInk : StudioMuted,700,.5f,256);
    return;
}
