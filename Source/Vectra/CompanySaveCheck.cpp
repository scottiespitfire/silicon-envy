#include "CompanySave.h"
#include "HomeControls.h"

#if !UE_BUILD_SHIPPING
#include "Misc/CommandLine.h"
#include "Misc/Crc.h"
#include "MayaFixture.h"
#include "PlantPlacement.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

namespace Vectra
{
    bool CheckCompanySaveFiles()
    {
#if UE_BUILD_DEVELOPMENT
        bool Scratch54=false;
#if WITH_DEV_AUTOMATION_TESTS
        FString User54;
        Scratch54=FParse::Param(FCommandLine::Get(),TEXT("UE54Scratch")) &&
            FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User54) && !User54.IsEmpty();
#endif
        if (!Scratch54 && (!FParse::Param(FCommandLine::Get(), TEXT("VectraSaveTest")) ||
            !FParse::Param(FCommandLine::Get(), TEXT("VectraSaveWrite")))) return false;

#define VECTRA_SAVE_REQUIRE(Condition) \
        do { if (!(Condition)) { UE_LOG(LogTemp, Error, TEXT("Save file check failed at line %d: %s"), \
            __LINE__, TEXT(#Condition)); return false; } } while (false)

        // This test owns two empty slots in a fresh QA profile. Slot 0 is
        // reserved for the menu script, including on a failed test.
        constexpr int32 Receipt = 1, Delivery = 2;
        constexpr int32 AfterPrinter=FWorkshopProgress::WorktopBytes+FWorkshopProgress::AfterWorktop;
        constexpr int32 AfterBasil=FWorkshopProgress::AfterHarvest+FWorkshopProgress::AfterScores;
        constexpr int32 AfterEgg=FWorkshopProgress::PrinterBytes+AfterPrinter;
        const FString Folder = FPaths::Combine(FPaths::ProjectSavedDir(), Scratch54 ? TEXT("UE54Scratch") : TEXT("SaveGamesQA"));
        const FString PaidPath = FPaths::Combine(Folder, TEXT("Company2.sav"));
        const FString InboundPath = FPaths::Combine(Folder, TEXT("Company3.sav"));
        const FString BackupPath = InboundPath + TEXT(".bak");
        const auto RefreshCrc=[](TArray<uint8>& Bytes)
        {
            const uint32 Crc=FCrc::MemCrc32(Bytes.GetData(),Bytes.Num()-4);
            for(int I=0;I<4;++I) Bytes[Bytes.Num()-4+I]=uint8(Crc>>(8*I));
        };
        FCompanySimulation Sim;
        FCompanySave Record;
        Record.State = Sim.Snapshot();
        Record.SavedUtc = FDateTime::UtcNow().ToUnixTimestamp();
        Record.ReadMail = 3;
        Record.HomeBits = 0xA34 | (4u<<20) | (5u<<23) | (3u<<26);
        Record.bDeskVisited = true;
        Record.bWindowOpen = true;
        const auto Same = [](const FCompanySave& A, const FCompanySave& B)
        {
            return A.Work == B.Work && A.Fasteners == B.Fasteners && A.HomeBits == B.HomeBits && A.State == B.State && A.ReadMail == B.ReadMail && A.SavedUtc == B.SavedUtc &&
                A.bDeskVisited == B.bDeskVisited && A.bCartonOpen == B.bCartonOpen &&
                A.bPatioOpen == B.bPatioOpen && A.bWindowOpen == B.bWindowOpen &&
                A.bRigConnected == B.bRigConnected;
        };
        const auto Expect = [&](int32 Slot, ESaveStatus Status, const FCompanySave& Expected)
        {
            FCompanySave Value;
            Value.SavedUtc = 123;
            const FCompanySave Sentinel = Value;
            return LoadCompany(Slot, Value) == Status &&
                Same(Value, Status == ESaveStatus::Empty || Status == ESaveStatus::Invalid || Status == ESaveStatus::Newer ? Sentinel : Expected);
        };
        const auto RoundTrip = [&](int32 Slot)
        {
            Record.State = Sim.Snapshot();
            FCompanySave Loaded;
            const auto Before = Sim.Revision();
            return SaveCompany(Slot, Record) && LoadCompany(Slot, Loaded) == ESaveStatus::Valid &&
                Same(Loaded, Record) && Sim.Restore(Loaded.State) &&
                Sim.Revision() != Before && Sim.Snapshot() == Record.State;
        };
        VECTRA_SAVE_REQUIRE(Expect(Receipt, ESaveStatus::Empty, Record));
        VECTRA_SAVE_REQUIRE(Expect(Delivery, ESaveStatus::Empty, Record));
        VECTRA_SAVE_REQUIRE(Expect(-1, ESaveStatus::Invalid, Record) && !SaveCompany(-1, Record));
        VECTRA_SAVE_REQUIRE(Expect(3, ESaveStatus::Invalid, Record) && !SaveCompany(3, Record));

        // Use a non-default V33 product and split equipment shipment. The
        // founder suffix must neither displace those fields nor change cash.
        const auto CheckFounder=[&](const FCompanySave& Existing)
        {
            TArray<uint8> Legacy33;
            VECTRA_SAVE_REQUIRE(Existing.Work.Founder==FFounderProfile{} &&
                FFileHelper::LoadFileToArray(Legacy33,*InboundPath) &&
                Legacy33.Num()>FWorkshopProgress::V34Bytes+16 && Legacy33[4]==FCompanySave::FileVersion);
            // A pre-conversation file starts with no questions. A new answer
            // must survive a disk round trip without changing the company.
            TArray<uint8> Legacy47=Legacy33;
            Legacy47.SetNum(Legacy47.Num()-FWorkshopProgress::V48Bytes);
            Legacy47[4]=47;
            RefreshCrc(Legacy47);
            FCompanySave Talk52=Existing;
            Talk52.Work.JulesTopics=0x95;
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Legacy47,*InboundPath) &&
                Expect(Delivery,ESaveStatus::Valid,Existing) && SaveCompany(Delivery,Talk52) &&
                Expect(Delivery,ESaveStatus::Valid,Talk52));
            // The 0.21.47 wire format ended after the wall print options.
            TArray<uint8> Legacy45=Legacy33;
            Legacy45.SetNum(Legacy45.Num()-FLiving48::Bytes-FLiving48::ExtraBytes-FWorkshopProgress::V48Bytes);
            Legacy45[4]=45;
            RefreshCrc(Legacy45);
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Legacy45,*InboundPath) &&
                Expect(Delivery,ESaveStatus::Valid,Existing));
            FCompanySave Local48=Existing;
            VECTRA_SAVE_REQUIRE(Local48.Work.Living48.Start(2) && Local48.Work.Living48.HandleDoor() &&
                Local48.Work.Living48.Bench(0) && SaveCompany(Delivery,Local48) &&
                Expect(Delivery,ESaveStatus::Valid,Local48));
            // Existing in-progress v46 jobs keep their rack and agreed price.
            TArray<uint8> Legacy46;
            VECTRA_SAVE_REQUIRE(FFileHelper::LoadFileToArray(Legacy46,*InboundPath));
            Legacy46.SetNum(Legacy46.Num()-FLiving48::ExtraBytes-FWorkshopProgress::V48Bytes);
            Legacy46[4]=46;
            RefreshCrc(Legacy46);
            Local48.Work.Living48.Migrate48();
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Legacy46,*InboundPath) &&
                Expect(Delivery,ESaveStatus::Valid,Local48));
            Local48.Work.Living48.Stage=FLiving48::Return;
            VECTRA_SAVE_REQUIRE(!SaveCompany(Delivery,Local48));
            Legacy33.SetNum(Legacy33.Num()-FWorkshopProgress::Post38Bytes);
            Legacy33[4]=38;
            RefreshCrc(Legacy33);
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Legacy33,*InboundPath) &&
                Expect(Delivery,ESaveStatus::Valid,Existing));
            Legacy33.SetNum(Legacy33.Num()-FWorkshopProgress::V38Bytes);
            Legacy33[4]=37;
            RefreshCrc(Legacy33);
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Legacy33,*InboundPath) &&
                Expect(Delivery,ESaveStatus::Valid,Existing));
            Legacy33.SetNum(Legacy33.Num()-FWorkshopProgress::V37Bytes);
            Legacy33[4]=36;
            RefreshCrc(Legacy33);
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Legacy33,*InboundPath) &&
                Expect(Delivery,ESaveStatus::Valid,Existing));
            Legacy33.SetNum(Legacy33.Num()-FWorkshopProgress::V36Bytes);
            Legacy33[4]=35;
            RefreshCrc(Legacy33);
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Legacy33,*InboundPath) &&
                Expect(Delivery,ESaveStatus::Valid,Existing));
            auto Legacy34=Legacy33;
            Legacy34.SetNum(Legacy34.Num()-FWorkshopProgress::V35Bytes);
            Legacy34[4]=34;
            RefreshCrc(Legacy34);
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Legacy34,*InboundPath) &&
                Expect(Delivery,ESaveStatus::Valid,Existing));
            Legacy33.SetNum(Legacy33.Num()-FWorkshopProgress::V34Bytes-FWorkshopProgress::V35Bytes);
            Legacy33[4]=33;
            RefreshCrc(Legacy33);
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Legacy33,*InboundPath) &&
                Expect(Delivery,ESaveStatus::Valid,Existing));

            // Exercise the upgrade when only the backup is readable.
            auto Incomplete=Legacy33;
            Incomplete[4]=34;
            RefreshCrc(Incomplete);
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Legacy33,*BackupPath) &&
                FFileHelper::SaveArrayToFile(Incomplete,*InboundPath) && Expect(Delivery,ESaveStatus::Recovered,Existing));
            auto Arriving=Existing;
            Arriving.Work.Founder={"Ren Hale",5,4,3,2,1,2,1,0};
            TArray<uint8> Archived33;
            VECTRA_SAVE_REQUIRE(SaveCompany(Delivery,Arriving,&Existing,ESaveStatus::Recovered) &&
                Expect(Delivery,ESaveStatus::Valid,Arriving) &&
                FFileHelper::LoadFileToArray(Archived33,*(InboundPath+TEXT(".v33"))) && Archived33==Legacy33);

            auto Inside=Arriving;
            Inside.Work.Founder.Keys=1;
            TArray<uint8> Entered;
            VECTRA_SAVE_REQUIRE(SaveCompany(Delivery,Inside,&Arriving) &&
                Expect(Delivery,ESaveStatus::Valid,Inside) && !SaveCompany(Delivery,Existing,&Arriving) &&
                FFileHelper::LoadFileToArray(Entered,*InboundPath) &&
                Entered.Num()==Legacy33.Num()+FWorkshopProgress::V34Bytes+FWorkshopProgress::V35Bytes+FWorkshopProgress::V36Bytes+FWorkshopProgress::V37Bytes+FWorkshopProgress::V38Bytes+FWorkshopProgress::Post38Bytes && Entered[4]==FCompanySave::FileVersion);
            const int32 ProfileAt=Entered.Num()-4-FWorkshopProgress::V36Bytes-FWorkshopProgress::V37Bytes-FWorkshopProgress::V38Bytes-FWorkshopProgress::Post38Bytes-FWorkshopProgress::V34Bytes-FWorkshopProgress::V35Bytes;
            const int32 ChoicesAt=ProfileAt+21;
            const uint8 ExpectedChoices[]={5,4,3,2,1,2,1,1};
            VECTRA_SAVE_REQUIRE(!FMemory::Memcmp(Entered.GetData()+ProfileAt,Inside.Work.Founder.Name,21) &&
                !FMemory::Memcmp(Entered.GetData()+ChoicesAt,ExpectedChoices,sizeof(ExpectedChoices)));
            auto InvalidFounder=Inside;
            InvalidFounder.Work.Founder.Keys=2;
            VECTRA_SAVE_REQUIRE(!SaveCompany(Delivery,InvalidFounder,&Inside) && Expect(Delivery,ESaveStatus::Valid,Inside));
            const auto RecoverFounder=[&](TArray<uint8> Bytes)
            {
                RefreshCrc(Bytes);
                return FFileHelper::SaveArrayToFile(Bytes,*InboundPath) &&
                    Expect(Delivery,ESaveStatus::Recovered,Arriving);
            };
            const uint8 OutsideRange[]={6,6,5,6,3,3,3,2};
            for(int32 I=0;I<8;++I)
            {
                auto BrokenChoice=Entered;
                BrokenChoice[ChoicesAt+I]=OutsideRange[I];
                VECTRA_SAVE_REQUIRE(RecoverFounder(BrokenChoice));
            }
            for(int32 I=0;I<3;++I)
            {
                auto BadState=Entered;
                BadState[ChoicesAt+8+I]=3;
                VECTRA_SAVE_REQUIRE(RecoverFounder(BadState));
            }
            auto BadName=Entered;
            BadName[ProfileAt+20]='X'; // Hidden data after the terminator.
            VECTRA_SAVE_REQUIRE(RecoverFounder(BadName));
            for(int32 Missing : {1,8,FWorkshopProgress::V34Bytes})
            {
                auto Partial=Entered;
                Partial.SetNum(Partial.Num()-Missing);
                VECTRA_SAVE_REQUIRE(RecoverFounder(Partial));
            }
            VECTRA_SAVE_REQUIRE(SaveCompany(Delivery,Existing,&Arriving,ESaveStatus::Recovered) &&
                Expect(Delivery,ESaveStatus::Valid,Existing));
            UE_LOG(LogTemp,Display,TEXT("VECTRA_FOUNDER_SAVE_PASS V33 archive, profile, keys and recovery"));
            return true;
        };

        {
            FCompanySave Moving;
            auto Shop=FCompanySimulation::NewCompany();
            Moving.State=Shop.Snapshot();
            Moving.SavedUtc=Record.SavedUtc;
            Moving.Work.Seats.PrinterY=72.;
            VECTRA_SAVE_REQUIRE(!SaveCompany(Delivery,Moving) && Expect(Delivery,ESaveStatus::Empty,Moving));
            Moving.Work.Seats.PrinterY=53.;
            VECTRA_SAVE_REQUIRE(Shop.PurchaseEquipment(EquipBench,Shop.Revision()));
            Moving.Work.Delivery.Order(EquipBench,Shop.ElapsedSeconds());
            Shop.Advance(16.f);
            VECTRA_SAVE_REQUIRE(Shop.PurchaseEquipment(EquipPrinter,Shop.Revision()));
            Moving.Work.Delivery.Order(EquipPrinter,Shop.ElapsedSeconds());
            VECTRA_SAVE_REQUIRE(Moving.Work.Delivery.Collect(Shop.ElapsedSeconds(),false));
            Moving.State=Shop.Snapshot();
            // Exercise actual V33 disk fields with non-default pricing, RAM, finish,
            // seller and delivery state together, including a rejected hostile record.
            VECTRA_SAVE_REQUIRE(Shop.Offer(2,5,false,Shop.Revision()) &&
                Shop.SetCapacity(true,Shop.Revision()) && Shop.SetOption(3,2,Shop.Revision()) &&
                Shop.SetOption(4,1,Shop.Revision()) && Shop.SetLook(25,false));
            Moving.State=Shop.Snapshot();
            Moving.Work.Positioned=1;
            Moving.Work.RugX=-184.; Moving.Work.RugY=462.; Moving.Work.RugYaw=105.;
            Moving.Work.Corners[0]=0x4e;
            VECTRA_SAVE_REQUIRE(SaveCompany(Delivery,Moving) && Expect(Delivery,ESaveStatus::Valid,Moving));
            VECTRA_SAVE_REQUIRE(CheckFounder(Moving));
            auto BrokenEdition=Moving;
            BrokenEdition.State.Product.Cards[0].Buyer=3;
            VECTRA_SAVE_REQUIRE(!SaveCompany(Delivery,BrokenEdition) && Expect(Delivery,ESaveStatus::Valid,Moving));
            auto Bad=Moving;
            Bad.Work.Seats.PrinterY=72.; // Paid, still on the van.
            VECTRA_SAVE_REQUIRE(!SaveCompany(Delivery,Bad));
            Bad=Moving;
            Bad.Work.RugY=220.;
            VECTRA_SAVE_REQUIRE(!SaveCompany(Delivery,Bad));
            Bad=Moving; Bad.Work.Delivery.Held=1<<EquipPrinter;
            VECTRA_SAVE_REQUIRE(!SaveCompany(Delivery,Bad));
            Bad=Moving; Bad.Work.Bay=1;
            VECTRA_SAVE_REQUIRE(!SaveCompany(Delivery,Bad)); // The bench is still in hand.
            Bad=Moving; Bad.Work.HasBayPose=1;
            VECTRA_SAVE_REQUIRE(!SaveCompany(Delivery,Bad));
            Bad=Moving;
            Bad.Work.Seats.CustomDesk=true;
            Bad.Work.Seats.DeskY=460.; // Do not strand a boxed bench by occupying its installation point.
            VECTRA_SAVE_REQUIRE(!SaveCompany(Delivery,Bad));
            Bad=Moving; Bad.Work.Corners[1]=0;
            VECTRA_SAVE_REQUIRE(!SaveCompany(Delivery,Bad) && Expect(Delivery,ESaveStatus::Valid,Moving));
            Moving.Work.Delivery.Place();
            Shop.Advance(15.f);
            Moving.State=Shop.Snapshot();
            VECTRA_SAVE_REQUIRE(Moving.Work.Delivery.Collect(Shop.ElapsedSeconds(),true) &&
                SaveCompany(Delivery,Moving) && Expect(Delivery,ESaveStatus::Valid,Moving));
            Bad=Moving;
            Bad.Work.Seats.PrinterY=72.;
            VECTRA_SAVE_REQUIRE(!SaveCompany(Delivery,Bad,&Moving) && Expect(Delivery,ESaveStatus::Valid,Moving));
            auto Installed=Moving;
            Installed.Work.Delivery.Place();
            Installed.Work.Seats.PrinterY=72.;
            VECTRA_SAVE_REQUIRE(SaveCompany(Delivery,Installed,&Moving) && Expect(Delivery,ESaveStatus::Valid,Installed) &&
                Installed.State.Cash==Moving.State.Cash);
            UE_LOG(LogTemp,Display,TEXT("VECTRA_PLACEMENT_SAVE_PASS split arrivals, carry, diagonal rug, fastener order"));

            // The same valid PC shift is forbidden until installation. A
            // carried stack must retain every other carton after placing it.
            const auto RejectBoxedPC=[&](const FCompanySave& Current)
            {
                auto Preview=Current;
                Preview.Work.Seats.ToolX[EquipComputer]=2.;
                Preview.Work.Seats.ToolY[EquipComputer]=-2.;
                return !SaveCompany(Delivery,Preview,&Current) && Expect(Delivery,ESaveStatus::Valid,Current);
            };
            VECTRA_SAVE_REQUIRE(RejectBoxedPC(Installed));
            auto Van=Installed;
            for (int Item : {EquipComputer,EquipMat})
            {
                VECTRA_SAVE_REQUIRE(Shop.PurchaseEquipment(Item,Shop.Revision()));
                Van.Work.Delivery.Order(Item,Shop.ElapsedSeconds());
            }
            Van.State=Shop.Snapshot();
            VECTRA_SAVE_REQUIRE(SaveCompany(Delivery,Van,&Installed) && RejectBoxedPC(Van));
            Bad=Van;
            VECTRA_SAVE_REQUIRE(Bad.Work.Presets.Store(0,FLayoutPreset{},Shop.Equipment().Mask) &&
                !SaveCompany(Delivery,Bad,&Van) && Expect(Delivery,ESaveStatus::Valid,Van));
            auto Stack=Van;
            Shop.Advance(16.f);
            Stack.State=Shop.Snapshot();
            VECTRA_SAVE_REQUIRE(Stack.Work.Delivery.Collect(Shop.ElapsedSeconds(),false) &&
                SaveCompany(Delivery,Stack,&Van) && RejectBoxedPC(Stack));
            auto Placed=Stack;
            Placed.Work.Delivery.Place();
            Placed.Work.Seats.ToolX[EquipComputer]=2.;
            Placed.Work.Seats.ToolY[EquipComputer]=-2.;
            VECTRA_SAVE_REQUIRE(Placed.Work.Delivery.Next()==EquipMat && Placed.State.Cash==Van.State.Cash &&
                SaveCompany(Delivery,Placed,&Stack) && Expect(Delivery,ESaveStatus::Valid,Placed));
            Bad=Placed;
            Bad.Work.Seats.ToolX[EquipMat]=2.;
            VECTRA_SAVE_REQUIRE(!SaveCompany(Delivery,Bad,&Placed) && Expect(Delivery,ESaveStatus::Valid,Placed));
        }
        VECTRA_SAVE_REQUIRE(Sim.ChangeCart(0, 1, Sim.Revision()) && Sim.ChangeCart(2, 3, Sim.Revision()));
        VECTRA_SAVE_REQUIRE(RoundTrip(Delivery) && Sim.CartTotal() == 158 && !Sim.CartReady());
        const FCompanySave Basket = Record;
        {
            auto Rest=Basket;
            Rest.Work.Bond.Trust=Tabby::ETrust::Guest;
            Rest.Work.Bond.LastAdvance=0.;
            Rest.Work.BowlFilled=FWorkshopProgress::PaidBowl|FWorkshopProgress::CountedVisit;
            Rest.Work.HasBayPose=1;
            Rest.Work.BayX=-92.; Rest.Work.BayY=450.; Rest.Work.BayAngle=30.;
            VECTRA_SAVE_REQUIRE(SaveCompany(Delivery,Rest) && Expect(Delivery,ESaveStatus::Valid,Rest));
            auto Ready=Rest;
            Rest.Work.BayY=220.;
            VECTRA_SAVE_REQUIRE(!SaveCompany(Delivery,Rest));

            Ready.Work.BowlFilled=0; // The guest finished the meal before coming indoors.
            Tabby::FVisit Visit;
            Visit.Place=Tabby::EPlace::Inside;
            Visit.Present=Visit.Settled=Visit.ClearSight=Visit.HandsFree=Visit.InReach=Visit.Consent=true;
            VECTRA_SAVE_REQUIRE(Ready.Work.Bond.Adopt(Visit,true,"Marmalade"));
            Ready.Work.Kitchen=0x8080; // Seasoned and cooked, no bite yet.
            Ready.Work.Egg=1;
            FCompanySimulation Meal;
            VECTRA_SAVE_REQUIRE(Meal.Restore(Ready.State));
            Meal.Advance(2.f);
            Ready.State=Meal.Snapshot();
            Ready.Work.Basil=1;
            Ready.Work.PickedAt=Meal.ElapsedSeconds();
            FCompanySave Tray;
            VECTRA_SAVE_REQUIRE(SaveCompany(Delivery,Ready) && LoadCompany(Delivery,Tray)==ESaveStatus::Valid &&
                Same(Tray,Ready) && Tray.Work.Egg==1 && Tray.Work.Basil==1 && Tray.Work.Bond.Trust==Tabby::ETrust::Adopted);
            VECTRA_SAVE_REQUIRE(Meal.Restore(Tray.State) && Meal.Consume(GoodRamen,Meal.Revision()) &&
                Tray.Work.Bond.Rename("Miso") && std::string_view(Tray.Work.Bond.Name.data(),4)=="Miso" &&
                Tray.Work.Bond.Name[4]==0 && Tray.Work.Bond.Name[5]==0);
            Tray.State=Meal.Snapshot();
            Tray.Work.Kitchen=0xB000; // Seasoned, one paid bite, bowl beside sofa.
            VECTRA_SAVE_REQUIRE(SaveCompany(Delivery,Tray,&Ready) && Expect(Delivery,ESaveStatus::Valid,Tray) &&
                Tray.State.Household.Stock[GoodRamen]==Ready.State.Household.Stock[GoodRamen]-1);
            auto Nameless=Tray;
            Nameless.Work.Bond.Name={};
            VECTRA_SAVE_REQUIRE(!SaveCompany(Delivery,Nameless) && Expect(Delivery,ESaveStatus::Valid,Tray));
            auto OutdoorMeal=Tray;
            for (const uint8 Bowl : {FWorkshopProgress::PaidBowl,Rest.Work.BowlFilled})
            {
                OutdoorMeal.Work.BowlFilled=Bowl;
                VECTRA_SAVE_REQUIRE(!SaveCompany(Delivery,OutdoorMeal) && Expect(Delivery,ESaveStatus::Valid,Tray));
            }

            // Keep the fixed name buffer, outdoor bowl and both kitchen bytes.
            // Recompute the CRC so only record validation can catch these errors.
            TArray<uint8> Supper;
            VECTRA_SAVE_REQUIRE(FFileHelper::LoadFileToArray(Supper,*InboundPath) &&
                Supper.Num()>FWorkshopProgress::HomeBytes+16 && Supper[4]==FCompanySave::FileVersion);
            const int32 NameEnd=Supper.Num()-4-FWorkshopProgress::ApartmentBytes+Tabby::FBond::FieldBytes-1;
            const int32 KitchenHigh=Supper.Num()-4-FWorkshopProgress::HomeBytes+3;
            const int32 BowlByte=Supper.Num()-4-FWorkshopProgress::HomeBytes-1;
            const int32 EggByte=Supper.Num()-5-AfterEgg;
            const int32 BasilByte=Supper.Num()-4-AfterBasil-FWorkshopProgress::BasilBytes;
            VECTRA_SAVE_REQUIRE(Supper[NameEnd]==0 && Supper[KitchenHigh]==0xB0 && Supper[KitchenHigh-1]==0 &&
                Supper[BowlByte]==0 && Supper[EggByte]==1 && Supper[BasilByte]==1);
            for (const int32 Offset : {NameEnd,KitchenHigh,BowlByte,EggByte,BasilByte})
            {
                auto Damaged=Supper;
                Damaged[Offset]=Offset==NameEnd ? uint8('X') :
                    Offset==BowlByte ? FWorkshopProgress::PaidBowl : Offset==KitchenHigh ? uint8(0x80) : uint8(2);
                RefreshCrc(Damaged);
                VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Damaged,*InboundPath) &&
                    Expect(Delivery,ESaveStatus::Recovered,Ready));
            }
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Supper,*InboundPath) &&
                Expect(Delivery,ESaveStatus::Valid,Tray));
            for (double Invalid : {-1.,0.,Meal.ElapsedSeconds()+.01})
            {
                auto Unpicked=Tray;
                Unpicked.Work.PickedAt=Invalid;
                VECTRA_SAVE_REQUIRE(!SaveCompany(Delivery,Unpicked,&Tray));
            }
            auto PlainEgg=Tray;
            PlainEgg.Work.Kitchen=0x4000; // Two paid bites, no chili or tray.
            PlainEgg.Work.Basil=0;
            VECTRA_SAVE_REQUIRE(SaveCompany(Delivery,PlainEgg,&Tray) && Expect(Delivery,ESaveStatus::Valid,PlainEgg));
            auto BasilOnly=Tray;
            BasilOnly.Work.Kitchen=0x4000; // No chili or egg required.
            BasilOnly.Work.Egg=0;
            VECTRA_SAVE_REQUIRE(SaveCompany(Delivery,BasilOnly,&PlainEgg) && Expect(Delivery,ESaveStatus::Valid,BasilOnly));
            auto Eaten=BasilOnly;
            Eaten.Work.Kitchen=0;
            VECTRA_SAVE_REQUIRE(!SaveCompany(Delivery,Eaten,&BasilOnly)); // No serving for the topping.
            Eaten.Work.Basil=0;
            VECTRA_SAVE_REQUIRE(Eaten.Work.PickedAt>0. && SaveCompany(Delivery,Eaten,&BasilOnly) &&
                Expect(Delivery,ESaveStatus::Valid,Eaten));
            VECTRA_SAVE_REQUIRE(SaveCompany(Delivery,Basket) && Expect(Delivery,ESaveStatus::Valid,Basket));
        }
        const auto Reject = [&](auto Corrupt)
        {
            FCompanySave Bad = Basket;
            Corrupt(Bad);
            return !SaveCompany(Delivery, Bad) && Expect(Delivery, ESaveStatus::Valid, Basket);
        };
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.Work.Bond.LastAdvance=1.; }));
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.Work.Bond.Trust=Tabby::ETrust::Friendly; }));
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.Work.HasBayPose=2; }));
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.Work.CoffeeProfile=9; }));
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.Work.Breakfast=255; }));
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.Work.Seats.X=-295.; })); // Blocks the starting spot.
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.Work.Seats.ChairX-=5.; })); // Missing custom flag.
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.Work.Seats.CustomChair=true; S.Work.Seats.ChairYaw=181.; }));
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.Work.Seats.ConsoleYaw=181.; }));
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.Work.Seats.ConsoleX=520.; }));
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.Work.Seats.DeskX=-20.; })); // Unflagged custom pose.
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.Work.Seats.CustomDesk=true; S.Work.Seats.DeskYaw=-181.; }));
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.Work.Seats.CustomDesk=true; S.Work.Seats.DeskX=-295.; })); // Spawn.
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ ++S.State.FormatVersion; }));
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.State.FirstSeller[0]='A'; })); // Before the first pack.
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.State.FirstSeller[20]='A'; })); // Hidden after an empty name.
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.State.Cart[2] = 9; }));
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.State.History.Count = 0; }));
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.SavedUtc = -1; }));
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.ReadMail = 8; }));
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.HomeBits = 0xffffffffu; }));
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.HomeBits = 7u<<20; }));
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.Fasteners = 1; }));
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.Work.Stencils=1; }));
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.Work.SnacksUsed=64; }));
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.Work.Bay=2; }));
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.Work.Layout=3; }));
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.Work.Layout=12; }));
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.Work.FanOn=2; }));
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.Work.Kitchen=5; }));
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.Work.Kitchen=0x30; }));
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.Work.Kitchen=0x1880; })); // Both on tray
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.Work.Kitchen=0x1000; })); // No meal
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.Work.Kitchen=0x2080; })); // Paid and unspent
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.Work.Kitchen=0x6000; }));
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.Work.Egg=1; }));
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.Work.Kitchen=0x40; S.Work.Egg=1; })); // Still boiling.
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.Work.Kitchen=0x80; S.Work.Egg=2; }));
        for (const uint16 Bits : {uint16(0x8000),uint16(0x8040),uint16(0x9880),uint16(0xE000)})
            VECTRA_SAVE_REQUIRE(Reject([Bits](auto& S){ S.Work.Kitchen=Bits; }));
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.Work.BowlFilled=2; }));
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.Work.BowlFilled=3; }));
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.Work.BowlFilled=4; }));
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.Work.Riser=1; }));
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.Work.Pads[0].Order=1; }));
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.bCartonOpen = true; }));
        VECTRA_SAVE_REQUIRE(Reject([](auto& S){ S.bRigConnected = true; }));

        for (int Item = 0; Item < PartCount; ++Item)
        {
            const int Missing = Sim.Required(Item) - Sim.CartCount(Item);
            if (Missing) VECTRA_SAVE_REQUIRE(Sim.ChangeCart(Item, Missing, Sim.Revision()));
        }
        VECTRA_SAVE_REQUIRE(Sim.Checkout(Sim.Revision()));
        Sim.Advance(6.f);
        Record.bWindowOpen = false;
        Record.bPatioOpen = true;
        VECTRA_SAVE_REQUIRE(RoundTrip(Delivery) && Sim.DeliverySecondsLeft() == 9. && Sim.Cash() == 238);
        const FCompanySave Inbound = Record;

        // Exercise the actual disk reader. Flipping a timestamp byte changes
        // no model rule, so only the checksum catches it. The first save must
        // remain recoverable even after saving over the damaged primary.
        TArray<uint8> Clean;
        VECTRA_SAVE_REQUIRE(FFileHelper::LoadFileToArray(Clean, *InboundPath) && Clean.Num() > 64);
        VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Clean, *PaidPath));
        VECTRA_SAVE_REQUIRE(Expect(Receipt, ESaveStatus::Invalid, Inbound)); // Wrong slot.
        // V6 added the campaign word and a separate early product identity.
        // V3 through V5 all carried snapshot format 6. WireBytes includes
        // all five issuer fields. Leave room for the regenerated CRC.
        static_assert(FWorkshopProgress::SeatBytes==49);
        static_assert(FWorkshopProgress::ConsoleBytes==24);
        static_assert(FWorkshopProgress::CourtBytes==4);
        static_assert(FWorkshopProgress::DeskBytes==25);
        static_assert(FWorkshopProgress::V17Bytes==26);
        static_assert(FWorkshopProgress::PrinterBytes==16);
        static_assert(FWorkshopProgress::WorktopBytes==96);
        static_assert(FWorkshopProgress::PlantBytes==34);
        static_assert(FLayoutPresets::Count==3 && FLayoutPresets::FieldBytes==906);
        static_assert(FWorkshopProgress::ArcadeBytes==24);
        static_assert(FWorkshopProgress::V20Bytes==43+906+24);
        static_assert(FWorkshopProgress::V23Bytes==131);
        static_assert(FWorkshopProgress::V24Bytes==1);
        static_assert(FWorkshopProgress::V26Bytes==BoardCount);
        static_assert(FWorkshopProgress::V27Bytes==1);
        static_assert(FWorkshopProgress::V28Bytes==12);
        static_assert(FWorkshopProgress::V29Bytes==1);
        static_assert(FWorkshopProgress::V30Bytes==34);
        static_assert(FWorkshopProgress::V31Bytes==18);
        static_assert(FWorkshopProgress::V32Bytes==5 && FWorkshopProgress::V33Bytes==344);
        static_assert(FWorkshopProgress::V34Bytes==29);
        static_assert(FWorkshopProgress::HomeBytes==25+84+12+61+55+49+24+4+26+16+96+34+9+906+24+2+14+131+1+9+BoardCount+1+12+1+34+18+5+344+29+FWorkshopProgress::V35Bytes+FWorkshopProgress::V36Bytes+FWorkshopProgress::V37Bytes+FWorkshopProgress::V38Bytes+FWorkshopProgress::Post38Bytes);
        // Build all legacy cuts from the end of the latest payload.
        constexpr int32 AfterCraft=FWorkshopProgress::V33Bytes+FWorkshopProgress::V34Bytes+FWorkshopProgress::V35Bytes+FWorkshopProgress::V36Bytes+FWorkshopProgress::V37Bytes+FWorkshopProgress::V38Bytes+FWorkshopProgress::Post38Bytes;
        constexpr int32 AfterPizzaPose=FWorkshopProgress::V32Bytes+AfterCraft;
        constexpr int32 AfterMastery=FWorkshopProgress::V31Bytes+AfterPizzaPose;
        constexpr int32 AfterInstruments=FWorkshopProgress::V30Bytes+AfterMastery;
        constexpr int32 AfterMoveIn=FWorkshopProgress::V29Bytes+AfterInstruments;
        constexpr int32 AfterOwned=FWorkshopProgress::V28Bytes+AfterMoveIn;
        constexpr int32 AfterResultFlags=FWorkshopProgress::V27Bytes+AfterOwned;
        constexpr int32 AfterClamps=FWorkshopProgress::V26Bytes+AfterResultFlags;
        constexpr int32 AfterRecipe=FWorkshopProgress::V25Bytes+AfterClamps;
        static_assert(FWorkshopProgress::AfterAlbum==FWorkshopProgress::V24Bytes+AfterRecipe);
        constexpr int32 AfterCourt=FWorkshopProgress::V17Bytes+AfterEgg;
        constexpr int32 AfterConsole=FWorkshopProgress::CourtBytes+AfterCourt;
        const auto ToV5=[](TArray<uint8>& Bytes)
        {
            constexpr int32 Tail=4+4*21+3*4 + 4+8 + FWorkshopProgress::WireBytes;
            if (Bytes.Num()<=Tail+16 || Bytes[4]!=FCompanySave::FileVersion || Bytes[12]!=8) return false;
            Bytes.SetNum(Bytes.Num()-Tail);
            Bytes[4]=5;
            Bytes[12]=6;
            return true;
        };
        TArray<uint8> V4=Clean;
        VECTRA_SAVE_REQUIRE(ToV5(V4));
        V4.SetNum(V4.Num()-int32(6*4+2*8+FCompanyHistory::Capacity*4+4*21+3*4));
        V4[4]=4;
        TArray<uint8> Old=V4;
        Old.SetNum(Old.Num()-int32((4*GoodCount+FCompanyHistory::Capacity)*4+2*8));
        Old[4]=3;
        RefreshCrc(V4);
        RefreshCrc(Old);
        VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Old,*InboundPath));
        auto Migrated=Inbound;
        Migrated.State.Household.LastDeskWatered=Migrated.State.Household.LastWatered=Migrated.State.History.Elapsed;
        VECTRA_SAVE_REQUIRE(Expect(Delivery,ESaveStatus::Valid,Migrated));
        const auto Exact=[](const FString& Path,const TArray<uint8>& Expected)
        {
            TArray<uint8> Bytes;
            return FFileHelper::LoadFileToArray(Bytes,*Path) && Bytes==Expected;
        };
        const auto CheckRecipes=[&](const FCompanySave& WithAlbum)
        {
            // V23 ends at the last GUID. Its original toast time, coffee
            // profile and both display pins must survive an upgrade together.
            auto Toast=WithAlbum;
            Toast.Work.Kitchen=0;
            Toast.Work.Breakfast=uint8((6<<3)|1); // First side at 1.5 seconds.
            Toast.Work.CoffeeProfile=8;
            TArray<uint8> V23;
            VECTRA_SAVE_REQUIRE(Toast.Work.Album.Count==8 && Toast.Work.Recipe==0 &&
                SaveCompany(Receipt,Toast,&WithAlbum) && FFileHelper::LoadFileToArray(V23,*PaidPath) &&
                V23.Num()>4+FWorkshopProgress::AfterScores &&
                V23[V23.Num()-5-AfterRecipe]==0);
            auto Legacy32=V23;
            Legacy32.SetNum(Legacy32.Num()-AfterCraft);
            Legacy32[4]=32;
            RefreshCrc(Legacy32);
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Legacy32,*PaidPath) && Expect(Receipt,ESaveStatus::Valid,Toast));
            auto Legacy31=V23;
            Legacy31.SetNum(Legacy31.Num()-AfterPizzaPose);
            Legacy31[4]=31;
            RefreshCrc(Legacy31);
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Legacy31,*PaidPath) && Expect(Receipt,ESaveStatus::Valid,Toast));
            auto Legacy30=V23;
            Legacy30.SetNum(Legacy30.Num()-AfterMastery);
            Legacy30[4]=30;
            RefreshCrc(Legacy30);
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Legacy30,*PaidPath) &&
                Expect(Receipt,ESaveStatus::Valid,Toast));
            auto V31Save=Toast;
            V31Save.State.TuningBonusCash=25;
            V31Save.State.Cash+=25;
            V31Save.Work.PizzaX=-245.f;
            V31Save.Work.PizzaY=-80.f;
            V31Save.Work.PizzaZ=0.2f;
            V31Save.Work.PizzaYaw=42.f;
            VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,V31Save,&Toast) &&
                Exact(PaidPath+TEXT(".v30"),Legacy30) && Expect(Receipt,ESaveStatus::Valid,V31Save));
            auto BadBonus=V23;
            BadBonus[BadBonus.Num()-4-AfterMastery]=200; // invalid TuningBonusCash (>165)
            RefreshCrc(BadBonus);
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(BadBonus,*PaidPath) &&
                Expect(Receipt,ESaveStatus::Recovered,Toast));
            // Extra V31 negative validation checks: PowerLimitPct=82, HasLastPassing=2, PizzaX=NaN.
            auto BadPower=V23;
            BadPower[BadPower.Num()-4-AfterInstruments+1]=82;
            RefreshCrc(BadPower);
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(BadPower,*PaidPath) &&
                Expect(Receipt,ESaveStatus::Recovered,Toast));
            auto BadPassFlag=V23;
            BadPassFlag[BadPassFlag.Num()-4-AfterInstruments+8]=2;
            RefreshCrc(BadPassFlag);
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(BadPassFlag,*PaidPath) &&
                Expect(Receipt,ESaveStatus::Recovered,Toast));
            auto BadPizzaNaN=V23;
            const int32 PizzaXAt=BadPizzaNaN.Num()-4-16-AfterPizzaPose;
            BadPizzaNaN[PizzaXAt]=0xFF; BadPizzaNaN[PizzaXAt+1]=0xFF;
            BadPizzaNaN[PizzaXAt+2]=0xFF; BadPizzaNaN[PizzaXAt+3]=0x7F;
            RefreshCrc(BadPizzaNaN);
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(BadPizzaNaN,*PaidPath) &&
                Expect(Receipt,ESaveStatus::Recovered,Toast));
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Legacy30,*PaidPath) &&
                SaveCompany(Receipt,Toast,&Toast) && Expect(Receipt,ESaveStatus::Valid,Toast));
            UE_LOG(LogTemp,Display,TEXT("VECTRA_V31_SAVE_PASS V30 migration, bonus cash, pizza pose and invalid bytes"));
            auto Legacy29=V23;
            Legacy29.SetNum(Legacy29.Num()-AfterInstruments);
            Legacy29[4]=29;
            RefreshCrc(Legacy29);
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Legacy29,*PaidPath) &&
                Expect(Receipt,ESaveStatus::Valid,Toast));
            auto MasterySave=Toast;
            MasterySave.Work.ActiveTuning={2,85,-1,1};
            MasterySave.Work.LastPassingTuning={1,90,0,0};
            MasterySave.Work.HasLastPassing=1;
            MasterySave.Work.Records.TryUpdate(1,63.4f,0.62f,31.8f,185);
            MasterySave.Work.Records.Badges=0x03;
            MasterySave.Work.Records.ChallengeFlags=0x02;
            MasterySave.Work.MasteryFlags=0x03;
            MasterySave.Work.BonusEarnedUSD=25;
            VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,MasterySave,&Toast) &&
                Exact(PaidPath+TEXT(".v29"),Legacy29) && Expect(Receipt,ESaveStatus::Valid,MasterySave));
            auto BadMastery=V23;
            BadMastery[BadMastery.Num()-4-AfterInstruments]=99; // invalid ClockOffsetSteps
            RefreshCrc(BadMastery);
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(BadMastery,*PaidPath) &&
                Expect(Receipt,ESaveStatus::Recovered,Toast));
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Legacy29,*PaidPath) &&
                SaveCompany(Receipt,Toast,&Toast) && Expect(Receipt,ESaveStatus::Valid,Toast));
            UE_LOG(LogTemp,Display,TEXT("VECTRA_MASTERY_SAVE_PASS V29 migration, V30 tuning/records and invalid byte"));
            auto Legacy28=V23;
            Legacy28.SetNum(Legacy28.Num()-AfterMoveIn);
            Legacy28[4]=28;
            RefreshCrc(Legacy28);
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Legacy28,*PaidPath) &&
                Expect(Receipt,ESaveStatus::Valid,Toast));
            auto BadRailPaid=V23;
            BadRailPaid[BadRailPaid.Num()-5-AfterInstruments]=4;
            RefreshCrc(BadRailPaid);
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(BadRailPaid,*PaidPath) &&
                Expect(Receipt,ESaveStatus::Recovered,Toast));
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Legacy28,*PaidPath) &&
                SaveCompany(Receipt,Toast,&Toast) && Exact(PaidPath+TEXT(".v28"),Legacy28) &&
                Expect(Receipt,ESaveStatus::Valid,Toast));
            UE_LOG(LogTemp,Display,TEXT("VECTRA_RAILPAID_SAVE_PASS V28 migration, V29 RailPaid and invalid byte"));
            auto Legacy27=V23;
            Legacy27.SetNum(Legacy27.Num()-AfterOwned);
            Legacy27[4]=27;
            RefreshCrc(Legacy27);
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Legacy27,*PaidPath) &&
                Expect(Receipt,ESaveStatus::Valid,Toast));
            auto MoveInSave=Toast;
            MoveInSave.Work.MoveInBits=0x15;
            MoveInSave.Work.PizzaState=4;
            MoveInSave.Work.PizzaKind=1;
            MoveInSave.Work.PizzaSlices=3;
            MoveInSave.Work.PizzaDue=15.;
            VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,MoveInSave,&Toast) &&
                Exact(PaidPath+TEXT(".v27"),Legacy27) && Expect(Receipt,ESaveStatus::Valid,MoveInSave));
            auto BadMoveIn=V23;
            BadMoveIn[BadMoveIn.Num()-4-AfterOwned]=0x80;
            RefreshCrc(BadMoveIn);
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(BadMoveIn,*PaidPath) &&
                Expect(Receipt,ESaveStatus::Recovered,Toast));
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Legacy27,*PaidPath) &&
                SaveCompany(Receipt,Toast,&Toast) && Expect(Receipt,ESaveStatus::Valid,Toast));
            UE_LOG(LogTemp,Display,TEXT("VECTRA_MOVEIN_PIZZA_SAVE_PASS V27 migration, V28 MoveInBits/Pizza and invalid byte"));
            auto Legacy26=V23;
            Legacy26.SetNum(Legacy26.Num()-AfterResultFlags);
            Legacy26[4]=26;
            RefreshCrc(Legacy26);
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Legacy26,*PaidPath) &&
                Expect(Receipt,ESaveStatus::Valid,Toast));
            auto BadOwned=V23;
            BadOwned[BadOwned.Num()-5-AfterOwned]=4;
            RefreshCrc(BadOwned);
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(BadOwned,*PaidPath) &&
                Expect(Receipt,ESaveStatus::Recovered,Toast));
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Legacy26,*PaidPath));
            auto NoRailGear=Toast;
            NoRailGear.Work.Rail.Owned=0;
            VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,NoRailGear,&Toast) &&
                Exact(PaidPath+TEXT(".v26"),Legacy26) && Expect(Receipt,ESaveStatus::Valid,NoRailGear));
            VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,Toast,&NoRailGear) && Expect(Receipt,ESaveStatus::Valid,Toast));
            UE_LOG(LogTemp,Display,TEXT("VECTRA_RAIL_OWNED_SAVE_PASS V26 migration, V27 OwnedBits and invalid byte"));
            auto Legacy25=V23;
            Legacy25.SetNum(Legacy25.Num()-AfterClamps);
            Legacy25[4]=25;
            Legacy25[12]=7;
            RefreshCrc(Legacy25);
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Legacy25,*PaidPath) &&
                Expect(Receipt,ESaveStatus::Valid,Toast));
            auto BadFlag=V23;
            BadFlag[BadFlag.Num()-5-AfterResultFlags]=2;
            RefreshCrc(BadFlag);
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(BadFlag,*PaidPath) &&
                Expect(Receipt,ESaveStatus::Recovered,NoRailGear));
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Legacy25,*PaidPath));
            VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,Toast,&Toast) &&
                Exact(PaidPath+TEXT(".v25"),Legacy25) && Expect(Receipt,ESaveStatus::Valid,Toast));
            UE_LOG(LogTemp,Display,TEXT("VECTRA_RESULTVALID_SAVE_PASS V25 migration, V26 persistence and invalid byte"));
            auto Legacy=V23;
            Legacy.SetNum(Legacy.Num()-AfterRecipe);
            Legacy[4]=24;
            Legacy[12]=7;
            RefreshCrc(Legacy);
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Legacy,*PaidPath) &&
                Expect(Receipt,ESaveStatus::Valid,Toast));
            auto Moved=Toast;
            Moved.bWindowOpen=true;
            Moved.Work.Rail={701,473,2};
            VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,Moved,&Toast) && Expect(Receipt,ESaveStatus::Valid,Moved) &&
                Exact(PaidPath+TEXT(".v24"),Legacy));
            auto BadClamp=Moved;
            BadClamp.Work.Rail.Scope=473;
            VECTRA_SAVE_REQUIRE(!SaveCompany(Receipt,BadClamp,&Moved));
            BadClamp.Work.Rail.Scope=621;
            VECTRA_SAVE_REQUIRE(!SaveCompany(Receipt,BadClamp,&Moved));
            BadClamp.Work.Rail.Scope=410;
            VECTRA_SAVE_REQUIRE(!SaveCompany(Receipt,BadClamp,&Moved));
            BadClamp=Moved;
            BadClamp.bWindowOpen=false;
            VECTRA_SAVE_REQUIRE(!SaveCompany(Receipt,BadClamp,&Moved));
            BadClamp=Moved;
            BadClamp.Work.Rail.Sash=4;
            VECTRA_SAVE_REQUIRE(!SaveCompany(Receipt,BadClamp,&Moved));
            VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,Toast,&Moved));
            UE_LOG(LogTemp,Display,TEXT("VECTRA_RAIL_SAVE_PASS V24 migration, V25 persistence, invalid clamps and sash"));
            V23.SetNum(V23.Num()-FWorkshopProgress::AfterAlbum);
            V23[4]=23;
            V23[12]=7;
            RefreshCrc(V23);
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(V23,*PaidPath) &&
                Expect(Receipt,ESaveStatus::Valid,Toast));
            auto Overdone=Toast;
            Overdone.Work.Breakfast=uint8((31<<3)|1); // Original toast cannot still be hot at 7.75 s.
            VECTRA_SAVE_REQUIRE(!SaveCompany(Receipt,Overdone,&Toast) && Exact(PaidPath,V23));

            auto Previous=Toast;
            auto Plated=Toast;
            for (uint8 Dish=1; Dish<=3; ++Dish)
            {
                auto Hot=Toast;
                Hot.Work.Recipe=Dish;
                VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,Hot,&Previous) && Expect(Receipt,ESaveStatus::Valid,Hot));
                Plated=Hot;
                Plated.Work.Breakfast=3;
                Plated.Work.Kitchen=0x80;
                VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,Plated,&Hot) && Expect(Receipt,ESaveStatus::Valid,Plated));
                Previous=Plated;
                Previous.Work.Kitchen=0x3000; // One bite eaten, plate beside the sofa.
                VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,Previous,&Plated) && Expect(Receipt,ESaveStatus::Valid,Previous));
            }
            TArray<uint8> MealBytes;
            VECTRA_SAVE_REQUIRE(Exact(PaidPath+TEXT(".v23"),V23) && FFileHelper::LoadFileToArray(MealBytes,*PaidPath) &&
                MealBytes.Num()==V23.Num()+FWorkshopProgress::AfterAlbum && MealBytes[4]==FCompanySave::FileVersion);
            const int32 RecipeByte=MealBytes.Num()-5-AfterRecipe;
            const int32 BreakfastByte=MealBytes.Num()-4-FWorkshopProgress::AfterScores;
            VECTRA_SAVE_REQUIRE(MealBytes[RecipeByte]==3 && MealBytes[BreakfastByte]==3 && MealBytes[BreakfastByte+1]==8);
            auto Changed=Previous;
            Changed.Work.Recipe=2;
            VECTRA_SAVE_REQUIRE(!SaveCompany(Receipt,WithAlbum,&Changed)); // Stale only by recipe.
            Changed.Work.Recipe=4;
            VECTRA_SAVE_REQUIRE(!SaveCompany(Receipt,Changed,&Previous));
            Changed=Previous;
            Changed.Work.Breakfast=0;
            VECTRA_SAVE_REQUIRE(!SaveCompany(Receipt,Changed,&Previous) && Exact(PaidPath,MealBytes));

            // Each checksum is correct. Only the malformed dish, missing
            // breakfast, or missing final byte should force the plated backup.
            const auto RecoverMeal=[&](TArray<uint8> Bytes)
            {
                RefreshCrc(Bytes);
                return FFileHelper::SaveArrayToFile(Bytes,*PaidPath) && Expect(Receipt,ESaveStatus::Recovered,Plated);
            };
            auto BrokenMeal=MealBytes;
            BrokenMeal[RecipeByte]=255;
            VECTRA_SAVE_REQUIRE(RecoverMeal(BrokenMeal));
            BrokenMeal=MealBytes;
            BrokenMeal[BreakfastByte]=0;
            VECTRA_SAVE_REQUIRE(RecoverMeal(BrokenMeal));
            MealBytes.SetNum(MealBytes.Num()-FWorkshopProgress::V24Bytes);
            VECTRA_SAVE_REQUIRE(RecoverMeal(MealBytes) &&
                SaveCompany(Receipt,WithAlbum,&Plated,ESaveStatus::Recovered) &&
                Expect(Receipt,ESaveStatus::Valid,WithAlbum) && Exact(PaidPath+TEXT(".v23"),V23));
            UE_LOG(LogTemp,Display,TEXT("VECTRA_RECIPE_SAVE_PASS V23 album, hot skillet, plated meals, bites, stale writer and recovery"));
            return true;
        };
        const auto CheckAlbum=[&](const FCompanySave& LampOwner)
        {
            // Keep a lit lamp at the end of the V22 payload. Recover a short
            // primary from that version's backup and archive the exact bytes.
            const FString Backup=PaidPath+TEXT(".bak");
            TArray<uint8> V22;
            VECTRA_SAVE_REQUIRE(LampOwner.Work.Album==FAlbumIndex{} && LampOwner.Work.SpinLit &&
                FFileHelper::LoadFileToArray(V22,*PaidPath) && V22.Num()>4+FWorkshopProgress::AfterLamp);
            V22.SetNum(V22.Num()-FWorkshopProgress::AfterLamp);
            V22[4]=22;
            V22[12]=7;
            RefreshCrc(V22);
            auto Short=V22;
            Short.SetNum(Short.Num()-1);
            RefreshCrc(Short);
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(V22,*PaidPath) &&
                Expect(Receipt,ESaveStatus::Valid,LampOwner) && FFileHelper::SaveArrayToFile(V22,*Backup) &&
                FFileHelper::SaveArrayToFile(Short,*PaidPath) && Expect(Receipt,ESaveStatus::Recovered,LampOwner));

            // Synthetic references need no images. All eight entries survive
            // migration, with the first and last displayed on different surfaces.
            auto Full=LampOwner;
            auto& Roll=Full.Work.Album;
            Roll.Count=8;
            Roll.Fridge=1;
            Roll.Wall=8;
            for (uint32 I=0; I<8; ++I) Roll.Frames[I]=FGuid(0xa1051000u+I,2u,3u,4u);
            VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,Full,&LampOwner,ESaveStatus::Recovered) &&
                Exact(PaidPath+TEXT(".v22"),V22) && Exact(Backup,V22) && Expect(Receipt,ESaveStatus::Valid,Full));
            VECTRA_SAVE_REQUIRE(CheckRecipes(Full));
            auto Shared=Full;
            auto& Pins=Shared.Work.Album;
            Pins.Count=Pins.Fridge=Pins.Wall=2;
            for (int I=2; I<8; ++I) Pins.Frames[I]=FGuid{};
            auto Stale=Full;
            Stale.Work.Album.Wall=0;
            TArray<uint8> Film;
            VECTRA_SAVE_REQUIRE(!SaveCompany(Receipt,Shared,&Stale) && SaveCompany(Receipt,Shared,&Full) &&
                Expect(Receipt,ESaveStatus::Valid,Shared) && FFileHelper::LoadFileToArray(Film,*PaidPath) &&
                Film.Num()==V22.Num()+FWorkshopProgress::AfterLamp && Film[4]==FCompanySave::FileVersion);
            auto Invalid=Shared;
            Invalid.Work.Album.Frames[1]=Pins.Frames[0];
            VECTRA_SAVE_REQUIRE(!SaveCompany(Receipt,Invalid,&Shared) && Exact(PaidPath,Film));

            const int32 Index=Film.Num()-4-FWorkshopProgress::AfterLamp;
            VECTRA_SAVE_REQUIRE(Film[Index]==2 && Film[Index+1]==2 && Film[Index+2]==2);
            const auto RecoverFilm=[&](TArray<uint8> Bytes)
            {
                RefreshCrc(Bytes);
                return FFileHelper::SaveArrayToFile(Bytes,*PaidPath) && Expect(Receipt,ESaveStatus::Recovered,Full);
            };
            // Correct checksums isolate count, pin, gap, duplicate and unused-ID errors.
            for (int I=0; I<3; ++I)
            {
                auto Broken=Film;
                Broken[Index+I]=I ? 3 : 9;
                VECTRA_SAVE_REQUIRE(RecoverFilm(Broken));
            }
            auto Broken=Film;
            FMemory::Memzero(Broken.GetData()+Index+3,16);
            VECTRA_SAVE_REQUIRE(RecoverFilm(Broken));
            Broken=Film;
            FMemory::Memcpy(Broken.GetData()+Index+19,Broken.GetData()+Index+3,16);
            VECTRA_SAVE_REQUIRE(RecoverFilm(Broken));
            Broken=Film;
            Broken[Index+35]=1;
            VECTRA_SAVE_REQUIRE(RecoverFilm(Broken));
            for (int32 Missing : {1,128,FWorkshopProgress::V23Bytes})
            {
                Broken=Film;
                Broken.SetNum(Broken.Num()-FWorkshopProgress::AfterAlbum-Missing);
                VECTRA_SAVE_REQUIRE(RecoverFilm(Broken));
            }
            VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,LampOwner,&Full,ESaveStatus::Recovered) &&
                Expect(Receipt,ESaveStatus::Valid,LampOwner) && Exact(PaidPath+TEXT(".v22"),V22));
            UE_LOG(LogTemp,Display,TEXT("VECTRA_ALBUM_SAVE_PASS V22 backup, eight frames, shared pins, stale writer and recovery"));
            return true;
        };
        const auto CheckLayoutsAndScores=[&](const FCompanySave& Live,const FCompanySave& Shifted)
        {
            // A slot saved before the first purchase, a room with just a bench,
            // and a fully equipped exchange. The live stations never change.
            auto Layouts=Live;
            auto& Library=Layouts.Work.Presets;
            FLayoutPreset Early;
            Early.Bits=1u<<5;
            FLayoutPreset Rug;
            Rug.Bay=1;
            Rug.Positioned=1;
            Rug.RugX=-184.; Rug.RugY=462.; Rug.RugYaw=105.;
            FLayoutPreset Room;
            Room.Bits=Shifted.HomeBits;
            Room.Layout=Shifted.Work.Layout;
            Room.Seats=Shifted.Work.Seats;
            Room.HasBayPose=Shifted.Work.HasBayPose;
            Room.BayX=Shifted.Work.BayX; Room.BayY=Shifted.Work.BayY; Room.BayAngle=Shifted.Work.BayAngle;
            VECTRA_SAVE_REQUIRE(WorkshopMovement::FindPotSpot(Room.Seats,0) &&
                WorkshopMovement::FindPotSpot(Room.Seats,1) && Library.Store(0,Early,0) &&
                Library.Store(1,Rug,1<<EquipBench) && Library.Store(2,Room,EquipmentAll) &&
                SaveCompany(Receipt,Layouts,&Live) && Expect(Receipt,ESaveStatus::Valid,Layouts) &&
                !SaveCompany(Receipt,Live,&Live)); // Stale by the preset library alone.
            auto Bad=Layouts;
            Bad.Work.Presets.Slots[1].RugY=220.; // Straddles the divider.
            VECTRA_SAVE_REQUIRE(!SaveCompany(Receipt,Bad,&Layouts));
            Bad=Layouts;
            Bad.Work.Presets.Slots[2].BayY=Room.Seats.DeskY; // Occupies the desk.
            VECTRA_SAVE_REQUIRE(!SaveCompany(Receipt,Bad,&Layouts) && Expect(Receipt,ESaveStatus::Valid,Layouts));
            auto Scored=Layouts;
            for (int I=0;I<6;++I) Scored.Work.ArcadeBest[I]=I==5 ? 99999999 : 111*(I+1);
            FCompanySave Readback;
            TArray<uint8> Raw;
            VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,Scored,&Layouts) &&
                LoadCompany(Receipt,Readback)==ESaveStatus::Valid && Same(Readback,Scored) &&
                Readback.State==Live.State && !SaveCompany(Receipt,Live,&Layouts) &&
                FFileHelper::LoadFileToArray(Raw,*PaidPath) && Raw.Num()>AfterBasil+4 &&
                Raw.Num()<=4096);
            // Recalling a pre-purchase slot keeps later equipment and live switches.
            FLayoutPreset Restored;
            Restored.Bits=1;
            Restored.Bay=1;
            Restored.Seats.PrinterY=72.;
            Restored.Seats.ToolY[EquipComputer]=-2.;
            VECTRA_SAVE_REQUIRE(Readback.Work.Presets.Recall(0,EquipmentAll,Restored) &&
                Restored.Bits==(Early.Bits|1u) && Restored.Bay==1 && Restored.Seats.PrinterY==72. &&
                Restored.Seats.ToolY[EquipComputer]==-2.);
            for (int32 Invalid : {-1,100000000})
            {
                Bad=Scored;
                Bad.Work.ArcadeBest[3]=Invalid;
                VECTRA_SAVE_REQUIRE(!SaveCompany(Receipt,Bad,&Scored) && Exact(PaidPath,Raw));
            }
            VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,Live,&Scored) && Exact(PaidPath+TEXT(".bak"),Raw));
            const auto Recover=[&](TArray<uint8> Bytes)
            {
                RefreshCrc(Bytes);
                return FFileHelper::SaveArrayToFile(Bytes,*PaidPath) && Expect(Receipt,ESaveStatus::Recovered,Scored);
            };
            auto PreLamp=Raw;
            PreLamp.SetNum(PreLamp.Num()-FWorkshopProgress::AfterBreakfast);
            PreLamp[4]=21;
            PreLamp[12]=7;
            RefreshCrc(PreLamp);
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(PreLamp,*PaidPath) &&
                Expect(Receipt,ESaveStatus::Valid,Scored) && SaveCompany(Receipt,Live,&Scored) &&
                Exact(PaidPath+TEXT(".v21"),PreLamp));
            auto ShopRecord=Scored;
            FCompanySimulation LampSim;
            VECTRA_SAVE_REQUIRE(LampSim.Restore(Scored.State) &&
                LampSim.BuySecondSpin(LampSim.SecondSpinPrice(),LampSim.Revision()));
            ShopRecord.State=LampSim.Snapshot();
            ShopRecord.Work.SpinDue=LampSim.ElapsedSeconds()+FCompanySimulation::DeliverySeconds;
            VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,ShopRecord,&Live) && Expect(Receipt,ESaveStatus::Valid,ShopRecord));
            Bad=ShopRecord;
            Bad.Work.SpinPlace=1;
            VECTRA_SAVE_REQUIRE(!SaveCompany(Receipt,Bad,&ShopRecord));
            auto Installed=ShopRecord;
            LampSim.Advance(FCompanySimulation::DeliverySeconds+1.f);
            Installed.State=LampSim.Snapshot();
            Installed.Work.SpinPlace=14;
            Installed.Work.SpinLit=1;
            VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,Installed,&ShopRecord) && Expect(Receipt,ESaveStatus::Valid,Installed));
            VECTRA_SAVE_REQUIRE(CheckAlbum(Installed));
            Bad=Installed;
            Bad.Work.SpinPlace=28;
            VECTRA_SAVE_REQUIRE(!SaveCompany(Receipt,Bad,&Installed) && SaveCompany(Receipt,Scored,&Installed) &&
                SaveCompany(Receipt,Live,&Scored));
            UE_LOG(LogTemp,Display,TEXT("VECTRA_SECONDSPIN_SAVE_PASS v21 archive, delivery and installed lamp"));
            // An actual V20 record ends just after the six scores. It must
            // restore both kitchen defaults and every byte of the room design.
            auto PreBreakfast=Raw;
            PreBreakfast.SetNum(PreBreakfast.Num()-FWorkshopProgress::AfterScores);
            PreBreakfast[4]=20;
            PreBreakfast[12]=7;
            RefreshCrc(PreBreakfast);
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(PreBreakfast,*PaidPath) &&
                Expect(Receipt,ESaveStatus::Valid,Scored));
            auto Morning=Scored;
            Morning.Work.CoffeeProfile=8;
            Morning.Work.Kitchen=0;
            Morning.Work.Breakfast=uint8((9<<3)|2);
            VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,Morning,&Scored) &&
                Exact(PaidPath+TEXT(".v20"),PreBreakfast) && Expect(Receipt,ESaveStatus::Valid,Morning) &&
                SaveCompany(Receipt,Scored,&Morning) && SaveCompany(Receipt,Live,&Scored) &&
                Exact(PaidPath+TEXT(".bak"),Raw));
            UE_LOG(LogTemp,Display,TEXT("VECTRA_BREAKFAST_SAVE_PASS v20 migration and timed flip"));
            const int32 FirstSlot=Raw.Num()-4-AfterBasil;
            const int32 FirstScore=Raw.Num()-4-FWorkshopProgress::AfterScores-FWorkshopProgress::ArcadeBytes;
            VECTRA_SAVE_REQUIRE(Raw[FirstSlot]==1 && Raw[FirstScore]==111);
            auto Damaged=Raw;
            for (int32 Offset : {6,5})
            {
                Damaged=Raw;
                Damaged[Raw.Num()-FWorkshopProgress::AfterBreakfast-Offset]=Offset==6 ? 255 : 9;
                VECTRA_SAVE_REQUIRE(Recover(Damaged)); // Valid CRC, invalid toast or grind.
            }
            Damaged=Raw;
            Damaged[FirstSlot]=2; // Non-boolean Used flag.
            VECTRA_SAVE_REQUIRE(Recover(Damaged));
            // The second slot's flags and doubles still decode, but a rug
            // centred at X=0 would extend through the east wall.
            constexpr int32 SlotBytes=FLayoutPresets::FieldBytes/FLayoutPresets::Count;
            constexpr int32 RugXOffset=1+4+5+3*8; // Used, finishes, five flags and bay pose.
            Damaged=Raw;
            FMemory::Memzero(Damaged.GetData()+FirstSlot+SlotBytes+RugXOffset,8);
            VECTRA_SAVE_REQUIRE(Recover(Damaged));
            for (int32 High : {FirstScore+3,Raw.Num()-5-FWorkshopProgress::AfterScores})
            {
                Damaged=Raw;
                Damaged[High]=High==FirstScore+3 ? 0x80 : 0x06; // Negative, then over the limit.
                VECTRA_SAVE_REQUIRE(Recover(Damaged));
            }
            for (int32 Missing : {1,FWorkshopProgress::AfterScores+FWorkshopProgress::ArcadeBytes+1,AfterBasil})
            {
                Damaged=Raw;
                Damaged.SetNum(Damaged.Num()-Missing);
                VECTRA_SAVE_REQUIRE(Recover(Damaged));
            }
            VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,Live,&Scored,ESaveStatus::Recovered) &&
                Expect(Receipt,ESaveStatus::Valid,Live));
            UE_LOG(LogTemp,Display,TEXT("VECTRA_PRESET_SAVE_PASS three layouts, later purchases, geometry, recovered %d bytes"),Raw.Num());
            UE_LOG(LogTemp,Display,TEXT("VECTRA_ARCADE_SAVE_PASS six scores, boundaries, stale writer and recovery"));
            return true;
        };
        // Exercise support changes with the printer and tools already shifted
        // and a half-padded board on the bench in the other room.
        const auto CheckPlants=[&](const FCompanySave& Original,const TArray<uint8>& V19,
                                   const TArray<uint8>& Upgraded,const FCompanySave& Next)
        {
            const FString Backup=PaidPath+TEXT(".bak");
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(V19,*PaidPath) &&
                Expect(Receipt,ESaveStatus::Valid,Original) && !Original.Work.Seats.OnDesk[0] &&
                !Original.Work.Seats.OnDesk[1] && !Original.Work.Basil && Original.Work.PickedAt==0. &&
                Original.Work.Presets==FLayoutPresets{});
            for (int32 Score:Original.Work.ArcadeBest) VECTRA_SAVE_REQUIRE(Score==0);
            FCompanySimulation Watering;
            VECTRA_SAVE_REQUIRE(Watering.Restore(Original.State) && Watering.WaterPlant(Watering.Revision(),true));
            auto RightOnly=Original;
            RightOnly.State=Watering.Snapshot();
            VECTRA_SAVE_REQUIRE(WorkshopMovement::FindPotSpot(RightOnly.Work.Seats,0) &&
                RightOnly.Work.Seats.OnDesk[0] && !RightOnly.Work.Seats.OnDesk[1] &&
                SaveCompany(Receipt,RightOnly,&Original) && Expect(Receipt,ESaveStatus::Valid,RightOnly) &&
                Exact(PaidPath+TEXT(".v19"),V19) && Exact(Backup,Upgraded));
            auto Both=RightOnly;
            auto& Pots=Both.Work.Seats;
            FCompanySave Readback;
            TArray<uint8> Raw;
            VECTRA_SAVE_REQUIRE(WorkshopMovement::FindPotSpot(Pots,1) && Pots.OnDesk[0] && Pots.OnDesk[1] &&
                SaveCompany(Receipt,Both,&RightOnly) && LoadCompany(Receipt,Readback)==ESaveStatus::Valid &&
                Same(Readback,Both) && Readback.State.Household.LastDeskWatered>Readback.State.Household.LastWatered &&
                Readback.State.Cash==Original.State.Cash && !SaveCompany(Receipt,Next,&RightOnly) &&
                FFileHelper::LoadFileToArray(Raw,*PaidPath) && Raw.Num()==V19.Num()+FWorkshopProgress::AfterWorktop && Raw[4]==FCompanySave::FileVersion);
            auto Conflict=Both;
            Conflict.Work.Seats.PotX[1]=Pots.PrinterX;
            Conflict.Work.Seats.PotY[1]=Pots.PrinterY;
            VECTRA_SAVE_REQUIRE(!SaveCompany(Receipt,Conflict,&Both));
            Conflict=Both;
            Conflict.Work.Seats.PrinterX=-11.;
            Conflict.Work.Seats.PrinterY=53.;
            Conflict.Work.Seats.PotX[0]=-32.;
            Conflict.Work.Seats.PotY[0]=53.; // Clears the housing but blocks the label feed.
            VECTRA_SAVE_REQUIRE(!SaveCompany(Receipt,Conflict,&Both));
            auto LeftOnly=Both;
            LeftOnly.Work.Seats.OnDesk[0]=false;
            VECTRA_SAVE_REQUIRE(!SaveCompany(Receipt,LeftOnly,&Both) && Exact(PaidPath,Raw));
            LeftOnly.Work.Seats.PotX[0]=LeftOnly.Work.Seats.PotY[0]=0.;
            VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,LeftOnly,&Both) && Expect(Receipt,ESaveStatus::Valid,LeftOnly) &&
                Exact(Backup,Raw));
            const auto Recover=[&](TArray<uint8> Bytes)
            {
                RefreshCrc(Bytes);
                return FFileHelper::SaveArrayToFile(Bytes,*PaidPath) && Expect(Receipt,ESaveStatus::Recovered,Both);
            };
            constexpr int32 PotBytes=FWorkshopProgress::PlantBytes/2;
            const int32 RightFlag=V19.Num()-4,LeftFlag=RightFlag+PotBytes;
            VECTRA_SAVE_REQUIRE(Raw[RightFlag]==1 && Raw[LeftFlag]==1);
            auto Damaged=Raw;
            FMemory::Memcpy(Damaged.GetData()+LeftFlag,Raw.GetData()+RightFlag,PotBytes);
            VECTRA_SAVE_REQUIRE(Recover(Damaged)); // Same spot with a correct checksum.
            for (int32 Flag : {RightFlag,LeftFlag})
            {
                Damaged=Raw;
                Damaged[Flag]=2;
                VECTRA_SAVE_REQUIRE(Recover(Damaged));
                Damaged[Flag]=0; // Stray coordinates on a fixed support.
                VECTRA_SAVE_REQUIRE(Recover(Damaged));
            }
            const int32 HarvestEnd=Raw.Num()-4-AfterBasil;
            for (int32 High : {RightFlag+8,LeftFlag+16,HarvestEnd-1}) // X, Y and harvest clock.
            {
                Damaged=Raw;
                Damaged[High]=0x7f;
                Damaged[High-1]=0xf8;
                VECTRA_SAVE_REQUIRE(Recover(Damaged));
            }
            for (int32 Missing : {AfterBasil+1,
                AfterBasil+FWorkshopProgress::BasilBytes+1,FWorkshopProgress::AfterWorktop})
            {
                Damaged=Raw;
                Damaged.SetNum(Damaged.Num()-Missing);
                VECTRA_SAVE_REQUIRE(Recover(Damaged));
            }
            VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,Next,&Both,ESaveStatus::Recovered) &&
                Expect(Receipt,ESaveStatus::Valid,Next) && Exact(PaidPath+TEXT(".v19"),V19));
            return true;
        };
        const FString ArchivePath=InboundPath+TEXT(".v3");
        TArray<uint8> OriginalBackup;
        VECTRA_SAVE_REQUIRE(FFileHelper::LoadFileToArray(OriginalBackup,*BackupPath));
        VECTRA_SAVE_REQUIRE(!SaveCompany(Delivery,Inbound,&Basket,ESaveStatus::Valid));
        VECTRA_SAVE_REQUIRE(SaveCompany(Delivery,Inbound,&Migrated,ESaveStatus::Valid));
        VECTRA_SAVE_REQUIRE(Exact(ArchivePath,Old) && Exact(InboundPath,Clean));

        // A different V3 source cannot overwrite the archive or either generation.
        TArray<uint8> Other=Old;
        Other[16]^=1;
        RefreshCrc(Other);
        VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Other,*InboundPath));
        VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(OriginalBackup,*BackupPath));
        VECTRA_SAVE_REQUIRE(!SaveCompany(Delivery,Inbound));
        VECTRA_SAVE_REQUIRE(Exact(ArchivePath,Old) && Exact(InboundPath,Other) && Exact(BackupPath,OriginalBackup));
        // A retry after publishing the exact archive is safe.
        VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Old,*InboundPath));
        VECTRA_SAVE_REQUIRE(SaveCompany(Delivery,Inbound) && Exact(ArchivePath,Old));
        VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(OriginalBackup,*BackupPath));

        // Receipt still has the wrong-slot primary. Recover its valid V3 backup,
        // then rotate both generations and check the archive survives intact.
        TArray<uint8> RecoveredOld=Old;
        RecoveredOld[8]=uint8(Receipt);
        RefreshCrc(RecoveredOld);
        VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(RecoveredOld,*(PaidPath+TEXT(".bak"))));
        VECTRA_SAVE_REQUIRE(Expect(Receipt,ESaveStatus::Recovered,Migrated));
        VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,Inbound,&Migrated,ESaveStatus::Recovered));
        VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,Inbound) && Exact(PaidPath+TEXT(".v3"),RecoveredOld));
        VECTRA_SAVE_REQUIRE(Expect(Receipt,ESaveStatus::Valid,Inbound));
        TArray<uint8> Broken = Clean;
        Broken[16] ^= 1;
        VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Broken, *InboundPath));
        VECTRA_SAVE_REQUIRE(Expect(Delivery, ESaveStatus::Recovered, Basket));
        VECTRA_SAVE_REQUIRE(SaveCompany(Delivery, Inbound));
        VECTRA_SAVE_REQUIRE(Expect(Delivery, ESaveStatus::Valid, Inbound));

        // Header layout. Four 32-bit header words, UTC, mail, flags,
        // kit, the fixed cart, unpacked count, then cash. A valid checksum
        // cannot make an unsupported version or an impossible balance valid.
        constexpr int32 CashOffset = 16 + 8 + 2 + 4 + 4 * PartCount + 4;
        // Flip the last packed socket byte, not a sign bit of a valid double.
        const int32 LastPadByte=Clean.Num()-5-FWorkshopProgress::SetupBytes;
        const int32 BondStart=Clean.Num()-4-FWorkshopProgress::ApartmentBytes;
        const int32 ConsoleEnd=Clean.Num()-4-AfterConsole;
        const int32 ChairFlag=ConsoleEnd-1-FWorkshopProgress::ConsoleBytes;
        TArray<uint8> BeforeBackup54;
        VECTRA_SAVE_REQUIRE(FFileHelper::LoadFileToArray(BeforeBackup54,*BackupPath));
        for (const int32 HeaderOffset54 : {4,12})
        {
            auto Future54=Clean;
            ++Future54[HeaderOffset54];
            RefreshCrc(Future54);
            for (bool Primary54 : {true,false})
            {
                const auto& First54=Primary54 ? Future54 : Clean;
                const auto& Second54=Primary54 ? Clean : Future54;
                VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(First54,*InboundPath) &&
                    FFileHelper::SaveArrayToFile(Second54,*BackupPath) &&
                    Expect(Delivery,ESaveStatus::Newer,Inbound) &&
                    !SaveCompany(Delivery,Inbound) &&
                    !SaveCompany(Delivery,Inbound,&Inbound,ESaveStatus::Valid) &&
                    !SaveCompany(Delivery,Inbound,&Inbound,ESaveStatus::Recovered) &&
                    Exact(InboundPath,First54) && Exact(BackupPath,Second54) && Exact(ArchivePath,Old));
            }
        }
        VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Clean,*InboundPath) &&
            FFileHelper::SaveArrayToFile(BeforeBackup54,*BackupPath));
        UE_LOG(LogTemp,Display,TEXT("VECTRA_FUTURE54_PASS protected=4"));
        for (const int32 Offset : {25, CashOffset, LastPadByte, BondStart-25, BondStart, ChairFlag})
        {
            Broken = Clean;
            Broken[Offset] ^= 0x80;
            const int32 End = Broken.Num() - 4;
            const uint32 Checksum = FCrc::MemCrc32(Broken.GetData(), End);
            for (int I = 0; I < 4; ++I) Broken[End + I] = static_cast<uint8>(Checksum >> (8 * I));
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Broken, *InboundPath));
            VECTRA_SAVE_REQUIRE(Expect(Delivery, ESaveStatus::Recovered, Basket));
        }
        // A fresh checksum cannot make an infinite angle or a short V15 pose valid.
        Broken=Clean;
        Broken[ConsoleEnd-1]=0x7f;
        Broken[ConsoleEnd-2]=0xf0;
        RefreshCrc(Broken);
        VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Broken,*InboundPath) &&
            Expect(Delivery,ESaveStatus::Recovered,Basket));
        for (const int32 Missing : {1,8,16,FWorkshopProgress::ConsoleBytes})
        {
            Broken=Clean;
            Broken[4]=15;
            Broken[12]=7;
            Broken.SetNum(Broken.Num()-AfterConsole-Missing);
            RefreshCrc(Broken);
            VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Broken,*InboundPath) &&
                Expect(Delivery,ESaveStatus::Recovered,Basket));
        }
        Broken.SetNum(18);
        VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Broken, *BackupPath));
        VECTRA_SAVE_REQUIRE(Expect(Delivery, ESaveStatus::Invalid, Basket));
        Broken.Init(0, 4097);
        VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Broken, *InboundPath));
        VECTRA_SAVE_REQUIRE(Expect(Delivery, ESaveStatus::Invalid, Basket));
        VECTRA_SAVE_REQUIRE(RoundTrip(Delivery) && RoundTrip(Delivery)); // Repair both generations.

        Sim.Advance(8.f);
        VECTRA_SAVE_REQUIRE(Sim.DeliverySecondsLeft() == 1. && !Sim.UnpackOne(Sim.Revision()));
        Sim.Advance(1.f);
        Record.bCartonOpen = true;
        for (int Count : {1, 2, 6})
            VECTRA_SAVE_REQUIRE(Sim.UnpackOne(Sim.Revision()) && Sim.UnpackedCount() == Count);
        VECTRA_SAVE_REQUIRE(RoundTrip(Receipt) && Sim.UnpackedCount() == 6);
        FCompanySave SplitTray = Record;
        SplitTray.State.Unpacked = 5;
        VECTRA_SAVE_REQUIRE(!SaveCompany(Receipt, SplitTray));
        VECTRA_SAVE_REQUIRE(Sim.UnpackOne(Sim.Revision()) && Sim.UnpackOne(Sim.Revision()));
        Record.bCartonOpen = false;
        VECTRA_SAVE_REQUIRE(Sim.TakeKit(Sim.Revision()) && RoundTrip(Receipt));
        VECTRA_SAVE_REQUIRE(Sim.SetDown(Sim.Revision()));
        Record.Work.Stencils=1;
        VECTRA_SAVE_REQUIRE(RoundTrip(Receipt));
        Record.Work.Stencils=0;

        for (int Index = 0; Index <= Sim.Tier(); ++Index)
        {
            VECTRA_SAVE_REQUIRE(!Sim.Select(1, Sim.Revision()) && !Sim.Select(2, Sim.Revision()));
            VECTRA_SAVE_REQUIRE(Sim.FitNext(Sim.Revision()) && Sim.FitNext(Sim.Revision()));
            VECTRA_SAVE_REQUIRE(RoundTrip(Receipt) && Sim.ChipsFitted() == 1 && !Sim.HasResult());
            for (int Step = 1; Step < Sim.ChipsRequired(); ++Step)
                VECTRA_SAVE_REQUIRE(Sim.FitNext(Sim.Revision()));
            VECTRA_SAVE_REQUIRE(Sim.Fitted()==2);
            for (int Prep=1; Prep<=3; ++Prep)
            {
                Record.Fasteners=uint16(Prep)<<9;
                if (Prep==1)
                {
                    auto& Pads=Record.Work.Pads[Index];
                    VECTRA_SAVE_REQUIRE(Pads.Place(3,4) && Pads.Place(1,4) && RoundTrip(Receipt));
                    for (uint32 Invalid : {0x11u,0x10u,0x5u,0x1234u})
                    {
                        auto Bad=Record;
                        Bad.Work.Pads[Index].Order=Invalid;
                        VECTRA_SAVE_REQUIRE(!SaveCompany(Receipt,Bad) && Expect(Receipt,ESaveStatus::Valid,Record));
                    }
                    auto AngledRoom=Record;
                    for (const bool Angled : {false,true})
                    {
                        // Move both stations with two nonsequential pads on the
                        // live board. The original and inset stops still load.
                        auto Inset=Record;
                        Inset.Work.Bay=1;
                        VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,Inset,&Record) &&
                            Expect(Receipt,ESaveStatus::Valid,Inset));
                        auto Swapped=Record;
                        Swapped.Work.Seats.CustomDesk=true;
                        Swapped.Work.Seats.DeskX=Angled ? -62. : 0.;
                        Swapped.Work.Seats.DeskY=Angled ? 459. : 460.;
                        Swapped.Work.Seats.DeskYaw=Angled ? 37. : 0.;
                        Swapped.Work.HasBayPose=1;
                        Swapped.Work.BayX=Swapped.Work.Seats.DeskX;
                        Swapped.Work.BayY=0.;
                        Swapped.Work.BayAngle=Swapped.Work.Seats.DeskYaw;
                        FCompanySave Resumed;
                        VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,Swapped,&Inset) &&
                            LoadCompany(Receipt,Resumed)==ESaveStatus::Valid && Same(Resumed,Swapped) &&
                            Resumed.Work.Pads[Index].Order==Pads.Order && Resumed.State==Sim.Snapshot() &&
                            !SaveCompany(Receipt,Record,&Inset));

                        auto Conflict=Resumed;
                        if (Angled)
                        {
                            AngledRoom=Resumed;
                            // Mirroring the turn puts the low corner across the chair.
                            Conflict.Work.BayAngle=-37.;
                            const WorkshopMovement::FTurned Reversed(Conflict.Work.BayX,Conflict.Work.BayY,-37.);
                            VECTRA_SAVE_REQUIRE(Reversed.Overlaps(Conflict.Work.Seats.Swivel()) &&
                                !SaveCompany(Receipt,Conflict,&Resumed) && Expect(Receipt,ESaveStatus::Valid,Resumed));
                            Conflict=Resumed;
                        }
                        // Neither a free bench nor either legacy stop can occupy
                        // the same footprint as the bedroom PC.
                        Conflict.Work.BayY=Resumed.Work.Seats.DeskY;
                        VECTRA_SAVE_REQUIRE(!SaveCompany(Receipt,Conflict,&Resumed));
                        Conflict.Work.HasBayPose=0;
                        Conflict.Work.BayX=Conflict.Work.BayAngle=0.;
                        Conflict.Work.BayY=460.;
                        VECTRA_SAVE_REQUIRE(!SaveCompany(Receipt,Conflict,&Resumed));
                        Conflict.Work.Bay=1;
                        VECTRA_SAVE_REQUIRE(!SaveCompany(Receipt,Conflict,&Resumed) &&
                            Expect(Receipt,ESaveStatus::Valid,Resumed));

                        // Put the loaded swap in the backup. Give the primary
                        // the desk's exact position and yaw as its bench pose, with a
                        // valid checksum, and recover the complete job.
                        TArray<uint8> Overlap;
                        VECTRA_SAVE_REQUIRE(FFileHelper::LoadFileToArray(Overlap,*PaidPath) &&
                            Overlap.Num()>FWorkshopProgress::ApartmentBytes+16 && Overlap[4]==FCompanySave::FileVersion &&
                            SaveCompany(Receipt,Record,&Resumed) && Exact(PaidPath+TEXT(".bak"),Overlap));
                        const int32 BayFlag=Overlap.Num()-4-FWorkshopProgress::ApartmentBytes+Tabby::FBond::FieldBytes;
                        const int32 DeskFlag=Overlap.Num()-4-AfterCourt;
                        VECTRA_SAVE_REQUIRE(Overlap[BayFlag]==1 && Overlap[DeskFlag]==1);
                        FMemory::Memcpy(Overlap.GetData()+BayFlag+1,Overlap.GetData()+DeskFlag+1,3*sizeof(double));
                        RefreshCrc(Overlap);
                        VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(Overlap,*PaidPath) &&
                            Expect(Receipt,ESaveStatus::Recovered,Swapped) &&
                            SaveCompany(Receipt,Record,&Swapped,ESaveStatus::Recovered) &&
                            Expect(Receipt,ESaveStatus::Valid,Record));
                    }
                    UE_LOG(LogTemp,Display,TEXT("VECTRA_ROOM_SAVE_PASS straight and 37-degree swaps, partial board, chair conflict, stale writer and overlap recovery"));
                    // V10 saved a count only. A count of two means sockets 0 and 1.
                    TArray<uint8> V10;
                    VECTRA_SAVE_REQUIRE(FFileHelper::LoadFileToArray(V10,*PaidPath) &&
                        V10.Num()>FWorkshopProgress::SetupBytes+FWorkshopProgress::PadBytes+16 && V10[4]==FCompanySave::FileVersion);
                    // V13 retained the original chair rail and fixed couch. Upgrade
                    // while moving both seats, leaving the exact old record intact.
                    auto V13=V10;
                    V13.SetNum(V13.Num()-FWorkshopProgress::SeatBytes-FWorkshopProgress::ConsoleBytes-AfterConsole);
                    V13[4]=13;
                    V13[12]=7;
                    RefreshCrc(V13);
                    VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(V13,*PaidPath) &&
                        Expect(Receipt,ESaveStatus::Valid,Record));
                    auto Furnished=Record;
                    Furnished.HomeBits|=FHomeControls::WallTV;
                    Furnished.Work.Seats.X+=5.;
                    Furnished.Work.Seats.CustomChair=true;
                    Furnished.Work.Seats.ChairX-=5.;
                    VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,Furnished,&Record,ESaveStatus::Valid) &&
                        Exact(PaidPath+TEXT(".v13"),V13) && Expect(Receipt,ESaveStatus::Valid,Furnished));
                    // Retain a real V14 chair, couch and wall mount. Only the console
                    // defaults on read. A competing writer changes just its pose.
                    TArray<uint8> V14;
                    VECTRA_SAVE_REQUIRE(FFileHelper::LoadFileToArray(V14,*PaidPath) && V14.Num()==V10.Num());
                    V14.SetNum(V14.Num()-FWorkshopProgress::ConsoleBytes-AfterConsole);
                    V14[4]=14;
                    V14[12]=7;
                    RefreshCrc(V14);
                    VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(V14,*PaidPath) &&
                        Expect(Receipt,ESaveStatus::Valid,Furnished));
                    auto MovedConsole=Furnished;
                    MovedConsole.Work.Seats.ConsoleX=-48.;
                    MovedConsole.Work.Seats.ConsoleY=-198.;
                    MovedConsole.Work.Seats.ConsoleYaw=1.;
                    TArray<uint8> ConsoleBytes;
                    VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,MovedConsole,&Furnished,ESaveStatus::Valid) &&
                        Expect(Receipt,ESaveStatus::Valid,MovedConsole) && Exact(PaidPath+TEXT(".v14"),V14) &&
                        FFileHelper::LoadFileToArray(ConsoleBytes,*PaidPath) && ConsoleBytes.Num()==V10.Num() &&
                        ConsoleBytes[4]==FCompanySave::FileVersion);
                    VECTRA_SAVE_REQUIRE(!SaveCompany(Receipt,Record,&Furnished,ESaveStatus::Valid) && Exact(PaidPath,ConsoleBytes));
                    const FString PaidBackup=PaidPath+TEXT(".bak");
                    VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,Furnished,&MovedConsole,ESaveStatus::Valid) &&
                        Exact(PaidBackup,ConsoleBytes));
                    auto ShortPose=ConsoleBytes;
                    ShortPose.SetNum(ShortPose.Num()-AfterConsole-1);
                    ShortPose[4]=15;
                    ShortPose[12]=7;
                    RefreshCrc(ShortPose);
                    VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(ShortPose,*PaidPath) &&
                        Expect(Receipt,ESaveStatus::Recovered,MovedConsole) &&
                        SaveCompany(Receipt,Furnished,&MovedConsole,ESaveStatus::Recovered) &&
                        Exact(PaidPath+TEXT(".v14"),V14));
                    UE_LOG(LogTemp,Display,TEXT("VECTRA_CONSOLE_SAVE_PASS v14 archive, moved console, stale pose, truncated primary"));

                    // A complete V15 pose ends immediately before the checksum.
                    // Preserve it byte-for-byte when recording the first court best.
                    auto V15=ConsoleBytes;
                    V15.SetNum(V15.Num()-AfterConsole);
                    V15[4]=15;
                    V15[12]=7;
                    RefreshCrc(V15);
                    VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(V15,*PaidPath) &&
                        MovedConsole.Work.CourtBest==0 && Expect(Receipt,ESaveStatus::Valid,MovedConsole));
                    auto Streak=MovedConsole;
                    Streak.Work.CourtBest=1000000;
                    TArray<uint8> BestBytes;
                    VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,Streak,&MovedConsole) &&
                        Expect(Receipt,ESaveStatus::Valid,Streak) && Exact(PaidPath+TEXT(".v15"),V15) &&
                        FFileHelper::LoadFileToArray(BestBytes,*PaidPath) && BestBytes.Num()==ConsoleBytes.Num() &&
                        BestBytes[4]==FCompanySave::FileVersion);
                    auto Impossible=Streak;
                    ++Impossible.Work.CourtBest;
                    VECTRA_SAVE_REQUIRE(!SaveCompany(Receipt,Impossible,&Streak) &&
                        !SaveCompany(Receipt,Furnished,&MovedConsole) && Exact(PaidPath,BestBytes));

                    // 1,000,000 is 0x000F4240. A one-byte change with a new
                    // checksum must fail validation even in the recovery generation.
                    const int32 BestStart=BestBytes.Num()-4-AfterConsole;
                    VECTRA_SAVE_REQUIRE(BestBytes[BestStart]==0x40 && BestBytes[BestStart+1]==0x42 &&
                        BestBytes[BestStart+2]==0x0f && BestBytes[BestStart+3]==0);
                    auto TooMany=BestBytes;
                    ++TooMany[BestStart];
                    RefreshCrc(TooMany);
                    VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,Furnished,&Streak) && Exact(PaidBackup,BestBytes) &&
                        FFileHelper::SaveArrayToFile(TooMany,*PaidPath) && Expect(Receipt,ESaveStatus::Recovered,Streak));
                    auto ShortBest=BestBytes;
                    ShortBest.SetNum(ShortBest.Num()-AfterCourt-1);
                    ShortBest[4]=16;
                    ShortBest[12]=7;
                    RefreshCrc(ShortBest);
                    VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(ShortBest,*PaidPath) &&
                        Expect(Receipt,ESaveStatus::Recovered,Streak) && FFileHelper::SaveArrayToFile(TooMany,*PaidBackup) &&
                        Expect(Receipt,ESaveStatus::Invalid,Streak));
                    VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(BestBytes,*PaidBackup) &&
                        SaveCompany(Receipt,Furnished,&Streak,ESaveStatus::Recovered) &&
                        Expect(Receipt,ESaveStatus::Valid,Furnished) && Exact(PaidPath+TEXT(".v15"),V15));
                    UE_LOG(LogTemp,Display,TEXT("VECTRA_COURT_SAVE_PASS v15 archive, v16 best, range, backup and truncation"));

                    // A V16 company retains its original rail preset and court best.
                    // The preset remains dormant while the free desk pose is active.
                    auto Preset=Record;
                    Preset.Work.Layout=2;
                    Preset.Work.CourtBest=7;
                    TArray<uint8> V16;
                    VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,Preset,&Furnished) &&
                        FFileHelper::LoadFileToArray(V16,*PaidPath) && V16.Num()==BestBytes.Num());
                    V16.SetNum(V16.Num()-AfterCourt);
                    V16[4]=16;
                    V16[12]=7;
                    RefreshCrc(V16);
                    VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(V16,*PaidPath) && Preset.Work.Egg==0 &&
                        Expect(Receipt,ESaveStatus::Valid,Preset));
                    auto MovedDesk=Preset;
                    MovedDesk.Work.Seats.CustomDesk=true;
                    MovedDesk.Work.Seats.DeskX=-20.;
                    MovedDesk.Work.Seats.DeskYaw=2.;
                    TArray<uint8> DeskRecord;
                    VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,MovedDesk,&Preset) &&
                        Exact(PaidPath+TEXT(".v16"),V16) && Expect(Receipt,ESaveStatus::Valid,MovedDesk) &&
                        FFileHelper::LoadFileToArray(DeskRecord,*PaidPath) &&
                        DeskRecord.Num()==V16.Num()+AfterCourt && DeskRecord[4]==FCompanySave::FileVersion);
                    auto V17=DeskRecord;
                    V17.SetNum(V17.Num()-AfterEgg);
                    V17[4]=17;
                    V17[12]=7;
                    RefreshCrc(V17);
                    const int32 DeskFlag=V17.Num()-4-FWorkshopProgress::V17Bytes;
                    VECTRA_SAVE_REQUIRE(V17[DeskFlag]==1 && V17[DeskFlag-4]==7 &&
                        !SaveCompany(Receipt,Furnished,&Preset) && Exact(PaidPath,DeskRecord));
                    const auto RecoverDesk=[&](TArray<uint8> Bytes)
                    {
                        RefreshCrc(Bytes);
                        return FFileHelper::SaveArrayToFile(Bytes,*PaidPath) &&
                            Expect(Receipt,ESaveStatus::Recovered,Preset);
                    };
                    auto DamagedDesk=V17;
                    DamagedDesk[DeskFlag]=2;
                    VECTRA_SAVE_REQUIRE(RecoverDesk(DamagedDesk));
                    DamagedDesk[DeskFlag]=0; // Coordinates present without the custom flag.
                    VECTRA_SAVE_REQUIRE(RecoverDesk(DamagedDesk));
                    for (int32 I=0; I<3; ++I)
                    {
                        DamagedDesk=V17;
                        const int32 High=DeskFlag+8*(I+1);
                        DamagedDesk[High]=0x7f;
                        DamagedDesk[High-1]=I==1 ? uint8(0xf0) : uint8(0xf8); // Infinite Y, NaN X or yaw.
                        VECTRA_SAVE_REQUIRE(RecoverDesk(DamagedDesk));
                    }
                    DamagedDesk=V17;
                    DamagedDesk[DeskFlag+FWorkshopProgress::DeskBytes]=1; // Egg with no meal.
                    VECTRA_SAVE_REQUIRE(RecoverDesk(DamagedDesk));
                    for (const int32 Missing : {1,2}) // Missing egg or truncated yaw.
                    {
                        DamagedDesk=V17;
                        DamagedDesk.SetNum(DamagedDesk.Num()-Missing);
                        VECTRA_SAVE_REQUIRE(RecoverDesk(DamagedDesk));
                    }
                    VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,MovedDesk,&Preset,ESaveStatus::Recovered) && Exact(PaidPath,DeskRecord) &&
                        SaveCompany(Receipt,Furnished,&MovedDesk) && Exact(PaidBackup,DeskRecord) &&
                        Exact(PaidPath+TEXT(".v16"),V16));
                    UE_LOG(LogTemp,Display,TEXT("VECTRA_DESK_SAVE_PASS v16 archive, v17 free desk, invalid poses, backup"));
                    UE_LOG(LogTemp,Display,TEXT("VECTRA_EGG_SAVE_PASS cooked, paid, v16 default and malformed topping"));

                    // V17 has a turned desk and a partly padded board, but no
                    // printer coordinates. Only the printer changes on upgrade.
                    VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(V17,*PaidPath) &&
                        MovedDesk.Work.Seats.PrinterX==-20. && MovedDesk.Work.Seats.PrinterY==53. &&
                        Expect(Receipt,ESaveStatus::Valid,MovedDesk));
                    auto PrintedSpot=MovedDesk;
                    PrintedSpot.Work.Seats.PrinterX=-19.;
                    PrintedSpot.Work.Seats.PrinterY=72.;
                    TArray<uint8> PrinterRecord;
                    VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,PrintedSpot,&MovedDesk) &&
                        Expect(Receipt,ESaveStatus::Valid,PrintedSpot) && Exact(PaidPath+TEXT(".v17"),V17) &&
                        FFileHelper::LoadFileToArray(PrinterRecord,*PaidPath) &&
                        PrinterRecord.Num()==DeskRecord.Num() && PrinterRecord[4]==FCompanySave::FileVersion);
                    auto V18=PrinterRecord;
                    V18.SetNum(V18.Num()-AfterPrinter);
                    V18[4]=18;
                    V18[12]=7;
                    RefreshCrc(V18);
                    const int32 PrinterStart=V18.Num()-4-FWorkshopProgress::PrinterBytes;
                    VECTRA_SAVE_REQUIRE(FMemory::Memcmp(PrinterRecord.GetData(),DeskRecord.GetData(),PrinterStart)==0 &&
                        !SaveCompany(Receipt,Furnished,&MovedDesk)); // Stale by just the printer pose.
                    const auto RejectPrinter=[&](double X,double Y)
                    {
                        auto Bad=PrintedSpot;
                        Bad.Work.Seats.PrinterX=X;
                        Bad.Work.Seats.PrinterY=Y;
                        return !SaveCompany(Receipt,Bad,&PrintedSpot) && Exact(PaidPath,PrinterRecord) && Exact(PaidBackup,DeskRecord);
                    };
                    VECTRA_SAVE_REQUIRE(RejectPrinter(9.,53.) && RejectPrinter(-15.,17.) && RejectPrinter(-21.,72.));
                    VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,Furnished,&PrintedSpot) && Exact(PaidBackup,PrinterRecord));
                    const auto RecoverPrinter=[&](TArray<uint8> Bytes)
                    {
                        RefreshCrc(Bytes);
                        return FFileHelper::SaveArrayToFile(Bytes,*PaidPath) &&
                            Expect(Receipt,ESaveStatus::Recovered,PrintedSpot);
                    };
                    // Change the default X from -20 to +9 on disk, directly
                    // over the carton at Y=53. Exercise the actual record reader.
                    auto DamagedPrinter=V18;
                    FMemory::Memcpy(DamagedPrinter.GetData()+PrinterStart,DeskRecord.GetData()+PrinterStart,FWorkshopProgress::PrinterBytes);
                    DamagedPrinter[PrinterStart+6]=0x22;
                    DamagedPrinter[PrinterStart+7]=0x40;
                    VECTRA_SAVE_REQUIRE(RecoverPrinter(DamagedPrinter));
                    for (int32 High : {PrinterStart+7,PrinterStart+15})
                    {
                        DamagedPrinter=V18;
                        DamagedPrinter[High]=0x7f;
                        DamagedPrinter[High-1]=0xf8; // Quiet NaN on each axis separately.
                        VECTRA_SAVE_REQUIRE(RecoverPrinter(DamagedPrinter));
                    }
                    for (int32 Missing : {1,8,FWorkshopProgress::PrinterBytes})
                    {
                        DamagedPrinter=V18;
                        DamagedPrinter.SetNum(DamagedPrinter.Num()-Missing);
                        VECTRA_SAVE_REQUIRE(RecoverPrinter(DamagedPrinter));
                    }
                    VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,Furnished,&PrintedSpot,ESaveStatus::Recovered) &&
                        Expect(Receipt,ESaveStatus::Valid,Furnished) && Exact(PaidPath+TEXT(".v17"),V17));
                    UE_LOG(LogTemp,Display,TEXT("VECTRA_PRINTER_SAVE_PASS v17 archive, installed local pose, overlap, stale writer and backup"));

                    // V18 retains its printer and uses the original six mounts.
                    // Exchange the rooms again, then shift just the worktop items.
                    AngledRoom.Work.Seats.PrinterX=PrintedSpot.Work.Seats.PrinterX;
                    AngledRoom.Work.Seats.PrinterY=PrintedSpot.Work.Seats.PrinterY;
                    TArray<uint8> FixedMounts;
                    VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(V18,*PaidPath) &&
                        Expect(Receipt,ESaveStatus::Valid,PrintedSpot) &&
                        SaveCompany(Receipt,AngledRoom,&PrintedSpot) && Exact(PaidPath+TEXT(".v18"),V18) &&
                        Exact(PaidBackup,PrinterRecord) && FFileHelper::LoadFileToArray(FixedMounts,*PaidPath) &&
                        FixedMounts.Num()==V18.Num()+AfterPrinter && FixedMounts[4]==FCompanySave::FileVersion);
                    auto Arranged=AngledRoom;
                    constexpr double Offsets[][2]={{2.,-2.},{2.,0.},{-2.,3.},{0.,6.},{-2.,4.},{5.,0.}};
                    for (int I=EquipComputer;I<=EquipHeatGun;++I)
                    {
                        Arranged.Work.Seats.ToolX[I]=Offsets[I-1][0];
                        Arranged.Work.Seats.ToolY[I]=Offsets[I-1][1];
                    }
                    TArray<uint8> WorktopRecord;
                    FCompanySave Reloaded;
                    const int32 ToolStart=FixedMounts.Num()-4-AfterPrinter;
                    VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,Arranged,&AngledRoom) &&
                        LoadCompany(Receipt,Reloaded)==ESaveStatus::Valid && Same(Reloaded,Arranged) &&
                        Reloaded.Work.BayAngle==37. && Reloaded.Work.Pads[Index].Order==Pads.Order &&
                        Reloaded.State==Sim.Snapshot() && FFileHelper::LoadFileToArray(WorktopRecord,*PaidPath) &&
                        WorktopRecord.Num()==FixedMounts.Num() &&
                        FMemory::Memcmp(WorktopRecord.GetData(),FixedMounts.GetData(),ToolStart)==0 &&
                        !SaveCompany(Receipt,Furnished,&AngledRoom)); // Stale only by the offsets.
                    auto Illegal=AngledRoom;
                    Illegal.Work.Seats.ToolX[EquipPaste]=-6.; // Across the screw trays.
                    VECTRA_SAVE_REQUIRE(!SaveCompany(Receipt,Illegal,&Arranged));
                    Illegal=AngledRoom;
                    Illegal.Work.Seats.ToolX[EquipHeatGun]=-2.; // Clips the paste syringe.
                    VECTRA_SAVE_REQUIRE(!SaveCompany(Receipt,Illegal,&Arranged));
                    Illegal=Arranged;
                    Illegal.Work.Seats.ToolY[0]=1.; // No slot zero on the wire.
                    VECTRA_SAVE_REQUIRE(!SaveCompany(Receipt,Illegal,&Arranged) && Exact(PaidPath,WorktopRecord) &&
                        Exact(PaidBackup,FixedMounts) && SaveCompany(Receipt,Furnished,&Arranged) &&
                        Exact(PaidBackup,WorktopRecord));
                    const auto RecoverTools=[&](TArray<uint8> Bytes)
                    {
                        RefreshCrc(Bytes);
                        return FFileHelper::SaveArrayToFile(Bytes,*PaidPath) &&
                            Expect(Receipt,ESaveStatus::Recovered,Arranged);
                    };
                    auto V19=WorktopRecord;
                    V19.SetNum(V19.Num()-FWorkshopProgress::AfterWorktop);
                    V19[4]=19;
                    V19[12]=7;
                    RefreshCrc(V19);
                    auto DamagedTools=FixedMounts;
                    DamagedTools.SetNum(V19.Num());
                    DamagedTools[4]=19;
                    DamagedTools[12]=7;
                    const int32 PasteX=ToolStart+16*(EquipPaste-1);
                    DamagedTools[PasteX+6]=0x18;
                    DamagedTools[PasteX+7]=0xc0; // -6.0 on disk, with a valid CRC.
                    VECTRA_SAVE_REQUIRE(RecoverTools(DamagedTools));
                    for (int32 High : {ToolStart+7,V19.Num()-5})
                    {
                        DamagedTools=V19;
                        DamagedTools[High]=0x7f;
                        DamagedTools[High-1]=0xf8;
                        VECTRA_SAVE_REQUIRE(RecoverTools(DamagedTools));
                    }
                    for (int32 Missing : {1,8,FWorkshopProgress::WorktopBytes})
                    {
                        DamagedTools=V19;
                        DamagedTools.SetNum(DamagedTools.Num()-Missing);
                        VECTRA_SAVE_REQUIRE(RecoverTools(DamagedTools));
                    }
                    VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,Furnished,&Arranged,ESaveStatus::Recovered) &&
                        Expect(Receipt,ESaveStatus::Valid,Furnished) && Exact(PaidPath+TEXT(".v18"),V18));
                    UE_LOG(LogTemp,Display,TEXT("VECTRA_WORKTOP_SAVE_PASS v18 archive, stack, six shifts at 37 degrees, stale writer, overlap and recovery"));
                    VECTRA_SAVE_REQUIRE(CheckPlants(Arranged,V19,WorktopRecord,Furnished));
                    UE_LOG(LogTemp,Display,TEXT("VECTRA_PLANT_SAVE_PASS v19 archive, independent pots, moisture, basil, conflicts and recovery"));
                    VECTRA_SAVE_REQUIRE(CheckLayoutsAndScores(Furnished,Arranged));
                    VECTRA_SAVE_REQUIRE(!SaveCompany(Receipt,Record,&Record,ESaveStatus::Valid) &&
                        SaveCompany(Receipt,Record,&Furnished,ESaveStatus::Valid) &&
                        Exact(PaidPath+TEXT(".v13"),V13) && Exact(PaidPath,V10));
                    UE_LOG(LogTemp,Display,TEXT("VECTRA_SEATS_SAVE_PASS v13 archive, sofa, chair, stale layout"));
                    auto V12=V10;
                    V12.SetNum(V12.Num()-FWorkshopProgress::ApartmentBytes);
                    V12[4]=12;
                    V12[12]=7;
                    RefreshCrc(V12);
                    VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(V12,*PaidPath) &&
                        Expect(Receipt,ESaveStatus::Valid,Record));
                    VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,Record,&Record,ESaveStatus::Valid) &&
                        Exact(PaidPath+TEXT(".v12"),V12));
                    UE_LOG(LogTemp,Display,TEXT("VECTRA_BOND_SAVE_PASS v12 archive, bond, rotated bay"));
                    auto V11=V10;
                    V11.SetNum(V11.Num()-FWorkshopProgress::SetupBytes);
                    V11[4]=11;
                    V11[12]=7;
                    RefreshCrc(V11);
                    VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(V11,*PaidPath) &&
                        Expect(Receipt,ESaveStatus::Valid,Record));
                    VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,Record,&Record,ESaveStatus::Valid) &&
                        Exact(PaidPath+TEXT(".v11"),V11));
                    UE_LOG(LogTemp,Display,TEXT("VECTRA_SETUP_SAVE_PASS v11 archive, existing equipment"));
                    V10.SetNum(V10.Num()-FWorkshopProgress::PadBytes-FWorkshopProgress::SetupBytes);
                    V10[4]=10;
                    V10[12]=7;
                    RefreshCrc(V10);
                    auto Sequential=Record;
                    Sequential.Work.Pads[Index]=FPadRun::Sequential(2);
                    VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(V10,*PaidPath) &&
                        Expect(Receipt,ESaveStatus::Valid,Sequential));
                    VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,Record,&Sequential,ESaveStatus::Valid) &&
                        Exact(PaidPath+TEXT(".v10"),V10) && Expect(Receipt,ESaveStatus::Valid,Record));
                    UE_LOG(LogTemp,Display,TEXT("VECTRA_PAD_SAVE_PASS v10 archive, nonsequential placement"));
                    Pads={};
                }
                VECTRA_SAVE_REQUIRE(RoundTrip(Receipt) && Record.Fasteners==(uint16(Prep)<<9));
            }
            VECTRA_SAVE_REQUIRE(Sim.FitNext(Sim.Revision()) && Sim.FitNext(Sim.Revision()));
            Record.Fasteners=4;
            Record.Work.Riser=1;
            VECTRA_SAVE_REQUIRE(RoundTrip(Receipt));
            Record.Work.Riser=0;
            Record.bRigConnected = true;
            VECTRA_SAVE_REQUIRE(Sim.StartBenchmark(Sim.Revision()));
            Sim.Advance(3.5f);
            VECTRA_SAVE_REQUIRE(RoundTrip(Receipt) && Sim.IsRunning() && !Sim.HasResult());
            VECTRA_SAVE_REQUIRE(Record.State.BenchmarkRemaining == 8.5 && !Sim.LiftCard(Sim.Revision()));
            Sim.Advance(8.5f);
            VECTRA_SAVE_REQUIRE(Sim.HasResult() && Sim.GetOrder().Lab.LastScore() == Boards[Index].Score);
            if (Index == 0) VECTRA_SAVE_REQUIRE(Sim.Mount(Sim.Revision()));
            Record.bRigConnected = false;
        }
        VECTRA_SAVE_REQUIRE(!Sim.Select(1, Sim.Revision()) && RoundTrip(Receipt));
        VECTRA_SAVE_REQUIRE(Sim.WasTested(0) && !Sim.WasTested(1) && !Sim.WasTested(2));
        VECTRA_SAVE_REQUIRE(Sim.GetOrder().Reference().MemoryGB == 16 && Sim.GetOrder().Lab.LastScore() == 18450);
        Record.bWindowOpen = true;
        Record.bPatioOpen = false;
        Record.ReadMail = 7;
        VECTRA_SAVE_REQUIRE(Sim.LiftCard(Sim.Revision()) && RoundTrip(Receipt));
        VECTRA_SAVE_REQUIRE(!Sim.OriginalSeller()[0] && !Sim.FirstApproved());
        VECTRA_SAVE_REQUIRE(Sim.PackCard(Sim.Revision()) && RoundTrip(Receipt));
        VECTRA_SAVE_REQUIRE(!Sim.FirstApproved() &&
            FMemory::Memcmp(Sim.OriginalSeller(),Sim.Brand().Company,sizeof(Record.State.FirstSeller))==0);
        FMemory::Memcpy(Record.Work.NextModel,"Arc",4);
        Record.Work.NextFinish=3;
        VECTRA_SAVE_REQUIRE(RoundTrip(Receipt) && Record.Work.NextFinish==3 &&
            !FCStringAnsi::Strcmp(Record.Work.NextModel,"Arc"));
        FMemory::Memzero(Record.Work.NextModel);
        Record.Work.NextFinish=0;
        VECTRA_SAVE_REQUIRE(Sim.PrintLabel(Sim.Revision()) && RoundTrip(Receipt));
        VECTRA_SAVE_REQUIRE(Sim.TakeLabel(Sim.Revision()) && RoundTrip(Receipt));
        VECTRA_SAVE_REQUIRE(Sim.ApplyLabel(Sim.Revision()) && RoundTrip(Receipt));
        VECTRA_SAVE_REQUIRE(Sim.TakeParcel(Sim.Revision()) && RoundTrip(Receipt));
        VECTRA_SAVE_REQUIRE(Sim.StageBox(Sim.Revision()));
        const auto PriorReview = Sim.Revision();
        VECTRA_SAVE_REQUIRE(RoundTrip(Receipt) && !Sim.SchedulePickup(PriorReview));
        VECTRA_SAVE_REQUIRE(Sim.SchedulePickup(Sim.Revision()));
        // Exercise both schedules through the actual reader and writer in
        // SaveGamesQA. The old snapshot differs only in its initial countdown.
        const auto Booking = Sim.Snapshot();
        {
            auto Reward=Booking;
            Reward.CraftMarks[0]=Craft::All;
            FCompanySimulation Skilled;
            VECTRA_SAVE_REQUIRE(Skilled.Restore(Reward) && Skilled.CertifiedPremium()==24);
            const int Before=Skilled.Cash();
            auto SaleRecord=Record;
            SaleRecord.State=Skilled.Snapshot();
            TArray<uint8> Wire;
            FCompanySave Copy;
            VECTRA_SAVE_REQUIRE(EncodeVisit(SaleRecord,Wire) && DecodeVisit(Wire,Copy) &&
                Copy.State==SaleRecord.State && Skilled.Restore(Copy.State));
            Skilled.Advance(10.f);
            VECTRA_SAVE_REQUIRE(Skilled.Cash()==Before+660+24 && Skilled.Statement().Balance==Skilled.Cash());
            const auto Settled=Skilled.Snapshot();
            VECTRA_SAVE_REQUIRE(Skilled.Restore(Settled) && !Skilled.SchedulePickup(Skilled.Revision()));
            Skilled.Advance(121.f);
            VECTRA_SAVE_REQUIRE(Skilled.Cash()==Before+684 && Skilled.BeginNextOrder(Skilled.Revision()) &&
                Skilled.Restore(Skilled.Snapshot()) && Skilled.CraftPremium(0)==24 && Skilled.CraftPremium(1)==0);
            Reward.CraftMarks[0]=128;
            VECTRA_SAVE_REQUIRE(!Skilled.Restore(Reward));
            UE_LOG(LogTemp,Display,TEXT("VECTRA_CRAFT_SAVE_PASS pickup, visit, restore, next contract"));
        }
        auto OldBooking = Booking;
        OldBooking.PickupRemaining = 6.;
        VECTRA_SAVE_REQUIRE(Sim.Restore(OldBooking));
        Sim.Advance(2.5f);
        VECTRA_SAVE_REQUIRE(RoundTrip(Receipt) && Sim.PickupSecondsLeft() == 3.5);
        VECTRA_SAVE_REQUIRE(Sim.EffectivePickupSeconds() == 6. && Sim.Cash() == 238);
        Sim.Advance(3.5f);
        VECTRA_SAVE_REQUIRE(RoundTrip(Receipt) && Sim.Cash() == 898 && Sim.EffectiveTransitDuration() == 60.);
        Sim.Advance(59.75f);
        VECTRA_SAVE_REQUIRE(RoundTrip(Receipt) && !Sim.CanBeginNextOrder());
        Sim.Advance(.25f);
        Record.ReadMail |= 8;
        VECTRA_SAVE_REQUIRE(RoundTrip(Receipt) && Sim.CanBeginNextOrder() && Sim.Cash() == 898);
        Record.ReadMail = 7;
        VECTRA_SAVE_REQUIRE(Sim.Restore(Booking) && Sim.PickupSecondsLeft() == 10.);
        Sim.Advance(6.f);
        VECTRA_SAVE_REQUIRE(RoundTrip(Receipt) && Sim.PickupSecondsLeft() == 4. && Sim.Cash() == 238);
        VECTRA_SAVE_REQUIRE(Sim.EffectivePickupSeconds() == 10. && !Sim.GetOrder().IsShipped());
        Sim.Advance(3.5f);
        VECTRA_SAVE_REQUIRE(Sim.PickupSecondsLeft() == .5 && Sim.Cash() == 238);
        Sim.Advance(.5f);
        VECTRA_SAVE_REQUIRE(RoundTrip(Receipt) && Sim.Dispatch() == EDispatch::Collected);
        VECTRA_SAVE_REQUIRE(Sim.Cash() == 898 && Sim.GetOrder().ShippedBoard().MemoryGB == 16);
        VECTRA_SAVE_REQUIRE(Sim.GetOrder().HasReference() && Sim.GetOrder().Reference().Score == 18450);
        Sim.Advance(60.f);
        VECTRA_SAVE_REQUIRE(Sim.EffectiveTransitDuration() == 120. && !Sim.AtDestination());
        Sim.Advance(60.f);
        VECTRA_SAVE_REQUIRE(!Sim.SchedulePickup(Sim.Revision()) && !Sim.LiftCard(Sim.Revision()) && Sim.Cash() == 898);
        VECTRA_SAVE_REQUIRE(Expect(Receipt, ESaveStatus::Valid, Record));
        const auto FirstReceipt = Record;
        Record.ReadMail |= 8;
        VECTRA_SAVE_REQUIRE(Sim.CanBeginNextOrder() && RoundTrip(Receipt));
        // V8 could have approved a sale, then changed the company name.
        // Simulate that file and verify the V11 round trip cannot invent an issuer.
        TArray<uint8> OldSale;
        VECTRA_SAVE_REQUIRE(Sim.FirstApproved() && FFileHelper::LoadFileToArray(OldSale,*PaidPath) &&
            OldSale.Num()>FWorkshopProgress::HomeBytes+16 && OldSale[4]==FCompanySave::FileVersion);
        // Home Studio 0.20.2 recorded the first seller only. Migrate that
        // exact wire form, including its checksum and untouched archive.
        TArray<uint8> V9=OldSale;
        V9.SetNum(V9.Num()-FWorkshopProgress::SellerBytes-FWorkshopProgress::PadBytes-FWorkshopProgress::SetupBytes);
        V9[4]=9;
        V9[12]=7;
        RefreshCrc(V9);
        VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(V9,*PaidPath) && Expect(Receipt,ESaveStatus::Valid,Record));
        VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,Record,&Record,ESaveStatus::Valid) &&
            Exact(PaidPath+TEXT(".v9"),V9) && Expect(Receipt,ESaveStatus::Valid,Record));
        UE_LOG(LogTemp,Display,TEXT("VECTRA_SELLER_SAVE_PASS v9 issuer and archive"));
        OldSale.SetNum(OldSale.Num()-FWorkshopProgress::HomeBytes);
        OldSale[4]=8;
        OldSale[12]=7;
        RefreshCrc(OldSale);
        VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(OldSale,*PaidPath));
        FCompanySave Unattributed;
        FCompanySimulation PriorSale;
        VECTRA_SAVE_REQUIRE(LoadCompany(Receipt,Unattributed)==ESaveStatus::Valid &&
            PriorSale.Restore(Unattributed.State) && PriorSale.FirstApproved() && !PriorSale.OriginalSeller()[0]);
        VECTRA_SAVE_REQUIRE(SaveCompany(Receipt,Unattributed,&Unattributed,ESaveStatus::Valid) &&
            Exact(PaidPath+TEXT(".v8"),OldSale) && Expect(Receipt,ESaveStatus::Valid,Unattributed));
        VECTRA_SAVE_REQUIRE(Sim.BeginNextOrder(Sim.Revision()));
        Record.ReadMail = 1;
        Record.Fasteners=0;
        VECTRA_SAVE_REQUIRE(RoundTrip(Receipt) && Sim.Tier()==1 && Sim.Cash()==898 && Sim.Required(2)==6);
        VECTRA_SAVE_REQUIRE(SaveCompany(Receipt, FirstReceipt));
        VECTRA_SAVE_REQUIRE(Expect(Delivery, ESaveStatus::Valid, Inbound));
        VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(V4,*InboundPath));
        VECTRA_SAVE_REQUIRE(Expect(Delivery,ESaveStatus::Valid,Inbound));
        auto Named=Inbound;
        Named.State.Brand.Company[0]='Z';
        Named.State.Brand.Models[0][0]='M';
        Named.State.Brand.Stripe[0]=5;
        VECTRA_SAVE_REQUIRE(SaveCompany(Delivery,Named,&Inbound,ESaveStatus::Valid));
        VECTRA_SAVE_REQUIRE(Exact(InboundPath+TEXT(".v4"),V4));
        VECTRA_SAVE_REQUIRE(Expect(Delivery,ESaveStatus::Valid,Named));
        // An original 16 GB company keeps its own identity, order and timer.
        TArray<uint8> V5;
        VECTRA_SAVE_REQUIRE(FFileHelper::LoadFileToArray(V5,*InboundPath) && ToV5(V5));
        RefreshCrc(V5);
        VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(V5,*InboundPath));
        VECTRA_SAVE_REQUIRE(Expect(Delivery,ESaveStatus::Valid,Named));
        FCompanySimulation Legacy;
        FCompanySave FromV5;
        VECTRA_SAVE_REQUIRE(LoadCompany(Delivery,FromV5)==ESaveStatus::Valid &&
            FromV5.State.Campaign==0 && FromV5.State.GamerBrand==FProductIdentity{} &&
            FromV5.State.Brand==Named.State.Brand && Legacy.Restore(FromV5.State) &&
            !Legacy.Starter() && Legacy.GetOrder().Lab.Board().MemoryGB==16 &&
            Legacy.Cash()==238 && Legacy.DeliverySecondsLeft()==9.);
        VECTRA_SAVE_REQUIRE(SaveCompany(Delivery,Named,&FromV5,ESaveStatus::Valid));
        VECTRA_SAVE_REQUIRE(Exact(InboundPath+TEXT(".v5"),V5) && Expect(Delivery,ESaveStatus::Valid,Named));
        // The previous starter campaign had one plant clock and supplied tools.
        // Remove the V8/V9 extensions and the two V7 fields and rebuild the V6 checksum.
        auto Earlier=FCompanySimulation::NewCompany(true);
        Earlier.Advance(17.f);
        VECTRA_SAVE_REQUIRE(Earlier.WaterPlant(Earlier.Revision(),false));
        FCompanySave Prior;
        Prior.State=Earlier.Snapshot();
        Prior.SavedUtc=Named.SavedUtc;
        VECTRA_SAVE_REQUIRE(SaveCompany(Delivery,Prior,&Named,ESaveStatus::Valid));
        TArray<uint8> V6;
        VECTRA_SAVE_REQUIRE(FFileHelper::LoadFileToArray(V6,*InboundPath) && V6.Num()>32 && V6[4]==FCompanySave::FileVersion);
        V6.SetNum(V6.Num()-int32(sizeof(int32)+sizeof(double))-FWorkshopProgress::WireBytes);
        V6[4]=6;
        V6[12]=7;
        RefreshCrc(V6);
        VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(V6,*InboundPath));
        Prior.State.Household.LastDeskWatered=Prior.State.Household.LastWatered;
        VECTRA_SAVE_REQUIRE(Expect(Delivery,ESaveStatus::Valid,Prior) && Earlier.Restore(Prior.State));
        VECTRA_SAVE_REQUIRE(Earlier.Starter() && Earlier.Cash()==750 && Earlier.Equipment().Complete() &&
            !Earlier.PurchaseEquipment(EquipBench,Earlier.Revision()));
        VECTRA_SAVE_REQUIRE(SaveCompany(Delivery,Prior,&Prior,ESaveStatus::Valid) &&
            Exact(InboundPath+TEXT(".v6"),V6) && Expect(Delivery,ESaveStatus::Valid,Prior));
        // A new workshop can own only a printer. Preserve its debit and both
        // independent plant clocks through the real on-disk reader.
        auto Partial=FCompanySimulation::NewCompany();
        VECTRA_SAVE_REQUIRE(Partial.PurchaseEquipment(EquipPrinter,Partial.Revision()));
        Partial.Advance(13.f);
        VECTRA_SAVE_REQUIRE(Partial.WaterPlant(Partial.Revision(),true));
        FCompanySave PartialSave;
        PartialSave.State=Partial.Snapshot();
        PartialSave.SavedUtc=Named.SavedUtc;
        VECTRA_SAVE_REQUIRE(SaveCompany(Delivery,PartialSave,&Prior,ESaveStatus::Valid) &&
            Expect(Delivery,ESaveStatus::Valid,PartialSave));
        TArray<uint8> V7;
        VECTRA_SAVE_REQUIRE(FFileHelper::LoadFileToArray(V7,*InboundPath) && V7.Num()>40 && V7[4]==FCompanySave::FileVersion);
        V7.SetNum(V7.Num()-FWorkshopProgress::WireBytes);
        V7[4]=7;
        V7[12]=7;
        RefreshCrc(V7);
        VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(V7,*InboundPath) && Expect(Delivery,ESaveStatus::Valid,PartialSave));
        auto Snacks=PartialSave;
        Snacks.Work.SnacksUsed=0x21;
        Snacks.Work.BowlFilled=1;
        VECTRA_SAVE_REQUIRE(SaveCompany(Delivery,Snacks,&PartialSave,ESaveStatus::Valid) &&
            Exact(InboundPath+TEXT(".v7"),V7) && Expect(Delivery,ESaveStatus::Valid,Snacks));
        VECTRA_SAVE_REQUIRE(!SaveCompany(Delivery,Named,&PartialSave,ESaveStatus::Valid));
        TArray<uint8> V8;
        VECTRA_SAVE_REQUIRE(FFileHelper::LoadFileToArray(V8,*InboundPath) && V8.Num()>44 && V8[4]==FCompanySave::FileVersion);
        V8.SetNum(V8.Num()-FWorkshopProgress::HomeBytes);
        V8[4]=8;
        V8[12]=7;
        RefreshCrc(V8);
        VECTRA_SAVE_REQUIRE(FFileHelper::SaveArrayToFile(V8,*InboundPath) && Expect(Delivery,ESaveStatus::Valid,Snacks));
        auto Apartment=Snacks;
        Apartment.Work.Layout=0xfa;
        Apartment.Work.Kitchen=0x193;
        Apartment.Work.FanOn=1;
        VECTRA_SAVE_REQUIRE(SaveCompany(Delivery,Apartment,&Snacks,ESaveStatus::Valid) &&
            Exact(InboundPath+TEXT(".v8"),V8) && Expect(Delivery,ESaveStatus::Valid,Apartment));
        VECTRA_SAVE_REQUIRE(!SaveCompany(Delivery,Named,&Snacks,ESaveStatus::Valid));
        VECTRA_SAVE_REQUIRE(SaveCompany(Delivery,Named,&Apartment,ESaveStatus::Valid));
        UE_LOG(LogTemp,Display,TEXT("VECTRA_LAYOUT_SAVE_PASS v8 migration, layout, kitchen, fan"));
        UE_LOG(LogTemp,Display,TEXT("VECTRA_APARTMENT_SAVE_PASS v7 archive, partial bench, snacks, stale writer"));
        UE_LOG(LogTemp,Display,TEXT("VECTRA_WORKSHOP_SAVE_PASS v6 archive, printer only, separate plant clocks"));
        // A real disk round trip during production and after collection.
        // Reinstate the inbound fixture for the next process.
        FCompanySimulation Partner;
        auto Logo=Named.State.Brand;
        Logo.Stripe[0]=1;
        VECTRA_SAVE_REQUIRE(PrepareMayaReferral(Partner,Logo));
        VECTRA_SAVE_REQUIRE(Partner.StartPair(PairDrift,Partner.Revision()));
        Partner.Advance(31.25f);
        FCompanySave Pending;
        Pending.State=Partner.Snapshot();
        // Distinct issuers reveal accidental swaps across the saved edition slots.
        Pending.State.LaterSellers[0][0]='A';
        Pending.State.LaterSellers[1][0]='B';
        Pending.SavedUtc=Named.SavedUtc;
        VECTRA_SAVE_REQUIRE(SaveCompany(Delivery,Pending,&Named,ESaveStatus::Valid));
        FCompanySave Reloaded;
        VECTRA_SAVE_REQUIRE(LoadCompany(Delivery,Reloaded)==ESaveStatus::Valid && Same(Reloaded,Pending));
        VECTRA_SAVE_REQUIRE(Partner.Restore(Reloaded.State) && Partner.Cash()==112);
        auto Updated=Partner.Brand();
        Updated.Company[0]='C';
        VECTRA_SAVE_REQUIRE(Partner.SetBrand(Updated,Partner.Revision()) &&
            Partner.EditionSeller(1)[0]=='A' && Partner.EditionSeller(2)[0]=='B');
        Partner.Advance(28.75f);
        VECTRA_SAVE_REQUIRE(Partner.CollectPair(Partner.Revision()) && Partner.Cash()==1512);
        Pending.State=Partner.Snapshot();
        VECTRA_SAVE_REQUIRE(SaveCompany(Delivery,Pending,&Reloaded,ESaveStatus::Valid));
        VECTRA_SAVE_REQUIRE(LoadCompany(Delivery,Reloaded)==ESaveStatus::Valid && Same(Reloaded,Pending));
        VECTRA_SAVE_REQUIRE(Partner.Restore(Reloaded.State) && !Partner.CollectPair(Partner.Revision()));
        VECTRA_SAVE_REQUIRE(SaveCompany(Delivery,Named) && SaveCompany(Delivery,Named));
        UE_LOG(LogTemp, Display, TEXT("VECTRA_SAVE_FILES_PASS receipt=898 delivery=9s"));
        return true;
#undef VECTRA_SAVE_REQUIRE
#else
        return false;
#endif
    }
}
#endif
