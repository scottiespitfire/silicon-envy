// Run only under TestCompanySaves in a fresh, isolated QA profile.
if(FParse::Param(FCommandLine::Get(),TEXT("VectraAlbumTest")))
{
    auto Start=[this,&At](float T,int32 Number,bool New)
    {
        At(T,[this,Number,New](){
            SelectedSlot=Number;
            StartSlot(New);
        });
    };
    auto Look=[this,&At](float T,double X,double Y,FVector Target)
    {
        At(T,[this,X,Y,Target](){
            Walker->SetActorLocation(Office->GetActorLocation()+FVector(X,Y,90.));
            auto Face=(Office->GetActorLocation()+Target-Walker->EyeLocation()).Rotation();
            Walker->SetLook(Face.Yaw,Face.Pitch);
        });
    };
    auto Displays=[this](){
        const auto& Roll=Entertainment.CameraRoll;
        return ActiveSlot==0 && !bSaveFailed && Roll && Roll->Lens.Pinned==0 && Roll->Lens.Framed==0 &&
            Roll->Print.IsValid() && Roll->Print->IsVisible() && Roll->Wall.Panels.IsValid() &&
            Roll->Paper.IsValid() && Roll->Wall.Ink.IsValid() &&
            Roll->PictureAt(0) && Roll->Paper->K2_GetTextureParameterValue(TEXT("SlateUI"))==Roll->PictureAt(0) &&
            Roll->Wall.Ink->K2_GetTextureParameterValue(TEXT("SlateUI"))==Roll->PictureAt(0);
    };
    Start(.6f,0,Write);
    if(Write)
    {
        At(.93f,[this](){
            bPatioOpen=true;
            DoorOpen=1.f;
            bWaitForDusk=true;
        });
        Look(1.10f,174.,532.,FVector(309.,488.,135.));
        Key(1.64f,EKeys::E);
        Check(2.04f,TEXT("balcony shower ready for persistent photo"),[this](){
            return Entertainment.CameraActive && Entertainment.CameraRoll &&
                Entertainment.CameraRoll->Scope.Active && Entertainment.CameraRoll->Scope.Trail;
        });
        Key(2.23f,EKeys::LeftMouseButton);
        Check(2.98f,TEXT("actual exposure is in the slot"),[this](){
            const auto& Album=Slots[0].Work.Album;
            TArray<FColor> Pixels;
            if(bSaveFailed || Album.Count!=1 || !Album.Valid() ||
                !Film::Read(0,Album.Frames[0],Pixels) || Pixels.Num()!=1280*720) return false;
            bool Visible=false;
            for(const auto& Sample:Pixels) if(Sample.R>40 && Sample!=Pixels[0]) { Visible=true;break; }
            return Visible && !Film::Read(1,Album.Frames[0],Pixels);
        });
        Key(3.25f,EKeys::F7);
        Key(3.77f,EKeys::P);
        Key(4.22f,EKeys::F);
        Check(4.70f,TEXT("same shot on wall and door"),Displays);
        Shot(4.91f,TEXT("AlbumChosen.png"));
        Escape(5.25f);
        Look(5.65f,-312.,0.,FVector(-424.,0.,155.));
        Shot(6.34f,TEXT("AlbumWall.png"));
        // Capture the prints so a separate damaged image can be tested.
        Key(6.69f,EKeys::F8);
        Key(7.23f,EKeys::Enter);
        Escape(7.84f);
        Check(8.30f,TEXT("company zero owns two immutable prints"),[this,Displays](){
            FCompanySave OnDisk;
            return Displays() && !Entertainment.CameraActive && SaveProgress(true) &&
                LoadCompany(0,OnDisk)==ESaveStatus::Valid && OnDisk.Work.Album.Count==2 &&
                OnDisk.Work.Album.Wall==1 && OnDisk.Work.Album.Fridge==1;
        });
        At(8.56f,[this](){FinishSession(false);});
        Start(9.04f,1,true);
        Check(9.65f,TEXT("new company does not borrow any photos"),[this](){
            return ActiveSlot==1 && !Entertainment.CameraRoll && !Entertainment.PhotoCount && !bSaveFailed &&
                Slots[1].Work.Album==FAlbumIndex{};
        });
        At(9.88f,[this](){FinishSession(false);});
        Check(10.43f,TEXT("damage one isolated test frame only"),[this](){
            const auto& Album=Slots[0].Work.Album;
            TArray<FColor> Pixels;
            return bTitle && Album.Count==2 && Film::DamageFixture(0,Album.Frames[1]) &&
                !Film::Read(0,Album.Frames[1],Pixels) && Film::Read(0,Album.Frames[0],Pixels);
        });
        At(10.85f,[](){
            UE_LOG(LogTemp,Display,TEXT("VECTRA_ALBUMWRITE_PASS"));
            FPlatformMisc::RequestExit(false);
        });
        return;
    }

    Check(1.30f,TEXT("restarted company restores displays and both entries"),[this,Displays](){
        return Displays() && Entertainment.PhotoCount==2 && !Entertainment.CameraActive &&
            Slots[1].Work.Album.Count==0 && !Entertainment.CameraRoll->PictureAt(1);
    });
    Look(1.54f,-312.,0.,FVector(-424.,0.,155.));
    Shot(2.21f,TEXT("AlbumRestart.png"));
    Look(2.55f,-295.,128.,FVector(-424.,0.,155.));
    Shot(3.08f,TEXT("AlbumEdge.png"));
    Look(3.54f,-98.,62.,FVector(-98.,157.,66.));
    Shot(4.18f,TEXT("AlbumDoor.png"));
    Key(4.54f,EKeys::F7);
    Shot(5.15f,TEXT("AlbumMissing.png"));
    Key(5.50f,EKeys::Delete);
    Key(5.96f,EKeys::Delete);
    Check(6.50f,TEXT("discard missing photo keeps good displays"),[this,Displays](){
        return Displays() && Entertainment.PhotoCount==1 && Slots[0].Work.Album.Count==1 &&
            Entertainment.CameraRoll->Lens.Selected==0;
    });
    Key(6.72f,EKeys::F6);
    Check(7.37f,TEXT("export restored image"),[this](){
        return Entertainment.CameraRoll && Entertainment.CameraRoll->Message==TEXT("PNG saved in Saved/Photos");
    });
    Key(7.60f,EKeys::F);
    Check(8.02f,TEXT("restore originals independently of fridge"),[this](){
        return Entertainment.CameraRoll && !Entertainment.CameraRoll->Wall.Panels.IsValid() &&
            Entertainment.CameraRoll->Print.IsValid() && Entertainment.CameraRoll->Print->IsVisible() &&
            Slots[0].Work.Album.Fridge==1 && !Slots[0].Work.Album.Wall;
    });
    Escape(8.25f);
    Look(8.64f,-312.,0.,FVector(-424.,0.,155.));
    Shot(9.31f,TEXT("AlbumOriginal.png"));
    Key(9.66f,EKeys::F7);
    Key(10.15f,EKeys::F);
    Check(10.58f,TEXT("mount it again"),Displays);
    const auto LastId=MakeShared<FGuid>();
    At(10.72f,[this,LastId](){*LastId=Slots[0].Work.Album.Frames[0];});
    Key(10.93f,EKeys::Delete);
    Key(11.35f,EKeys::Delete);
    Check(11.67f,TEXT("deleted frame available to previous backup"),[this,LastId](){
        TArray<FColor> Pixels;
        return !bSaveFailed && Entertainment.CameraRoll && !Entertainment.PhotoCount &&
            !Entertainment.CameraRoll->Wall.Panels.IsValid() && !Entertainment.CameraRoll->Print->IsVisible() &&
            Slots[0].Work.Album==FAlbumIndex{} && Film::Read(0,*LastId,Pixels);
    });
    Check(12.04f,TEXT("retire only after both generations release the print"),[this,LastId](){
        TArray<FColor> Pixels;
        return SaveProgress(true) && !Film::Read(0,*LastId,Pixels);
    });
    At(12.50f,[](){
        UE_LOG(LogTemp,Display,TEXT("VECTRA_ALBUMREAD_PASS"));
        FPlatformMisc::RequestExit(false);
    });
    return;
}
