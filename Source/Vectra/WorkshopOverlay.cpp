#include "WorkshopOverlay.h"
#include "StudioUI.h"
#include "WorkshopPalette.h"
#include "WorkshopShapes.h"
#include "WorkshopType.h"
#include "WorldClock.h"

#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"

void Vectra::DrawGameFPS(UCanvas* Canvas, int32 FramesPerSecond)
{
    if (!Canvas || !GEngine || FramesPerSecond<=0 || !FSlateApplication::IsInitialized()) return;
    using namespace VectraUI;
    // Rasterize at output resolution even when the scene is upscaled. The
    // top 45 design pixels stay clear of every workstation's controls.
    const float S=FMath::Min(Canvas->SizeX/1600.f,Canvas->SizeY/900.f);
    if (S<=0.f) return;
    // Keep the digits anchored as the frame rate crosses 100. "GAME"
    // distinguishes the live renderer from the simulated GPU benchmark.
    const float X=Canvas->SizeX-142.f*S;
    FCanvasFill Fill(320);
    Fill.SoftRect(X,12*S,130*S,28*S,6*S,StudioInk.CopyWithNewOpacity(.36f),3*S,4*S);
    Fill.SoftRect(X-1*S,9*S,132*S,30*S,6.5f*S,StudioRule.CopyWithNewOpacity(.78f));
    Fill.SoftRect(X,10*S,130*S,28*S,6*S,StudioInk.CopyWithNewOpacity(.88f));
    Fill.SoftRect(X+7*S,10.5f*S,116*S,1*S,.5f*S,StudioWhite.CopyWithNewOpacity(.12f));
    Fill.Flush(Canvas);
    const FLinearColor RateTint=FramesPerSecond>=90 ? StudioLime : FramesPerSecond>=60 ? StudioWhite : Swatch(0xF5BE56);
    FStudioUI UI(Canvas,X,0.f,S);
    UI.Type(TEXT("GAME"),10,24,13,StudioBody,600,0.f,37);
    UI.Type(FString::Printf(TEXT("%d FPS"),FramesPerSecond),121,24,16,RateTint,600,1.f,72);
}

void Vectra::DrawWorkshopOverlay(AHUD* Hud, UCanvas* Canvas, float Width, float Height,
                                 const FString& Prompt, const FString& Status,
                                 bool bHints, bool bShowHelpTip, int32 Cash, double Seconds)
{
    if (!Hud || !Canvas || !GEngine || Width<=0 || Height<=0 || !FSlateApplication::IsInitialized()) return;
    using namespace VectraUI;
    const float S=FMath::Max(.6f,FMath::Min(Width/1600.f,Height/900.f));
    const float CX=Width*.5f, CY=Height*.5f, Margin=FMath::RoundToFloat(36*S);
    const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
    const auto Body=TextFace(S,18.5f), Key=TextFace(S,19.f,true);
    const FLinearColor Ink=Graphite, White=ReadoutWhite, Secondary=Swatch(0xD3DAD9);
    const FLinearColor Accent=Swatch(0xCDF583);
    FCanvasFill Fill(900);
    const auto CaptionWidth=[&](const FString& Value,const FSlateFontInfo& Font)
    {
        return float(Measure->Measure(Value,Font).X);
    };
    const auto Fit=[&](const FString& Value,FSlateFontInfo Font,float Available)
    {
        const float W=CaptionWidth(Value,Font);
        if (W>Available && W>0.f) Font.Size=FMath::Max(7.f,FMath::FloorToFloat(Font.Size*Available/W));
        return Font;
    };
    const auto Draw=[&](const FString& Value,const FSlateFontInfo& Font,float X,float Y,
                        FLinearColor Tint,float Align=0.f,bool Shadow=true)
    {
        const FVector2D Extent=Measure->Measure(Value,Font);
        const FVector2D Origin(FMath::RoundToDouble(X-Align*Extent.X),FMath::RoundToDouble(Y-.5*Extent.Y));
        FCanvasTextItem Item(Origin,FText::FromString(Value),Font,Tint);
        if (Shadow) Item.EnableShadow(Ink.CopyWithNewOpacity(.64f),FVector2D(0,FMath::Max(1.f,FMath::RoundToFloat(S))));
        Canvas->DrawItem(Item);
    };

    // A rim around the dot keeps it visible against sky and bright parts.
    const float R=FMath::Max(1.35f,2.f*S);
    Fill.SoftRect(CX-R,CY-R,2*R,2*R,R,Ink.CopyWithNewOpacity(.72f),1.5f*S,1.5f*S);
    Fill.SoftRect(CX-R,CY-R,2*R,2*R,R,White.CopyWithNewOpacity(.95f));

    // Keep the clock steady as the numbers change. The backing fades all
    // the way out into the scene, without rectangular plates behind labels.
    const auto Local=WorldTime(Seconds);
    const auto CashFace=TextFace(S,23.f,true);
    const auto ClockFace=TextFace(S,19.f,true);
    const auto ModeFace=TextFace(S,17.f);
    const FString Balance=FString::Printf(TEXT("$%s"),*FText::AsNumber(Cash).ToString());
    const FString Day=Local.CalendarDate();
    const float TagY=Margin+7.f*S;
    const float DividerX=Margin+CaptionWidth(Balance,CashFace)+15*S;
    const float DateX=DividerX+16*S;
    const float TimeX=DateX+CaptionWidth(Day,Body)+11*S;
    const float SoloX=TimeX+CaptionWidth(TEXT("00:00"),ClockFace)+31*S;
    const float MetaEnd=SoloX+CaptionWidth(TEXT("Solo"),ModeFace);

    // Existing status lines use a spaced slash to separate the current
    // state from the next action. Leave quantity separators like 4 / 8 alone.
    FString Subject=Status, Detail;
    const int32 BreakAt=Status.Find(TEXT("   /   "));
    if (BreakAt!=INDEX_NONE)
    {
        Subject=Status.Left(BreakAt).TrimEnd();
        Detail=Status.Mid(BreakAt+7).TrimStart();
    }
    const float StatusX=Margin+13*S;
    const auto SubjectFace=Fit(Subject,Key,Width-StatusX-Margin);
    const auto DetailFace=Fit(Detail,Body,Width-StatusX-Margin);
    const float ContextEnd=StatusX+FMath::Max(CaptionWidth(Subject,SubjectFace),CaptionWidth(Detail,DetailFace));
    const float ContextY=TagY+34*S;
    const float LastY=Status.IsEmpty() ? TagY : ContextY+(Detail.IsEmpty() ? 0 : 24*S);
    Fill.SoftRect(-48*S,-48*S,48*S+FMath::Max(MetaEnd,ContextEnd),LastY+55*S,14*S,
        Ink.CopyWithNewOpacity(.64f),132*S,64*S);
    Fill.Gradient(DividerX,TagY-8*S,DividerX+FMath::Max(1.f,S),TagY+8*S,
        White.CopyWithNewOpacity(.38f),White.CopyWithNewOpacity(.38f));
    Fill.SoftRect(SoloX-13*S,TagY-2.5f*S,5*S,5*S,2.5f*S,Accent);
    if (!Status.IsEmpty())
        Fill.SoftRect(Margin,ContextY-7*S,2.6f*S,14*S,1.3f*S,Accent);

    // The filled key and verb share one low, centred silhouette. Keep it
    // clear of the control guide and size it to the actual interaction.
    const float Cap=28*S, Gap=11*S, PY=FMath::RoundToFloat(Height-83*S);
    const auto Action=Fit(Prompt,TextFace(S,21.f,true),Width-2*Margin-Cap-Gap-16*S);
    const float PromptW=Cap+Gap+CaptionWidth(Prompt,Action), PX=CX-.5f*PromptW;
    if (!Prompt.IsEmpty())
    {
        Fill.SoftRect(PX-8*S,PY-21*S,PromptW+25*S,42*S,21*S,Ink.CopyWithNewOpacity(.73f),2*S,2*S);
        Fill.SoftRect(PX,PY-.5f*Cap,Cap,Cap,Cap*.5f,Accent);
    }
    Fill.Flush(Canvas);
    Draw(Balance,CashFace,Margin,TagY,Cash<0 ? FaultRed : White);
    Draw(Day,Body,DateX,TagY,White);
    Draw(Local.ClockText(),ClockFace,TimeX,TagY,White);
    Draw(TEXT("Solo"),ModeFace,SoloX,TagY,Secondary);
    if (!Subject.IsEmpty()) Draw(Subject,SubjectFace,StatusX,ContextY,White);
    if (!Detail.IsEmpty()) Draw(Detail,DetailFace,StatusX,ContextY+24*S,Secondary);
    if (!Prompt.IsEmpty())
    {
        Draw(TEXT("E"),Key,PX+.5f*Cap,PY,Ink,.5f,false);
        Draw(Prompt,Action,PX+Cap+Gap,PY,White);
    }

    if (!bHints)
    {
        if (bShowHelpTip)
        {
            const float Side=Width-Margin;
            const float TipY=Height-Margin;
            const float TipX=Side-CaptionWidth(TEXT("Controls"),Body)-10*S;
            Fill.SoftRect(TipX-14*S,TipY-10*S,Side-TipX+20*S,20*S,10*S,Ink.CopyWithNewOpacity(.54f),28*S,19*S);
            Fill.Flush(Canvas);
            Draw(TEXT("H"),Key,TipX,TipY,Accent,1.f);
            Draw(TEXT("Controls"),Body,Side,TipY,White,1.f);
        }
        return;
    }

    struct FBinding { FString Input; FString Verb; };
    static const FBinding Controls[]={
        {TEXT("WASD"),TEXT("Move")},
        {TEXT("Mouse or arrows"),TEXT("Look")},
        {TEXT("Left Shift"),TEXT("Move faster")},
        {TEXT("E"),TEXT("Interact")},
        {TEXT("B"),TEXT("Decorate")},
        {TEXT("Esc / F10"),TEXT("Settings")},
        {TEXT("H"),TEXT("Hide controls")}
    };
    float Keys=0, Actions=0;
    for (const auto& Row : Controls)
    {
        Keys=FMath::Max(Keys,CaptionWidth(Row.Input,Key));
        Actions=FMath::Max(Actions,CaptionWidth(Row.Verb,Body));
    }
    const float Pad=19*S, Line=29*S;
    const float GuideW=Keys+Actions+3*Pad, GuideH=Line*UE_ARRAY_COUNT(Controls)+Pad;
    const float Left=Width-Margin-GuideW;
    const bool Overlaps=!Prompt.IsEmpty() && Left<PX+PromptW+30*S;
    const float Top=Height-(Overlaps ? 125*S : Margin)-GuideH;
    Fill.SoftRect(Left,Top,GuideW,GuideH,13*S,Ink.CopyWithNewOpacity(.84f));
    Fill.Flush(Canvas);
    float Y=Top+.5f*(Pad+Line);
    for (const auto& Row : Controls)
    {
        Draw(Row.Input,Key,Left+Pad+Keys,Y,Accent,1.f,false);
        Draw(Row.Verb,Body,Left+2*Pad+Keys,Y,White,0.f,false);
        Y+=Line;
    }
}
