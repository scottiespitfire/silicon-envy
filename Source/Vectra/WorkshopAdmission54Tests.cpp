#include "WorkshopAdmission54.h"
#include "WorkshopLobby54.h"

#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWorkshopAdmissionTest54, "SiliconEnvy.Online.HostAdmission",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::CommandletContext |
    EAutomationTestFlags::ProductFilter)

bool FWorkshopAdmissionTest54::RunTest(const FString&)
{
    using namespace Vectra::PrivatePlay;
    using R = EBenchRequest;
    using D = EDecision;
    FWorkshopAdmission54 Host;
    FSeat54 A, B, Copy;
    const FString Owner(TEXT("P:owner")), Ida(TEXT("P:a")), Idb(TEXT("P:b")), Idc(TEXT("P:c"));

    TestFalse(TEXT("Solo rejects invitations"), Host.Invite(Ida, 0.));
    TestFalse(TEXT("More than four players rejected"), Host.Open(Owner, 5));
    TestTrue(TEXT("Host starts a three-player company"), Host.Open(Owner, 3));
    TestFalse(TEXT("Host cannot be replaced"), Host.Open(Ida, 3));
    TestFalse(TEXT("Host cannot enter as guest"), Host.Invite(Owner, 0.));
    TestFalse(TEXT("Unknown account rejected"), Host.Attach(Ida, 0., Copy));
    TestTrue(TEXT("Host grants two seats"), Host.Invite(Ida, 0.) && Host.Invite(Idb, 0.));
    TestFalse(TEXT("Outstanding grants reserve slots"), Host.Invite(Idc, 0.));
    TestTrue(TEXT("Only granted users admitted"), Host.Attach(Ida, 1., A) && Host.Attach(Idb, 1., B));
    TestFalse(TEXT("Concurrent login rejected"), Host.Attach(Ida, 1., Copy));
    TestFalse(TEXT("Seat bound to account"), Host.Heartbeat(Idb, A, 1.));
    TestTrue(TEXT("Guest A takes bench"), Host.Request(Ida, A, 1., 1, 7, 7, R::Take) == D::Accepted);
    TestFalse(TEXT("Host respects lease"), Host.HostUsingBench(true, 1.));
    TestTrue(TEXT("Guest B cannot claim busy bench"), Host.Request(Idb, B, 1., 1, 7, 7, R::Take) == D::Busy);
    TestTrue(TEXT("Revision mismatch"), Host.Request(Ida, A, 2., 2, 6, 7, R::Use) == D::StaleView);
    TestTrue(TEXT("Refusal is consumed"), Host.Request(Ida, A, 2., 2, 7, 7, R::Use) == D::Duplicate);
    TestTrue(TEXT("Missing command rejected"), Host.Request(Ida, A, 2., 4, 7, 7, R::Use) == D::OutOfOrder);
    int32 Applied = 0;
    for (int32 Retry = 0; Retry < 3; ++Retry)
        if (Host.Request(Ida, A, 2., 3, 7, 7, R::Use) == D::Accepted) ++Applied;
    TestEqual(TEXT("One accepted edit per sequence"), Applied, 1);
    TestTrue(TEXT("Disconnect"), Host.Detach(Ida, A, 3.));
    TestTrue(TEXT("Guest B gets released bench"), Host.Request(Idb, B, 3., 2, 7, 7, R::Take) == D::Accepted);
    TestTrue(TEXT("Recovery retains sequence, renews seat"),
        Host.Attach(Ida, 4., Copy) && Copy.LastSequence == 3 && Copy.Generation != A.Generation);
    TestFalse(TEXT("Delayed old disconnect ignored"), Host.Detach(Ida, A, 4.));
    TestTrue(TEXT("Reconnect retry ignored"), Host.Request(Ida, Copy, 4., 3, 7, 7, R::Use) == D::Duplicate);
    TestTrue(TEXT("New seat does not inherit lease"), Host.Request(Ida, Copy, 4., 4, 7, 7, R::Use) == D::Denied);
    TestTrue(TEXT("Replay does not renew a lease"), Host.Request(Idb, B, 7., 2, 7, 7, R::Take) == D::Duplicate);
    TestTrue(TEXT("Timeout releases bench"), Host.HostUsingBench(true, 8.));
    TestFalse(TEXT("Late old heartbeat cannot resurrect seat"), Host.Heartbeat(Idb, B, 8.));
    Host.Revoke(Ida);
    TestFalse(TEXT("Revoked guest cannot resume"), Host.Attach(Ida, 8., Copy));
    TestTrue(TEXT("Host can reassign seat"), Host.Invite(Idc, 8.));
    TestFalse(TEXT("Expired reconnect denied"), Host.Attach(Idb, 39., Copy));
    TestFalse(TEXT("Expired invitation denied"), Host.Attach(Idc, 69., Copy));
    Host.Close();
    TestFalse(TEXT("No host migration"), Host.Heartbeat(Idb, B, 70.));
    TestTrue(TEXT("New session with same owner"), Host.Open(Owner, 2) &&
        Host.Invite(Ida, 0.) && Host.Attach(Ida, 1., Copy));
    TestTrue(TEXT("New session epoch"), Copy.Epoch != A.Epoch && Copy.LastSequence == 0);
    TestFalse(TEXT("Previous epoch refused"), Host.Heartbeat(Ida, A, 1.));
    return true;
}
#endif
