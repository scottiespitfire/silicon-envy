// The selected diagram is a preview. Only the company's draft can earn
// proofs, and only the simulation can apply its technology to a product.
const FStudioUI UI42(Canvas,Left,Top,Scale);
const auto& Research42=Sim.Research42();
const TCHAR* Names42[]={TEXT(""),TEXT("Efficiency"),TEXT("Cooling"),TEXT("Throughput")};
const TCHAR* Effects42[]={TEXT(""),TEXT("Cut dynamic power by 4%"),TEXT("Lower load heat by 3 \u00B0C"),TEXT("Add 3% to base throughput")};
const TCHAR* Goals42[]={TEXT(""),TEXT("Save at least 3 W"),TEXT("Run at least 3 \u00B0C cooler"),TEXT("Gain at least 3% in score")};
const auto Row42=[](int D){return 240.f+114.f*(D-1);};
const auto TrialX42=[](int T){return 1004.f+238.f*T;};
const auto DemoY42=[](int D){return 552.f+38.f*(D-1);};
const auto RowHot42=[&](int D){return Over(104,Row42(D),390,104) || Over(560,DemoY42(D)-18,920,36);};
const auto TestHot42=[&](int T){return Over(TrialX42(T),158,222,56);};
const bool ActionHot42=Over(1130,751,350,62);
const int Approved42=Sim.ApprovedCount();
const bool Locked42=Research42.Released!=0;
int D42=FMath::Clamp(Study42,1,3), T42=FMath::Clamp(Trial42,0,1);
const auto Select42=[&](int D,int T){
    D42=Study42=D;
    T42=Trial42=T;
    StudyAt42=Clock;
    StudyNote42.Reset();
};
if(bAcceptKeys)
{
    const FKey Keys42[]={EKeys::One,EKeys::Two,EKeys::Three};
    const FKey Pad42[]={EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree};
    int Pick42=0;
    for(int D=1;D<=3;++D)
        if((Click && RowHot42(D)) || Pressed(Keys42[D-1]) || Pressed(Pad42[D-1])) {Pick42=D; break;}
    if(Pressed(EKeys::Up) || Pressed(EKeys::Down))
        Pick42=1+(D42+(Pressed(EKeys::Up) ? 1 : 0))%3;
    // Consume a single intent. Navigation and Enter in one frame can never
    // clear a different draft or release the newly highlighted revision.
    if(Pick42)
    {
        Select42(Pick42,Pick42==Research42.Draft && Research42.Proofs==1 ? 1 : T42);
        Cue(Vectra::UiNavigate);
    }
    else if((Click && (TestHot42(0) || TestHot42(1))) || Pressed(EKeys::Left) || Pressed(EKeys::Right))
    {
        Select42(D42,Click ? int(TestHot42(1)) : int(Pressed(EKeys::Right)));
        Cue(Vectra::UiCompare);
    }
    else if(((Click && ActionHot42) || Pressed(EKeys::Enter)) && Clock>=AllowClickAt && Approved42 && !Locked42)
    {
        const bool New42=D42!=Research42.Draft;
        const bool Final42=!New42 && Research42.Proofs==3;
        if(!New42 && !Final42 && T42!=Research42.Proofs)
        {
            Select42(D42,int(Research42.Proofs));
            Cue(Vectra::UiCompare);
        }
        else if(!Final42 || Sim.CanRelease42())
        {
            const bool Changed42=New42 ? Sim.Choose42(D42,Sim.Revision()) :
                Final42 ? Sim.Release42(D42,Sim.Revision()) : Sim.Prove42(D42,T42,Sim.Revision());
            if(Changed42)
            {
                const bool Saved42=SaveProgress(true);
                const bool Nominal42=!New42 && !Final42 && !T42;
                Select42(D42,New42 ? 0 : 1);
                StudyNote42=!Saved42 ? TEXT("Save failed. Retry saving before leaving.") :
                    New42 ? TEXT("Draft selected. Start with the nominal proof.") :
                    Final42 ? TEXT("Release recorded. Earlier builds are unchanged.") :
                    Nominal42 ? TEXT("Nominal proof passed. Check the sustained load next.") :
                                TEXT("Both proofs passed. Review the results before release.");
                Cue(!Saved42 ? Vectra::UiMiss : Final42 ? Vectra::UiResearch :
                    New42 ? Vectra::UiConfirm : Vectra::UiInstrument);
                AllowClickAt=Clock+.50;
            }
            else
            {
                StudyNote42=TEXT("No change recorded. Check the active draft and trial.");
                StudyAt42=Clock;
                Cue(Vectra::UiMiss);
            }
        }
    }
}

const auto Result42=Research42.Comparison(D42,T42);
const bool Own42=Research42.Draft==D42;
const bool Ready42=Own42 && Research42.Proofs==3;
const bool Proven42=Own42 && (Research42.Proofs&(1<<T42));
const bool Swap42=!Own42 && Research42.Proofs!=0;
const bool Wait42=Ready42 && !Locked42 && !Sim.CanRelease42();
const auto Alert42=Swatch(0xFFC37A);
const auto Selected42=Swatch(0x243622);
const auto Plate42=Swatch(0x1A292B);
const float Settle42=bReducedMotion || StudyAt42<0. ? 1.f : FMath::Clamp(float((Clock-StudyAt42)/.13),0.f,1.f);
const auto Accent42=FMath::Lerp(StudioMuted,StudioLime,Settle42);
UI42.Rect(80,140,1440,715,StudioInk);
UI42.Rect(80,140,438,715,StudioPanel);
UI42.Type(TEXT("Proprietary design"),124,186,28,StudioWhite,700,0,370);
for(int D=1;D<=3;++D)
{
    const float Y42=Row42(D);
    const bool On42=D==D42;
    const bool Chosen42=D==Research42.Draft;
    UI42.Chip(104,Y42,390,104,On42 ? Selected42 : RowHot42(D) ? StudioRule : StudioInk,7);
    if(On42) UI42.Rect(104,Y42+8,4,88,StudioLime);
    UI42.Type(Digits(D),127,Y42+32,19,On42 ? StudioLime : StudioMuted);
    UI42.Type(Names42[D],161,Y42+32,23,On42 ? StudioLime : StudioWhite,700,0,178);
    if(Chosen42) UI42.Type(Locked42 ? TEXT("RELEASED") : TEXT("DRAFT"),472,Y42+32,16,StudioLime,600,1,119);
    UI42.Body(Effects42[D],161,Y42+72,21,StudioBody,0,309);
}
UI42.Type(TEXT("PROOF RECORD"),126,622,17,StudioMuted);
UI42.Type(Research42.Draft ? Names42[Research42.Draft] : TEXT("No draft"),474,622,19,StudioWhite,600,1,188);
for(int T=0;T<2;++T)
{
    const float Y42=664.f+36.f*T;
    const bool Complete42=(Research42.Proofs&(1<<T))!=0;
    UI42.Type(T ? TEXT("02  Sustained") : TEXT("01  Nominal"),126,Y42,20,StudioBody);
    UI42.Type(Complete42 ? TEXT("Passed") : TEXT("Pending"),474,Y42,19,Complete42 ? StudioLime : StudioMuted,600,1);
}
UI42.Rect(124,730,350,1,StudioRule);
UI42.Type(TEXT("1 / 2 / 3      Preview design"),126,768,18,StudioMuted,500,0,350);
UI42.Type(TEXT("Left / Right   Select trial"),126,804,18,StudioMuted,500,0,350);

UI42.Type(TEXT("8 GB reference rig"),560,174,25,StudioWhite,700,0,420);
UI42.Body(TEXT("Proof samples at two points in Relay"),560,206,19,StudioMuted,0,420);
for(int T=0;T<2;++T)
{
    const float X42=TrialX42(T);
    const bool On42=T==T42;
    UI42.Chip(X42,158,222,56,On42 ? Selected42 : TestHot42(T) ? StudioRule : StudioPanel,6);
    UI42.Type(T ? TEXT("Sustained  12 s") : TEXT("Nominal  5 s"),X42+111,186,20,
        On42 ? StudioLime : StudioBody,600,.5f,195);
    if(On42) UI42.Rect(X42+12,211,198,3,StudioLime);
}

// One batch for both cutaway diagrams. Keep the same board and package
// footprint under A and B, changing only the highlighted design feature.
UI42.Chip(560,243,448,182,StudioPanel,10);
UI42.Chip(1024,243,456,182,Selected42,10);
FCanvasFill Circuit42(800);
for(int B=0;B<2;++B)
{
    const float X42=B ? 1311.f : 839.f;
    const auto Mark42=B ? Accent42 : StudioMuted;
    const auto Metal42=B ? Swatch(0x668159) : Swatch(0x5A7274);
    const auto Block42=[&](float X,float Y,float W,float H,FLinearColor C){
        Circuit42.Gradient(Left+(X42+X)*Scale,Top+(274+Y)*Scale,Left+(X42+X+W)*Scale,Top+(274+Y+H)*Scale,C,C);
    };
    Block42(0,0,136,116,StudioInk);
    Block42(4,4,128,108,Plate42);
    for(int I=0;I<9;++I) Block42(19+I*8,112,5,7,Metal42);
    for(int I=0;I<4;++I)
    {
        Block42(17,16+I*23,13,17,StudioInk);
        Block42(20,19+I*23,7,11,Metal42);
        Block42(30,23+I*23,15,2,Metal42);
        Block42(97,23+I*23,19,2,Metal42);
        Block42(109,16+I*23,11,17,StudioInk);
        Block42(110,17+I*23,9,15,Metal42);
    }
    Block42(42,28,57,60,StudioInk);
    Block42(46,32,49,52,Metal42);
    Block42(49,35,43,46,StudioInk);
    if(D42==1)
    {
        // Switched power stages feeding the die.
        for(int I=0;I<4;++I)
        {
            Block42(20,19+I*23,7,11,Mark42);
            Block42(55,42+I*9,31,4,Metal42);
            Block42(55,42+I*9,B ? 19 : 31,4,Mark42);
        }
    }
    else if(D42==2)
    {
        // Heat spreader cutaway and fins.
        const int N42=B ? 11 : 7;
        Block42(38,31,66,54,StudioInk);
        for(int I=0;I<N42;++I) Block42(41+57.f*I/(N42-1),35,3,46,Mark42);
        Block42(33,49,75,4,Metal42);
        Block42(33,63,75,4,Metal42);
    }
    else
    {
        // Parallel work queues on the die and the memory bus.
        for(int I=0;I<4;++I)
        {
            for(int K=0;K<3;++K) Block42(54+K*12,40+I*10,9,7,I==3 && !B ? Metal42 : Mark42);
            Block42(99,23+I*23,10,2,Mark42);
        }
    }
}
Circuit42.Flush(Canvas);
const auto Metric42=[&](int Value42,int Metric,bool Signed42){
    const TCHAR* Suffix42=Metric==1 ? TEXT(" W") : Metric==2 ? TEXT(" \u00B0C") : TEXT(" pts");
    return FString(Signed42 && Value42>0 ? TEXT("+") : TEXT(""))+Digits(Value42)+Suffix42;
};
const int Base42[]={0,Result42.Base.Watts,Result42.Base.Temp,Result42.Base.Score};
const int Candidate42[]={0,Result42.Candidate.Watts,Result42.Candidate.Temp,Result42.Candidate.Score};
UI42.Type(TEXT("A   STOCK"),586,279,19,StudioMuted);
UI42.Type(Metric42(Base42[D42],D42,false),586,333,37,StudioWhite,700,0,235);
UI42.Type(TEXT("Baseline"),586,388,20,StudioMuted);
UI42.Type(FString(TEXT("B   "))+Names42[D42],1050,279,19,StudioLime,600,0,245);
UI42.Type(Metric42(Candidate42[D42],D42,false),1050,333,37,StudioWhite,700,0,242);
UI42.Type(Proven42 ? TEXT("Proof passed") : TEXT("Preview"),1050,388,20,Proven42 ? StudioLime : StudioBody);

UI42.Type(Metric42(Candidate42[D42]-Base42[D42],D42,true),578,449,18,StudioLime,600,0,127);
UI42.Body(FString(Goals42[D42])+TEXT(" and hold or improve both other readings."),716,449,19,StudioBody,0,756);

// A projection, never a substitute for the fixed 8 GB proofs. Use the next
// eligible contract and its actual options, or the last board as a demo once
// retail is finished. Compare like for like with stock tuning and a clean fit.
using FOrders42=Vectra::FLine45;
const int Current42=Sim.JobIndex();
const int Eligible42=Current42+int(!Approved42 || Sim.Kit()!=Vectra::EKit::Empty);
const bool Last42=Eligible42>=Sim.JobCount();
const int Model42=Last42 ? Current42 : Eligible42;
const auto& Edition42=Sim.Foundry().Cards[Model42];
const auto& Board42=Model42==Current42 ? Sim.BoardAt(Sim.Tier()) : Sim.JobBoard(Model42);
const auto Sample42=[&](int Path42)
{
    Vectra::FBenchTuningConfig Config42;
    Config42.Product=Edition42;
    Config42.Product.Tech=(Model42==Current42 ? Edition42.Tech&1023 : Sim.Foundry().Research)|(Path42<<10);
    return Vectra::ReadBenchmarkTuned(Board42,T42 ? 1.f : 5.f/Vectra::FCompanySimulation::BenchmarkSeconds,
                                      {},1.f,Config42,Vectra::FAssemblyDefects::Clean());
};
const auto Stock42=Sample42(0);
const auto Prefix42=Last42 ? TEXT("Last model") : Model42==Current42 ? TEXT("Current kit") : TEXT("Next kit");
const FString Caption42=FString(Prefix42)+TEXT("   /   ")+Digits(Board42.MemoryGB)+TEXT(" GB   /   ")+
    UTF8_TO_TCHAR(Sim.BuyerName(Model42,Edition42.Buyer));
UI42.Type(Caption42,560,486,21,StudioWhite,600,0,415);
UI42.Body(FString::Printf(TEXT("Stock tune   %.1f W    %.1f \u00B0C    %s pts"),
    Stock42.Reading.Watts,Stock42.Reading.Celsius,*Digits(Stock42.Metrics.TunedScore)),1470,486,19,StudioBody,1,475);
UI42.Type(TEXT("SIMULATION"),576,519,16,StudioMuted);
UI42.Type(TEXT("POWER"),850,519,16,StudioMuted,600,1);
UI42.Type(TEXT("TEMP"),976,519,16,StudioMuted,600,1);
UI42.Type(TEXT("SCORE"),1092,519,16,StudioMuted,600,1);
UI42.Type(FString(Names42[D42])+TEXT(" in production"),1128,519,16,StudioMuted,600,0,227);
UI42.Type(TEXT("LOT GAIN"),1460,519,16,StudioMuted,600,1,99);
UI42.Rect(1110,508,1,135,StudioRule);
const auto Premium42=[](int Buyer42,int Path42){
    return FOrders42::Qty(Buyer42)*(FOrders42::UnitPrice(Buyer42,Path42)-FOrders42::UnitPrice(Buyer42,0));
};
for(int M=1;M<=3;++M)
{
    const float Y42=DemoY42(M);
    const auto TrialRun42=Sample42(M);
    const auto Tint42=M==D42 ? StudioLime : StudioBody;
    if(M==D42 || RowHot42(M))
    {
        UI42.Rect(560,Y42-18,545,36,M==D42 ? Selected42 : StudioRule);
        UI42.Rect(1116,Y42-18,364,36,M==D42 ? Selected42 : StudioRule);
    }
    UI42.Type(Names42[M],576,Y42,20,Tint42,600,0,153);
    UI42.Type(FString::Printf(TEXT("%.1f W"),TrialRun42.Reading.Watts),850,Y42,19,M==1 ? StudioWhite : StudioBody,500,1,113);
    UI42.Type(FString::Printf(TEXT("%.1f \u00B0C"),TrialRun42.Reading.Celsius),976,Y42,19,M==2 ? StudioWhite : StudioBody,500,1,116);
    UI42.Type(Digits(TrialRun42.Metrics.TunedScore),1092,Y42,19,
        !TrialRun42.PassedSpec ? Alert42 : M==3 ? StudioWhite : StudioBody,500,1,102);
    const int Qty42=FOrders42::Qty(M);
    UI42.Body(FString(UTF8_TO_TCHAR(FOrders42::Buyer(M)))+TEXT("  x")+Digits(Qty42),1128,Y42,19,StudioWhite,0,214);
    UI42.Type(TEXT("+")+Money(Premium42(M,D42)),1460,Y42,20,Tint42,600,1,103);
}
const int Common42=Premium42(0,D42);
const int ExtraLot42=Premium42(D42,D42)-Common42*FOrders42::Qty(D42);
const auto& Factory42=Sim.Line45();
const auto Context42=Sim.Context45();
const TCHAR* Access42=Factory42.Rounds>=FOrders42::MaxRounds ? TEXT("Production closed") :
    !Context42.Leased ? TEXT("Garage required") :
    Context42.Cap<FOrders42::Qty(D42) ? TEXT("Expand capacity") :
    Factory42.Active==D42 || (Factory42.Done&FOrders42::Qty(D42)) ? TEXT("Next round") : TEXT("Future lots");
UI42.Type(FString(Names42[D42])+TEXT(" adds ")+Money(Common42)+TEXT("/card. ")+UTF8_TO_TCHAR(FOrders42::Buyer(D42))+
    TEXT(" pays ")+Money(ExtraLot42)+TEXT(" extra per lot."),572,670,19,StudioWhite,500,0,661);
UI42.Type(Access42,1460,670,18,StudioMuted,600,1,205);
UI42.Body(Locked42 && !Own42 ? FString(Names42[D42])+TEXT(" is a comparison only. ")+Names42[Research42.Released]+TEXT(" is permanent.") :
    FString(Locked42 ? TEXT("Released ") : TEXT("Releasing "))+Names42[D42]+
        (Locked42 ? TEXT(". You gave up ") : TEXT(" locks out "))+Names42[1+D42%3]+TEXT(", ")+Names42[1+(D42+1)%3]+
        TEXT(" and their buyer bonuses."),572,704,19,Alert42,0,894);
UI42.Rect(560,725,920,1,StudioRule);

const bool Skip42=Own42 && !Ready42 && T42!=Research42.Proofs;
const bool Enabled42=Approved42 && !Locked42 && !Wait42;
const TCHAR* Action42=!Approved42 ? TEXT("Awaiting approval") : Locked42 ? (Own42 ? TEXT("Design released") : TEXT("Comparison only")) :
    Wait42 ? TEXT("Kit already ordered") : !Own42 ? (Research42.Draft ? TEXT("Enter  Replace draft") : TEXT("Enter  Start draft")) :
    Ready42 ? TEXT("Enter  Release design") : Skip42 ? (T42 ? TEXT("Enter  View nominal") : TEXT("Enter  View sustained")) :
    T42 ? TEXT("Enter  Prove sustained") : TEXT("Enter  Prove nominal");
const TCHAR* Next42=!Approved42 ? TEXT("Your first customer must approve a card.") :
    Locked42 ? (Last42 ? TEXT("New lots use the released design.") : TEXT("The released design applies to later cards.")) :
    Wait42 ? TEXT("Wait for this customer to approve the card.") :
    Swap42 ? TEXT("Replacing the draft clears its proof record.") :
    Ready42 ? TEXT("Release permanently locks this choice.") :
    !Own42 ? TEXT("Choose one revision for your product line.") :
    Research42.Proofs ? TEXT("Prove the revision under sustained load.") : TEXT("Run the nominal proof before sustained load.");
UI42.Body(Next42,560,760,22,(Swap42 || Ready42) && !Locked42 ? Alert42 : StudioWhite,0,545);
const TCHAR* Extra42=Locked42 ? TEXT("Active lots and past sales keep their original terms.") :
    Ready42 && !Wait42 ? (Last42 ? TEXT("Only new production lots will change.") : TEXT("Applies from your next unpurchased kit.")) :
    TEXT("Pick a row to compare. Only the 8 GB rig earns proofs.");
const bool Note42=!StudyNote42.IsEmpty() && Clock-StudyAt42<3.5;
UI42.Body(Note42 ? StudyNote42 : FString(Extra42),560,801,19,bSaveFailed ? Alert42 : StudioMuted,0,545);
UI42.Chip(1130,751,350,62,!Enabled42 ? StudioRule : ActionHot42 ? Bright : StudioLime,8);
UI42.Type(Action42,1305,782,21,Enabled42 ? StudioInk : StudioMuted,700,.5f,326);
