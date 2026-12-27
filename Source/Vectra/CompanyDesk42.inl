// One frame for the founder's work, shared between the two properties.
const FStudioUI Co42(Canvas,Left,Top,Scale);
Co42.Rect(0,0,1600,900,StudioInk);
Co42.Rect(80,45,1440,86,StudioPanel);
Co42.Type(MakerName,114,88,25,StudioWhite,700,0,299);
const TCHAR* Tabs42[]={TEXT("R&D"),TEXT("Expansion"),TEXT("Garage"),TEXT("Production")};
for(int32 T42=0;T42<int32(UE_ARRAY_COUNT(Tabs42));++T42)
{
    const float X42=430+T42*186.f;
    const bool Hover42=Over(X42,55,179,65);
    const bool Here42=T42==CompanyPage42;
    if(Hover42 || Here42) Co42.Rect(X42,55,179,65,StudioRule);
    if(Here42) Co42.Rect(X42+12,116,155,3,StudioLime);
    Co42.Type(Tabs42[T42],X42+89,87,21,Here42?StudioLime:StudioWhite,600,.5f,165);
    if((Click && Hover42) || Pressed(T42==0?EKeys::F1:T42==1?EKeys::F2:T42==2?EKeys::F3:EKeys::F4))
    {
        Action45=INDEX_NONE; LineNote45.Reset();
        Confirm44=INDEX_NONE; Note44.Reset(); Quote43=INDEX_NONE; AssetNote43.Reset();
        CompanyPage42=T42;
        AllowClickAt=Clock+.27;
        Cue(Vectra::UiAdjust); return;
    }
}
Co42.Type(Money(Sim.Cash()),1310,88,23,StudioWhite,500,1,132);
const bool Back42=Over(1324,55,185,65);
Co42.Type(bAtGarage44?TEXT("Esc   Stand"):TEXT("Esc   Desktop"),1416,88,19,Back42?StudioLime:StudioMuted,600,.5f,171);
if((Click && Back42) || Pressed(EKeys::BackSpace)){
    if(bAtGarage44) SetView(EView::Walk); else OpenPage(0);
    return;
}
if(CompanyPage42==0)
{
#include "ResearchView42.inl"
}
else if(CompanyPage42==1)
{
#include "ExpansionView43.inl"
}
else if(CompanyPage42==2)
{
#include "GarageView44.inl"
}
else if(CompanyPage42==3)
{
#include "ProductionView45.inl"
}
