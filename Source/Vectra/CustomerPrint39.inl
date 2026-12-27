// A submitted system photo, a signed model name and a test certificate.
// The three 33.6 cm openings share the existing apartment picture mounts.
#include "Engine/Canvas.h"
#include "Kismet/KismetRenderingLibrary.h"

namespace Vectra::Keepsake39
{
    inline int Photo(const FCompanySimulation& Sim,int Job)
    {
        const int Buyer=Sim.Foundry().Cards[Job].Buyer;
        const int Memory=Sim.JobBoard(Job).MemoryGB;
        const int Index=Buyer ? Buyer : Memory==4 ? 6 : Memory==8 ? 7 : 0;
        const int FirstRetail=Sim.JobCount()-BoardCount;
        const int Stripe=Job<FirstRetail ? Sim.FirstEdition().Stripe[Job] : Sim.Brand().Stripe[Job-FirstRetail];
        return Index+8*(Sim.Foundry().Fans(Job)-1+3*Stripe);
    }

    inline FString Model(const FCompanySimulation& Sim,int Job)
    {
        const int FirstRetail=Sim.JobCount()-BoardCount;
        const char* ModelName=Job<FirstRetail ? Sim.FirstEdition().Models[Job] : Sim.Brand().Models[Job-FirstRetail];
        return FString(UTF8_TO_TCHAR(ModelName));
    }
}

bool Vectra::AfterHours::FPhotoStudio::Develop39(AActor* Office,const FCompanySimulation& Company,int Job)
{
    if(!IsValid(Office) || Job<0 || Job>=Company.ApprovedCount()) return false;
    UTexture2D* Photo=VectraUI::CustomerSnapshot(Keepsake39::Photo(Company,Job));
    if(!Photo || !Photo->GetResource() || !FSlateApplication::IsInitialized()) return false;
    using namespace VectraUI;
    auto* Film39=NewObject<UTextureRenderTarget2D>(Office);
    Film39->ClearColor=StudioInk;
    Film39->InitCustomFormat(1280,540,PF_B8G8R8A8,false);
    Film39->UpdateResourceImmediate(true);
    UCanvas* Page39=nullptr;
    FVector2D Size;
    FDrawToRenderTargetContext DrawContext;
    UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(Office,Film39,Page39,Size,DrawContext);
    if(!Page39) return false;
    const FStudioUI UI(Page39,0,0,1);
    const auto& Edition=Company.Foundry().Cards[Job];
    const int Stars=Company.RatingFor(Job);
    const FString Name(UTF8_TO_TCHAR(Company.BuyerName(Job,Edition.Buyer)));
    const auto Model=Keepsake39::Model(Company,Job);
    const FLinearColor StockPaper=Swatch(0xE4DECC);
    UI.Rect(0,0,420,540,StockPaper);
    UI.Rect(50,58,42,8,StudioInk);
    UI.Type(TEXT("BUILD ARCHIVE"),51,107,26,StudioInk,700);
    UI.Type(FString::Printf(TEXT("%02d"),Job+1),176,254,188,StudioInk,700,.5f);
    UI.Type(Model,176,409,32,StudioInk,700,.5f,276);
    UI.Type(FString::Printf(TEXT("%d GB   /   PASSED"),Company.Capacity(Job)),176,466,23,StudioInk,600,.5f);
    // Only 338 texels of the middle panel are exposed. Mat the whole
    // installation inside it so neither end of a three-fan board is cropped.
    UI.Rect(422,0,436,540,StockPaper);
    UI.Type(TEXT("INSTALLED"),640,97,29,StudioInk,700,.5f);
    FCanvasTileItem Tile(FVector2D(473.,176.),Photo->GetResource(),FVector2D(334.,188.),
                        FVector2D(0.,0.),FVector2D(1.,1.),FLinearColor::White);
    UI.Type(UTF8_TO_TCHAR(Company.BuyerBrief(Job,Edition.Buyer)),640,432,20,StudioInk,600,.5f,284);
    Tile.BlendMode=SE_BLEND_Opaque;
    Page39->DrawItem(Tile);
    UI.Type(TEXT("RELAY   /   SCORE"),1104,95,25,StudioMuted,600,.5f);
    UI.Type(FString::FromInt(Company.CustomerScore(Job)),1104,189,73,StudioLime,700,.5f,282);
    for(int I=0;I<5;++I) UI.Rect(975+53*I,291,44,13,I<Stars?StudioLime:StudioRule);
    UI.Type(Name,1104,387,36,StudioWhite,700,.5f,284);
    UI.Type(TEXT("APPROVED"),1104,450,25,StudioMuted,600,.5f);
    UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(Office,DrawContext);
    if(!Wall.Show(Office,Film39)) return false;
    Lens.Framed=-1;
    Award39=uint8(Job+1);
    return true;
}
