    // A short, isolated recording for Tools/CheckApartmentMix.py. No radio or
    // environment under the contact checks, so music cannot hide missing cues.
    if (FParse::Param(FCommandLine::Get(),TEXT("VectraApartmentReview")))
    {
        if (!PlayerOwner || !IsValid(Office.Get()) || bRouteAudio || RadioChannel || BenchVoice || Environment.Voices())
        {
            UE_LOG(LogTemp,Error,TEXT("Apartment review requires an isolated mixer"));
            FPlatformMisc::RequestExit(false);
            return;
        }
        Vectra::PrimeWorkshopAudio(GetWorld());
        constexpr float Start=.75f;
        At(Start,[this](){ Mixer::StartRecordingOutput(this,88.f); });
        const auto OK=MakeShared<bool>(true);
        using FFood=Vectra::EFridgeCue;
        using FCounterSound=Vectra::EKitchenCue;
        auto Food=[this,&At,OK](float T,FFood Event)
        {
            At(Start+T,[this,OK,Event](){
                if (!Vectra::PlayFridgeCue(GetWorld(),Event)) *OK=false;
            });
        };
        auto KitchenEvent=[this,&At,OK](float T,FCounterSound Event)
        {
            At(Start+T,[this,OK,Event](){
                if (!Vectra::PlayKitchenCue(GetWorld(),Event,1.f)) *OK=false;
            });
        };
        Food(.50f,FFood::LiftTin);
        Food(1.20f,FFood::ReturnTin);
        Food(1.90f,FFood::FillBowl);
        Food(2.90f,FFood::Apple);
        Food(3.80f,FFood::Juice);
        KitchenEvent(4.90f,FCounterSound::FillCan);
        KitchenEvent(7.10f,FCounterSound::CanDown);
        KitchenEvent(7.80f,FCounterSound::FillCup);
        KitchenEvent(10.10f,FCounterSound::FillPan);
        KitchenEvent(12.80f,FCounterSound::FillTank);
        // A second bite and drink exercise variation. The test is independent of the
        // fridge interaction and does not establish that the animation is correct.
        Food(15.10f,FFood::Apple);
        Food(15.90f,FFood::Juice);
        for (int32 Stage=1;Stage<=5;++Stage)
            At(Start+17.f+.7f*(Stage-1),[this,Stage](){Vectra::PlayAssembly(GetWorld(),Stage,false);});
        At(Start+20.50f,[this](){Vectra::PlayThermalPrep(GetWorld(),false,1,false);});
        At(Start+21.30f,[this](){Vectra::PlayThermalPrep(GetWorld(),true,4,false);});
        At(Start+22.60f,[this](){Vectra::PlayRatchet(GetWorld(),1,.42f,false);});
        At(Start+23.40f,[this](){Vectra::PlayRatchet(GetWorld(),1,.42f,true);});
        At(Start+24.20f,[this](){Vectra::PlayPack(GetWorld());});
        At(Start+25.30f,[this](){Vectra::PlayPrint(GetWorld());});
        At(Start+26.90f,[this](){Vectra::PlayLabelPeel(GetWorld());});
        At(Start+27.70f,[this](){Vectra::PlaySeal(GetWorld());});
        // Compare the same print at half gain and check the zero-effects case.
        // This is the effects slider only. It does not simulate pressing M.
        const float PriorLevel=Vectra::FxGain(GetWorld());
        At(Start+28.90f,[this,PriorLevel](){
            Vectra::SetFxGain(GetWorld(),.5f*PriorLevel);
            Vectra::PlayPrint(GetWorld());
        });
        At(Start+30.60f,[this,OK](){
            Vectra::SetFxGain(GetWorld(),0.f);
            if (Vectra::PlayFridgeCue(GetWorld(),FFood::LiftTin) ||
                Vectra::PlayKitchenCue(GetWorld(),FCounterSound::FillCan,1.f)) *OK=false;
            Vectra::PlayPrint(GetWorld());
            Vectra::PlayAssembly(GetWorld(),1,false);
        });
        At(Start+32.30f,[this,PriorLevel,OK](){
            Vectra::SetFxGain(GetWorld(),PriorLevel);
            if (!Vectra::PlayFridgeCue(GetWorld(),FFood::LiftTin)) *OK=false;
        });
        // Layer real production voices for a headroom check.
        At(Start+33.f,[this,OK](){
            RadioChannel=Vectra::StartRadio(GetWorld(),1);
            if (!RadioChannel) { *OK=false; return; }
            Vectra::UpdateRadio(RadioChannel,1,.70f);
            if (!Vectra::PlayPrint(GetWorld())) *OK=false;
            if (!Vectra::PlayKitchenCue(GetWorld(),FCounterSound::Boil,1.f)) *OK=false;
            Vectra::PlayDelivery(GetWorld());
        });
        At(Start+33.5f,[this](){Vectra::PlayStep(GetWorld(),Vectra::EFooting::Wood,false,0);});
        At(Start+35.3f,[this](){
            Vectra::StopRadio(RadioChannel);
            RadioChannel=nullptr;
        });
        // Keep the old 36.3 s fixture intact. The manual syringe releases
        // 224 ms after dispatch, independently of the assisted 874 ms stroke.
        At(Start+36.60f,[this](){Vectra::PlayThermalPrep(GetWorld(),true,1,false);});
        // Separate every placement so the actual stereo output can be tested.
        // Match the fixed-ear geometry used by the printer acoustics fixture.
        auto SpatialContact=[this,&At,OK](float T,int32 Index)
        {
            At(Start+T,[this,Index,OK](){
                if (!PlayerOwner || !IsValid(Office.Get())) { *OK=false; return; }
                FVector Ear;
                FRotator Facing;
                PlayerOwner->GetPlayerViewPoint(Ear,Facing);
                const bool Right=(Index%2)!=0;
                const FVector Point=Ear+Facing.RotateVector({48.,Right ? 165. : -165.,0.});
                const FVector Local=Office->GetActorTransform().InverseTransformPosition(Point);
                if (Index<2) Vectra::PlayInstall(GetWorld(),Office.Get(),Local,Right);
                else if (Index<14) Vectra::PlayWorktop(GetWorld(),Office.Get(),Local,Index/2,Right);
#if VECTRA_REVIEW_PLANTS
                else if (Index<16) Vectra::PlayPlanter(GetWorld(),Office.Get(),Local,Right);
                else if (Index==16) Vectra::PlayDeskSettle(GetWorld(),Office.Get(),Local);
                else Vectra::PlayWaterPlant(GetWorld(),nullptr,Office.Get(),Local);
#endif
            });
        };
        for(int32 Index=0;Index<14;++Index) SpatialContact(37.40f+.60f*Index,Index);
        // The bell belongs to Interface. Hearing both strikes with Effects at
        // zero and neither with Interface at zero catches a swapped bus.
        const float PriorNotice=Vectra::NoticeGain(GetWorld());
        At(Start+45.80f,[this](){
            Vectra::SetFxGain(GetWorld(),0.f);
            Vectra::PlayDelivery(GetWorld());
        });
        At(Start+46.90f,[this,PriorLevel](){
            Vectra::SetFxGain(GetWorld(),PriorLevel);
            Vectra::SetNoticeGain(GetWorld(),0.f);
            Vectra::PlayDelivery(GetWorld());
        });
        At(Start+47.95f,[this,PriorNotice](){ Vectra::SetNoticeGain(GetWorld(),PriorNotice); });
        for(int32 I=0;I<4;++I)
            At(Start+48.20f+.50f*I,[this](){Vectra::PlayAssembly(GetWorld(),2,false);});
        At(Start+50.30f,[this](){Vectra::PlayAssembly(GetWorld(),4,true);});
        At(Start+50.90f,[this](){Vectra::PlayAssembly(GetWorld(),3,true);});
#if VECTRA_REVIEW_PLANTS
        SpatialContact(51.65f,14); // Pot, basil harvest and desk, then two soil positions.
        SpatialContact(52.25f,15);
        SpatialContact(52.85f,16);
        SpatialContact(53.45f,17);
        SpatialContact(55.20f,18);
#if VECTRA_REVIEW_HEAT
        auto HeatContacts=MakeShared<Vectra::FContactAudio>();
        At(Start+57.40f,[this,HeatContacts,OK](){
            if (!PlayerOwner) { *OK=false; return; }
            FVector Ear;
            FRotator Facing;
            PlayerOwner->GetPlayerViewPoint(Ear,Facing);
            Vectra::PlayReflow(GetWorld(),Ear+Facing.RotateVector({48.,165.,0.}),*HeatContacts);
            if (HeatContacts->Voices.Num()!=1) *OK=false;
        });
        At(Start+58.60f,[HeatContacts](){ HeatContacts->Pause(true,false); });
        At(Start+59.40f,[HeatContacts](){ HeatContacts->Pause(false,false); });
        // Apple 1 and 2 and can 1 are in the original review. Exercise
        // every remaining choice and the return to the first apple.
        Food(62.40f,FFood::Apple);
        Food(63.15f,FFood::Apple);
        Food(63.90f,FFood::Apple);
        KitchenEvent(64.70f,FCounterSound::FillCan);
        KitchenEvent(66.90f,FCounterSound::FillCan);
        for(int32 I=0;I<3;++I)
        {
            At(Start+69.10f+2.f*I,[this,OK,I](){
                if(!Vectra::PlayKitchenCue(GetWorld(),FCounterSound::Eat,1.f,nullptr,3+I)) *OK=false;
            });
            At(Start+75.05f+.9f*I,[this,OK](){
                if(!Vectra::PlayKitchenCue(GetWorld(),FCounterSound::Sip,1.f,nullptr,2)) *OK=false;
            });
            KitchenEvent(77.85f+1.95f*I,FCounterSound::Pour);
            At(Start+83.70f+.5f*I,[this,OK,I](){
                if(!PlayerOwner) { *OK=false; return; }
                FVector Ear;
                FRotator Facing;
                PlayerOwner->GetPlayerViewPoint(Ear,Facing);
                static const TCHAR* const CameraClicks[]={TEXT("ShutterA"),TEXT("ShutterB"),TEXT("ShutterC")};
                Vectra::PlayFixture(GetWorld(),CameraClicks[I],Ear,.18f);
            });
        }
        constexpr float EndReview=85.5f;
#else
        constexpr float EndReview=57.4f;
#endif
#else
        constexpr float EndReview=52.f;
#endif
        At(Start+EndReview,[this](){
            Mixer::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("ApartmentReview"),FString());
        });
        At(Start+EndReview+2.f,[OK](){
            if (*OK) { UE_LOG(LogTemp,Display,TEXT("VECTRA_APARTMENT_REVIEW_PASS")); }
            else { UE_LOG(LogTemp,Error,TEXT("Apartment review voice or effects gate failed")); }
            FPlatformMisc::RequestExit(false);
        });
        return;
    }
