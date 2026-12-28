// Service bay. A drag is transient. Only a release on the matching footprint
// submits a repair to Bench(), which independently checks the failed component.
// Number keys and focus + Enter are equivalent single-step alternatives.
const auto Copper50=Swatch(0xD5AC71);
const auto Mask50=Swatch(0x1C3936);
const auto Trace50=Swatch(0x42605A);
const auto Part50=[&](int PartId50,float CX50,float CY50,FLinearColor Body50)
{
    if(PartId50==0)
    {
        UI48.Chip(CX50-35,CY50-35,70,70,StudioInk,7);
        for(int Fin50=0;Fin50<10;++Fin50)
        {
            const float Rad50=Fin50*.62831853f;
            const float DX50=FMath::Cos(Rad50), DY50=FMath::Sin(Rad50);
            UI48.Line(CX50+8*DX50,CY50+8*DY50,CX50+26*DX50-8*DY50,CY50+26*DY50+8*DX50,Body50,6);
        }
        UI48.Rect(CX50-5,CY50-5,10,10,Copper50);
    }
    else if(PartId50==1)
    {
        for(int Bank50=0;Bank50<2;++Bank50)
        {
            const float X50=CX50-38+Bank50*40;
            for(int Pin50=0;Pin50<6;++Pin50)
            {
                UI48.Rect(X50+3+Pin50*5,CY50-25,2,50,Copper50);
            }
            UI48.Rect(X50,CY50-19,36,38,StudioInk);
            UI48.Rect(X50+3,CY50-16,30,32,Body50);
            UI48.Rect(X50+7,CY50-12,4,4,StudioInk);
        }
    }
    else
    {
        for(int Phase50=0;Phase50<3;++Phase50)
        {
            const float X50=CX50-39+Phase50*27;
            UI48.Rect(X50,CY50-26,23,52,StudioInk);
            UI48.Rect(X50+2,CY50-24,19,22,Body50);
            UI48.Rect(X50+5,CY50+5,13,12,Body50);
            for(int Lead50=0;Lead50<4;++Lead50) UI48.Rect(X50+5+Lead50*4,CY50+18,2,5,Copper50);
        }
    }
};
for(int I=0;I<3;++I)
{
    const float Y50=379.f+82.f*I;
    const bool Over50=Ready && Hot(529,Y50,349,73);
    if(Click && Over50)
    {
        L.DragPart50=I;
        L.Focus=I;
        L.Notice.Reset();
    }
    if(Ready && (Hit48(Digits[I]) || (I==L.Focus && Hit48(EKeys::Enter)))) Choice=I;
    const bool Selected50=Ready && (Over50 || L.Focus==I || L.DragPart50==I);
    const FString Fee50=W.Spares(I) ? (Customer ?
        FString::Printf(TEXT("Use spare   /   +$%d credit"),FSide::Credit(I)) :
        FString::Printf(TEXT("Use spare   /   Save $%d"),FSide::Supplier(I,W.DealDay))) :
        Customer ? FString(TEXT("Supplied by owner")) :
        FString::Printf(TEXT("%s   /   $%d at sale"),I==FSide::Shortage(W.DealDay) ? TEXT("Scarce") : TEXT("Supplier"),W.RepairCost(I));
    UI48.Rect(529,Y50,349,73,Selected50 ? StudioRule : StudioPanel);
    UI48.Type(FString::FromInt(I+1),554,Y50+36,20,Ready ? StudioLime : StudioMuted,600,.5f);
    UI48.Type(Parts[I],582,Y50+23,21,Ready ? StudioWhite : StudioMuted,600,0,261);
    UI48.Type(Fee50,582,Y50+50,16,StudioBody,500,0,270);
    if(Ready && L.DragPart50<0)
        for(int Grip50=0;Grip50<3;++Grip50) UI48.Rect(853,Y50+31+Grip50*5,12,1,StudioMuted);
    ++Rows;
}

UI48.Chip(897,379,471,237,Mask50,13);
UI48.Type(TEXT("SERVICE PCB"),918,401,16,StudioBody,600);
UI48.Type(TEXT("12 V"),1345,401,16,StudioBody,500,1);
for(int Pad50=0;Pad50<35;++Pad50)
    if(Pad50!=7) UI48.Rect(946+Pad50*10,599,7,16,Copper50);
int OverSocket50=-1;
const TCHAR* Labels50[]={TEXT("FAN"),TEXT("BANK B"),TEXT("POWER")};
for(int I=0;I<3;++I)
{
    const float X50=914.f+149.f*I;
    const bool Hover50=Ready && Hot(X50,424,138,153);
    if(Hover50) OverSocket50=I;
    const bool Match50=L.DragPart50==I;
    const auto Edge50=Match50 ? StudioLime : Hover50 ? Copper50 : Trace50;
    for(int Track50=0;Track50<4;++Track50)
        UI48.Line(X50+32+Track50*9,573,X50+52+Track50*9,594,Trace50,2);
    UI48.Field(X50,424,138,153,Edge50,StudioPanel,Match50);
    Part50(I,X50+69,486,Match50 ? StudioLime : StudioMuted);
    UI48.Type(Labels50[I],X50+69,548,19,Match50 ? StudioLime : StudioBody,600,.5f,126);
}
if(L.DragPart50>=0)
{
    const bool Holding50=Pointer50 ? bTestHeld : PlayerOwner->IsInputKeyDown(EKeys::LeftMouseButton);
    if(!Holding50 || !Mouse)
    {
        if(Mouse && OverSocket50==L.DragPart50) Choice=L.DragPart50;
        else L.Notice=TEXT("Part returned to tray. Drop it on the matching socket or use 1-3.");
        L.DragPart50=-1;
    }
    else if(!bReducedMotion)
    {
        Part50(L.DragPart50,FMath::Clamp(MX,567.f,1324.f),FMath::Clamp(MY,414.f,577.f),StudioLime);
    }
}
