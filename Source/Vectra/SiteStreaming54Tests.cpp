#include "SiteStreaming54.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCompanySitePolicy54,
    "SiliconEnvy.Sites.Residency",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext |
    EAutomationTestFlags::CommandletContext | EAutomationTestFlags::ProductFilter)

bool FCompanySitePolicy54::RunTest(const FString&)
{
    using namespace Vectra;
    FSiteStreaming54 Subject;
    FSiteVisuals54 Def;
    TestFalse(TEXT("No authored site in the procedural build"), Def.ValidFor(ESite54::Garage));
    Def.Level = FSoftObjectPath(TEXT("/Game/Sites/Garage/Detail.Detail"));
    TestTrue(TEXT("Garage namespace"), Def.ValidFor(ESite54::Garage));
    TestFalse(TEXT("No cross-site references"), Def.ValidFor(ESite54::Laboratory));
    Def.Assets.Add(FSoftObjectPath(TEXT("/Game/Sites/Garage/Racks.Racks")));
    TestTrue(TEXT("Assets in the same namespace"), Def.ValidFor(ESite54::Garage));
    Def.Assets.Add(Def.Level);
    TestFalse(TEXT("A level cannot be loaded as its own dependency"), Def.ValidFor(ESite54::Garage));
    Def.Assets.Reset();
    Def.Level = FSoftObjectPath(TEXT("/Engine/Maps/Entry.Entry"));
    TestFalse(TEXT("Never instance Entry"), Subject.RegisterVisuals(ESite54::Campus, Def));
    Def.Level = FSoftObjectPath(TEXT("/Game/Sites/Campus/NoSuchSite54.NoSuchSite54"));
    TestTrue(TEXT("Campus namespace"), Def.ValidFor(ESite54::Campus));
    TestFalse(TEXT("An absent optional level leaves the procedural world available"),
        Subject.RegisterVisuals(ESite54::Campus, Def));
    Def.Level = FSoftObjectPath(TEXT("/Game/Sites/Laboratory/Lab.Lab"));
    TestTrue(TEXT("Laboratory namespace"), Def.ValidFor(ESite54::Laboratory));
    Def.LeaveCm = Def.EnterCm;
    TestFalse(TEXT("Dead band required"), Def.ValidFor(ESite54::Laboratory));

    auto Wants = [](bool Open, bool Resident, double Distance)
    {
        return FSiteStreaming54::WantsVisuals(Open, Resident, Distance, 1400., 1650.);
    };
    TestFalse(TEXT("Arrive locked"), Wants(false, false, 0.));
    TestFalse(TEXT("No negative distances"), Wants(true, false, -1.));
    TestFalse(TEXT("No repeated load on approach"), Wants(true, false, 1401.));
    TestTrue(TEXT("Load on approach"), Wants(true, false, 1400.));
    TestTrue(TEXT("Brief retreat stays resident"), Wants(true, true, 1650.));
    TestFalse(TEXT("Retire after leaving"), Wants(true, true, 1651.));
    TestFalse(TEXT("Lease revoked"), Wants(false, true, 0.));
    bool Resident = false;
    int32 Changes = 0;
    for (int32 Trip=0; Trip<20; ++Trip)
    {
        for (double Distance : {2100., 1390., 1410., 1399., 1520., 1620., 1700., 1550.})
        {
            const bool Next = Wants(true, Resident, Distance);
            Changes += Next != Resident;
            Resident = Next;
        }
    }
    TestEqual(TEXT("One request and one release per visit"), Changes, 40);
    Subject.UpdateGarage(nullptr, true, FVector::ZeroVector);
    Subject.Reset();
    Subject.Reset();
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCompanySiteTechnician54,
    "SiliconEnvy.Sites.TechnicianAsset",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext |
    EAutomationTestFlags::CommandletContext | EAutomationTestFlags::ProductFilter)

bool FCompanySiteTechnician54::RunTest(const FString&)
{
    Vectra::FSiteStreaming54 Subject;
    const auto& First = Subject.Technician();
    TestFalse(TEXT("Current Sam bank staged"), First.bLegacy);
    if (!TestTrue(TEXT("Mesh header present"), First.Data.Num() >= 16)) return false;
    TestTrue(TEXT("SEV1"), First.Data[0]=='S' && First.Data[1]=='E' &&
        First.Data[2]=='V' && First.Data[3]=='1');
    const uint8* Bytes = First.Data.GetData();
    const int32 Size = First.Data.Num();
    TestTrue(TEXT("Repeated layout change reuses the same bytes"),
             Subject.Technician().Data.GetData()==Bytes);
    Subject.Reset();
    TestEqual(TEXT("A new session can reacquire the mesh"), Subject.Technician().Data.Num(), Size);
    Subject.Reset();
    return true;
}
#endif
