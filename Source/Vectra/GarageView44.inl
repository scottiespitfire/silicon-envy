// Reviewing the route never confirms a pending purchase.
constexpr int LeaseCost44=Vectra::FTeam44::Lease, HireCost44=Vectra::FTeam44::Onboard;
const auto& Crew44=Sim.Team44();
const Vectra::FSamHistory54 History54(Sim);
const auto& Equipment44=Sim.Expansion43();
const bool TravelAllowed44=bAtGarage44 || !bSaveFailed;
const auto CanHire44=[&](){return Crew44.Leased && !Crew44.Hired && Sim.GroceryBudget()>=HireCost44;};
const bool TourHot44=Over(1120,177,360,62);
const bool LeaseHot44=Over(349,724,350,62);
const bool HireHot44=Over(1025,724,350,62);
const bool CancelHot44=Confirm44!=INDEX_NONE && Over(Confirm44==0 ? 143.f : 851.f,724,157,62);
if(bAcceptKeys)
{
    const bool Travel44=Click && TourHot44;
    const bool SelectLease44=Pressed(EKeys::Enter) || (Click && LeaseHot44);
    const bool SelectHire44=Pressed(EKeys::H) || (Click && HireHot44);
    const bool Stale44=Confirm44!=INDEX_NONE &&
        (Rev44!=Sim.Revision() || !(Confirm44==0 ? Sim.CanLease44() : Confirm44==1 && CanHire44()));
    if(Travel44 && TravelAllowed44 && Clock>=AllowClickAt)
    {
        Confirm44=INDEX_NONE;
        Note44.Reset();
        AllowClickAt=Clock+.50;
        ToggleGarage44();
        return;
    }
    if(bSaveFailed)
    {
        Confirm44=INDEX_NONE;
    }
    else if(Stale44 || (Confirm44!=INDEX_NONE && (Pressed(EKeys::C) || (Click && CancelHot44))))
    {
        Confirm44=INDEX_NONE;
        Note44=Stale44 ? TEXT("Company records changed. Review the cost again.") : TEXT("Cancelled. No payment taken.");
        Cue(Stale44 ? Vectra::UiMiss : Vectra::UiBack);
    }
    else if(!Travel44 && Clock>=AllowClickAt && SelectLease44!=SelectHire44 &&
            (SelectLease44 ? Sim.CanLease44() : CanHire44()))
    {
        const int Intent44=SelectHire44 ? 1 : 0;
        AllowClickAt=Clock+.50;
        if(Confirm44!=Intent44)
        {
            Confirm44=Intent44;
            Rev44=Sim.Revision();
            Note44.Reset();
            Cue(Vectra::UiCompare);
        }
        else
        {
            Confirm44=INDEX_NONE;
            const bool Changed44=SelectHire44 ? Sim.Hire44(Rev44) : Sim.Lease44(Rev44);
            const bool Saved44=Changed44 && SaveProgress(true);
            if(Changed44 && SelectHire44) GarageAudio49.Shift.JustHired=true;
            Note44=!Changed44 ? TEXT("Payment declined. Review the cost again.") :
                !Saved44 ? TEXT("Payment applied. Retry saving before leaving.") :
                SelectHire44 ? (History54.Customer() ? TEXT("Your customer Sam Rivera joined the team. Say hello by the garage bench.") :
                    TEXT("Sam Rivera joined the team. Say hello by the garage bench.")) :
                    bAtGarage44 ? TEXT("Lease signed. Press Esc to see your installed equipment.") :
                    TEXT("Lease signed. Take the patio gate, then turn left before the hoop.");
            Cue(Saved44 ? Vectra::UiCheckout : Vectra::UiMiss);
        }
    }
}

const bool Leased44=Crew44.Leased!=0, Hired44=Crew44.Hired!=0;
const bool Rig44=Equipment44.Has(1), ActivePair44=Sim.Pairs().Active>=0;
const int Available44=Sim.GroceryBudget();
const auto Amber44=Swatch(0xFFC37A);
const auto Green44=Swatch(0x243622);
const auto Steel44=Swatch(0x627777);
const auto Highlight44=Swatch(0xD2FF78);
const auto Button44=[&](float X,bool Hot,bool Enabled,const FString& Label){
    Co42.Chip(X,724,350,62,!Enabled ? StudioRule : Hot ? Highlight44 : StudioLime,8);
    Co42.Type(Label,X+175,755,21,Enabled ? StudioInk : StudioMuted,700,.5f,320);
};
Co42.Type(TEXT("Garage & team"),124,189,32,StudioWhite,700);
Co42.Body(bAtGarage44 ? TEXT("You're at the garage.") : TEXT("You're at the apartment."),124,230,21,StudioMuted);
Co42.Type(TEXT("AVAILABLE AFTER RESERVES"),1064,188,17,StudioMuted,600,1);
Co42.Type(Money(Available44),1064,226,26,StudioWhite,600,1,300);
Co42.Chip(1120,177,360,62,!TravelAllowed44 ? StudioRule : TourHot44 ? Highlight44 : StudioBody,8);
Co42.Type(!TravelAllowed44 ? TEXT("Waiting for save") : bAtGarage44 ? TEXT("Directions home") :
    TEXT("Walking directions"),1300,208,21,TravelAllowed44 ? StudioInk : StudioMuted,700,.5f,330);

Co42.Rect(104,273,674,538,StudioPanel);
Co42.Rect(802,273,694,538,StudioPanel);
Co42.Type(TEXT("Cherry Hill garage"),139,314,27,StudioWhite,700,0,378);
Co42.Type(Leased44 ? TEXT("LEASED") : TEXT("LEASE OFFER"),740,314,18,Leased44 ? StudioLime : StudioMuted,600,1);

// 9.6 x 7.2 m. The entrance, PC, staff station, production line, rack and
// dispatch bench follow the relative positions of the walkable garage.
const float PlanX44=141.f, PlanY44=353.f;
Co42.Field(PlanX44,PlanY44,280,210,Steel44,StudioInk,true);
const auto Bay44=[&](float X,float Y,float W,float H,const TCHAR* Label,bool InUse){
    const float BX=PlanX44+X, BY=PlanY44+Y;
    Co42.Rect(BX,BY,W,H,InUse ? Green44 : StudioPanel);
    Co42.Rect(BX,BY,W,3,InUse ? StudioLime : Steel44);
    Co42.Type(Label,BX+W*.5f,BY+H*.5f+1,15,InUse ? StudioLime : StudioBody,600,.5f,W-5);
};
Bay44(44,9,66,33,TEXT("PC"),true);
Bay44(119,9,75,33,Hired44 ? TEXT("SAM") : TEXT("TEAM"),Hired44);
Bay44(206,18,65,77,TEXT("BUILD"),Leased44);
Bay44(206,115,65,77,TEXT("TEST"),Leased44 && Rig44);
Bay44(56,166,107,35,TEXT("SHIP"),Leased44);
Co42.Rect(PlanX44-2,PlanY44+86,6,38,StudioPanel);
Co42.Arrow(PlanX44+18,PlanY44+105,StudioBody,7);
Co42.Type(TEXT("ENTRY"),PlanX44+39,PlanY44+105,15,StudioBody);
Co42.Type(TEXT("9.6 x 7.2 m"),PlanX44+130,PlanY44+136,15,StudioMuted,500,.5f);
Co42.Type(Leased44 ? TEXT("SETUP PAID") : TEXT("ONE-TIME SETUP"),449,372,17,StudioMuted);
Co42.Type(Money(LeaseCost44),449,409,32,StudioWhite,700);
Co42.Body(TEXT("No recurring rent."),449,446,20,StudioBody,0,287);
Co42.Type(TEXT("Save $50 per new pair"),449,500,21,StudioLime,600,0,285);
Co42.Body(Leased44 ? Digits(Sim.SavedPairs44())+TEXT(" paid pairs   /   ")+Money(50*Sim.SavedPairs44())+TEXT(" saved") :
    FString(TEXT("Three pairs cover setup.")),449,536,19,StudioBody,0,290);
Co42.Rect(139,590,600,1,StudioRule);
const FString RigPrice44=Money(Sim.EquipmentCost43(1));
FString LeaseReason44;
if(Leased44) LeaseReason44=TEXT("Your commercial equipment is installed here.");
else if(!Sim.PairUnlocked()) LeaseReason44=TEXT("Get final customer approval to unlock the lease.");
else if(!Rig44) LeaseReason44=TEXT("Buy the qualification rig in Expansion.");
else if(ActivePair44) LeaseReason44=TEXT("Collect payment on your active pair before moving.");
else if(Available44<LeaseCost44) LeaseReason44=Money(LeaseCost44-Available44)+TEXT(" more needed after reserves.");
else if(Confirm44==0) LeaseReason44=TEXT("After setup you'll have ")+Money(Available44-LeaseCost44)+TEXT(" available.");
else LeaseReason44=TEXT("Your rig is ready. Move production to the garage.");
Co42.Type(Rig44 ? TEXT("QUALIFICATION RIG OWNED") : FString(TEXT("REQUIRED   /   "))+RigPrice44+TEXT(" QUALIFICATION RIG"),
    139,629,18,Rig44 ? StudioLime : StudioMuted,600,0,598);
Co42.Body(LeaseReason44,139,674,22,Confirm44==0 ? Amber44 : StudioBody,0,599);
Button44(349,LeaseHot44,!bSaveFailed && Sim.CanLease44(),Leased44 ? TEXT("Lease active") : !Sim.CanLease44() ? TEXT("Lease unavailable") :
    Confirm44==0 ? FString(TEXT("Enter  Pay "))+Money(LeaseCost44)+TEXT(" & lease") : FString(TEXT("Enter  Review lease")));

// Cast3 wears blue workwear and a dark bob in the garage. Match the
// technician's badge to that character without touching the founder.
Co42.Type(TEXT("First employee"),840,314,27,StudioWhite,700);
Co42.Type(Hired44 ? TEXT("ON TEAM") : TEXT("APPLICANT"),1458,314,18,Hired44 ? StudioLime : StudioMuted,600,1);
Vectra::FFounderProfile Sam44;
Sam44.Skin=3; Sam44.Hair=3; Sam44.Shirt=1;
Co42.Chip(840,353,140,140,Swatch(0x365253),8);
DrawFounderPortrait(Canvas,Left+840*Scale,Top+353*Scale,140*Scale,Sam44);
Co42.Type(TEXT("Sam Rivera"),1010,382,32,StudioWhite,700);
Co42.Type(History54.Customer() ? TEXT("Production technician   /   Past customer") :
    TEXT("Production technician   /   Night Drive editor"),1010,422,21,StudioBody,600,0,448);
if(History54.Customer())
{
    const auto Rig54=Sim.ApprovalFor47(History54.First);
    const FString Credit54=FString::Printf(TEXT("Editing rig   /   %s   /   %d GB"),UTF8_TO_TCHAR(Rig54.Model),Rig54.GB);
    Co42.Type(Credit54,1010,455,19,StudioMuted,500,0,446);
    const auto Status54=Sim.ServiceStage41(History54.Last);
    const TCHAR* StatusText54=Status54==Vectra::EService41::Repaired ? TEXT("Last card repaired") :
        Status54==Vectra::EService41::Exchange ? TEXT("Last card exchanged") :
        Sim.ServicePenalty41(History54.Last)>0 ? TEXT("Open service request") :
        Sim.PriorityMet(History54.Last) ? TEXT("Met the editing brief") : TEXT("Missed the editing brief");
    Co42.Type(FString::Printf(TEXT("%d %s   /   %s"),History54.Orders,History54.Orders==1 ? TEXT("order") :
        TEXT("orders"),StatusText54),1010,483,18,StudioBody,500,0,446);
}
else Co42.Type(History54.Referred ? TEXT("Referred by Jules at Night Drive.") :
    TEXT("Builds and tests cards between edits."),1010,468,20,StudioMuted,500,0,447);
Co42.Body(Hired44 ? TEXT("Onboarding paid") : TEXT("One-time onboarding"),840,530,21,StudioBody);
Co42.Type(Money(HireCost44),1458,530,22,StudioWhite,600,1);
Co42.Body(TEXT("Per card delegated to Sam"),840,566,21,StudioBody);
Co42.Type(Money(Vectra::FLine45::Wage),1458,566,22,StudioWhite,600,1);
Co42.Rect(840,590,618,1,StudioRule);
Co42.Type(TEXT("NO IDLE WAGES"),840,629,18,StudioMuted);
FString HireReason44;
if(Hired44) HireReason44=TEXT("Allocate kits, then press D to review wages.");
else if(!Leased44) HireReason44=TEXT("Lease the garage to open the technician position.");
else if(Available44<HireCost44) HireReason44=Money(HireCost44-Available44)+TEXT(" more needed after reserves.");
else if(Confirm44==1) HireReason44=TEXT("After hiring you'll have ")+Money(Available44-HireCost44)+TEXT(" available.");
else HireReason44=History54.Customer() ? TEXT("Your customer wants to build the next card with you.") :
    TEXT("Hire Sam now or keep working on your own.");
Co42.Body(HireReason44,840,674,22,Confirm44==1 ? Amber44 : StudioBody,0,618);
Button44(1025,HireHot44,!bSaveFailed && CanHire44(),Hired44 ? TEXT("Sam hired") : !CanHire44() ? TEXT("Hiring unavailable") :
    Confirm44==1 ? FString(TEXT("H  Pay "))+Money(HireCost44)+TEXT(" & hire") : FString(TEXT("H  Review hire")));
if(Confirm44!=INDEX_NONE)
{
    const float CancelX44=Confirm44==0 ? 143.f : 851.f;
    Co42.Chip(CancelX44,724,157,62,CancelHot44 ? StudioRule : StudioInk,6);
    Co42.Type(TEXT("C  Cancel"),CancelX44+78.5f,755,20,StudioBody,600,.5f);
}
const FString TripGuide44=bAtGarage44 ? TEXT("Press Esc to stand. Walk under EXIT to the court, then turn left for the patio.") :
    Leased44 ? TEXT("Through the patio gate, turn left before the hoop and follow the arrows past the apartments. Bring empty hands.") :
    TEXT("The garage is across the court. A lease unlocks the sliding door.");
Co42.Body(bSaveFailed ? FString(TEXT("Progress is unsaved. Wait for a successful save before spending.")) :
    Note44.IsEmpty() ? TripGuide44 : Note44,
    124,846,20,bSaveFailed ? Amber44 : StudioMuted,0,1350);
