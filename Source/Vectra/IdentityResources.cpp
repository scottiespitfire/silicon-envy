#include "IdentityResources.h"

#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/FontFace.h"
#include "Fonts/CompositeFont.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "ImageCore.h"
#include "Misc/CoreDelegates.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"

namespace VectraUI::Identity
{
    // A single family survives HUD and world transitions. The composite's
    // reflected typeface entries keep the individual UFontFace objects alive.
    struct FResources
    {
        TStrongObjectPtr<UFont> Family;
        TStrongObjectPtr<UTexture2D> Logos[2];
        TStrongObjectPtr<UTexture2D> PartArt[5];
        TStrongObjectPtr<UTexture2D> PantryArt[5];
        TStrongObjectPtr<UTexture2D> Installations[8];
        bool bTriedInstall[8]{};
        int32 LastPrint[8]{};
        bool bTriedFamily = false;
        bool bTriedLogo[2]{};
        bool bTriedPart[5]{};
        bool bTriedPantry[5]{};
        const FName Names[3]{TEXT("Medium"), TEXT("SemiBold"), TEXT("Bold")};
        FDelegateHandle ExitHandle;

        FResources()
        {
            ExitHandle = FCoreDelegates::OnEnginePreExit.AddRaw(this, &FResources::Release);
        }

        ~FResources()
        {
            if (ExitHandle.IsValid()) FCoreDelegates::OnEnginePreExit.Remove(ExitHandle);
        }

        void Release()
        {
            // Static destructors can run after UObject shutdown.
            FCoreDelegates::OnEnginePreExit.Remove(ExitHandle);
            ExitHandle.Reset();
            Family.Reset();
            for (auto& Logo : Logos) Logo.Reset();
            for (auto& T : PartArt) T.Reset();
            for (auto& T : PantryArt) T.Reset();
            for(auto& T:Installations) T.Reset();
        }

        void LoadFamily()
        {
            bTriedFamily = true;
            const TCHAR* Files[] = {TEXT("SourceCodePro-Medium.ttf"), TEXT("SourceCodePro-SemiBold.ttf"),
                                    TEXT("SourceCodePro-Bold.ttf")};
            UFont* Font = NewObject<UFont>(GetTransientPackage(), NAME_None, RF_Transient);
            Font->FontCacheType = EFontCacheType::Runtime;
            Font->RuntimeFontSource = ERuntimeFontSource::Asset;
            Font->LegacyFontName = Names[0];
            auto& Composite = Font->GetMutableInternalCompositeFont();
            auto& Faces = Composite.DefaultTypeface.Fonts;
            Faces.Reserve(3);
            for (int32 Index=0; Index<3; ++Index)
            {
                const FString Path = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Identity/Fonts"), Files[Index]);
                TArray<uint8> Bytes;
                if (!FFileHelper::LoadFileToArray(Bytes, *Path, FILEREAD_Silent) || Bytes.Num()<12 ||
                    Bytes[0]!=0 || Bytes[1]!=1 || Bytes[2]!=0 || Bytes[3]!=0)
                {
                    UE_LOG(LogTemp, Warning, TEXT("Identity: invalid or missing %s. Using engine font."), Files[Index]);
                    return;
                }
                // Inline bytes prevent a first-frame fallback measurement while
                // Slate asynchronously opens the file. No editor import required.
                auto* Face = NewObject<UFontFace>(Font, NAME_None, RF_Transient);
                Face->SourceFilename = Path;
                Face->LoadingPolicy = EFontLoadingPolicy::Inline;
                Face->Hinting = EFontHinting::Default;
                Face->FontFaceData->SetData(MoveTemp(Bytes));
#if WITH_EDITORONLY_DATA
                Face->CacheSubFaces();
                if (Face->SubFaces.IsEmpty())
                {
                    UE_LOG(LogTemp, Warning, TEXT("Identity: unreadable %s. Using engine font."), Files[Index]);
                    return;
                }
#endif
                Faces.Emplace_GetRef(Names[Index]).Font = FFontData(Face);
            }
            if (const auto* Default = UEngine::GetLargeFont())
            {
                if (const auto* Base = Default->GetCompositeFont())
                {
                    Composite.FallbackTypeface = Base->FallbackTypeface;
                    Composite.SubTypefaces = Base->SubTypefaces;
                }
            }
            Family.Reset(Font);
            UE_LOG(LogTemp, Display, TEXT("Identity: Source Code Pro Medium / SemiBold / Bold ready"));
        }

        // Build a linear-light, premultiplied-alpha mipmap pyramid so high-res
        // Logo03 art downscales cleanly at title and settings icon sizes.
        static void BuildLinearMipmaps(UTexture2D* Texture)
        {
            if (!Texture || Texture->GetPixelFormat() != PF_B8G8R8A8) return;
            FTexturePlatformData* Data = Texture->GetPlatformData();
            if (!Data || Data->Mips.IsEmpty()) return;
            FTexture2DMipMap& Base = Data->Mips[0];
            int32 W = Base.SizeX, H = Base.SizeY;
            if (W <= 1 || H <= 1 || Data->Mips.Num() > 1) return;
            const int64 Expected = int64(W) * int64(H) * 4;
            const void* Raw = Base.BulkData.LockReadOnly();
            if (!Raw || Base.BulkData.GetBulkDataSize() < Expected)
            {
                Base.BulkData.Unlock();
                return;
            }
            TArray<FColor> Prev;
            Prev.SetNumUninitialized(W * H);
            FMemory::Memcpy(Prev.GetData(), Raw, Expected);
            Base.BulkData.Unlock();

            // Precompute sRGB -> linear lookup once for exact alpha-weighted averaging.
            static float ToLin[256];
            static bool bInit = false;
            if (!bInit)
            {
                for (int32 I = 0; I < 256; ++I)
                    ToLin[I] = FMath::Pow(float(I) / 255.f, 2.2f);
                bInit = true;
            }

            while (W > 1 || H > 1)
            {
                const int32 NW = FMath::Max(1, W / 2);
                const int32 NH = FMath::Max(1, H / 2);
                TArray<FColor> Next;
                Next.SetNumUninitialized(NW * NH);
                for (int32 Y = 0; Y < NH; ++Y)
                {
                    const int32 SY0 = Y * 2;
                    const int32 SY1 = FMath::Min(H - 1, SY0 + 1);
                    for (int32 X = 0; X < NW; ++X)
                    {
                        const int32 SX0 = X * 2;
                        const int32 SX1 = FMath::Min(W - 1, SX0 + 1);
                        float R = 0.f, G = 0.f, B = 0.f, A = 0.f;
                        const int32 Idx[4] = {SY0 * W + SX0, SY0 * W + SX1, SY1 * W + SX0, SY1 * W + SX1};
                        for (int32 K = 0; K < 4; ++K)
                        {
                            const FColor& C = Prev[Idx[K]];
                            const float AF = float(C.A) / 255.f;
                            R += ToLin[C.R] * AF;
                            G += ToLin[C.G] * AF;
                            B += ToLin[C.B] * AF;
                            A += AF;
                        }
                        FColor Out(0, 0, 0, FMath::Clamp(FMath::RoundToInt(A * 63.75f), 0, 255));
                        if (A > 1e-4f)
                        {
                            const float Inv = 1.f / A;
                            Out.R = FMath::Clamp(FMath::RoundToInt(FMath::Pow(R * Inv, 1.f / 2.2f) * 255.f), 0, 255);
                            Out.G = FMath::Clamp(FMath::RoundToInt(FMath::Pow(G * Inv, 1.f / 2.2f) * 255.f), 0, 255);
                            Out.B = FMath::Clamp(FMath::RoundToInt(FMath::Pow(B * Inv, 1.f / 2.2f) * 255.f), 0, 255);
                        }
                        Next[Y * NW + X] = Out;
                    }
                }
                FTexture2DMipMap* Mip = new FTexture2DMipMap(NW, NH, 1);
                Mip->BulkData.Lock(LOCK_READ_WRITE);
                void* Dst = Mip->BulkData.Realloc(int64(NW) * int64(NH) * 4);
                FMemory::Memcpy(Dst, Next.GetData(), int64(NW) * int64(NH) * 4);
                Mip->BulkData.Unlock();
                Data->Mips.Add(Mip);
                Prev = MoveTemp(Next);
                W = NW;
                H = NH;
            }
            Texture->Filter = TF_Trilinear;
            Texture->AddressX = TA_Clamp;
            Texture->AddressY = TA_Clamp;
            Texture->NeverStream = true;
            Texture->SRGB = true;
            Texture->UpdateResource();
        }

        UTexture2D* Logo(bool Icon)
        {
            const int32 Index = Icon ? 1 : 0;
            if (!bTriedLogo[Index])
            {
                bTriedLogo[Index] = true;
                const TCHAR* File = Icon ? TEXT("SE-03-Icon.png") : TEXT("SE-03-Horizontal.png");
                const FString Path = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Identity/Logo03"), File);
                // Runtime image import retains the PNG's straight alpha and
                // uploads the transient texture, including in editor -game.
                if (UTexture2D* Texture = FImageUtils::ImportFileAsTexture2D(Path))
                {
                    Logos[Index].Reset(Texture);
                    BuildLinearMipmaps(Texture);
                    if (!Texture->SRGB)
                    {
                        Texture->SRGB = true;
                        Texture->UpdateResource();
                    }
                    const int32 MipCount = Texture->GetPlatformData() ? Texture->GetPlatformData()->Mips.Num() : 1;
                    UE_LOG(LogTemp, Display, TEXT("Identity: %s %dx%d (%d mips) ready"),
                        File, Texture->GetSizeX(), Texture->GetSizeY(), MipCount);
                }
            }
            return Logos[Index].Get();
        }

        UTexture2D* LoadCardArt(TStrongObjectPtr<UTexture2D>& Slot, bool& bTried, const TCHAR* SubDir, const TCHAR* File)
        {
            if (!bTried)
            {
                bTried = true;
                const FString Path = FPaths::Combine(FPaths::ProjectContentDir(), SubDir, File);
                if (IFileManager::Get().FileExists(*Path))
                {
                    if (UTexture2D* Texture = FImageUtils::ImportFileAsTexture2D(Path))
                    {
                        Slot.Reset(Texture);
                        BuildLinearMipmaps(Texture);
                        if (!Texture->SRGB)
                        {
                            Texture->SRGB = true;
                            Texture->UpdateResource();
                        }
                        const int32 MipCount = Texture->GetPlatformData() ? Texture->GetPlatformData()->Mips.Num() : 1;
                        UE_LOG(LogTemp, Display, TEXT("Identity: %s/%s %dx%d (%d mips) ready"),
                            SubDir, File, Texture->GetSizeX(), Texture->GetSizeY(), MipCount);
                    }
                }
            }
            return Slot.Get();
        }

        UTexture2D* GetPartArt(int32 Id)
        {
            static const TCHAR* Files[5] = {
                TEXT("part_pcb.png"), TEXT("part_gpu.png"), TEXT("part_vram.png"),
                TEXT("part_heatsink.png"), TEXT("part_shroud.png")
            };
            if (Id < 0 || Id >= 5) return nullptr;
            return LoadCardArt(PartArt[Id], bTriedPart[Id], TEXT("Identity/Parts"), Files[Id]);
        }

        UTexture2D* Install(int32 Id)
        {
            // The key encodes the buyer, fan count and stripe from the sold
            // edition. Keep only the last variant for each recipient.
            if(Id<0 || Id>=144) return nullptr;
            const int32 Which=Id%8, Count=1+(Id/8)%3;
            auto& Slot=Installations[Which];
            if(bTriedInstall[Which] && LastPrint[Which]==Id) return Slot.Get();
            LastPrint[Which]=Id;
            bTriedInstall[Which]=true;
            Slot.Reset();
            const FString Root=FPaths::ProjectContentDir()/TEXT("Identity/Customers");
            const FString Photo=Count==2 ? FString::Printf(TEXT("user%d.png"),Which) :
                FString::Printf(TEXT("user%dx%d.png"),Which,Count);
            const FString MaskFile=FString::Printf(TEXT("user%dx%d_mask.png"),Which,Count);
            FImage Scene39,Mask39;
            if(!FImageUtils::LoadImage(*(Root/Photo),Scene39)) return nullptr;
            Scene39.ChangeFormat(ERawImageFormat::BGRA8,EGammaSpace::sRGB);
            if(FImageUtils::LoadImage(*(Root/MaskFile),Mask39) &&
                Mask39.SizeX==Scene39.SizeX && Mask39.SizeY==Scene39.SizeY)
            {
                Mask39.ChangeFormat(ERawImageFormat::BGRA8,EGammaSpace::sRGB);
                constexpr uint32 Tints[]={0x76B900,0x39C5DC,0xF49C45,0xA28BF5,0xE65559,0xDDE3EA};
                const uint32 RGB=Tints[Id/24];
                const FLinearColor Tint=FLinearColor::FromSRGBColor(FColor((RGB>>16)&255,(RGB>>8)&255,RGB&255));
                auto Colors=Scene39.AsBGRA8();
                for(int64 I=0;I<Colors.Num();++I)
                {
                    const uint8 A=Mask39.RawData[I*4];
                    if(A<3) continue;
                    const auto Light=FLinearColor::FromSRGBColor(Colors[I]);
                    const auto Paint=Tint*FMath::Clamp(.25f+Light.GetLuminance()*1.8f,.29f,1.4f);
                    Colors[I]=FMath::Lerp(Light,Paint,float(A)/255.f).ToFColorSRGB();
                    Colors[I].A=255;
                }
            }
            Slot.Reset(UTexture2D::CreateTransient(Scene39.SizeX,Scene39.SizeY,PF_B8G8R8A8,NAME_None,Scene39.RawData));
            if(Slot.IsValid())
            {
                Slot->SRGB=true;
                BuildLinearMipmaps(Slot.Get());
                Slot->UpdateResource();
            }
            return Slot.Get();
        }
        UTexture2D* GetPantryArt(int32 Id)
        {
            static const TCHAR* Files[5] = {
                TEXT("good_coffee.png"), TEXT("good_ramen.png"), TEXT("good_plant.png"),
                TEXT("good_catfood.png"), TEXT("good_pack.png")
            };
            if (Id < 0 || Id >= 5) return nullptr;
            return LoadCardArt(PantryArt[Id], bTriedPantry[Id], TEXT("Identity/Pantry"), Files[Id]);
        }
    };

    static FResources& Resources()
    {
        static FResources Instance;
        return Instance;
    }
}

FSlateFontInfo VectraUI::StudioFace(float Scale, float Height, int32 Weight)
{
    if (!IsInGameThread() || !GEngine || IsEngineExitRequested()) return {};
    auto& Cache = Identity::Resources();
    if (!Cache.bTriedFamily) Cache.LoadFamily();
    // Slate points at 96 dpi. Snap once for matching measurement and drawing.
    const float Points = Scale*Height*.75f;
    const float Size = FMath::IsFinite(Points) ? FMath::RoundToFloat(FMath::Clamp(Points,8.f,512.f)) : 8.f;
    if (Cache.Family)
    {
        const int32 Index = Weight>=650 ? 2 : Weight>=550 ? 1 : 0;
        // Canvas needs the UFont in FontObject, not just an FCompositeFont.
        return FSlateFontInfo(Cache.Family.Get(), Size, Cache.Names[Index]);
    }
    static const FName Mono(TEXT("Mono"));
    if (auto* Font = UEngine::GetMonospaceFont()) return FSlateFontInfo(Font, Size, Mono);
    return FSlateFontInfo(UEngine::GetLargeFont(), Size);
}

UTexture2D* VectraUI::StudioLogo(bool Icon)
{
    if (!IsInGameThread() || !GEngine || IsEngineExitRequested()) return nullptr;
    return Identity::Resources().Logo(Icon);
}

UTexture2D* VectraUI::StudioPartArt(int32 PartId)
{
    if (!IsInGameThread() || !GEngine || IsEngineExitRequested()) return nullptr;
    return Identity::Resources().GetPartArt(PartId);
}

UTexture2D* VectraUI::StudioPantryArt(int32 GoodId)
{
    if (!IsInGameThread() || !GEngine || IsEngineExitRequested()) return nullptr;
    return Identity::Resources().GetPantryArt(GoodId);
}

UTexture2D* VectraUI::CustomerSnapshot(int32 Index)
{
    if(!IsInGameThread() || !GEngine || IsEngineExitRequested()) return nullptr;
    return Identity::Resources().Install(Index);
}
