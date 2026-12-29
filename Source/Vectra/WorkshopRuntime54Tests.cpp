#include "WorkshopRuntime54.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/CommandLine.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FUE54SaveGuard,"SiliconEnvy.Persistence.NewerAndAsync",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::CommandletContext | EAutomationTestFlags::EngineFilter)
bool FUE54SaveGuard::RunTest(const FString&)
{
    using namespace Vectra;
    FString User;
    if (!FParse::Param(FCommandLine::Get(),TEXT("UE54Scratch")) ||
        !FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User) || User.IsEmpty())
    {
        AddError(TEXT("Use an isolated -UserDir with -UE54Scratch"));
        return false;
    }
    const auto Folder=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("UE54Scratch"));
    const auto Name=Folder/TEXT("Company1.sav");
    const auto Backup=Name+TEXT(".bak");
    if(IFileManager::Get().FileExists(*Name) || IFileManager::Get().FileExists(*Backup))
    {
        AddError(TEXT("Refusing a reused scratch profile"));
        return false;
    }
    FCompanySave A,Value;
    A.State=FCompanySimulation{}.Snapshot();
    A.SavedUtc=1234;
    A.ReadMail=3;
    A.HomeBits=0xA34 | (4u<<20) | (5u<<23) | (3u<<26);
    A.bDeskVisited=true;
    A.bWindowOpen=true;
    if(!TestTrue(TEXT("Empty scratch"),LoadCompany(0,Value)==ESaveStatus::Empty)) return false;
    FCompanyWriter54 Queue;
    Queue.Begin(0,41,A,Value,ESaveStatus::Empty);
    A.SavedUtc=1235;
    auto First=Queue.Finish();
    if(!TestTrue(TEXT("Immutable async commit"),First && First->Revision==41 &&
        First->Record.SavedUtc==1234 && !Queue.Busy())) return false;
    Queue.Begin(0,42,A,First->Record,ESaveStatus::Valid);
    if(!TestTrue(TEXT("Backup rotation"),Queue.Finish().IsValid())) return false;
    Queue.Begin(0,43,A,First->Record,ESaveStatus::Valid);
    TestFalse(TEXT("Stale worker rejected"),Queue.Finish().IsValid());
    TArray<uint8> Clean, Prior;
    if(!FFileHelper::LoadFileToArray(Clean,*Name) || !FFileHelper::LoadFileToArray(Prior,*Backup) ||
        Clean.Num()<32 || Prior.Num()<32) return false;
    for (int32 Offset : {4,12})
        for (bool Primary : {true,false})
        {
            auto Main=Clean, Old=Prior;
            auto& New=Primary ? Main : Old;
            ++New[Offset];
            const uint32 Crc=FCrc::MemCrc32(New.GetData(),New.Num()-4);
            for(int32 I=0;I<4;++I) New[New.Num()-4+I]=uint8(Crc>>(8*I));
            if(!FFileHelper::SaveArrayToFile(Main,*Name) || !FFileHelper::SaveArrayToFile(Old,*Backup)) return false;
            Value.SavedUtc=456;
            TestTrue(TEXT("Protected load with no partial output"),LoadCompany(0,Value)==ESaveStatus::Newer && Value.SavedUtc==456);
            TestFalse(TEXT("No explicit overwrite"),SaveCompany(0,A));
            Queue.Begin(0,44,A,A,ESaveStatus::Valid);
            TestFalse(TEXT("No stale autosave"),Queue.Finish().IsValid());
            TArray<uint8> X,Y;
            TestTrue(TEXT("Both generations preserved"),FFileHelper::LoadFileToArray(X,*Name) &&
                FFileHelper::LoadFileToArray(Y,*Backup) && X==Main && Y==Old);
        }
    Clean.Last()^=1;
    if(!FFileHelper::SaveArrayToFile(Clean,*Name) || !FFileHelper::SaveArrayToFile(Prior,*Backup)) return false;
    TestTrue(TEXT("Genuine corruption still recovers"),LoadCompany(0,Value)==ESaveStatus::Recovered && Value.SavedUtc==1234);
    return true;
}

#if UE_BUILD_DEVELOPMENT
namespace Vectra { bool CheckCompanySaveFiles(); }
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FUE54Regression,"SiliconEnvy.Persistence.PaymentAndMigration",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::CommandletContext | EAutomationTestFlags::EngineFilter)
bool FUE54Regression::RunTest(const FString&)
{
    FString User;
    if (!FParse::Param(FCommandLine::Get(),TEXT("UE54Scratch")) ||
        !FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User) || User.IsEmpty()) return false;
    AddExpectedErrorPlain(TEXT("VectraSave: Invalid slot index -1"), EAutomationExpectedErrorFlags::Contains,1);
    AddExpectedErrorPlain(TEXT("VectraSave: Invalid slot index 3"), EAutomationExpectedErrorFlags::Contains,1);
    AddExpectedErrorPlain(TEXT("VectraSave: Valid(Save) failed for"), EAutomationExpectedErrorFlags::Contains,111);
    AddExpectedErrorPlain(TEXT("VectraSave: ArchiveLegacy failed for"), EAutomationExpectedErrorFlags::Contains,1);
    return TestTrue(TEXT("Existing persistence, migration and repeated pickup suite"),Vectra::CheckCompanySaveFiles());
}
#endif

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FUE54Controls,"SiliconEnvy.Controls.RelayEdges",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::CommandletContext | EAutomationTestFlags::EngineFilter)
bool FUE54Controls::RunTest(const FString&)
{
    using namespace Vectra;
    FRelayEdge54 Edge{true};
    TestFalse(TEXT("Held through view change"),Edge.Step(true,true));
    TestFalse(TEXT("Release"),Edge.Step(false,false));
    TestTrue(TEXT("Fresh edge"),Edge.Step(true,true));
    TestFalse(TEXT("Repeated event suppressed"),Edge.Step(true,true));
    for(const auto& Key : {EKeys::D,EKeys::H,EKeys::B,EKeys::I,EKeys::L,EKeys::V,EKeys::R,EKeys::Four})
        TestTrue(TEXT("Reserved monitor action"),FWorkshopBindings::RelayReserved(Key));
    FWorkshopBindings Map;
    TestTrue(TEXT("Legacy defaults"),Map.Relay(EKeys::SpaceBar)==EKeys::SpaceBar && Map.Relay(EKeys::M)==EKeys::M);
    for(int32 I=Map.BenchStart;I<Map.Count;++I)
    {
        if(Map.Values[I]==EKeys::SpaceBar) Map.Values[I]=EKeys::K;
        if(Map.Values[I]==EKeys::M) Map.Values[I]=EKeys::O;
    }
    TestTrue(TEXT("Remapped Run and Pin"),Map.Relay(EKeys::SpaceBar)==EKeys::K && Map.Relay(EKeys::M)==EKeys::O);
    FString Isolated;
    if(FParse::Param(FCommandLine::Get(),TEXT("UE54Scratch")) &&
       FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Isolated) && !Isolated.IsEmpty())
    {
        const FString Temp=FConfigCacheIni::NormalizeConfigIniPath(FPaths::Combine(
            FPaths::ProjectSavedDir(),TEXT("Relay-")+FGuid::NewGuid().ToString()+TEXT(".ini")));
        TGuardValue<FString> Redirect(GGameUserSettingsIni,Temp);
        if(!FFileHelper::SaveStringToFile(TEXT("[SectionsToSave]\nbCanSaveAllSections=true\n[Workshop.Bindings]\nRun=SpaceBar\n"),*Temp)) return false;
        GConfig->LoadFile(Temp);
        if(!GConfig->FindConfigFile(Temp)) return false;
        Map.Save();
        TestTrue(TEXT("Isolated key file on disk"),IFileManager::Get().FileSize(*Temp)>0);
        GConfig->UnloadFile(Temp);
        GConfig->LoadFile(Temp);
        FWorkshopBindings Reopened;
        Reopened.Load();
        TestTrue(TEXT("Persist K/O across config reload"),Reopened.Relay(EKeys::SpaceBar)==EKeys::K &&
                 Reopened.Relay(EKeys::M)==EKeys::O);
        GConfig->UnloadFile(Temp);
    }
    for(int32 I=Map.BenchStart;I<Map.Count;++I)
        if(Map.Values[I]==EKeys::K) Map.Values[I]=EKeys::D;
    TestTrue(TEXT("Conflicting saved key preserved on bench"),Map.Bench(EKeys::SpaceBar)==EKeys::D &&
        Map.Relay(EKeys::SpaceBar)==EKeys::SpaceBar && Map.Relay(EKeys::M)==EKeys::O);
    return true;
}
#endif
