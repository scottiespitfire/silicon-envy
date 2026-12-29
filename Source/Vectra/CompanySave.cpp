#include "CompanySave.h"
#include "SaveCompatibility54.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "WorldClock.h"
#include "HomeControls.h"
#include "Kitchen.h"
#include "PhotoFiles.h"
#include "PlantPlacement.h"
#include "WorkshopShipping.h"
#include "Worktop.h"

#include "HAL/FileManager.h"
#include "HAL/PlatformFile.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/PlatformProcess.h"
#include "Misc/CommandLine.h"
#include "Misc/Crc.h"
#include "Misc/DateTime.h"
#include "Misc/Guid.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/ScopeLock.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

#if PLATFORM_WINDOWS
#include "Containers/StringConv.h"
#include "Windows/WindowsHWrapper.h"
#endif

namespace Vectra::CompanyFiles
{
    constexpr uint32 Magic = SaveCompatibility54::Magic; // SENV in little-endian byte order.
    constexpr uint32 FileVersion = FCompanySave::FileVersion;
    constexpr int64 MaxBytes = 512*1024;
    FCriticalSection Access;

    FString SlotPath(int32 Slot)
    {
#if WITH_DEV_AUTOMATION_TESTS
        if(FParse::Param(FCommandLine::Get(),TEXT("UE54Scratch")))
            return FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("UE54Scratch"),
                FString::Printf(TEXT("Company%d.sav"), Slot+1));
#endif
        const bool Testing = FParse::Param(FCommandLine::Get(), TEXT("VectraVisitTest")) ||
            FParse::Param(FCommandLine::Get(), TEXT("VectraSaveTest")) ||
            FParse::Param(FCommandLine::Get(), TEXT("VectraStarterTest"));
        return FPaths::Combine(FPaths::ProjectSavedDir(), Testing ? TEXT("SaveGamesQA") : TEXT("SaveGames/Contracts"),
                               FString::Printf(TEXT("Company%d.sav"), Slot + 1));
    }

    uint8 Flags(const FCompanySave& S)
    {
        return static_cast<uint8>((S.bCartonOpen ? 1 : 0) | (S.bRigConnected ? 2 : 0) |
            (S.bWindowOpen ? 4 : 0) | (S.bPatioOpen ? 8 : 0) | (S.bDeskVisited ? 16 : 0));
    }

    bool Valid(const FCompanySave& S)
    {
        if (!FHomeControls::Valid(S.HomeBits) || S.SavedUtc < 0 || S.SavedUtc > FDateTime::MaxValue().ToUnixTimestamp() || S.ReadMail > 15)
            return false;
        FCompanySimulation Candidate;
        if (!Candidate.Restore(S.State) || Candidate.Snapshot() != S.State) return false;
        // Three fastener counts, then three two-bit PCB preparation states.
        const auto& Work=S.Work;
        if((Work.GarageStyle45 && !Candidate.InGarage43()) || (Work.GarageStyle45&0xc0) ||
           (Work.GarageStyle45&3)==3 || (Work.GarageStyle45&12)==12 || (Work.GarageStyle45&48)==48) return false;
        if(!Work.Living48.Valid(Candidate.ApprovedCount(),WorldTime(Candidate.ElapsedSeconds()).Day)) return false;
        if(Work.AwardExtras46>3 || (!Work.Award39 && Work.AwardExtras46)) return false;
        if(Work.Award39 && (Work.Award39>Candidate.ApprovedCount() || Work.Album.Wall || !(Work.MoveInBits&32))) return false;
        if(!Work.Board37.ValidFor(Candidate.Tier(),Candidate.FamilySize())) return false;
        for(const auto& R:Work.Board37.Samples) if(R.Scorched!=Candidate.PowerDamaged41(R.Design)) return false;
        for(const auto& Sample37:Work.Board37.Samples)
            if(Candidate.Kit()!=EKit::AtBench || Sample37.Chips!=Candidate.BoardAt(Sample37.Design).ChipsRequired()) return false;
        if(Work.Runs37.Active.Id && (!Candidate.IsRunning() || Work.Runs37.Active.Job!=Candidate.JobIndex() ||
            Work.Runs37.Active.Spec!=Candidate.GetOrder().Lab.Board())) return false;
        if(Work.Guided>1 || Work.Reply>2 || Work.Landing>1 ||
            (Work.Landing && (Work.Founder.Keys || Work.MoveInBits || S.bDeskVisited || S.State.Equipment.Mask!=0 || S.State.Kit!=EKit::Empty)) ||
            !Work.Account.Valid(S.State,WorldTime(Candidate.ElapsedSeconds()).Day)) return false;
        if(!Work.Founder.Valid() || !Work.Rail.Valid(S.bWindowOpen)) return false;
        if(!Work.ValidMastery() || !Work.ValidPizzaPose()) return false;
        if(Work.MoveInBits>0x7F || Work.PizzaState>5 || Work.PizzaKind>2 || Work.PizzaSlices>6 ||
           !FMath::IsFinite(Work.PizzaDue) || Work.PizzaDue<0.) return false;
        if(Work.PizzaState==0 && (Work.PizzaKind || Work.PizzaSlices || Work.PizzaDue!=0.)) return false;
        if(Work.PizzaState==1 && !(Work.PizzaDue>0. && Work.PizzaDue<=Candidate.ElapsedSeconds()+20.001 && Work.PizzaSlices==6)) return false;
        if(Work.PizzaState>=2 && Work.PizzaState<=4 && Work.PizzaSlices<1) return false;
        if(Work.PizzaState==5 && Work.PizzaSlices!=0) return false;
        if (!S.State.SecondSpin)
        {
            if(Work.SpinDue!=0. || Work.SpinPlace || Work.SpinLit) return false;
        }
        else if(!(Work.SpinDue>=FCompanySimulation::DeliverySeconds &&
                  Work.SpinDue<=S.State.History.Elapsed+FCompanySimulation::DeliverySeconds) ||
                Work.SpinPlace>27 || Work.SpinLit>1 || (Work.SpinLit && Work.SpinPlace<2) ||
                (Work.SpinPlace && Work.SpinDue>S.State.History.Elapsed)) return false;
        if (!Work.Album.Valid() || Work.CourtBest>FWorkshopProgress::MaxCourtBest) return false;
        for (int32 Score:Work.ArcadeBest)
            if (Score<0 || Score>99999999) return false;
        if (Work.CoffeeProfile>8 || Work.Recipe>3 || (Work.Recipe && !Work.Breakfast) ||
            !FKitchen::ValidBreakfast(Work.Kitchen,Work.Breakfast,Work.Recipe) ||
            (Work.Breakfast && (Work.Egg || Work.Basil))) return false;
        // Toppings follow the cooked meal or its remaining paid bites.
        constexpr uint16 SavedMeal=0x0080|0x6000;
        if (Work.Egg>1 || Work.Basil>1 || ((Work.Egg || Work.Basil) && !(Work.Kitchen&SavedMeal))) return false;
        if (!FMath::IsFinite(Work.PickedAt) || Work.PickedAt<0. ||
            Work.PickedAt>Candidate.ElapsedSeconds()+.001 || (Work.Basil && Work.PickedAt==0.)) return false;
        if(!FHomeControls::ValidLayout(Work.Layout,S.HomeBits) || Work.FanOn>1 ||
           !FKitchen::Valid(Work.Kitchen) || ((Work.Kitchen&0x18) && !Candidate.Stock(GoodCoffee)) ||
           ((Work.Kitchen&0x80) && !Work.Breakfast && !Candidate.Stock(GoodRamen))) return false;
        const auto& Seats=Work.Seats;
        if(!FMath::IsFinite(Seats.ConsoleX) || !FMath::IsFinite(Seats.ConsoleY) ||
            !FMath::IsFinite(Seats.ConsoleYaw) || FMath::Abs(Seats.ConsoleYaw)>180.) return false;
        if(!FMath::IsFinite(Seats.DeskX) || !FMath::IsFinite(Seats.DeskY) ||
            !FMath::IsFinite(Seats.DeskYaw) || FMath::Abs(Seats.DeskYaw)>180. ||
            (!Seats.CustomDesk && (Seats.DeskX!=0. || Seats.DeskY!=0. || Seats.DeskYaw!=0.))) return false;
        // A guest can have a paid outdoor meal pending. Adoption happens
        // indoors after the bowl clears, and ends outdoor visits.
        if (Work.Bond.Trust==Tabby::ETrust::Adopted && Work.BowlFilled) return false;
        if ((S.Fasteners>>15) || Work.SnacksUsed>63 || (Work.Stencils>>BoardCount) ||
            Work.BowlFilled>3 || (Work.BowlFilled&FWorkshopProgress::CountedVisit &&
            (!(Work.BowlFilled&FWorkshopProgress::PaidBowl) || Work.Bond.LastAdvance<0.)) ||
            Work.Riser>1 || Work.Bay>1) return false;
        const auto& Delivery=Work.Delivery;
        const auto Gear=Candidate.Equipment();
        if (!FMath::IsFinite(Delivery.Due) || Delivery.Due<0. ||
            Delivery.Due>Candidate.ElapsedSeconds()+15.001 ||
            (Delivery.Mask && (Gear.Mask<0 || (Delivery.Mask&~Gear.Mask) ||
             Candidate.JobIndex()!=0 || (Candidate.Kit()>EKit::Stored &&
                (Delivery.Mask!=(1<<EquipPrinter) || Candidate.Dispatch()>EDispatch::Packed)))) ||
            (!Delivery.Mask && Delivery.Due!=0.) || (Delivery.Held&~Delivery.Mask) ||
            (Delivery.AtDoor&~Delivery.Mask) || (Delivery.Held&~Delivery.Ready(Candidate.ElapsedSeconds())) ||
            ((Delivery.Held&(1<<EquipPrinter)) && Delivery.Held!=(1<<EquipPrinter)) ||
            !FWorkshopEquipment{Gear.Mask&~Delivery.Mask}.Valid()) return false;
        // The same footprint applies on every desk. An uninstalled printer
        // retains the original quick-placement spot, including while carried.
        if (!FMath::IsFinite(Seats.PrinterX) || !FMath::IsFinite(Seats.PrinterY) ||
            PrinterSpotIssue(Seats.PrinterX,Seats.PrinterY)) return false;
        if ((!Gear.Has(EquipPrinter) || Delivery.Has(EquipPrinter)) &&
            (Seats.PrinterX!=-20. || Seats.PrinterY!=53.)) return false;
        if (!WorkshopMovement::ValidPots(Seats)) return false;
        if (!Work.Bond.Valid(Candidate.ElapsedSeconds()) || Work.HasBayPose>1) return false;
        const bool HasBench=Gear.Has(EquipBench) && !Delivery.Has(EquipBench);
        // The layout check reserves slot zero and all six footprints. Never
        // persist a preview of boxed gear, even when the target would fit.
        if (WorkshopMovement::WorktopIssue(Seats)) return false;
        for (int I=EquipComputer; I<=EquipHeatGun; ++I)
        {
            if ((!HasBench || !Gear.Has(I) || Delivery.Has(I)) &&
                (Seats.ToolX[I]!=0. || Seats.ToolY[I]!=0.)) return false;
        }
        if ((!HasBench && (Work.Bay || Work.HasBayPose)) || (Work.Bay && Work.HasBayPose)) return false;
        if (!Work.HasBayPose && (Work.BayX!=0. || Work.BayY!=460. || Work.BayAngle!=0.)) return false;
        // Resolve the two original stops exactly as BayPose does. A carried
        // or boxed bench has no floor footprint until installation.
        const FVector Bay=Work.Bay ? FVector(-30.,445.,0.) : FVector(Work.BayX,Work.BayY,Work.BayAngle);
        if (!FMath::IsFinite(Bay.X) || !FMath::IsFinite(Bay.Y) ||
            !FMath::IsFinite(Bay.Z) || FMath::Abs(Bay.Z)>180.) return false;
        if ((Work.HasBayPose || Seats!=WorkshopMovement::FSeats{}) &&
            FHomeControls::RoomIssue(Seats,Work.Layout,Bay,HasBench)) return false;
        if (Work.Positioned>1 || (!Work.Positioned && (Work.RugX!=-80. || Work.RugY!=0. || Work.RugYaw!=0.)) ||
            !FitsRug(Work.RugX,Work.RugY,Work.RugYaw) ||
            FMath::Abs(Work.RugYaw)>360.) return false;
        // Presets retain the equipment they were saved with. Later purchases
        // must not invalidate an earlier layout, or count as placed in transit.
        if (!Work.Presets.Valid()) return false;
        const int Installed=Gear.Mask&~Delivery.Mask;
        for (const auto& Slot:Work.Presets.Slots)
        {
            if (!Slot.Used) continue;
            if ((Slot.Required&~Installed) || !FHomeControls::Valid(Slot.Bits) ||
                !FHomeControls::ValidLayout(Slot.Layout,Slot.Bits) ||
                !FitsRug(Slot.RugX,Slot.RugY,Slot.RugYaw) || FMath::Abs(Slot.RugYaw)>360.) return false;
            const FVector RoomBay=Slot.Bay ? FVector(-30.,445.,0.) : FVector(Slot.BayX,Slot.BayY,Slot.BayAngle);
            if (FHomeControls::RoomIssue(Slot.Seats,Slot.Layout,RoomBay,(Slot.Required&(1<<EquipBench))!=0))
                return false;
        }
        if (Work.NextModel[0])
        {
            if (!FProductIdentity::Label(Work.NextModel) || Work.NextFinish>=6 ||
                Candidate.Dispatch()<EDispatch::Packed || Candidate.JobIndex()+1>=Candidate.JobCount()) return false;
        }
        else
        {
            if (Work.NextFinish) return false;
            for (char Letter:Work.NextModel) if (Letter) return false;
        }
        for(auto Order:Work.Corners)
        {
            unsigned Seen=0;
            for(int J=0;J<4;++J) Seen|=1u<<((Order>>(2*J))&3);
            if(Seen!=15u) return false;
        }
        if (Work.Riser && (!Candidate.Assembled() || Candidate.Dispatch()!=EDispatch::Bench ||
            S.bRigConnected || Candidate.IsRunning() || Candidate.GetOrder().Lab.Board().PowerWatts<=75 ||
            ((S.Fasteners>>(3*S.State.Selection))&7)!=4)) return false;
        for (int I=0; I<BoardCount; ++I)
        {
            const int Count=(S.Fasteners>>(3*I))&7;
            if (((S.Fasteners>>(9+2*I))&3) && S.State.Stages[I]!=2) return false;
            if (Count>4 || (Count && S.State.Stages[I]<3)) return false;
            const bool Stencil=(Work.Stencils & (1u<<I))!=0;
            if (Stencil || Work.Pads[I].Order)
            {
                if (Candidate.Kit()!=EKit::AtBench || I>Candidate.Tier() || I>=Candidate.FamilySize()) return false;
                if (Stencil && S.State.Stages[I]!=0) return false;
                if (Work.Pads[I].Order)
                {
                    const int Prep=(S.Fasteners>>(9+2*I))&3;
                    const int Populated=Candidate.BoardAt(I).ChipsRequired();
                    const bool Recorded=Work.Board37.Samples.ContainsByPredicate([&](const auto& B)
                    {return B.Design==I && B.Initialized && B.Pads.Order==Work.Pads[I].Order;});
                    if (S.State.Stages[I]!=2 || Prep==0 || !Work.Pads[I].Valid(Populated) ||
                        (Prep==1 ? Work.Pads[I].Count()>=Populated : !Recorded && Work.Pads[I].Count()!=Populated))
                        return false;
                }
            }
        }
        if ((S.ReadMail & 8) && !Candidate.AtDestination()) return false;
        if (S.bCartonOpen && Candidate.Kit() != EKit::Delivered) return false;
        if (S.bRigConnected && (!Candidate.Assembled() || Candidate.Dispatch() != EDispatch::Bench))
            return false;
        return true;
    }

    // One layout for both directions. Fixed extents come from the compiled
    // model, never from a file. No object layout, bool padding or raw enums.
    bool Fields(FArchive& Ar, int32 Slot, FCompanySave& S, uint32& Version)
    {
        uint32 Tag = Magic;
        int32 SavedSlot = Slot;
        uint8 Bits = Flags(S);
        auto& State = S.State;
        int32 Kit = static_cast<int32>(State.Kit);
        int32 Dispatch = static_cast<int32>(State.Dispatch);
        Ar.SetByteSwapping(!PLATFORM_LITTLE_ENDIAN);
        Ar << Tag << Version << SavedSlot << State.FormatVersion << S.SavedUtc << S.ReadMail << Bits;
        const uint32 ExpectedFormat = Version < 6 ? 6u : Version < 26 ? 7u : FCompanySnapshot::CurrentFormat;
        if (Ar.IsError() || Tag != Magic || (Version<3 || Version>FileVersion) || SavedSlot != Slot ||
            State.FormatVersion != ExpectedFormat || Bits > 31) return false;
        Ar << Kit;
        for (auto& N : State.Cart) Ar << N;
        Ar << State.Unpacked << State.Cash << State.DeliveryElapsed << State.BenchmarkRemaining << State.Selection;
        for (auto& N : State.Stages) Ar << N;
        for (auto& N : State.Chips) Ar << N;
        for (auto& N : State.Scores) Ar << N;
        Ar << State.ReferenceIndex << Dispatch << State.PickupRemaining;
        Ar << State.History.Elapsed << State.History.Count;
        for (auto& T : State.History.Time) Ar << T;
        for (auto& N : State.History.Value) Ar << N;
        Ar << S.HomeBits << State.Tier << S.Fasteners;
        auto& Home=State.Household;
        if(Version==3)
        {
            Home=FHousehold{};
            Home.LastWatered=State.History.Elapsed;
            for(auto& N:State.History.Spent) N=0;
        }
        else
        {
            for(auto& N:Home.Stock) Ar << N;
            for(auto& N:Home.Cart) Ar << N;
            for(auto& N:Home.Pending) Ar << N;
            for(auto& N:Home.Purchased) Ar << N;
            Ar << Home.OrderedAt << Home.LastWatered;
            for(auto& N:State.History.Spent) Ar << N;
        }
        if(Version>=5)
        {
            auto& P=State.Pairs;
            Ar << P.Screening << P.Active << P.Last << P.CedarPaid << P.JonPaid << P.DriftPaid;
            Ar << P.StartedAt << P.LastPaidAt;
            for(auto& N:State.History.PairNet) Ar << N;
            auto& B=State.Brand;
            Ar.Serialize(B.Company,sizeof(B.Company));
            Ar.Serialize(B.Models,sizeof(B.Models));
            for(auto& I:B.Stripe) Ar << I;
        }
        if (Version>=6)
        {
            Ar << State.Campaign;
            auto& Early=State.GamerBrand;
            Ar.Serialize(Early.Company,sizeof(Early.Company));
            Ar.Serialize(Early.Models,sizeof(Early.Models));
            for (auto& Stripe:Early.Stripe) Ar << Stripe;
        }
        else if (Ar.IsLoading()) State.FormatVersion=FCompanySnapshot::CurrentFormat;
        if (Version>=7) Ar << State.Equipment.Mask << Home.LastDeskWatered;
        else if (Ar.IsLoading())
        {
            State.Equipment.Mask=EquipmentLegacy;
            Home.LastDeskWatered=Home.LastWatered;
        }
        uint8 Counts[BoardCount]{};
        if (Version>=8)
        {
            Ar << S.Work.SnacksUsed << S.Work.Stencils;
            for (int I=0;I<BoardCount;++I)
            {
                if (Ar.IsSaving()) Counts[I]=uint8(S.Work.Pads[I].Count());
                Ar << Counts[I];
                if (Counts[I]>8) return false;
            }
            Ar << S.Work.Riser << S.Work.Bay << S.Work.BowlFilled;
            if(Version<13 && S.Work.BowlFilled>1) return false;
            if (Version>=9)
            {
                Ar << S.Work.Layout << S.Work.FanOn << S.Work.Kitchen;
                if (Version<15 && S.Work.Kitchen>=0x800) return false;
                Ar.Serialize(State.FirstSeller, sizeof(State.FirstSeller));
            }
        }
        else if (Ar.IsLoading()) S.Work=FWorkshopProgress{};
        if (Version>=10) Ar.Serialize(State.LaterSellers, sizeof(State.LaterSellers));
        else if (Ar.IsLoading()) FMemory::Memzero(State.LaterSellers, sizeof(State.LaterSellers));
        for (int I=0;I<BoardCount;++I)
        {
            auto& Run=S.Work.Pads[I];
            if (Version>=11)
            {
                uint32 Word=Run.Order;
                Ar << Word;
                Run.Order=Word;
                if (Run.Count()!=Counts[I]) return false;
            }
            else if (Ar.IsLoading())
            {
                // Older versions stored a count only during the partial step.
                if (Counts[I] && ((S.Fasteners>>(9+2*I))&3)!=1) return false;
                Run=FPadRun::Sequential(Counts[I]);
            }
        }
        if (Version>=12)
        {
            auto& D=S.Work.Delivery;
            Ar << D.Mask << D.Held << D.AtDoor << D.Due;
            for (auto& Order:S.Work.Corners) Ar << Order;
            Ar.Serialize(S.Work.NextModel,sizeof(S.Work.NextModel));
            Ar << S.Work.NextFinish << S.Work.Positioned << S.Work.RugX << S.Work.RugY << S.Work.RugYaw;
        }
        if (Version>=13)
        {
            auto& W=S.Work;
            uint8 Trust=static_cast<uint8>(W.Bond.Trust);
            Ar << Trust << W.Bond.LastAdvance;
            if (Ar.IsLoading()) W.Bond.Trust=static_cast<Tabby::ETrust>(Trust);
            Ar.Serialize(W.Bond.Name.data(),W.Bond.Name.size());
            Ar << W.HasBayPose << W.BayX << W.BayY << W.BayAngle;
        }
        auto& P=S.Work.Seats;
        if (Ar.IsLoading()) P=WorkshopMovement::FSeats{};
        if (Version>=14)
        {
            uint8 Custom=P.CustomChair ? 1 : 0;
            Ar << P.X << P.Y << P.Yaw << P.ChairX << P.ChairY << P.ChairYaw << Custom;
            if (Custom>1) return false;
            if (Ar.IsLoading()) P.CustomChair=Custom!=0;
        }
        if (Version>=15) Ar << P.ConsoleX << P.ConsoleY << P.ConsoleYaw;
        if (Version>=16) Ar << S.Work.CourtBest;
        else if (Ar.IsLoading()) S.Work.CourtBest=0;
        if (Version>=17)
        {
            uint8 Custom=P.CustomDesk ? 1 : 0;
            Ar << Custom << P.DeskX << P.DeskY << P.DeskYaw << S.Work.Egg;
            if (Custom>1) return false;
            if (Ar.IsLoading()) P.CustomDesk=Custom!=0;
        }
        else if (Ar.IsLoading()) S.Work.Egg=0;
        // The FSeats reset above gives V17 and older files the original spot.
        if (Version>=18) Ar << P.PrinterX << P.PrinterY;
        // V18 and older keep their fixed mounts at zero offset.
        static_assert(EquipComputer==1 && EquipHeatGun==6);
        if (Version>=19)
            for (int I=EquipComputer; I<=EquipHeatGun; ++I) Ar << P.ToolX[I] << P.ToolY[I];
        // The existing right and left plant clocks stay with their original
        // indices. Before V20 each plant rested on its own fixed support.
        if (Version>=20)
        {
            for (int I=0; I<2; ++I)
            {
                uint8 OnDesk=P.OnDesk[I] ? 1 : 0;
                Ar << OnDesk << P.PotX[I] << P.PotY[I];
                if (OnDesk>1) return false;
                if (Ar.IsLoading()) P.OnDesk[I]=OnDesk!=0;
            }
            Ar << S.Work.Basil << S.Work.PickedAt;
            if (!S.Work.Presets.Serialize(Ar)) return false;
            for (int32& Score:S.Work.ArcadeBest) Ar << Score;
        }
        else if (Ar.IsLoading())
        {
            S.Work.Basil=0;
            S.Work.PickedAt=0.;
            S.Work.Presets=FLayoutPresets{};
            for (int32& Score:S.Work.ArcadeBest) Score=0;
        }
        if (Version>=21) Ar << S.Work.Breakfast << S.Work.CoffeeProfile;
        else if (Ar.IsLoading()) S.Work.Breakfast=S.Work.CoffeeProfile=0;
        if (Version>=22) Ar << State.SecondSpin << S.Work.SpinDue << S.Work.SpinPlace << S.Work.SpinLit;
        else if(Ar.IsLoading())
        {
            State.SecondSpin=0;
            S.Work.SpinDue=0.;
            S.Work.SpinPlace=S.Work.SpinLit=0;
        }
        if (Version>=23)
        {
            auto& Album=S.Work.Album;
            Ar << Album.Count << Album.Fridge << Album.Wall;
            for (FGuid& Frame:Album.Frames) Ar << Frame.A << Frame.B << Frame.C << Frame.D;
        }
        else if (Ar.IsLoading()) S.Work.Album=FAlbumIndex{};
        if (Version>=24) Ar << S.Work.Recipe;
        else if (Ar.IsLoading()) S.Work.Recipe=0;
        if (Version>=25) Ar << S.Work.Rail.Scope << S.Work.Rail.Station << S.Work.Rail.Sash;
        else if (Ar.IsLoading()) S.Work.Rail=FRailSetup{};
        if (Version>=26)
        {
            for (int I=0; I<BoardCount; ++I)
            {
                uint8 ValidResult=State.ResultValid[I] ? 1 : 0;
                Ar << ValidResult;
                if (ValidResult>1) return false;
                if (Ar.IsLoading()) State.ResultValid[I]=ValidResult!=0;
            }
        }
        else if (Ar.IsLoading())
        {
            // Promote V3–V25 saves without breaking active history or dispatch invariants.
            // Pre-V26 formats cannot distinguish a genuinely tested assembled board from
            // a stale refit, so preserve ResultValid only for the selected, complete,
            // non-running sample with a recorded score; clear all other slots while
            // keeping WasTested() history intact.
            State.FormatVersion=FCompanySnapshot::CurrentFormat;
            for (int I=0; I<BoardCount; ++I) State.ResultValid[I]=false;
            if (State.Selection>=0 && State.Selection<BoardCount &&
                Kit==static_cast<int32>(EKit::AtBench) && State.BenchmarkRemaining<=0. &&
                State.Stages[State.Selection]==FDesignSession::CompleteStage &&
                State.Scores[State.Selection]>0)
            {
                State.ResultValid[State.Selection]=true;
            }
        }
        if (Version>=27)
        {
            Ar << S.Work.Rail.Owned;
            if (S.Work.Rail.Owned>3) return false;
        }
        else if (Ar.IsLoading()) S.Work.Rail.Owned=3;
        if (Version>=28)
        {
            Ar << S.Work.MoveInBits << S.Work.PizzaState << S.Work.PizzaKind << S.Work.PizzaSlices << S.Work.PizzaDue;
            if (S.Work.MoveInBits>0x7F || S.Work.PizzaState>5 || S.Work.PizzaKind>2 || S.Work.PizzaSlices>6 ||
                !FMath::IsFinite(S.Work.PizzaDue) || S.Work.PizzaDue<0.) return false;
        }
        else if (Ar.IsLoading())
        {
            S.Work.MoveInBits=0x7F;
            S.Work.PizzaState=S.Work.PizzaKind=S.Work.PizzaSlices=0;
            S.Work.PizzaDue=0.;
        }
        if (Version>=29)
        {
            Ar << State.RailPaid;
            if (State.RailPaid>3) return false;
        }
        else if (Ar.IsLoading()) State.RailPaid=0;
        if (Version>=30)
        {
            auto SerializeTune=[&](FGpuTuning& T)
            {
                Ar << T.ClockOffsetSteps << T.PowerLimitPct << T.FanCurveSteps;
                if (Ar.IsSaving())
                {
                    // Pack MemClockSteps (-4..+10) into upper bits of Cooling byte while keeping
                    // MemClockSteps==0 bit-identical (0 or 1) for V30/V31 save compatibility.
                    const uint8 EncMem=(T.MemClockSteps==0) ? 0u : uint8(FMath::Clamp(int32(T.MemClockSteps)+5,1,15));
                    uint8 Packed=uint8((T.Cooling & 1u) | (EncMem << 1));
                    Ar << Packed;
                }
                else
                {
                    uint8 Packed=0;
                    Ar << Packed;
                    const uint8 EncMem=Packed >> 1;
                    T.Cooling=Packed & 1u;
                    T.MemClockSteps=(EncMem==0) ? 0 : (EncMem<=15 ? int8_t(int32(EncMem)-5) : int8_t(99));
                }
            };
            SerializeTune(S.Work.ActiveTuning);
            SerializeTune(S.Work.LastPassingTuning);
            Ar << S.Work.HasLastPassing;
            auto& Rec=S.Work.Records;
            Ar << Rec.FastestFPS << Rec.BestEfficiency << Rec.QuietestDBA << Rec.BestProfitUSD;
            Ar << Rec.FastestJob << Rec.EfficiencyJob << Rec.QuietestJob << Rec.ProfitJob;
            Ar << Rec.Badges << Rec.ChallengeFlags << S.Work.MasteryFlags << S.Work.BonusEarnedUSD;
            if (!S.Work.ValidMastery()) return false;
        }
        else if (Ar.IsLoading()) S.Work.ResetMasteryDefaults();
        if (Version>=31)
        {
            Ar << State.TuningBonusCash << S.Work.PizzaX << S.Work.PizzaY << S.Work.PizzaZ << S.Work.PizzaYaw;
            if (State.TuningBonusCash>165 || !S.Work.ValidPizzaPose()) return false;
        }
        else if (Ar.IsLoading())
        {
            State.TuningBonusCash=0;
            S.Work.ResetPizzaPose();
        }
        if (Version>=32) Ar.Serialize(State.CraftMarks,sizeof(State.CraftMarks));
        else if (Ar.IsLoading()) FMemory::Memzero(State.CraftMarks,sizeof(State.CraftMarks));
        if(Version>=33) State.Product.Fields(Ar);
        else if(Ar.IsLoading()) State.Product={};
        if(Version>=34)
        {
            S.Work.Founder.Fields(Ar);
            if(Ar.IsError() || !S.Work.Founder.Valid()) return false;
        }
        else if(Ar.IsLoading()) S.Work.Founder=FFounderProfile{};
        if(Version>=35)
        {
            Ar << S.Work.Guided << S.Work.Landing << S.Work.Reply << State.LeasePaid;
            S.Work.Account.Fields(Ar);
        }
        else if(Ar.IsLoading())
        {
            S.Work.Guided=1;
            S.Work.Landing=S.Work.Reply=0;
            State.LeasePaid=0;
            S.Work.Account={};
        }
        if(Version>=36)
        {
            if(!S.Work.Runs37.Fields(Ar) || !S.Work.Board37.Fields(Ar)) return false;
        }
        else if(Ar.IsLoading()) { S.Work.Runs37={}; S.Work.Board37={}; }
        if(Version>=37)
        {
            if(!S.Work.Runs37.Fields39(Ar,S.Work.ActiveTuning,S.Work.LastPassingTuning)) return false;
            Ar << S.Work.Award39;
        }
        else if(Ar.IsLoading()) S.Work.Award39=0;
        if(Version>=38)
        {
            if(!S.Work.Runs37.Fields40(Ar)) return false;
        }
        else if(Ar.IsLoading())
        {
            // A legacy trace has no itemised payout. Keep unknowns explicit.
            auto& Book=S.Work.Runs37;
            Book.Best40={}; Book.Marks40=Book.PriorMarks40=Book.BestMarks40=0;
            Book.LastState40=Book.PriorState40=0;
            if(Book.Latest.Passed)
            {
                const auto& L=Book.Latest;
                FBenchTuningConfig C; C.Product=L.Product;
                const auto Old=ReadBenchmarkRun(L.Spec,L.Tune,L.SQ,C,L.Defects);
                if(Old.Stable) { Book.Best40=L; Book.LastState40=FRunBook37::Stable40; }
                else Book.LastState40=FRunBook37::Unstable40;
            }
        }
        if(Version>=39)
        {
            if(!State.Service.Fields(Ar)) return false;
        }
        else if(Ar.IsLoading())
        {
            State.Service={};
            for(const auto& R:S.Work.Board37.Samples)
                if(R.Scorched && R.Design<BoardCount) State.Service.DamageMask|=uint8(1u<<R.Design);
        }
        if(Version>=40)
        {
            if(!State.Research42.Fields(Ar)) return false;
        }
        else if(Ar.IsLoading()) State.Research42={};
        if(Version>=41)
        {
            if(!State.Expansion43.Fields(Ar)) return false;
        }
        else if(Ar.IsLoading()) State.Expansion43={};
        if(Version>=42)
        {
            if(!State.Team44.Fields(Ar)) return false;
        }
        else if(Ar.IsLoading()) State.Team44={};
        if(Version>=43)
        {
            if(!State.Line45.Fields(Ar)) return false;
        }
        else if(Ar.IsLoading()) State.Line45={};
        if(Version>=44) Ar<<S.Work.GarageStyle45;
        else if(Ar.IsLoading()) S.Work.GarageStyle45=0;
        if(Version>=45) Ar<<S.Work.AwardExtras46;
        else if(Ar.IsLoading()) S.Work.AwardExtras46=S.Work.Award39 ? 3 : 0;
        if(Version>=46) S.Work.Living48.Fields(Ar);
        else if(Ar.IsLoading()) S.Work.Living48={};
        if(Version>=47) S.Work.Living48.Extras(Ar);
        else if(Ar.IsLoading()) S.Work.Living48.Migrate48();
        if(Version>=48) Ar<<S.Work.JulesTopics;
        else if(Ar.IsLoading()) S.Work.JulesTopics=0;
        if (Version<9 && Ar.IsLoading()) FMemory::Memzero(State.FirstSeller, sizeof(State.FirstSeller));
        if (Ar.IsError()) return false;
        if (Ar.IsLoading())
        {
            State.Kit = static_cast<EKit>(Kit);
            State.Dispatch = static_cast<EDispatch>(Dispatch);
            if(Version<33 && State.Tier>=0 && State.Tier<BoardCount && State.Campaign>=0 && State.Campaign<=2)
            {
                // Older saves can reconstruct the current sale from the actual lab record.
                // Earlier generations have no telemetry. Leave those readings unknown.
                const int32 RestoredJob=State.Tier+(State.Campaign==2 ? StarterCount : 0);
                State.Product.Generation=RestoredJob+1;
                if(State.Dispatch==EDispatch::Collected && State.Selection>=0 && State.Selection<BoardCount)
                    State.Product.Cards[RestoredJob].Score=State.Scores[State.Selection];
            }
            S.bCartonOpen = (Bits & 1) != 0;
            S.bRigConnected = (Bits & 2) != 0;
            S.bWindowOpen = (Bits & 4) != 0;
            S.bPatioOpen = (Bits & 8) != 0;
            S.bDeskVisited = (Bits & 16) != 0;
        }
        return true;
    }

    using SaveCompatibility54::ERead;

    struct FRecordBytes
    {
        uint32 Version = 0;
        TArray<uint8> Bytes;
    };

    ERead ReadRecord(IPlatformFile& Disk, const FString& Name, int32 Slot, FCompanySave& Out,
                     FRecordBytes* Raw = nullptr)
    {
        if (!Disk.FileExists(*Name))
            return Disk.DirectoryExists(*Name) ? ERead::Unreadable : ERead::Missing;
        TUniquePtr<IFileHandle> File(Disk.OpenRead(*Name));
        if (!File) return ERead::Unreadable;
        const int64 Size = File->Size();
        if (Size < 0) return ERead::Unreadable;
        if (Size <= 4) return ERead::Corrupt;
        TArray<uint8> Bytes;
        Bytes.SetNumUninitialized(Size > MaxBytes ? 16 : static_cast<int32>(Size));
        if (!File->Read(Bytes.GetData(), Bytes.Num())) return ERead::Unreadable;
        if (SaveCompatibility54::Newer(Bytes.GetData(), Bytes.Num(), FileVersion, FCompanySnapshot::CurrentFormat))
            return ERead::Newer;
        if (Size > MaxBytes) return ERead::Corrupt;

        FCompanySave Value;
        FMemoryReader Reader(Bytes, true);
        uint32 Version = 0;
        if (!Fields(Reader, Slot, Value, Version) || Reader.Tell() + 4 != Size) return ERead::Corrupt;
        uint32 Integrity = 0;
        Reader << Integrity;
        if (Reader.IsError() || Integrity != FCrc::MemCrc32(Bytes.GetData(), Bytes.Num() - 4) ||
            !Valid(Value)) return ERead::Corrupt;
        Out = Value;
        if (Raw)
        {
            Raw->Version = Version;
            Raw->Bytes = MoveTemp(Bytes);
        }
        return ERead::Good;
    }

    bool Publish(IPlatformFile& Disk, const FString& Temp, const FString& Name, bool bReplace)
    {
#if PLATFORM_WINDOWS
        // Keep the previous file in place until Windows commits a same-directory rename.
        // Retry briefly on transient AV/indexer sharing violations.
        const FString From = Disk.ConvertToAbsolutePathForExternalAppForWrite(*Temp);
        const FString To = Disk.ConvertToAbsolutePathForExternalAppForWrite(*Name);
        const DWORD MoveFlags = (bReplace ? MOVEFILE_REPLACE_EXISTING : 0) | MOVEFILE_WRITE_THROUGH;
        for (int32 Attempt = 0; Attempt < 6; ++Attempt)
        {
            if (::MoveFileExW(TCHAR_TO_WCHAR(*From), TCHAR_TO_WCHAR(*To), MoveFlags) != 0)
                return true;
            const DWORD Err = ::GetLastError();
            if ((Err == ERROR_SHARING_VIOLATION || Err == ERROR_ACCESS_DENIED) && Attempt < 5)
            {
                FPlatformProcess::Sleep(0.015f);
                continue;
            }
            UE_LOG(LogTemp, Error, TEXT("VectraSave: MoveFileExW failed '%s' -> '%s' (Win32Error=%u, Replace=%d)"),
                *From, *To, uint32(Err), bReplace ? 1 : 0);
            return false;
        }
        return false;
#else
        return IFileManager::Get().Move(*Name, *Temp, bReplace);
#endif
    }

    bool WriteVerified(IPlatformFile& Disk, const FString& Name, int32 Slot,
                       const TArray<uint8>& Bytes, const FCompanySave& Value, bool bReplace)
    {
        const FString Temp = Name + TEXT(".") + FGuid::NewGuid().ToString(EGuidFormats::Digits) + TEXT(".tmp");
        const FString AbsName = Disk.ConvertToAbsolutePathForExternalAppForWrite(*Name);
        const FString AbsTemp = Disk.ConvertToAbsolutePathForExternalAppForWrite(*Temp);
        TUniquePtr<IFileHandle> File(Disk.OpenWrite(*Temp));
        if (!File)
        {
#if PLATFORM_WINDOWS
            const uint32 WinErr = uint32(::GetLastError());
            UE_LOG(LogTemp, Error, TEXT("VectraSave: Failed to open temp file '%s' for target '%s' (Win32Error=%u)"),
                *AbsTemp, *AbsName, WinErr);
#else
            UE_LOG(LogTemp, Error, TEXT("VectraSave: Failed to open temp file '%s' for target '%s'"), *AbsTemp, *AbsName);
#endif
            return false;
        }
        const bool Written = File->Write(Bytes.GetData(), Bytes.Num()) && File->Flush(true);
        File.Reset();
        if (!Written)
        {
            UE_LOG(LogTemp, Error, TEXT("VectraSave: Write/Flush failed on '%s' (%d bytes, target '%s')"),
                *AbsTemp, Bytes.Num(), *AbsName);
            Disk.DeleteFile(*Temp);
            return false;
        }

        FCompanySave Check;
        FRecordBytes Raw;
        const ERead ReadStatus = ReadRecord(Disk, Temp, Slot, Check, &Raw);
        const bool FieldsMatch = (ReadStatus == ERead::Good && Raw.Bytes == Bytes &&
            Check.State == Value.State && Check.ReadMail == Value.ReadMail && Check.HomeBits == Value.HomeBits &&
            Check.Work == Value.Work && Check.Fasteners == Value.Fasteners && Flags(Check) == Flags(Value) && Check.SavedUtc == Value.SavedUtc);
        if (FieldsMatch && Publish(Disk, Temp, Name, bReplace))
            return true;
        if (!FieldsMatch)
        {
            UE_LOG(LogTemp, Error, TEXT("VectraSave: Readback verification mismatch on '%s' (ReadStatus=%d, BytesMatch=%d, StateMatch=%d, WorkMatch=%d)"),
                *AbsName, int32(ReadStatus), Raw.Bytes == Bytes ? 1 : 0,
                Check.State == Value.State ? 1 : 0, Check.Work == Value.Work ? 1 : 0);
        }
        Disk.DeleteFile(*Temp);
        return false;
    }

    bool Commit(IPlatformFile& Disk, const FString& Name, int32 Slot, FCompanySave Value)
    {
        TArray<uint8> Bytes;
        FMemoryWriter Writer(Bytes, true);
        uint32 Version = FileVersion;
        if (!Fields(Writer, Slot, Value, Version)) return false;
        uint32 Integrity = FCrc::MemCrc32(Bytes.GetData(), Bytes.Num());
        Writer << Integrity;
        if (Writer.IsError() || Bytes.Num() > MaxBytes) return false;
        return WriteVerified(Disk, Name, Slot, Bytes, Value, true);
    }

    // Keep the original, checksum included, outside the rotating V4 recovery pair.
    // An interrupted migration may already have published this exact archive.
    bool ArchiveLegacy(IPlatformFile& Disk, const FString& Name, int32 Slot,
                   const FRecordBytes& Source, const FCompanySave& Value)
    {
        FCompanySave Existing;
        FRecordBytes Raw;
        const auto Status = ReadRecord(Disk, Name, Slot, Existing, &Raw);
        if (Status == ERead::Missing) return WriteVerified(Disk, Name, Slot, Source.Bytes, Value, false);
        return Status == ERead::Good && Raw.Bytes == Source.Bytes;
    }
}

#if !UE_BUILD_SHIPPING
// Write the same checksum and slot ID as a QA slot zero save, but never
// compete with the title screen's "newest company" selection.
bool WriteStage38(const TCHAR* Mark,const Vectra::FCompanySave& Save)
{
    using namespace Vectra::CompanyFiles;
    if (!FParse::Param(FCommandLine::Get(),TEXT("VectraStarterTest")) ||
        !FParse::Param(FCommandLine::Get(),TEXT("VectraRecord38")) || !Valid(Save)) return false;
    auto& Disk=FPlatformFileManager::Get().GetPlatformFile();
    const FString Folder=FPaths::ProjectSavedDir()/TEXT("SaveGamesQA");
    const FString Target=Folder/(FString(Mark)+TEXT(".stage"));
    return Disk.CreateDirectoryTree(*Folder) && !Disk.FileExists(*Target) && Commit(Disk,Target,0,Save);
}
#endif

Vectra::ESaveStatus Vectra::LoadCompany(int32 Slot, FCompanySave& Out)
{
    using namespace CompanyFiles;
    if (Slot < 0 || Slot >= 3) return ESaveStatus::Invalid;
    UE::TScopeLock<FCriticalSection> Lock(Access);
    auto& Disk = FPlatformFileManager::Get().GetPlatformFile();
    const FString Name = SlotPath(Slot);
    TRACE_CPUPROFILER_EVENT_SCOPE(SE54_LoadCompany);
    FCompanySave Primary, Recovery;
    const auto Main = ReadRecord(Disk, Name, Slot, Primary);
    const auto Backup = ReadRecord(Disk, Name + TEXT(".bak"), Slot, Recovery);
    if (SaveCompatibility54::Protected(Main, Backup)) return ESaveStatus::Newer;
    if (Main == ERead::Good) { Out = MoveTemp(Primary); return ESaveStatus::Valid; }
    if (Backup == ERead::Good) { Out = MoveTemp(Recovery); return ESaveStatus::Recovered; }
    return Main == ERead::Missing && Backup == ERead::Missing ? ESaveStatus::Empty : ESaveStatus::Invalid;
}

bool Vectra::SaveCompany(int32 Slot, const FCompanySave& Save, const FCompanySave* Expected,
                         ESaveStatus ExpectedStatus)
{
    using namespace CompanyFiles;
    TRACE_CPUPROFILER_EVENT_SCOPE(SE54_VerifiedCommit);
    if (Slot < 0 || Slot >= 3)
    {
        UE_LOG(LogTemp, Error, TEXT("VectraSave: Invalid slot index %d"), Slot);
        return false;
    }
    const FString Name = SlotPath(Slot);
    auto& Disk = FPlatformFileManager::Get().GetPlatformFile();
    const FString AbsName = Disk.ConvertToAbsolutePathForExternalAppForWrite(*Name);
    if (!Valid(Save))
    {
        FCompanySimulation Candidate;
        const bool bStateOk = Candidate.Restore(Save.State) && Candidate.Snapshot() == Save.State;
        UE_LOG(LogTemp, Error, TEXT("VectraSave: Valid(Save) failed for '%s' (StateOk=%d, MasteryOk=%d, PizzaOk=%d, HomeBitsOk=%d)"),
            *AbsName, bStateOk ? 1 : 0, Save.Work.ValidMastery() ? 1 : 0,
            Save.Work.ValidPizzaPose() ? 1 : 0, FHomeControls::Valid(Save.HomeBits) ? 1 : 0);
        return false;
    }
    UE::TScopeLock<FCriticalSection> Lock(Access);
    const FString Dir = FPaths::GetPath(Name);
    if (!Disk.CreateDirectoryTree(*Dir))
    {
#if PLATFORM_WINDOWS
        UE_LOG(LogTemp, Error, TEXT("VectraSave: CreateDirectoryTree failed for '%s' (target '%s', Win32Error=%u)"),
            *Dir, *AbsName, uint32(::GetLastError()));
#else
        UE_LOG(LogTemp, Error, TEXT("VectraSave: CreateDirectoryTree failed for '%s' (target '%s')"), *Dir, *AbsName);
#endif
        return false;
    }
    // Hold an exclusive sibling handle across comparison, backup and replacement.
    // Retry briefly on Windows in case AV/indexer transiently touches the lock file.
    const FString LockPath = Name + TEXT(".lock");
    TUniquePtr<IFileHandle> Guard;
    for (int32 Attempt = 0; Attempt < 6; ++Attempt)
    {
        Guard.Reset(Disk.OpenWrite(*LockPath, false, false));
        if (Guard) break;
        if (Attempt < 5) FPlatformProcess::Sleep(0.015f);
    }
    if (!Guard)
    {
#if PLATFORM_WINDOWS
        UE_LOG(LogTemp, Error, TEXT("VectraSave: Lock file busy/denied '%s' (target '%s', Win32Error=%u)"),
            *Disk.ConvertToAbsolutePathForExternalAppForWrite(*LockPath), *AbsName, uint32(::GetLastError()));
#else
        UE_LOG(LogTemp, Error, TEXT("VectraSave: Lock file busy/denied '%s' (target '%s')"), *LockPath, *AbsName);
#endif
        return false;
    }

    // Only a verified primary can replace the backup. A caller may explicitly
    // replace a corrupt file, but a transient I/O failure must leave it alone.
    FCompanySave Previous;
    FRecordBytes Source;
    const auto Main = ReadRecord(Disk, Name, Slot, Previous, &Source);
    // Check both generations again under the interprocess lock. Even an
    // explicit Replace must not retire a backup written by a newer game.
    const FString BackupName=Name+TEXT(".bak");
    FCompanySave OldBackup;
    const auto Backup=ReadRecord(Disk,BackupName,Slot,OldBackup,Main==ERead::Good ? nullptr : &Source);
    if (!SaveCompatibility54::Writable(Main, Backup))
    {
        UE_LOG(LogTemp, Warning, TEXT("VectraSave: slot %d protected or unavailable"), Slot);
        return false;
    }
    ESaveStatus Found=ESaveStatus::Valid;
    if (Main!=ERead::Good)
    {
        if (Backup==ERead::Good) Previous=OldBackup;
        Found=Backup==ERead::Good ? ESaveStatus::Recovered :
            Main==ERead::Missing && Backup==ERead::Missing ? ESaveStatus::Empty : ESaveStatus::Invalid;
    }
    if (Expected)
    {
        const FCompanySave& Prior=Previous;
        if (Found!=ExpectedStatus)
        {
            UE_LOG(LogTemp, Warning, TEXT("VectraSave: Optimistic status mismatch at '%s' (Found=%d, Expected=%d)"),
                *AbsName, int32(Found), int32(ExpectedStatus));
            return false;
        }
        if (Found==ESaveStatus::Valid || Found==ESaveStatus::Recovered)
            if (Prior.State!=Expected->State || Prior.SavedUtc!=Expected->SavedUtc ||
                Prior.Work!=Expected->Work || Prior.ReadMail!=Expected->ReadMail || Prior.HomeBits!=Expected->HomeBits || Prior.Fasteners!=Expected->Fasteners || Flags(Prior)!=Flags(*Expected))
            {
                UE_LOG(LogTemp, Warning, TEXT("VectraSave: Optimistic content mismatch at '%s' (another copy modified the slot)"), *AbsName);
                return false;
            }
    }
    if ((Source.Version >= 3 && Source.Version < FileVersion) && !ArchiveLegacy(Disk,Name+FString::Printf(TEXT(".v%u"),Source.Version),Slot,Source,Previous))
    {
        UE_LOG(LogTemp, Error, TEXT("VectraSave: ArchiveLegacy failed for '%s.v%u'"), *AbsName, Source.Version);
        return false;
    }
    const bool Retiring=Main==ERead::Good && Backup==ERead::Good &&
        OldBackup.Work.Album.Count>0;
    if (Main==ERead::Good && !Commit(Disk,BackupName,Slot,Previous))
    {
        UE_LOG(LogTemp, Error, TEXT("VectraSave: Backup commit failed for '%s.bak'"), *AbsName);
        return false;
    }
    if (!Commit(Disk,Name,Slot,Save))
    {
        UE_LOG(LogTemp, Error, TEXT("VectraSave: Primary commit failed for '%s'"), *AbsName);
        return false;
    }
    // Still under both locks. Only a superseded, verified backup can retire
    // frames, and both newly committed generations must keep their references.
    if (Retiring) RetireFilm(Slot,OldBackup.Work.Album,Previous.Work.Album,Save.Work.Album);
    return true;
}

bool Vectra::EncodeVisit(FCompanySave Value,TArray<uint8>& Bytes)
{
    using namespace CompanyFiles;
    Value.Work.Album={}; // Photographs stay with the host.
    uint32 Version=FileVersion;
    FMemoryWriter Writer(Bytes,true);
    return Fields(Writer,0,Value,Version) && !Writer.IsError() && Writer.Tell()<=MaxBytes;
}

bool Vectra::DecodeVisit(const TArray<uint8>& Bytes,FCompanySave& Out)
{
    using namespace CompanyFiles;
    if(Bytes.IsEmpty() || Bytes.Num()>MaxBytes) return false;
    FMemoryReader Reader(Bytes,true);
    FCompanySave Value;
    uint32 Version=0;
    if(!Fields(Reader,0,Value,Version) || Reader.IsError() || Version!=FileVersion ||
       Reader.Tell()!=Bytes.Num() || !Valid(Value)) return false;
    Out=Value;
    return true;
}
