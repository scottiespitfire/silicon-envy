// New pages consume input only after opening. A number and Enter on one
// frame cannot send a reply, place an order or confirm a payment.
if (StartTab!=PhoneTab) Trigger=false;
else
{
    const int32 Scroll=PhoneStep ? PhoneStep : Step ? Step :
        int32(HitPhoneKey(EKeys::Right) || HitPhoneKey(EKeys::D)) -
        int32(HitPhoneKey(EKeys::Left) || HitPhoneKey(EKeys::A));
    if (PhoneTab==1 && EliActive && !EliReply36)
    {
        if (Scroll) Phone3D.ReplyPick=1-Phone3D.ReplyPick;
        if (Trigger)
        {
            EliReply36=uint8(Phone3D.ReplyPick+1);
            if (SaveProgress(true) && !bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiConfirm);
        }
    }
    else if (PhoneTab==6 && (ToggleGuidance || HitPhoneKey(EKeys::T)))
    {
        bGuided36=!bGuided36;
        if (SaveProgress(true) && !bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiConfirm);
    }
    else if (PhoneTab==7)
    {
        Phone3D.CalendarOffset=Trigger ? 0 : FMath::Clamp(Phone3D.CalendarOffset+Scroll,0,6);
    }
    else if (PhoneTab==8)
    {
        const int32 Last=FMath::Max(0,Ledger36.Count-Vectra::PhoneLayout::VisibleEntries);
        Phone3D.LedgerOffset=Trigger ? 0 : FMath::Clamp(Phone3D.LedgerOffset+Scroll,0,Last);
    }
    else if (PhoneTab==9)
    {
        if (HitPhoneKey(EKeys::R)) Phone3D.BillPick=0;
        else if (HitPhoneKey(EKeys::U)) Phone3D.BillPick=1;
        else if (Scroll) Phone3D.BillPick=Phone3D.BillPick<0 ? int32(Scroll<0) : 1-Phone3D.BillPick;
        else if (Trigger && Phone3D.BillPick>=0)
        {
            const bool IsRent=Phone3D.BillPick==0;
            const int32 Due=IsRent ? Ledger36.Rent(WalkTime.Day) : Ledger36.Utilities(WalkTime.Day);
            if (Due<=0) Feedback(TEXT("Already covered"));
            else if (Due>Sim.GroceryBudget()) Feedback(TEXT("Insufficient funds"));
            else if (PayHome36(IsRent))
            {
                Feedback(IsRent ? TEXT("Rent paid") : TEXT("Utilities paid"));
                if (!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiPaid);
            }
            else Feedback(TEXT("Payment unavailable"));
            Phone3D.BillPick=-1;
        }
    }
}
