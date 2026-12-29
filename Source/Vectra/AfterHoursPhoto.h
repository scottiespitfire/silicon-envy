#pragma once
#include "Entertainment.h"
#include "WorkshopBindings.h"
#include "LocalNews.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "AfterHoursLens.h"
#include "PhotoFiles.h"
#include "CompanySimulation.h"
#include "AfterHoursTone.h"
#include "StudioUI.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "Engine/TextureRenderTarget2D.h"
#include "GameFramework/PlayerController.h"
#include "Components/SceneCaptureComponent2D.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "UObject/StrongObjectPtr.h"

namespace Vectra::AfterHours
{
#include "PhotoTriptych.inl"
#include "NightScope.inl"

    struct FPhotoStudio
    {
        FLens Lens;
        FObservatory Scope;
        TStrongObjectPtr<UTextureRenderTarget2D> Live;
        TArray<TStrongObjectPtr<UTexture>> Shots;
        FTriptych Wall;
        uint8 Award39=0;
        uint8 AwardExtras46=0; // Optional left build archive and right Relay score.
        bool Develop39(AActor* Office,const FCompanySimulation& Company,int Job);

        FAlbumIndex Index{};
        int32 Slot=INDEX_NONE;
        bool Changed=false;
        bool Tried[FLens::Capacity]{};
        static_assert(FLens::Capacity==FAlbumIndex::Capacity);
        TWeakObjectPtr<USceneCaptureComponent2D> Finder;
        TWeakObjectPtr<UProceduralMeshComponent> Print;
        TWeakObjectPtr<UMaterialInstanceDynamic> Paper;
        double NextRefresh=0., MessageEnd=0.;
        FString Message;
        static constexpr int Width=Film::Width,Height=Film::Height;

        void Stop()
        {
            if(auto* Capture=Finder.Get()) Capture->DestroyComponent();
            Finder.Reset();
            Scope.Active=false;
            Live.Reset();
            Lens.Reviewing=Lens.RemovePending=false;
            NextRefresh=MessageEnd=0.;
        }
        ~FPhotoStudio()
        {
            Stop();
            if(auto* Picture=Print.Get())
                if(IsValid(Picture->GetWorld()) && !Picture->GetWorld()->bIsTearingDown) Picture->DestroyComponent();
        }

        UTextureRenderTarget2D* NewFilm()
        {
            auto* Result=NewObject<UTextureRenderTarget2D>();
            Result->ClearColor=FLinearColor::Black;
            Result->InitCustomFormat(Width,Height,PF_B8G8R8A8,false);
            Result->UpdateResourceImmediate(true);
            return Result;
        }
        bool Expose(APlayerController* PC,double Clock,bool Shoot)
        {
            if(!FApp::CanEverRender()) return false;
            if(!Finder.IsValid())
            {
                auto* C=NewObject<USceneCaptureComponent2D>(PC);
                C->bCaptureEveryFrame=false;
                C->bCaptureOnMovement=false;
                C->bUseRayTracingIfEnabled=false;
                C->CaptureSource=SCS_FinalColorLDR;
                C->ShowFlags.SetMotionBlur(false);
                C->ShowFlags.SetTemporalAA(false);
                C->ShowFlags.SetScreenSpaceReflections(false);
                C->RegisterComponent();
                Finder=C;
            }
            auto* C=Finder.Get();
            if(!C) return false;
            if(!Live.IsValid()) Live.Reset(NewFilm());
            if(!Shoot && NextRefresh>Clock && C->TextureTarget==Live.Get()) return true;
            FVector Origin;
            FRotator Aim;
            PC->GetPlayerViewPoint(Origin,Aim);
            C->SetWorldLocationAndRotation(Origin,Aim);
            C->FOVAngle=Lens.Degrees();
            C->PostProcessBlendWeight=1.f;
            auto& PP=C->PostProcessSettings;
            PP.bOverride_AutoExposureBias=true;
            PP.AutoExposureBias=Lens.Light*.5f;
            PP.bOverride_DepthOfFieldFocalDistance=true;
            PP.DepthOfFieldFocalDistance=Lens.Distance();
            PP.bOverride_DepthOfFieldFstop=true;
            PP.DepthOfFieldFstop=2.8f;
            C->TextureTarget=Live.Get();
            C->CaptureScene();
            NextRefresh=Clock+1./15.;
            if(Shoot)
            {
                C->TextureTarget=nullptr;
                return Keep(Clock);
            }
            return true;
        }
        bool Keep(double Clock)
        {
            FGuid Id;
            if(Slot!=INDEX_NONE)
            {
                TArray<FColor> Pixels;
                if(!ReadExposure(Live.Get(),Pixels) || !Film::Write(Slot,Pixels,Id))
                {
                    Notice(TEXT("Unable to store the photo. Check disk space."),Clock);
                    return true;
                }
            }
            if(!Lens.Add()) return false;
            Index.Frames[Lens.Selected]=Id;
            Changed=true;
            Shots.Emplace(Live.Get());
            Live.Reset();
            return true;
        }

        static bool ReadExposure(UTextureRenderTarget2D* Image,TArray<FColor>& Pixels)
        {
            auto* Target=Image ? Image->GameThread_GetRenderTargetResource() : nullptr;
            if(!Target || !Target->ReadPixels(Pixels) || Pixels.Num()!=Width*Height) return false;
            for(auto& Pixel:Pixels) Pixel.A=255;
            return true;
        }

        UTexture* PictureAt(int32 At)
        {
            if(!Shots.IsValidIndex(At)) return nullptr;
            // A missing file keeps its place. Neither display may silently
            // substitute a different picture. Load other shots only on demand.
            if(!Shots[At].IsValid() && !Tried[At] && Slot!=INDEX_NONE)
            {
                Tried[At]=true;
                TArray<FColor> Pixels;
                if(!Film::Read(Slot,Index.Frames[At],Pixels)) return nullptr;
                auto* Image=UTexture2D::CreateTransient(Width,Height,PF_B8G8R8A8,NAME_None,
                    TConstArrayView64<uint8>(reinterpret_cast<const uint8*>(Pixels.GetData()),Pixels.Num()*sizeof(FColor)));
                if(Image)
                {
                    Image->SRGB=true;
                    Image->NeverStream=true;
                    Image->UpdateResource();
                    Shots[At].Reset(Image);
                }
            }
            return Shots[At].Get();
        }

        FAlbumIndex Snapshot() const
        {
            FAlbumIndex Save=Index;
            Save.Count=uint8(Lens.Count);
            Save.Fridge=uint8(Lens.Pinned+1);
            Save.Wall=uint8(Lens.Framed+1);
            return Save;
        }

        void Restore(int32 Company,const FAlbumIndex& Saved,AActor* Office)
        {
            if(!Saved.Valid() || !Lens.Restore(Saved.Count,Saved.Fridge,Saved.Wall)) return;
            Slot=Company;
            Index=Saved;
            Shots.SetNum(Lens.Count);
            if(Lens.Pinned>=0) ShowFridge(Office,Lens.Pinned);
            if(Lens.Framed>=0) Wall.Show(Office,PictureAt(Lens.Framed));
        }

        bool SaveCopy()
        {
            auto* Image=PictureAt(Lens.Selected);
            if(!Image) return false;
            TArray<FColor> Pixels;
            if(auto* Exposure=Cast<UTextureRenderTarget2D>(Image))
            {
                if(!ReadExposure(Exposure,Pixels)) return false;
            }
            else if(!Film::Read(Slot,Index.Frames[Lens.Selected],Pixels)) return false;
            TArray64<uint8> PNG;
            FImageUtils::PNGCompressImageArray(Width,Height,Pixels,PNG);
            const FString Root=FPaths::ProjectSavedDir()/TEXT("Photos");
            if(!PNG.Num() || !IFileManager::Get().MakeDirectory(*Root,true)) return false;
            const FString Path=Root/(TEXT("CherryHill-")+FGuid::NewGuid().ToString()+TEXT(".png"));
            return FFileHelper::SaveArrayToFile(PNG,*Path,&IFileManager::Get(),FILEWRITE_NoReplaceExisting);
        }

        bool ShowFridge(AActor* Office,int32 At)
        {
            if(At<0)
            {
                if(Print.IsValid()) Print->SetVisibility(false);
                if(Paper.IsValid()) Paper->SetTextureParameterValue(TEXT("SlateUI"),nullptr);
                return true;
            }
            auto* Chosen=PictureAt(At);
            if(!Office || !Chosen) return false;
            if(!Print.IsValid())
            {
                // The refrigerator hinge is a direct child of the apartment
                // root. Never attach a photo to a task parcel or printer.
                USceneComponent* Hinge=nullptr;
                TInlineComponentArray<USceneComponent*> RoomNodes(Office);
                for(auto* Part:RoomNodes)
                    if(Part && Part->GetAttachParent()==Office->GetRootComponent() &&
                        Part->GetRelativeLocation().Equals(FVector(-114,159,10),.01))
                    { Hinge=Part; break; }
                if(!Hinge) return false;
                auto* Sheet=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Opaque.Widget3DPassThrough_Opaque"));
                if(!Sheet) return false;
                auto* Mesh=NewObject<UProceduralMeshComponent>(Office);
                Mesh->SetupAttachment(Hinge);
                Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Mesh->SetCanEverAffectNavigation(false);
                Mesh->SetCastShadow(false);
                // Top edge slides under the existing orange paw magnet.
                const TArray<FVector> Corners={{28,-2.18,51.5},{4,-2.18,51.5},{4,-2.18,38},{28,-2.18,38}};
                const TArray<int32> Tri={0,2,1,0,3,2};
                const TArray<FVector2D> UV={{0.,0.},{1.,0.},{1.,1.},{0.,1.}};
                TArray<FVector> N;
                N.Init(-FVector::RightVector,4);
                Mesh->CreateMeshSection(0,Corners,Tri,N,UV,TArray<FColor>(),TArray<FProcMeshTangent>(),false);
                auto* Ink=UMaterialInstanceDynamic::Create(Sheet,Mesh);
                if(!Ink) return false;
                Ink->SetVectorParameterValue(TEXT("TintColorAndOpacity"),FLinearColor::White);
                Ink->SetVectorParameterValue(TEXT("BackColor"),FLinearColor::Black);
                Mesh->SetMaterial(0,Ink);
                Mesh->RegisterComponent();
                Print=Mesh;
                Paper=Ink;
            }
            if(!Paper.IsValid() || !Print.IsValid()) return false;
            Print->SetVisibility(true);
            Paper->SetTextureParameterValue(TEXT("SlateUI"),Chosen);
            return true;
        }
        bool Pin(AActor* Office)
        {
            const int32 At=Lens.Pinned==Lens.Selected ? -1 : Lens.Selected;
            if(!ShowFridge(Office,At)) return false;
            Lens.Pinned=At;
            Changed=true;
            return true;
        }
        bool Frame(AActor* Office)
        {
            if(Lens.Framed==Lens.Selected) Wall.Clear();
            else if(!Wall.Show(Office,PictureAt(Lens.Selected))) return false;
            Award39=0;
            AwardExtras46=0;
            Changed=Lens.ToggleFrame();
            return Changed;
        }
        void Remove(AActor* Office,double Clock)
        {
            const int32 Was=Lens.Selected;
            const bool OnDoor=Lens.Pinned==Was, OnWall=Lens.Framed==Was;
            if(!Lens.Discard()) return;
            if(OnDoor) ShowFridge(Office,-1);
            if(OnWall) Wall.Clear();
            for(int32 I=Was;I<Lens.Count;++I)
            {
                Index.Frames[I]=Index.Frames[I+1];
                Tried[I]=Tried[I+1];
            }
            Tried[Lens.Count]=false;
            Index.Frames[Lens.Count]=FGuid();
            Shots.RemoveAt(Was);
            Changed=true;
            Notice(TEXT("Removed from the album. Exported files are unchanged."),Clock);
        }
        void Notice(const TCHAR* Words,double Clock){Message=Words; MessageEnd=Clock+2.;}
    };

    inline bool Camera(FEntertainment& App,UCanvas* Canvas,APlayerController* Player,bool Allowed,double Clock,AActor* Office,int32 ActiveSlot,const FInWorldTime& SkyTime,bool Still,bool WallReady,const Vectra::FWorkshopBindings& Keys,bool OpenCamera=false,bool OpenAlbum=false)
    {
        const auto Raw=[&](const FKey& K){return Player->WasInputKeyJustPressed(K);};
        const bool Switch=OpenCamera || Raw(Keys.Key(EKeys::F8));
        const bool AlbumSwitch=OpenAlbum || Raw(Keys.Key(EKeys::F7));
        if(Allowed && App.CameraActive && App.CameraRoll && App.CameraRoll->Lens.RemovePending && Raw(EKeys::Escape))
        {
            App.CameraRoll->Lens.RemovePending=false;
            App.CameraRoll->MessageEnd=0.;
            return true;
        }
        if(App.CameraActive && App.CameraRoll && App.CameraRoll->Scope.Active &&
            !App.CameraRoll->Lens.Reviewing && !FObservatory::Dark(SkyTime))
        {
            App.CameraRoll->Stop();
            App.CameraActive=false;
            return true;
        }
        if(App.CameraActive && (!Allowed || Switch || Raw(EKeys::Escape) || Raw(EKeys::F10)))
        {
            if(App.CameraRoll) App.CameraRoll->Stop();
            App.CameraActive=false;
            return Allowed && !Raw(EKeys::F10);
        }
        if(!Allowed) return false;
        if(!App.CameraActive && !Switch && !AlbumSwitch) return false;
        if(!App.CameraRoll) App.CameraRoll=MakeShared<FPhotoStudio>();
        App.CameraActive=true;
        auto& Studio=*App.CameraRoll;
        Studio.Slot=ActiveSlot;
        auto& Lens=Studio.Lens;
        auto& Scope=Studio.Scope;
        // A bound button can open the view, but that press cannot also
        // expose, delete, export or adjust the first frame.
        const bool LiveInput=!Switch && !AlbumSwitch;
        const auto Hit=[&](const FKey& K){return LiveInput && Raw(Keys.Photo(K));};
        const auto Pointer=[&](const FKey& K){return LiveInput && Raw(Keys.Pointer(K));};
        const auto Caption=[&](const FKey& K){return Keys.PhotoLabel(K);};
        const FString AlbumKey=Keys.Label(EKeys::F7);
        const auto AlbumNotice=[&](const TCHAR* Status)
        {
            Studio.Notice(*FString::Printf(TEXT("%s    /    %s to review"),Status,*AlbumKey),Clock);
        };
        if(AlbumSwitch)
        {
            Lens.Toggle();
            Studio.MessageEnd=0.;
        }
        UTexture* Picture=nullptr;
        if(Lens.Reviewing)
        {
            if(Hit(EKeys::Left) || Hit(EKeys::Right))
            {
                Lens.Browse(Hit(EKeys::Right) ? 1 : -1);
                Studio.MessageEnd=0.;
            }
            else if(Lens.Count && Hit(EKeys::Delete))
            {
                Studio.Remove(Office,Clock);
            }
            else if(Lens.Count && Hit(EKeys::F))
            {
                Lens.RemovePending=false;
                const bool Done=WallReady && Studio.Frame(Office);
                Studio.Notice(!WallReady ? TEXT("Unpack the art carton first") : !Done ? TEXT("Photo unavailable") : Lens.Framed<0 ? TEXT("Original wall art restored") :
                    TEXT("Hung across the three living room frames"),Clock);
            }
            else if(Lens.Count && Hit(EKeys::F6))
            {
                Lens.RemovePending=false;
                Studio.Notice(Studio.SaveCopy() ? TEXT("PNG saved in Saved/Photos") : TEXT("Unable to export this photo"),Clock);
            }
            else if(Lens.Count && Hit(EKeys::P))
            {
                Lens.RemovePending=false;
                const bool Done=Studio.Pin(Office);
                Studio.Notice(!Done ? TEXT("Fridge unavailable") : Lens.Pinned<0 ? TEXT("Photo unpinned") : TEXT("Pinned to the fridge"),Clock);
            }
            Picture=Studio.PictureAt(Lens.Selected);
        }
        else if(Scope.Active)
        {
            if(!FObservatory::Dark(SkyTime))
            {
                Studio.Stop();
                App.CameraActive=false;
                return true;
            }
            const auto Previous=Scope;
            if(LiveInput) Scope.Aim(Player,Clock,Keys);
            const bool Release=Pointer(EKeys::LeftMouseButton) || Hit(EKeys::Enter);
            const bool Refresh=!Scope.Valid || !Studio.Live.IsValid() || Scope.Offset!=Previous.Offset ||
                Scope.Zoom!=Previous.Zoom || Scope.Target!=Previous.Target ||
                Scope.Trail!=LocalNews::Meteors(SkyTime) || (!Still && Scope.Trail && Clock>=Studio.NextRefresh);
            if(!Studio.Live.IsValid()) Studio.Live.Reset(Studio.NewFilm());
            const bool Rendered=!Refresh || Scope.Render(Player,Studio.Live.Get(),SkyTime,Still);
            Scope.Valid=Rendered;
            if(Refresh) Studio.NextRefresh=Clock+1./20.;
            Picture=Studio.Live.Get();
            if(!Rendered) Studio.Notice(TEXT("Telescope unavailable"),Clock);
            else if(Release && Lens.Count>=FLens::Capacity) AlbumNotice(TEXT("Album full"));
            else if(Release)
            {
                const int32 Before=Lens.Count;
                Studio.Keep(Clock);
                if(Lens.Count>Before) AlbumNotice(TEXT("Added to album"));
            }
        }
        else
        {
            Lens.Adjust(int(Pointer(EKeys::MouseScrollUp)||Hit(EKeys::Up))-int(Pointer(EKeys::MouseScrollDown)||Hit(EKeys::Down)),
                int(Hit(EKeys::Right))-int(Hit(EKeys::Left)),int(Hit(EKeys::Equals))-int(Hit(EKeys::Hyphen)));
            if(Hit(EKeys::G)) Lens.Grid=!Lens.Grid;
            const bool Release=Pointer(EKeys::LeftMouseButton) || Hit(EKeys::Enter);
            const bool Take=Release && Lens.Count<FLens::Capacity;
            const int32 Before=Lens.Count;
            if(!Studio.Expose(Player,Clock,Take)) Studio.Notice(TEXT("Camera unavailable"),Clock);
            else if(Lens.Count>Before) AlbumNotice(TEXT("Added to album"));
            else if(Release && !Take) AlbumNotice(TEXT("Album full"));
            Picture=Lens.Count>Before ? Studio.Shots.Last().Get() : Studio.Live.Get();
        }
        App.PhotoCount=Lens.Count;
        App.PinnedPhoto=Lens.Pinned;
        const float Scale=FMath::Min(Canvas->SizeX/1600.f,Canvas->SizeY/900.f);
        const float Left=(Canvas->SizeX-1600.f*Scale)*.5f,Top=(Canvas->SizeY-900.f*Scale)*.5f;
        const VectraUI::FStudioUI UI(Canvas,Left,Top,Scale);
        UI.Rect(-Left/Scale,-Top/Scale,Canvas->SizeX/Scale,Canvas->SizeY/Scale,VectraUI::StudioInk);
        UI.Type(Lens.Reviewing?TEXT("PHOTO ALBUM"):Scope.Active ? TEXT("TELESCOPE") : TEXT("VIEWFINDER"),74,48,28,VectraUI::StudioWhite,700);
        UI.Type(Lens.Reviewing?FString::Printf(TEXT("%s album    /    %s exports a separate copy"),
            ActiveSlot>=0 ? TEXT("Company") : TEXT("Session"),*Caption(EKeys::F6)):
            Scope.Active ? FString::Printf(TEXT("%s    /    %dx    /    %s"),FObservatory::Name(Scope.Target),
                FMath::RoundToInt(Scope.Power()*40.f),*LocalNews::SkyGuide(SkyTime)) :
            FString::Printf(TEXT("%d mm focus     %d deg     EV %+.1f"),int(Lens.Distance()*10),int(Lens.Degrees()),Lens.Light*.5),
            800,48,21,VectraUI::StudioBody,600,.5f,790);
        UI.Type(FString::Printf(TEXT("%d / 8    ESC   Close"),Lens.Count),1526,48,22,VectraUI::StudioMuted,600,1);
        if(Picture)
        {
            Canvas->K2_DrawTexture(Picture,{Left+160*Scale,Top+85*Scale},{1280*Scale,720*Scale},{0,0},{1,1},
                FLinearColor::White,BLEND_Opaque,0.f,{0,0});
            if(!Lens.Reviewing && Scope.Active) Scope.Overlay(Canvas,Left,Top,Scale);
            else if(!Lens.Reviewing && Lens.Grid)
            {
                const FLinearColor Guide(1.f,1.f,1.f,.29f);
                for(int I=1;I<3;++I)
                {
                    UI.Rect(160+1280.f*I/3.f,85,1,720,Guide);
                    UI.Rect(160,85+240.f*I,1280,1,Guide);
                }
            }
        }
        else UI.Body(Lens.Reviewing ? (Lens.Count ? TEXT("Photo unavailable. Restore its file or remove this entry.") :
            FString::Printf(TEXT("No photos yet. Press %s to frame a shot."),*AlbumKey)) : TEXT("Opening camera"),800,450,30,VectraUI::StudioBody,.5f);
        if(Lens.Reviewing && Lens.Count)
        {
            UI.Type(FString::Printf(TEXT("%02d"),Lens.Selected+1),80,415,29,VectraUI::StudioWhite,700,.5f);
            if(Lens.Pinned==Lens.Selected) UI.Type(TEXT("FRIDGE"),80,454,18,VectraUI::StudioLime,600,.5f);
            if(Lens.Framed==Lens.Selected) UI.Type(TEXT("WALL"),80,481,18,VectraUI::StudioLime,600,.5f);
        }
        if(Clock<Studio.MessageEnd || Lens.RemovePending)
        {
            UI.Rect(380,727,840,54,VectraUI::StudioInk);
            UI.Body(Lens.RemovePending ? FString::Printf(TEXT("Press %s again to remove this photo. Esc cancels."),*Caption(EKeys::Delete)) : Studio.Message,800,754,23,VectraUI::StudioLime,.5f,804);
        }
        const FString Direction=Caption(EKeys::Left)+TEXT(" / ")+Caption(EKeys::Right);
        const FString Shoot=Keys.Label(EKeys::LeftMouseButton)+TEXT(" / ")+Caption(EKeys::Enter);
        FString Hints;
        if(Lens.Reviewing)
            Hints=FString::Printf(TEXT("%s   Browse     %s   Fridge     %s   Wall     %s   Export PNG     %s   Remove     %s   Return"),
                *Direction,*Caption(EKeys::P),*Caption(EKeys::F),*Caption(EKeys::F6),*Caption(EKeys::Delete),*AlbumKey);
        else if(Scope.Active)
            Hints=FString::Printf(TEXT("1-5   Target     %s + Up / Down   Aim     %s   Zoom     %s   Guides     Home   Center     %s   Shoot     %s   Album"),
                *Direction,*Keys.PointerLabel(),*Caption(EKeys::G),*Shoot,*AlbumKey);
        else
            Hints=FString::Printf(TEXT("%s   Shoot     %s   Zoom     %s   Focus     %s / %s   Exposure     %s   Grid     %s   Album"),
                *Shoot,*Keys.PointerLabel(),*Direction,*Caption(EKeys::Hyphen),*Caption(EKeys::Equals),*Caption(EKeys::G),*AlbumKey);
        UI.Type(Hints,800,852,23,VectraUI::StudioWhite,600,.5f,1500);
        return true;
    }
}
