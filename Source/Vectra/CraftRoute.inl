// Isolated QA only. Use the normal shop, tools, Relay and physical parcel interactions.
// Look places the observer at each workstation. Only travel/wait time is skipped.
    if(FParse::Param(FCommandLine::Get(),TEXT("VectraBenchReview50")))
    {
#include "BenchReview50.inl"
        return;
    }
    Check(.70f,TEXT("fresh Eli request"),[this,&Sim](){
        const auto& Card=Sim.GetOrder().Lab.Board();
        return View==EView::Walk && !Home.FirstSaleVisible() && !ReadMail && Sim.JobCount()==5 && Sim.Tier()==0 &&
            Card.MemoryGB==4 && Card.PackageGB==2 && Card.PowerWatts==60 && Sim.RequiredScore()==8000 &&
            Sim.Cash()==750 && Sim.Kit()==EKit::Empty && !Sim.CartTotal() && Sim.PartsCost()==105 &&
            Sim.Required(2)==2 && Sim.Pieces()==6 && !Sim.PairUnlocked();
    });
    Look(1.88f,-165,-32,5.55f,-16.2f);
    Key(2.17f,EKeys::E);
    Check(2.96f,TEXT("unread desktop invitation"),[this](){return View==EView::Desk && bDesktop && !ReadMail;});
    Key(6.06f,EKeys::Three);
    Check(6.45f,TEXT("orders before the first purchase"),[this](){
        return bOrdersTab && !bWorkshopApp && !ReadMail;
    });
    Click(6.60f,1250,665);
    Click(6.85f,1250,665);
    ReadbackDelay+=.94f;
    const auto MatchesPurchase=[this,&Sim](int32 Count){
        const FName Tags[]={TEXT("EquipBench"),TEXT("EquipPC"),TEXT("EquipMat"),TEXT("EquipDriver"),
            TEXT("EquipPaste"),TEXT("EquipIron"),TEXT("EquipHeat")};
        static_assert(UE_ARRAY_COUNT(Tags)==int32(EquipPrinter));
        if ((Sim.Equipment().Mask & ~WaitingEquipment.Mask)!=((1<<Count)-1) || !Shipping.Printer.IsValid() ||
            Shipping.Printer->IsHidden()!=(Count<=EquipPrinter)) return false;
        for (int32 I=0; I<EquipPrinter; ++I)
        {
            const auto TaggedMeshes=Office->GetComponentsByTag(UPrimitiveComponent::StaticClass(),Tags[I]);
            if (TaggedMeshes.IsEmpty()) return false;
            for (const auto* Part : TaggedMeshes)
                if (CastChecked<UPrimitiveComponent>(Part)->bHiddenInGame!=(I>=Count)) return false;
        }
        return true;
    };
    Check(6.37f,TEXT("empty workshop and physical printer absent"),[this,&Sim,MatchesPurchase](){
        return bWorkshopApp && !Sim.Equipment().Count() && !Walker->bHasBench &&
            Sim.GroceryBudget()==226 && MatchesPurchase(0);
    });
    Shot(6.46f,TEXT("StarterWorkshop.png"));
    for(int32 Item=0;Item<EquipPrinter;++Item)
    {
        Click(6.85f+Item*.43f,1400.,263.+Item*56.);
        Check(7.11f+Item*.43f,TEXT("paid goods stay boxed"),[this,MatchesPurchase,Item](){
            return MatchesPurchase(0) && WaitingEquipment.Count()==Item+1;
        });
    }
    Check(10.21f,TEXT("seven build purchases in transit"),[this,&Sim,MatchesPurchase](){
        return Sim.Equipment().BuildReady() && !Sim.Equipment().Complete() && Sim.Cash()==566 && Sim.CompanyValue()==750 &&
            !Walker->bHasBench && MatchesPurchase(0) && WaitingEquipment.Count()==7;
    });
    Click(10.40f,1450,75);
    Check(10.75f,TEXT("return to desktop"),[this](){return bDesktop && !bWorkshopApp;});
    Key(11.08f,EKeys::Escape);
    At(11.60f,[&Sim](){Sim.Advance(16.);});
    Look(11.75f,-295,-65,-43.4f,-40.f);
    Shot(11.99f,TEXT("StarterEquipment.png"));
    Key(12.08f,EKeys::E);
    Check(12.32f,TEXT("carrying the bench carton"),[this](){return WaitingEquipment.Next()==0;});
    Look(12.45f,-175,460,0.f,-28.f);
    for(int I=0;I<7;++I) {
        Key(12.75f+.38f*I,EKeys::E);
        Check(13.0f+.38f*I,TEXT("unpack each bench item"),[I,MatchesPurchase](){return MatchesPurchase(I+1);});
    }
    Look(16.1f,-165,-32,5.55f,-16.f);
    Check(16.7f,TEXT("workshop ready without printer"),[this,MatchesPurchase](){
        return !WaitingEquipment.Mask && MatchesPurchase(7);
    });
    Key(17.05f,EKeys::E);
    Check(17.92f,TEXT("reopen desktop"),[this](){return View==EView::Desk && bDesktop;});
    ReadbackDelay+=7.40f;
    ReadbackDelay+=8.02f;
    Click(3.12f,1265,145);
    Check(3.44f,TEXT("open Eli in Mail"),[this](){
        return View==EView::Desk && !bDesktop && !bSupplierTab && !bOrdersTab && !bMarketTab &&
            bMailOpen && InboxRow==0 && ReadMail==1;
    });
    Shot(3.55f,TEXT("StarterMail.png"));
    Key(4.36f,EKeys::Enter);
    Check(4.65f,TEXT("parts list without a purchase"),[this,&Sim](){
        return bSupplierTab && !bHouseholdShop && Sim.CartTotal()==0 && Sim.Cash()==566;
    });
    Key(4.80f,EKeys::A);
    Key(5.14f,EKeys::A);
    Check(5.41f,TEXT("two guided lines before memory"),[&Sim](){
        return Sim.CartCount(0)==1 && Sim.CartCount(1)==1 && !Sim.CartCount(2) && Sim.CartTotal()==55;
    });
    Shot(5.55f,TEXT("StarterStore.png"));
    Click(6.38f,1284,640);
    Key(6.74f,EKeys::A);
    Key(7.09f,EKeys::A);
    Check(7.36f,TEXT("two modules and a complete bill"),[&Sim](){
        return Sim.CartReady() && Sim.CartTotal()==105 && Sim.CartCount(2)==2 && Sim.Cash()==566;
    });
    Click(7.51f,1284,712);
    Check(7.86f,TEXT("Eli checkout reserves the next kit"),[this,&Sim](){
        return bOrdersTab && Sim.Kit()==EKit::Ordered && Sim.Cash()==461 &&
            Sim.PartsReserve()==209 && Sim.GroceryBudget()==226;
    });
    Key(8.03f,EKeys::Escape); Key(8.28f,EKeys::Escape);
    At(8.48f,[&Sim](){Sim.Advance(FCompanySimulation::DeliverySeconds);});
    Look(8.62f,-295,-65,-59.f,-46.f);
    Key(8.92f,EKeys::E);
    Check(9.24f,TEXT("open delivered carton"),[this,&Sim](){
        return View==EView::Walk && Sim.Kit()==EKit::Delivered && bCartonOpen && !Sim.UnpackedCount();
    });
    Key(9.45f,EKeys::E,3.64f);
    Check(13.38f,TEXT("five packages contain six components"),[this,&Sim](){
        return Sim.Kit()==EKit::Stored && Sim.UnpackedCount()==6 && Stock && !Stock->IsHidden();
    });
    Look(13.53f,-295,-65,-113.f,-28.f);
    Key(13.83f,EKeys::E);
    Check(14.17f,TEXT("lift organizer"),[this,&Sim](){return Sim.Kit()==EKit::Carried && Carry && !Carry->IsHidden();});
    Shot(14.28f,TEXT("CraftCarry.png"));
    Look(14.38f,-175,460,0.f,-28.f);
    Key(14.71f,EKeys::E);
    Check(15.02f,TEXT("place organizer while standing"),[this,&Sim](){
        return View==EView::Walk && Sim.Kit()==EKit::AtBench;
    });

    Key(15.49f,EKeys::E);
    Check(16.25f,TEXT("enter actual workshop"),[this](){return View==EView::Lab && NeedsStencil();});
    Shot(16.36f,TEXT("CraftMat.png"));
    auto Drop=[this,&At,&Check,&Sim,&Key,KeysOnly](float Time,double X,double Y,int Stage,int Chips){
        if(KeysOnly)
        {
            Key(Time,EKeys::Enter);
            Check(Time+.29f,TEXT("keyboard aligns before fitting"),[this,&Sim,Stage,Chips](){
                return bPartLatched && bBenchKeyPart && (Sim.Fitted()!=Stage || Sim.ChipsFitted()!=Chips);
            });
            Key(Time+.43f,EKeys::Enter);
        }
        else
        {
        At(Time,[this,Stage,Chips](){
            bTestPress=bTestPointer=bTestHeld=true;
            TestPointer=Stage==1 && Chips==0 ? FVector2D(1197,322) : Stage>=3 ? FVector2D(1320,Stage==3 ? 507 : 660) :
                FVector2D(Chips==1 ? 1330 : 1425,322);
        });
        At(Time+.21f,[this,X,Y](){TestPointer=FVector2D(X,Y);});
        Check(Time+.37f,TEXT("part follows the pointer before release"),[this,&Sim,Stage,Chips,X,Y](){
            return View==EView::Lab && bHoldingPart && !bPartLatched && PartPointer.Equals(FVector2D(X,Y),.5) &&
                (Sim.Fitted()!=Stage || Sim.ChipsFitted()!=Chips);
        });
        At(Time+.52f,[this](){bTestHeld=false;});
        }
        Check(Time+.76f,TEXT("seat exactly one part"),[this,&Sim,Stage,Chips](){
            return View==EView::Lab && !bHoldingPart && !bPartLatched && !bDropPart && !bRigConnected &&
                Sim.Fitted()==Stage && Sim.ChipsFitted()==Chips && Turn==0.f && Tilt==0.f;
        });
    };
    auto Stroke=[this,&At,&Key,KeysOnly](float Time,FVector Contact,float Duration,int32 Kind=2){
        const bool Stencil=Kind==0;
        if(KeysOnly)
        {
            Key(Time,EKeys::Enter,Stencil ? .80f : Duration);
            return;
        }
        At(Time,[this,Kind](){
            bTestPress=bTestPointer=bTestHeld=true;
            TestPointer=Kind==0 ? FVector2D(448,438) : Kind==1 ? FVector2D(92,229) :
                Kind==3 ? FVector2D(54,446) : Kind==5 ? FVector2D(107,661) :
                Kind==6 ? FVector2D(185,184) : FVector2D(366,156);
        });
        At(Time+.18f,[this,Contact,Stencil](){
            const auto V=ViewCamera->GetActorQuat().UnrotateVector(BenchPose().TransformPosition(Contact)-ViewCamera->GetActorLocation());
            const double Focal=800./FMath::Tan(FMath::DegreesToRadians(double(ViewCamera->GetCameraComponent()->FieldOfView)*.5));
            TestPointer=FVector2D(800.+V.Y*Focal/V.X+(Stencil ? 140. : 0.),450.-V.Z*Focal/V.X);
        });
        At(Time+Duration,[this](){ bTestHeld=false; });
        At(Time+Duration+.14f,[this](){ bTestPointer=false; });
    };

    Stroke(17.f,{0.,0.,-1.67},1.25f,0);
    Check(18.45f,TEXT("stencil deposited"),[this](){return !NeedsStencil();});
    Drop(18.65f,580,440,1,0);
    Drop(19.67f,561,355,1,1);
    Drop(20.69f,617,355,2,2);
    Shot(21.62f,TEXT("CraftChips.png"));
    // Keyboard access sweeps each physically installed chip to its own temperature.
    Key(22.f,EKeys::Enter,8.4f);
    Check(30.6f,TEXT("all three reflow peaks"),[this,&Sim](){
        UE_LOG(LogTemp,Display,TEXT("CRAFT_QA heat %.1f %.1f %.1f"),ChipReflowTempC[0][0],ChipReflowTempC[0][1],ChipReflowTempC[0][2]);
        return Prep[0]==1 && Sim.CraftMarksForJob(0)==Craft::Joints;
    });
    Stroke(30.84f,MemoryPad(1)+FVector(0.,0.,-1.31),.52f);
    Check(31.55f,TEXT("first VRAM pad"),[this](){return PlacedPads[0].Has(1) && !PlacedPads[0].Has(0);});
    Stroke(31.78f,MemoryPad(0)+FVector(0.,0.,-1.31),.52f);
    Check(32.5f,TEXT("both pads aligned"),[this,&Sim](){
        UE_LOG(LogTemp,Display,TEXT("CRAFT_QA pads %.1f %.1f"),PlacedPadCov[0][0],PlacedPadCov[0][1]);
        return Prep[0]==2 && Sim.CraftMarksForJob(0)==3;
    });
    Key(32.65f,EKeys::Enter,1.f);
    Check(33.85f,TEXT("die covered"),[this,&Sim](){return Prep[0]==3 && AssemblyDefects[0].ThermalPasteCoverage>=.90f && Sim.CraftMarksForJob(0)==7;});
    Shot(33.94f,TEXT("CraftPeel.png"));
    if(KeysOnly) Key(34.12f,EKeys::F);
    else
    {
        At(34.05f,[this](){
            // Grab the visible mesh, independently of the larger PEEL label.
            const FVector Tab=Cooler->GetComponentTransform().TransformPosition({-1.86,3.38,-1.404});
            const FVector V=ViewCamera->GetActorQuat().UnrotateVector(Tab-ViewCamera->GetActorLocation());
            const double Focal40=800./FMath::Tan(FMath::DegreesToRadians(22.));
            TestPointer={800.+V.Y*Focal40/V.X,450.-V.Z*Focal40/V.X};
            bTestPointer=bTestHeld=bTestPress=true;
        });
        At(34.20f,[this](){TestPointer+=FVector2D(75.,-58.);});
        At(34.38f,[this](){bTestHeld=false;});
    }
    Check(34.6f,TEXT("removed backing"),[this,&Sim](){return AssemblyDefects[0].bCoolerFilmRemoved && Sim.CraftMarksForJob(0)==Craft::Prep;});
    Drop(34.84f,580,440,3,2);
    Drop(35.85f,580,440,4,2);
    Shot(36.86f,TEXT("CraftDriver.png"));
    auto Fasten=[this,&At,&Check,&Sim,&Key,KeysOnly](float Start,bool DragFirst){
        for (int32 I=0; I<4; ++I)
        {
            const float T=Start+.75f*I;
            if(KeysOnly) Key(T,EKeys::Enter,.36f);
            else
            {
            At(T,[this,I,DragFirst](){
                const auto V=ViewCamera->GetActorQuat().UnrotateVector(
                    BenchPose().TransformPosition(ScrewPosition((I+2)%4))-ViewCamera->GetActorLocation());
                if (V.X<=0.) return;
                const double Focal=800./FMath::Tan(FMath::DegreesToRadians(
                    double(ViewCamera->GetCameraComponent()->FieldOfView)*.5));
                TestPointer=FVector2D(800.+V.Y*Focal/V.X,450.-V.Z*Focal/V.X);
                bTestPointer=true;
                bTestPress=!(DragFirst && I==0);
                bTestHeld=false;
            });
            At(T+.16f,[this](){bTestPress=bTestPointer=false;});
            }
            Check(T+.60f,TEXT("one manual driver stroke"),[this,&Sim,I,KeysOnly](){
                return View==EView::Lab && Sim.Assembled() && ScrewCount[0]==I+1 &&
                    (KeysOnly || ((ScrewOrder[0]>>(2*I))&3)==(I+2)%4) && IsSecured()==(I==3) && DriverStart<0. && !bRigConnected;
            });
        }
    };

    At(37.21f,[this](){TestPointer={1040,449};bTestPointer=bTestPress=bTestHeld=true;});
    Fasten(37.68f,true);
    Stroke(40.88f,{-5.95,-3.7,-1.47},.5f,5);
    Check(41.93f,TEXT("plug slot power"),[this](){return IsSecured() && bRigConnected;});
    Shot(42.f,TEXT("CraftWired.png"));
    Key(42.4f,EKeys::SpaceBar);
    Check(43.38f,TEXT("Relay ready"),[this,&Sim](){return View==EView::Test && !Sim.IsRunning() && !Sim.HasResult();});
#include "PowerPlayback37.inl"
    Key(43.55f,EKeys::SpaceBar);
    Check(44.17f,TEXT("Relay running"),[&Sim](){return Sim.IsRunning() && Sim.Cash()==461;});
    Shot(47.03f,TEXT("Forecast.png"));
    Check(56.19f,TEXT("earned premium"),[&Sim](){
        UE_LOG(LogTemp,Display,TEXT("CRAFT_QA earned %d net %d cash %d"),Sim.CertifiedPremium(),Sim.ProjectedProfit(0),Sim.Cash());
        return Sim.MeetsSpec() && Sim.ProjectedProfit(0)==108 && Sim.CertifiedPremium()==24 && Sim.Cash()==461;
    });
    Shot(56.30f,TEXT("CraftPass.png"));
    const auto Aim=[this,&At](float T,FVector Local){
        At(T,[this,Local](){const auto R=(Office->GetActorLocation()+Local-Walker->EyeLocation()).Rotation(); Walker->SetLook(R.Yaw,R.Pitch);});
    };
    auto Verify=[&Check,&Sim](float T,const TCHAR* Label,EDispatch Want){
        Check(T,Label,[Want,&Sim](){
            UE_LOG(LogTemp,Display,TEXT("CRAFT_QA shipment %d want %d cash %d"),int(Sim.Dispatch()),int(Want),Sim.Cash());
            return Sim.Dispatch()==Want && Sim.Cash()==(Want<=EDispatch::Packed ? 461 : 435);
        });
    };
    Key(56.34f,EKeys::M);
    Check(56.52f,TEXT("pin before deferred printer checkout"),[&Sim](){return Sim.GetOrder().HasReference();});
    if(Power37) Verify37(56.53f,TEXT("Eli_pin"),[this](){
        return Runs37.Pin.Id==3 && Runs37.Latest==Runs37.Pin && Runs37.Pin.Passed &&
            Runs37.Pin.Premium==24 && Runs37.Previous.Id==2 && Runs37.Previous.FaultTick==154;
    });
    Key(56.56f,EKeys::Escape);
    Key(57.38f,EKeys::E);
    Verify(57.76f,TEXT("lift tested card"),EDispatch::Carrying);
    Look(57.92f,-157,-26,0.f,-20.f);
    Aim(58.07f,{9,53,80});
    Key(58.31f,EKeys::E);
    Verify(58.73f,TEXT("boxed"),EDispatch::Packed);
    Aim(59.f,{20,-14,111});
    Key(59.28f,EKeys::E);
    Key(60.24f,EKeys::Three);
    Check(60.59f,TEXT("printer missing on packed order"),[this,&Sim](){
        return bOrdersTab && Sim.Dispatch()==EDispatch::Packed && Sim.Cash()==461 && !Sim.PrintLabel(Sim.Revision());
    });
    Shot(60.63f,TEXT("NeedPrinter.png"));
    Key(60.93f,EKeys::P);
    Check(61.25f,TEXT("Orders links back to Workshop"),[this](){return bWorkshopApp && GearRow==EquipPrinter;});
    Key(61.60f,EKeys::Enter);
    Check(61.93f,TEXT("late printer saves in transit"),[this,&Sim](){
        FCompanySave Disk;
        if(LoadCompany(2,Disk)!=ESaveStatus::Empty || Sim.Cash()!=435 ||
            WaitingEquipment.Mask!=(1<<EquipPrinter) || Sim.Dispatch()!=EDispatch::Packed) return false;
        SlotStatus[2]=ESaveStatus::Empty;
        Slots[2]=FCompanySave{};
        ActiveSlot=2;
        const bool Written=SaveProgress(true);
        ActiveSlot=INDEX_NONE;
        return Written && LoadCompany(2,Disk)==ESaveStatus::Valid &&
            Disk.Work.Delivery.Mask==(1<<EquipPrinter) && Disk.State.Dispatch==EDispatch::Packed;
    });
    Key(62.2f,EKeys::Escape);
    Key(62.53f,EKeys::Escape);
    At(62.99f,[&Sim](){Sim.Advance(16.f);});
    Look(63.26f,-295,-65,-43.4f,-37.f);
    Key(63.57f,EKeys::E);
    Check(63.84f,TEXT("only the printer arrives"),[this](){return WaitingEquipment.Next()==EquipPrinter;});
    Look(64.03f,-165,-32,5.55f,-16.f);
    Key(64.43f,EKeys::E);
    Check(64.77f,TEXT("printer placed after packing"),[this,MatchesPurchase](){
        return !WaitingEquipment.Mask && MatchesPurchase(8);
    });
    Key(65.05f,EKeys::E);
    Key(66.02f,EKeys::Three);
    ReadbackDelay+=5.88f;
    Key(60.68f,EKeys::P);
    Verify(61.08f,TEXT("printing"),EDispatch::Printed);
    Key(61.41f,EKeys::Escape);
    Key(61.81f,EKeys::Escape);
    Aim(62.67f,{-20,53,83});
    Key(63.58f,EKeys::E);
    Verify(63.93f,TEXT("label collected"),EDispatch::LabelInHand);
    Aim(64.17f,{9,53,80});
    Key(64.48f,EKeys::E);
    Verify(64.85f,TEXT("sealed"),EDispatch::Sealed);
    Key(65.13f,EKeys::E);
    Verify(65.49f,TEXT("take box"),EDispatch::Labelled);
    Look(65.75f,-215,-116,-90.f,-59.f);
    Aim(65.93f,{-220,-190,5});
    Key(66.25f,EKeys::E);
    Verify(66.65f,TEXT("at door"),EDispatch::Staged);
    Key(66.85f,EKeys::E);
    Key(67.27f,EKeys::E);
    Verify(67.62f,TEXT("one pickup booked"),EDispatch::Scheduled);
    At(67.86f,[&Sim](){Sim.Advance(10.f);});
    Check(68.17f,TEXT("one pickup paid"),[&Sim](){return Sim.Cash()==648 && Sim.Statement().Orders==1 && Sim.Dispatch()==EDispatch::Collected;});
    At(68.48f,[&Sim](){Sim.Advance(60.f);});
    Check(68.82f,TEXT("buyer has it"),[&Sim](){return Sim.BuyerTesting() && Sim.Cash()==648;});
    At(69.f,[this](){bWaitForReply=true;});
    Check(69.4f,TEXT("8 GB referral"),[&Sim](){return Sim.FirstApproved() && Sim.Cash()==648 && Sim.CanBeginNextOrder() && Sim.NextBoard().MemoryGB==8;});
    if(Power37) { Nora37(); return; }
    if(FParse::Param(FCommandLine::Get(),TEXT("VectraVentureRoute")))
    {
        At(69.70f,[this,&Sim,Passed](){
            UE_LOG(LogTemp,Display,TEXT("CRAFT_QA STARTER_PASS %d"),int(*Passed));
            SetView(EView::Desk); bDesktop=true;
        });
        Key(70.65f,EKeys::F);
        Key(71.1f,EKeys::Four);
        Check(71.44f,TEXT("catalogued Eli"),[this,&Sim](){
            return VenturePage==3 && Sim.ApprovedCount()==1 && Sim.Foundry().Cards[0].Score>=8000;
        });
        Shot(71.6f,TEXT("FirstEdition.png"));
        Key(72.1f,EKeys::Three);
        Key(72.55f,EKeys::Enter);
        Click(72.95f,215,586);
        Check(73.38f,TEXT("linked study"),[this,&Sim](){
            return VenturePage==2 && Sim.Foundry().Research==33 && Sim.Credits()==0;
        });
        Shot(73.5f,TEXT("Study.png"));
        At(74.f,[this,&Sim,Passed](){ if(!Sim.BeginNextOrder(Sim.Revision())) *Passed=false; else ResetJobTune40(); });
        Key(74.5f,EKeys::One);
        Click(74.95f,841,588);
        Key(75.40f,EKeys::Right);
        Shot(75.8f,TEXT("Quote.png"));
        Key(76.2f,EKeys::Two);
        Click(76.7f,927,450);
        Click(77.2f,685,620);
        Shot(77.66f,TEXT("Plan.png"));
        At(78.1f,[this,&Sim,Passed](){
            FCompanySimulation Roundtrip;
            const bool Accept=VenturePage==1 && Sim.JobIndex()==1 && Sim.BuildSpec().Buyer==2 && Sim.BuildSpec().Bid==5 &&
                Sim.BuildSpec().Cooler==2 && Sim.BuildSpec().Extra && Sim.Required(2)==6 && Sim.BuildSpec().Tech==33 &&
                Roundtrip.Restore(Sim.Snapshot()) && Roundtrip.Foundry()==Sim.Foundry();
            UE_LOG(LogTemp,Display,TEXT("CRAFT_QA FOUNDRY edit=%d buyer=%d bid=%d cooler=%d extra=%d tech=%d"),
                int(Accept),Sim.BuildSpec().Buyer,Sim.BuildSpec().Bid,Sim.BuildSpec().Cooler,Sim.BuildSpec().Extra,Sim.BuildSpec().Tech);
            if(!Accept)*Passed=false;
        });
        Key(78.5f,EKeys::K);
        Shot(79.24f,TEXT("CustomShop.png"));
        At(80.f,[this,&Sim,Passed](){
            if(VenturePage!=-1 || !bSupplierTab) *Passed=false;
            for(int I=0; I<PartCount;++I) Sim.ChangeCart(I,Sim.Required(I),Sim.Revision());
            if(Sim.CartTotal()!=Sim.PartsCost() || !Sim.Checkout(Sim.Revision())) *Passed=false;
            Sim.Advance(16.f);
            Sim.Unpack(Sim.Revision()); Sim.TakeKit(Sim.Revision()); Sim.SetDown(Sim.Revision());
            for(int I=0;I<15 && !Sim.Assembled();++I) Sim.FitNext(Sim.Revision());
            if(!Sim.Assembled()) *Passed=false;
            SetView(EView::Lab);
        });
        Shot(81.4f,TEXT("CustomBoard.png"));
        At(82.f,[&Sim,Passed](){
            FCompanySimulation Loaded;
            UE_LOG(LogTemp,Display,TEXT("CRAFT_QA VENTURE_RESULT %d"),int(*Passed && Loaded.Restore(Sim.Snapshot()) && Loaded.Required(2)==6));
            FPlatformMisc::RequestExit(false);
        });
        return;
    }
    // Keep the subsequent tuned-board fixture distinct from the fresh manual run.
    At(69.70f,[this,Passed,&Sim](){
        UE_LOG(LogTemp,Display,TEXT("CRAFT_QA STARTER_PASS %d"),int(*Passed));
        if(!*Passed || !Sim.BeginNextOrder(Sim.Revision()) || !Sim.SetOption(4,2,Sim.Revision())) { *Passed=false; return; }
        ResetJobTune40();
        for(int I=0;I<PartCount;++I) Sim.ChangeCart(I,Sim.Required(I),Sim.Revision());
        Sim.Checkout(Sim.Revision());
        Sim.Advance(16.f);
        Sim.Unpack(Sim.Revision());
        Sim.TakeKit(Sim.Revision());
        Sim.SetDown(Sim.Revision());
        for(int I=0;I<12 && !Sim.Assembled();++I) Sim.FitNext(Sim.Revision());
        if(!Sim.SetCraft(Craft::Prep,Sim.Revision())) { *Passed=false; return; }
        CurrentAssemblyDefects(1);
        ResetAssemblyDefects(1,false);
        // Use the purchased compound, deposited by ResetAssemblyDefects. Changing
        // the selected tool alone must never change the thermal properties.
        if(!AssemblyDefects[1].bUseLiquidMetal || AssemblyDefects[1].AppliedMetalFraction<.99f ||
           AssemblyDefects[1].bLiquidMetalShort) { *Passed=false; return; }
        ScrewCount[1]=4;
        Prep[1]=3;
        bRigConnected=true; bRiserSeated=false; bTestLog=false; bBenchGuide=false; bCraftEvaluated=false;
        SetView(EView::Test);
        ActiveTuning=Vectra::FGpuTuning{4,95,0,0,6};
    });
    Key(70.8f,EKeys::SpaceBar);
    Shot(73.f,TEXT("CraftTunedLive.png"));
    Shot(81.95f,TEXT("CraftPeak.png"));
    Shot(84.f,TEXT("CraftTuned.png"));
    At(84.6f,[this,Passed,&Sim](){
        UE_LOG(LogTemp,Display,TEXT("CRAFT_QA TUNED score=%d marks=%d premium=%d view=%d secure=%d"),
            Sim.GetOrder().Lab.LastScore(),int(Sim.CraftMarksForJob(1)),Sim.CertifiedPremium(),int(View),int(IsSecured()));
        UE_LOG(LogTemp,Display,TEXT("CRAFT_QA RESULT %d"),int(*Passed && Sim.CertifiedPremium()==54 && Sim.CraftMarksForJob(1)==Craft::Known));
        FPlatformMisc::RequestExit(false);
    });
