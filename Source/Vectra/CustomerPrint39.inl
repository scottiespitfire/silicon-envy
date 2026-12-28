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
        // The studio uses the editing workstation. Slot 6 is Eli's old tower.
        const int Index=Buyer==FEdition::Jules47 ? 2 : Buyer ? Buyer : Memory==4 ? 6 : Memory==8 ? 7 : 0;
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
    const FLinearColor StockPaper=Swatch(0x293838),PaperInk=Swatch(0xDED7C5);
    const FLinearColor Brass=Swatch(0xD4AC70),Quiet=Swatch(0xB6BCAF);
    UI.Rect(0,0,1280,540,StockPaper);
    // Keep the full submitted image within the 338 px centre opening. The
    // deep paper mat replaces the bright full-height cream proof sheet.
    UI.Rect(477,121,326,185,Brass);
    FCanvasTileItem Tile(FVector2D(479.,123.),Photo->GetResource(),FVector2D(322.,181.),
                        FVector2D(0.,0.),FVector2D(1.,1.),FLinearColor::White);
    Tile.BlendMode=SE_BLEND_Opaque;
    Page39->DrawItem(Tile);
    UI.Type(Name,640,354,38,PaperInk,600,.5f,302);
    UI.Type(Model,640,404,28,Quiet,500,.5f,302);
    if(AwardExtras46&1)
    {
        UI.Type(TEXT("CUSTOMER BUILD"),186,111,27,Quiet,600,.5f,283);
        UI.Type(FString::Printf(TEXT("%02d"),Job+1),186,225,127,PaperInk,700,.5f,282);
        UI.Rect(154,321,64,4,Brass);
        UI.Type(Model,186,376,31,PaperInk,600,.5f,294);
        UI.Type(FString::Printf(TEXT("%d GB"),Company.Capacity(Job)),186,425,26,Quiet,500,.5f);
    }
    if(AwardExtras46&2)
    {
        const int Measured=Company.CustomerScore(Job);
        UI.Type(TEXT("RELAY SCORE"),1094,111,27,Quiet,600,.5f,282);
        UI.Type(Measured>0 ? FString::FromInt(Measured) : FString(TEXT("Unrecorded")),
            1094,224,75,PaperInk,700,.5f,290);
        for(int I=0;I<5;++I) UI.Rect(967+53*I,310,42,11,I<Stars ? Brass : StudioRule);
        UI.Type(Name,1094,376,31,PaperInk,600,.5f,289);
        UI.Type(TEXT("APPROVED"),1094,425,26,Quiet,500,.5f);
    }
    UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(Office,DrawContext);
    if(!Wall.Show(Office,Film39,AwardExtras46)) return false;
    Lens.Framed=-1;
    Award39=uint8(Job+1);
    return true;
}
