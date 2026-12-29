#include "VectraLab.h"
#include "WorkshopPawn.h"
#include "Apartment.h"
#include "StudioUI.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Sockets.h"
#include "SocketSubsystem.h"
#include "IPAddress.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"

#if !UE_BUILD_SHIPPING
THIRD_PARTY_INCLUDES_START
#pragma push_macro("UI")
#define UI OPENSSL_UI
#include <openssl/hmac.h>
#include <openssl/rand.h>
#include <openssl/crypto.h>
#pragma pop_macro("UI")
THIRD_PARTY_INCLUDES_END

#include "VisitFounder.h"
#include "WorkshopRooms.h"
#include "WorkshopAudio.h"
#include "BenchHeatAudio.h"
#include "Camera/CameraComponent.h"
#include "Camera/CameraActor.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Misc/Base64.h"

// Fresh per-launch secrets arrive only via the private launcher environment.
// A credential proves possession, not account identity. Local development only.
struct FVisitInvites
{
    TArray<FString> Keys;
    TArray<FGuid> Challenges;
    int Active=INDEX_NONE;
    int Company=INDEX_NONE;
    double Expires=0.;
    bool Closed=false;
    static constexpr int Digest=32;

    bool Load(bool Host)
    {
        const TCHAR* Name=TEXT("ENVY_PRIVATE_VISIT");
        FString List=FPlatformMisc::GetEnvironmentVariable(Name);
        FPlatformMisc::SetEnvironmentVar(Name,TEXT(""));
        List.ParseIntoArray(Keys,TEXT(","),false);
        if(Keys.IsEmpty() || Keys.Num()>(Host ? 8 : 1)) return false;
        for(int J=0;J<Keys.Num();++J)
        {
            if(Keys[J].Len()!=64 || Keys.Find(Keys[J])!=J) return false;
            for(TCHAR C : Keys[J]) if(!FChar::IsHexDigit(C)) return false;
        }
        Challenges.SetNum(Keys.Num());
        if(!Host) Active=0;
        return true;
    }
    bool Replace(const TArray<uint8>& Fresh,double Now)
    {
        if(Closed || Company<0 || Active>=0 || Fresh.Num()!=32) return false;
        Keys.Reset();
        Keys.Add(BytesToHex(Fresh.GetData(),Fresh.Num()).ToLower());
        Challenges.Reset();
        Challenges.AddDefaulted();
        Expires=Now+180.;
        return true;
    }
    void Release()
    {
        if(Keys.IsValidIndex(Active)) Keys[Active].Empty();
        Active=INDEX_NONE;
    }
    bool Sign(int Index,const uint8* Data,int N,uint8* Out) const
    {
        if(!Keys.IsValidIndex(Index) || Keys[Index].IsEmpty()) return false;
        FTCHARToUTF8 Bytes(*Keys[Index]);
        unsigned Len=0;
        return HMAC(EVP_sha256(),Bytes.Get(),Bytes.Length(),Data,N,Out,&Len)!=nullptr && Len==Digest;
    }
    int Verify(const uint8* Data,int N,double Time) const
    {
        if(Closed || N<=Digest || (Active<0 && (Company<0 || Time>=Expires))) return INDEX_NONE;
        uint8 Expected[Digest];
        for(int I=0;I<Keys.Num();++I)
        {
            if(Active>=0 && I!=Active) continue;
            if(Sign(I,Data,N-Digest,Expected) && CRYPTO_memcmp(Expected,Data+N-Digest,Digest)==0)
                return I;
        }
        return INDEX_NONE;
    }
};

// Private development transport. Solo never enters this code. The launcher
// verifies a specific Tailscale peer before opting in. Each update is a full
// view, never a delta. Only the host can change the authoritative state.
struct FCompanyVisit
{
    using Kit=Vectra::EKit;
    using Ship=Vectra::EDispatch;
    enum Action : uint8 { Idle,Open,Unpack,Take,Place,Lift,Box,Peel,Seal,Carry,Stage,Leave,Chip,Connect,RunTest,Lamp,Fan,Television,WorkMat,ToolAction,PutBack,Count };
    enum : uint8 { Ask=16,Accept=17,Decline=18,Offer=19,Declined=20 };
    FGuid Challenge;
    FString CompanyName;
    double OfferDeadline=0., DecisionAt=0.;
    uint8 Decision=Ask;
    bool DeclineConfirmed=false,InviteCopied=false;
    static constexpr uint32 Protocol=0x53452133; // low bit distinguishes host and guest
    AVectraLab& H;
    Vectra::FCompanySimulation& Sim;
    FSocket* Socket=nullptr;
    TSharedPtr<FInternetAddr> Peer;
    FGuid Seat;
    FVisitInvites Invites;
    uint32 BindIP=0x7f000001u, PeerIP=0x7f000001u;
    FVisitFounder Founder;
    uint8 LocalStyle=0,OtherStyle=0;
    FRotator OtherLook=FRotator::ZeroRotator;
    double GestureUntil=0.,InviteMessageUntil=0.,NextRoomUse=0.;
    double FramedAt=0.;
    bool SawFounder=false,VisualError=false;
    bool PrivateLink=false, Printing=false, DropSample=false;
    static constexpr int PartBytes=1000;
    // A view is a live summary. Keep the host's two 256x256 paste canvases
    // out of the datagrams, retaining coverage, material mix and contacts.
    // This copy is never used to write a slot or to modify the host's board.
    static constexpr int ViewBytes=8*PartBytes; // FPartial::Mask has eight bits.
    static bool LiveView(Vectra::FCompanySave View,TArray<uint8>& Bytes)
    {
        for(auto& Sample:View.Work.Board37.Samples)
        {
            Sample.Alpha.Empty();
            Sample.Material.Empty();
        }
        return Vectra::EncodeVisit(MoveTemp(View),Bytes) && !Bytes.IsEmpty() && Bytes.Num()<=ViewBytes;
    }
    struct FPartial
    {
        uint32 Frame=0;
        uint8 Mask=0;
        TArray<uint8> Data;
    };
    FPartial Views[4];
    bool ReadLink()
    {
        const auto Read=[](const TCHAR* Name,uint32& Out)
        {
            const FString Text=FPlatformMisc::GetEnvironmentVariable(Name);
            FPlatformMisc::SetEnvironmentVar(Name,TEXT(""));
            return LexTryParseString(Out,*Text) && Text==FString::Printf(TEXT("%u"),Out) &&
                (Out & 0xffc00000u)==0x64400000u;
        };
        PrivateLink=FParse::Param(FCommandLine::Get(),TEXT("VisitPrivate"));
        if(!PrivateLink) return true;
        if(Testing || !Read(TEXT("ENVY_VISIT_BIND"),BindIP)) return false;
        // Host can run with a one-way Tailscale share (PeerIP==0 accepts any authenticated 100.64/10 peer).
        if(Host)
        {
            const bool HasPeer=Read(TEXT("ENVY_VISIT_PEER"),PeerIP);
            if(!HasPeer) PeerIP=0;
            return !HasPeer || PeerIP!=BindIP;
        }
        return Read(TEXT("ENVY_VISIT_PEER"),PeerIP) && PeerIP!=BindIP;
    }
    bool Watch=false, Ended=false, Repeat=false, BenchTest=false;
    FVector Steering=FVector::ZeroVector;
    bool Probed=false, SawRoom=false, SawLamp=false;
    double NextCable=0.;
    uint32 PriorBits=0;
    int WalkFrames=0;
    bool Host=false, Testing=false, Reload=false, Live=false, Owns=false, Entered=false;
    bool BenchLease=false, HostBusy=false, HostRoomBlocked=false, HostOnSofa=false;
    double Start=0., Last=0., SendAt=0., Now=0.;

    int InitialChips=0;
    bool SawPrint=false, CheckedBench=false;
    uint32 LastView=0;
    bool priorOpen=false;
    uint32 Serial=0, Accepted=0, Sequence=0, Seen=0, Epoch=1, PendingEpoch=0, PriorRevision=0;
    Action Pending=Idle;
    int Joins=0, Leaves=0, Steps=0, Denied=0, Duplicates=0;
    FVector Partner=FVector::ZeroVector;
    // Confirm a narrowly aimed switch against a recent host-approved pose.
    // Check current reach, room, facing and ownership before accepting it.
    struct FSeenPose { FVector Eye=FVector::ZeroVector; double Time=-1.; };
    FSeenPose SeenPoses[12]{};
    int SeenPoseIndex=0;
    explicit FCompanyVisit(AVectraLab& HUD):H(HUD),Sim(HUD.Mode->Simulation){}
    ~FCompanyVisit()
    {
        if(Host && Live) {for(int I=0;I<3;++I) Send(true);}
        if(Socket)
        {
            Socket->Close();
            ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->DestroySocket(Socket);
        }
    }

    using Op=AVectraLab::EMatOp;
    Op PendingOp=Op::None;
    uint8 PendingDetail=0;
    bool AwaitStand=false;
    double NextStroke=0.;
    int PriorHeat=INDEX_NONE;

    bool AtMat() const
    {
        return Sim.Dispatch()==Ship::Bench && Sim.Kit()==Kit::AtBench && !H.WaitingEquipment.Mask &&
               Sim.Equipment().Complete() && Sim.Equipment().Mask!=Vectra::EquipmentLegacy;
    }
    bool Work(Op Tool,uint8 Detail)
    {
        if(!BenchLease) return false;
        if(Tool==Op::Stand) {ReleaseBench();return true;}
        if(!AtMat() || Blocked(ToolAction) || !Reach(WorkMat,Partner,(Target(WorkMat)-Partner).GetSafeNormal())) return false;
        const auto Revision=Sim.Revision();
        const int D=Sim.GetOrder().Lab.Selection(),Stage=Sim.Fitted(),Chips=Sim.ChipsFitted();
        auto& Prep=H.Prep[D];
        auto& Pads=H.PlacedPads[D];
        auto& Screws=H.ScrewCount[D];
        auto& Corners=H.ScrewOrder[D];
        const bool Connected=H.bRigConnected || H.bRiserSeated;
        if(Sim.IsRunning() || H.ReflowDesign!=INDEX_NONE || Now<NextStroke) return false;
        const bool Sound=!H.bMuted;
        switch(Tool)
        {
        case Op::Stencil:
            if(!H.NeedsStencil()) return false;
            H.bStenciled[D]=true;
            break;
        case Op::Part:
            if(Detail!=Stage || H.NeedsStencil() || H.PreparingBoard() || Sim.Assembled() ||
               !Sim.FitNext(Revision)) return false;
            if(Sound) Vectra::PlayAssembly(H.GetWorld(),Stage+1,false);
            break;
        case Op::Heat:
            if(Stage!=2 || Prep!=0 || Chips!=Sim.ChipsRequired()) return false;
            H.ReflowDesign=D;
            H.ReflowUntil=Sim.ElapsedSeconds()+3.2;
            if(Sound) Vectra::PlayReflow(H.GetWorld(),H.LabCenter,H.Home.Contacts);
            break;
        case Op::Pad:
            if(Stage!=2 || Prep!=1 || !Pads.Place(Detail,Chips)) return false;
            if(Pads.Count()==Chips) Prep=2;
            if(Sound) Vectra::PlayThermalPrep(H.GetWorld(),false,1,H.bReducedMotion);
            break;
        case Op::Paste:
            if(Stage!=2 || Prep!=2 || Pads.Count()!=Chips) return false;
            Prep=3;
            if(Sound) Vectra::PlayThermalPrep(H.GetWorld(),true,1,H.bReducedMotion);
            break;
        case Op::Screw:
        {
            if(!Sim.Assembled() || Connected || Screws>=4 || Detail>=4) return false;
            int Slot=Screws;
            while(Slot<4 && ((Corners>>(2*Slot))&3)!=Detail) ++Slot;
            if(Slot>=4) return false;
            const int Delta=Detail^((Corners>>(2*Screws))&3);
            Corners=uint8(Corners^(Delta<<(2*Slot))^(Delta<<(2*Screws)));
            ++Screws;
            if(Sound) Vectra::PlayRatchet(H.GetWorld(),Screws,.0f,false,&H.Home.Contacts);
            break;
        }
        case Op::Lead:
            if(Detail!=uint8(H.bRiserSeated) || !H.SeatRigLead()) return false;
            NextStroke=Now+.24;
            break;
        case Op::Test:
            if(!H.IsSecured() || !H.bRigConnected || H.bRiserSeated || !Sim.StartBenchmark(Revision)) return false;
            H.PlotIndex=0;
            break;
        case Op::Pin:
            if(!H.IsSecured() || !Sim.Mount(Revision)) return false;
            break;
        case Op::Select:
            if(Detail>=Sim.FamilySize() || !Sim.Select(Detail,Revision)) return false;
            H.bRigConnected=H.bRiserSeated=false;
            break;
        case Op::Undo:
            if(Connected) H.bRigConnected=H.bRiserSeated=false;
            else if(Screws)
            {
                if(Sound) Vectra::PlayRatchet(H.GetWorld(),Screws,0.f,true,&H.Home.Contacts);
                --Screws;
            }
            else if(Stage==2 && Prep)
            {
                if(Prep<=2 && Pads.Order) {Pads.Lift();Prep=1;}
                else --Prep;
            }
            else
            {
                if(!Sim.UndoFit(Revision)) return false;
                if(Stage<=3) Pads={};
                if(Stage==3) Prep=1;
                if(Stage<=2) Prep=0;
                if(Stage==1 && !Chips) H.bStenciled[D]=false;
            }
            break;
        default:return false;
        }
        GestureUntil=Now+.6;
        H.RefreshParts(false);
        H.UpdateHarness();
        H.SyncWorkshop();
        H.SaveProgress(true);
        UE_LOG(LogTemp,Display,TEXT("VISIT_TOOL tool=%d detail=%d stage=%d chips=%d pads=%d screws=%d"),
            int(Tool),int(Detail),Sim.Fitted(),Sim.ChipsFitted(),Pads.Count(),int(Screws));
        return true;
    }
    void EndMat()
    {
        AwaitStand=false;
        H.bExploded=false;
        H.bBenchGuide=false;
        H.Turn=H.Tilt=H.Gap=0.f;
        H.ShowBenchTool(0,{});
        if(H.View!=AVectraLab::EView::Walk) H.SetView(AVectraLab::EView::Walk);
        H.Walker->VisitIntent=FVector2D::ZeroVector;
    }
    void BeginMat()
    {
        H.Walker->VisitIntent=FVector2D::ZeroVector;
        Steering=FVector::ZeroVector;
        H.bExploded=false;
        H.Turn=H.Tilt=H.Gap=0.f;
        H.SetView(AVectraLab::EView::Lab);
        if(Sim.IsRunning()) H.ViewTest();
    }
    void Submit(Op Tool,int32 Detail)
    {
        if(Tool==Op::Stand) AwaitStand=true;
        if(!Live || !BenchLease || Pending!=Idle) return;
        PendingOp=Tool;
        PendingDetail=uint8(Detail);
        Command(ToolAction);
    }

    void ReadMat(const Vectra::FCompanySave& View,bool Leased,uint16 Heat,uint32 Ack)
    {
        const bool Was=BenchLease;
        const bool Finishing=Pending==ToolAction && Ack==Sequence;
        const auto D=Sim.GetOrder().Lab.Selection();
        const int32 Previous=H.ScrewCount[D];
        const bool NewHeat=Heat && H.ReflowDesign==INDEX_NONE;
        H.ReflowDesign=Heat ? D : INDEX_NONE;
        H.ReflowUntil=Heat ? Sim.ElapsedSeconds()+.001*Heat : -1.;
        for(int J=0;J<Vectra::BoardCount;++J)
        {
            H.ScrewCount[J]=(View.Fasteners>>(3*J))&7;
            // The chosen loose corner is still in flight until UpdateDriver
            // sends it. An intervening view only knows the last fixed prefix.
            if(J!=D || H.DriverStart<0. || !Leased || !Was)
                H.ScrewOrder[J]=View.Work.Corners[J];
            H.Prep[J]=View.State.Stages[J]>=3 ? 3 : (View.Fasteners>>(9+2*J))&3;
            H.PlacedPads[J]=View.Work.Pads[J];
            H.bStenciled[J]=View.State.Stages[J]>0 || (View.Work.Stencils&(1u<<J))!=0;
        }
        BenchLease=Leased;
        if(!Leased)
        {
            if(Was) EndMat();
            return;
        }
        if(!Was) BeginMat();
        if(NewHeat && !H.bMuted) Vectra::PlayReflow(H.GetWorld(),H.LabCenter,H.Home.Contacts);
        if(H.IsSecured() && H.bDriverPicked)
        {
            H.bDriverPicked=false;
            Vectra::SetDriverAtRest(H.Office,true);
        }
        if(Finishing)
        {
            if(PendingOp==Op::Test && Sim.IsRunning()) {H.PlotIndex=0; H.ViewTest();}
            if(PendingOp==Op::Lead && (H.bRigConnected || H.bRiserSeated))
            {
                H.ConnectAt=H.bReducedMotion ? -10. : H.GetWorld()->GetTimeSeconds();
                H.Turn=H.Tilt=H.Gap=0.f;
                if(!H.bMuted) Vectra::PlayAssembly(H.GetWorld(),5,false,H.bReducedMotion ? 0.f : .24f);
            }
            if(PendingOp==Op::Undo || PendingOp==Op::Select)
            {
                H.bExploded=H.bDriverPicked=false;
                H.Gap=0.f;
                H.FitAt=-10.;
                Vectra::SetDriverAtRest(H.Office,true);
            }
            if(PendingOp==Op::Screw && Previous<H.ScrewCount[D] && Testing)
                UE_LOG(LogTemp,Display,TEXT("VISIT_SCREW_ACK %d"),int(H.ScrewCount[D]));
        }
    }

    bool Init()
    {
        const TCHAR* Args=FCommandLine::Get();
        Testing=FParse::Param(Args,TEXT("VectraVisitTest"));
        BenchTest=Testing && FParse::Param(Args,TEXT("VisitBench"));
        Repeat=Testing && FParse::Param(Args,TEXT("VisitRepeat"));
        Watch=Testing && FParse::Param(Args,TEXT("VisitWatch"));
        Reload=Testing && FParse::Param(Args,TEXT("VisitReload"));
        Host=FParse::Param(Args,TEXT("VisitHost"));
        int32 Choice=Host ? 0 : 1;
        FParse::Value(Args,TEXT("FounderLook="),Choice);
        LocalStyle=uint8(FMath::Clamp(Choice,0,3));
        OtherStyle=Host ? 1 : 0;
        Start=Last=Now=FPlatformTime::Seconds();
        if(Testing && !FParse::Param(Args,TEXT("VisitIsolated"))) return false;
        if(Reload) return true;
        int Port=0;
        if(!ReadLink() || !FParse::Value(Args,TEXT("VisitPort="),Port) || Port<1024 || Port>65535 ||
           !Invites.Load(Host)) return false;
        auto* Sub=ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
        if(!Sub) return false;
        Socket=Sub->CreateSocket(NAME_DGram,TEXT("Silicon Envy local visit"),FNetworkProtocolTypes::IPv4);
        auto Local=Sub->CreateInternetAddr();
        Local->SetIp(BindIP);
        Local->SetPort(Host ? Port : 0);
        if(!Socket || !Socket->SetNonBlocking(true) || !Socket->Bind(*Local)) return false;
        Peer=Sub->CreateInternetAddr();
        Peer->SetIp(PeerIP);
        Peer->SetPort(Port);
        if(!Host)
        {
            Seat=FGuid::NewGuid();
            H.Walker->bVisitControlled=true;
            H.Walker->SetWalking(false);
            H.Mode->bCompanyPaused=true;
        }
        UE_LOG(LogTemp,Display,TEXT("VISIT_BOUND host=%d"),int(Host));
        return true;
    }

    static bool Holding(const Vectra::FCompanySimulation& S)
    {
        return S.Kit()==Kit::Carried || S.Dispatch()==Ship::Carrying ||
               S.Dispatch()==Ship::LabelInHand || S.Dispatch()==Ship::Labelled;
    }

    // The same fixture resolver drives the guest prompt and the host check.
    // All positions are apartment-local, including rearranged workstations.
    FVector Target(Action A) const
    {
        switch(A)
        {
        case Take: return H.Stock->GetActorLocation()-H.Office->GetActorLocation();
        case Fan: return H.Home.DeskPose().TransformPosition({20.,-71.,94.});
        case Television: return H.Home.TVLocation();
        case Lamp: return H.Home.WorkLamp();
        case PutBack: case WorkMat: case Place: case Lift: case Chip: case Connect: case RunTest: return H.LabCenter-H.Office->GetActorLocation();
        case Peel: return H.Home.DeskPose().TransformPosition({H.Home.Seats.PrinterX,H.Home.Seats.PrinterY,83.});
        case Box: case Seal: case Carry: return H.Home.DeskPose().TransformPosition({9.,53.,80.});
        default: return H.Parcel->GetActorLocation()-H.Office->GetActorLocation();
        }
    }
    bool TuningOK() const
    {
        return Sim.JobIndex()<1 ||
            Vectra::ReadBenchmarkTuned(Sim.BoardAt(Sim.GetOrder().Lab.Selection()),1.f,H.ActiveTuning).PassedSpec;
    }
    Action Next(bool GuestOwns) const
    {
        if(Holding(Sim) && !GuestOwns) return Idle;
        if(Sim.Kit()==Kit::Delivered) return H.bCartonOpen ? Unpack : Open;
        if(Sim.Kit()==Kit::Stored && !H.WaitingEquipment.Mask) return Take;
        if(Sim.Kit()==Kit::Carried) return Place;
        switch(Sim.Dispatch())
        {
        case Ship::Bench:
            if(AtMat() && (!Sim.MeetsSpec() || !TuningOK() || !H.IsSecured() || Sim.IsRunning())) return WorkMat;
            if(Sim.Kit()==Kit::AtBench && !Sim.IsRunning() && Sim.Fitted()==1 &&
                Sim.ChipsFitted()<Sim.ChipsRequired()) return Chip;
            if(Sim.Kit()!=Kit::AtBench || !Sim.Assembled() || !H.IsSecured() || Sim.IsRunning()) return Idle;
            if(Sim.MeetsSpec() && TuningOK()) return Lift;
            return H.bRigConnected ? RunTest : Connect;
        case Ship::Carrying:return Box;
        case Ship::Printed:return H.PrintProgress()>=1.f ? Peel : Idle;
        case Ship::LabelInHand:return Seal;
        case Ship::Sealed:return Carry;
        case Ship::Labelled:return Stage;
        default:return Idle;
        }
    }
    bool Reach(Action A,FVector Eye,FVector Aim) const
    {
        const FVector Point=Target(A);
        const FVector D=Point-Eye;
        return !Eye.ContainsNaN() && !Aim.ContainsNaN() && Aim.IsNormalized() &&
            Eye.Z>=150. && Eye.Z<=180. && Eye.X>=-490. && Eye.X<=7. && Eye.Y>=-220. && Eye.Y<=700. &&
            (Point.Y>220. ? Eye.Y>232. : Eye.Y<220.) && D.Size2D()<210. &&
            FVector::DotProduct(D.GetSafeNormal(),Aim)>.88;
    }
    Action Focus(bool GuestOwns,const FVector& Eye,const FVector& Aim) const
    {
        if(GuestOwns && Sim.Dispatch()==Ship::Carrying && Reach(PutBack,Eye,Aim)) return PutBack;
        if(!Holding(Sim))
            for(Action Room:{Fan,Television})
                if(Reach(Room,Eye,Aim) && FVector::DotProduct((Target(Room)-Eye).GetSafeNormal(),Aim)>.96)
                    return Room;
        if(!Holding(Sim) && H.Home.bHasBench && Reach(Lamp,Eye,Aim))
        {
            const FVector D=Target(Lamp)-Eye;
            if(FVector::DotProduct(D.GetSafeNormal(),Aim)>.96) return Lamp;
        }
        return Next(GuestOwns);
    }
    bool Busy() const
    {
        return H.bTitle || H.bSettings || H.bSaveFailed || H.Home.Decorating() ||
            H.bOnSofa || H.View==AVectraLab::EView::Lab || H.View==AVectraLab::EView::Test ||
            H.Kitchen.Carrying() || H.Neighborhood.Carrying() || H.WaitingEquipment.Held ||
            H.Court.Held() || H.SpinPlace==1 || H.BreakStarted>=0.;
    }
    bool Blocked(Action A) const
    {
        if(A!=Lamp && A!=Fan && A!=Television) return Busy();
        return H.bTitle || H.bSettings || H.bSaveFailed || H.Home.Decorating() ||
            (A==Television && H.bOnSofa);
    }
    bool RecentSwitch(Action A,const FVector& Eye,const FVector& Aim) const
    {
        if(Holding(Sim) || (A!=Fan && A!=Lamp && A!=Television)) return false;
        for(const auto& Sample:SeenPoses)
            if(Now-Sample.Time<=.20 && (Sample.Eye-Eye).SizeSquared()<=35.*35. &&
               Focus(false,Sample.Eye,Aim)==A) return true;
        return false;
    }
    void ReleaseBench()
    {
        if(!BenchLease) return;
        BenchLease=false;
        ++Epoch;
        UE_LOG(LogTemp,Display,TEXT("VISIT_BENCH_RELEASE chips=%d"),Sim.ChipsFitted());
    }
    bool Apply(Action A,const FVector& Eye,const FVector& Aim)
    {
        const auto Targeted=Focus(Owns,Eye,Aim);
        if(BenchLease || Blocked(A) || !Reach(A,Eye,Aim) ||
            (A!=Targeted && !(A==WorkMat && Targeted==Lift) && !RecentSwitch(A,Eye,Aim))) return false;
        unsigned R=Sim.Revision();
        switch(A)
        {
        case Open:H.bCartonOpen=true;break;
        case Unpack:
            if(H.GetWorld()->GetTimeSeconds()-H.UnpackAt<.55 || !Sim.UnpackOne(R)) return false;
            H.UnpackAt=H.GetWorld()->GetTimeSeconds();break;
        case Take:if(H.bCartonOpen || !Sim.TakeKit(R)) return false;break;
        case Place:if(!Sim.SetDown(R)) return false; H.RefreshParts(false); break;
        case WorkMat:
            if(!AtMat() || H.DriverStart>=0.) return false;
            H.bExploded=false;
            H.Gap=H.Tilt=H.Turn=0.f;
            BenchLease=true;
            NextStroke=0.;
            UE_LOG(LogTemp,Display,TEXT("VISIT_MAT_ACQUIRED chips=%d"),Sim.ChipsFitted());
            break;
        case Chip:
            if(!H.bStenciled[Sim.GetOrder().Lab.Selection()] || H.WaitingEquipment.Mask ||
               !Sim.FitNext(R)) return false;
            H.RefreshParts(false);

            UE_LOG(LogTemp,Display,TEXT("VISIT_CHIP chips=%d lease=%d"),Sim.ChipsFitted(),int(BenchLease));
            break;
        case Connect:
            if(Now<NextCable || !H.SeatRigLead()) return false;
            NextCable=Now+.38;
            break;
        case RunTest:
            if(Now<NextCable || !H.bRigConnected || H.bRiserSeated || H.bExploded ||
                !Sim.StartBenchmark(R)) return false;
            H.PlotIndex=0;
            break;
        case Television:
        case Fan:
        case Lamp:
            if(Now<NextRoomUse) return false;
            NextRoomUse=Now+.32;
            if(A==Television) H.Home.NextChannel();
            else if(A==Fan) H.bHarborOn=!H.bHarborOn;
            else H.Home.ToggleWorkLamp();
            PriorBits=H.Home.Pack();
            break;
        case Lift:if(!Sim.LiftCard(R)) return false;break;
        case PutBack:if(!Sim.ReturnCard(R)) return false;break;
        case Box:if(!Sim.PackCard(R)) return false;break;
        case Peel:if(!Sim.TakeLabel(R)) return false;break;
        case Seal:if(!Sim.ApplyLabel(R)) return false;break;
        case Carry:if(!Sim.TakeParcel(R)) return false;break;
        case Stage:if(!Sim.StageBox(R)) return false;break;
        default:return false;
        }
        GestureUntil=Now+.65;
        Owns=Holding(Sim);
        H.bRemoteHands=Owns;
        H.SyncWorkshop();
        H.SaveProgress(true);
        ++Steps;
        UE_LOG(LogTemp,Display,TEXT("VISIT_COMMIT action=%d step=%d cash=%d"),int(A),Steps,Sim.Cash());
        return true;
    }
    void Disconnect()
    {
        if(!Live) return;
        Founder.Clear();
        OtherLook=FRotator::ZeroRotator;
        GestureUntil=0.;
        Live=false;
        Invites.Release();
        if(!Host)
        {
            H.Walker->SetVisitOffset(FVector::ZeroVector);
            if(BenchLease) {BenchLease=false;EndMat();}
            H.Walker->SetWalking(false);
            H.Mode->bCompanyPaused=true;
            H.bRemoteHands=Owns=false;
            Pending=Idle;
            UE_LOG(LogTemp,Display,TEXT("VISIT_DISCONNECTED closed=%d"),int(Ended));
        }
        if(Host)
        {
            ++Leaves;
            ReleaseBench();
            // The item remains in its one existing simulation state. The local
            // player takes its controls even after an ungraceful process loss.
            H.bRemoteHands=Owns=false;
            H.SyncWorkshop();
            UE_LOG(LogTemp,Display,TEXT("VISIT_RELEASE held=%d"),int(Holding(Sim)));
        }
    }
    // Keep collision and actions on the authoritative pawn. Interpolate only
    // the camera between received positions, dropping the offset at stations.
    FVector CameraLag=FVector::ZeroVector;
    double LastViewAt=0.;
    int BlendedFrames=0;
    void FollowGuest()
    {
        const double Dt=Now-LastViewAt;
        LastViewAt=Now;
        if(BenchLease || H.bReducedMotion || Dt<=0. || Dt>.15) CameraLag=FVector::ZeroVector;
        else CameraLag*=FMath::Exp(-Dt*32.);
        if(CameraLag.SizeSquared()<.0025) CameraLag=FVector::ZeroVector;
        if(Testing && CameraLag.SizeSquared()>.01 && ++BlendedFrames==12)
            UE_LOG(LogTemp,Display,TEXT("VISIT_CAMERA_PASS"));
        H.Walker->SetVisitOffset(CameraLag);
    }
    void Travel(const FVector& Intent)
    {
        if(BenchLease) return;
        const auto& P=*H.Walker;
        WorkshopMovement::FTravel Path{Partner.X,Partner.Y};
        const FVector D=Intent*(330.*FMath::Clamp(Now-Last,0.,.12));
        Path.Move(D.X,D.Y,P.bBalconyAccess,P.bCourtAccess,false,P.ChairState,
                  P.bHasBench,P.BenchShift.X,P.BenchShift.Y,P.DeskX,P.BenchYaw,&P.Seats,P.MoveInBits);
        Partner=FVector(Path.X,Path.Y,165.-Path.Drop());
        if(!D.IsNearlyZero()) ++WalkFrames;
    }
    void Send(bool Closing=false)
    {
        TArray<uint8> Bytes;
        FMemoryWriter W(Bytes);
        const auto Keys=H.Walker->VisitIntent;
        FVector Eye=Host ? H.Walker->EyeLocation()-H.Office->GetActorLocation() :
            (Testing ? Steering : FVector(Keys.X,Keys.Y,0.));
        ++Serial;
        uint32 Tag=Protocol+uint32(Host);
        W<<Tag<<Seat<<Serial<<Eye;
        if(Closing)
        {
            uint8 Flags=8;
            W<<Accepted<<Epoch<<Flags;
        }
        else if(Host)
        {
            TArray<uint8> Snapshot;
            if(!LiveView(H.CaptureCompany(),Snapshot))
            {
                if(Testing) Finish(false,TEXT("live view cannot fit"));
                return;
            }
            const bool RoomBlocked=H.bTitle || H.bSettings || H.bSaveFailed || H.Home.Decorating();
            uint8 Flags=uint8(Owns) | (Busy() ? 2 : 0) | (H.PrintProgress()<1.f ? 4 : 0) |
                (RoomBlocked ? 16 : 0) | (H.bOnSofa ? 32 : 0) | (H.Court.GateOpen() ? 64 : 0);
            uint8 Channel=uint8(H.Home.TVChannel());
            if(W.IsError()) return;
            uint16 Length=uint16(Snapshot.Num());
            FVector Facing=H.PlayerOwner->GetControlRotation().Vector();
            uint8 Activity=uint8(H.View==AVectraLab::EView::Lab || H.View==AVectraLab::EView::Test);
            uint8 Mat=BenchLease ? 1 : 0;
            uint16 Heat=H.ReflowDesign==Sim.GetOrder().Lab.Selection() ?
                uint16(FMath::Clamp(FMath::CeilToInt((H.ReflowUntil-Sim.ElapsedSeconds())*1000.),1,3200)) : 0;
            W<<Accepted<<Epoch<<Flags<<Partner<<Channel<<LocalStyle<<Facing<<Activity<<Mat<<Heat<<Length;
            const int Parts=(Length+PartBytes-1)/PartBytes;
            // Each chunk is authenticated separately. Leave room for IP and
            // tunnel overhead. No retransmission of stale company state.
            int32 DuplicateSize=0;
            const bool Exercise=Testing && !DropSample && Parts>1;
            for(int I=0;I<Parts;++I)
            {
                const int Index=Testing ? Parts-1-I : I;
                if(Exercise && Index==0) continue;
                TArray<uint8> Packet=Bytes;
                Packet.Add(uint8(Index));
                Packet.Append(Snapshot.GetData()+Index*PartBytes,FMath::Min(PartBytes,int(Length)-Index*PartBytes));
                Transmit(Packet,Invites.Active,*Peer);
                if(Exercise && I==0)
                    Socket->SendTo(Packet.GetData(),Packet.Num(),DuplicateSize,*Peer);
            }
            if(Exercise)
            {
                UE_LOG(LogTemp,Display,TEXT("VISIT_FRAGMENT_TEST parts=%d"),Parts);
                DropSample=true;
            }
            SendAt=Now+.04;
            return;
        }
        else if(!Live)
        {
            W<<Sequence<<PendingEpoch<<Decision<<Challenge<<LocalStyle;
        }
        else
        {
            uint8 A=Pending;
            FVector Aim=H.PlayerOwner->GetControlRotation().Vector();
            W<<Sequence<<PendingEpoch<<A<<Aim;
            if(Pending==ToolAction)
            {
                uint8 Tool=uint8(PendingOp);
                W<<Tool<<PendingDetail;
            }
        }
        if(!W.IsError()) Transmit(Bytes,Invites.Active,*Peer);
        SendAt=Now+(Live ? .03 : .25);
    }
    void Transmit(TArray<uint8>& Bytes,int Index,const FInternetAddr& To)
    {
        int32 Sent=0;
        uint8 Mac[FVisitInvites::Digest];
        if(!Invites.Sign(Index,Bytes.GetData(),Bytes.Num(),Mac)) return;
        Bytes.Append(Mac,FVisitInvites::Digest);
        Socket->SendTo(Bytes.GetData(),Bytes.Num(),Sent,To);
    }
    // Until accepted, send only a company name, deadline and challenge.
    void Reply(int Index,FGuid Visitor,const FInternetAddr& To,uint8 Kind)
    {
        TArray<uint8> Data;
        FMemoryWriter Out(Data);
        uint32 Tag=Protocol+1, Zero=0;
        FVector Origin=FVector::ZeroVector;
        ++Serial;
        Out<<Tag<<Visitor<<Serial<<Origin<<Zero<<Zero<<Kind;
        if(Kind==Offer)
        {
            auto& Nonce=Invites.Challenges[Index];
            if(!Nonce.IsValid()) Nonce=FGuid::NewGuid();
            uint16 Seconds=uint16(FMath::Clamp(FMath::CeilToInt(Invites.Expires-Now),1,180));
            auto Brand=Sim.Brand();
            Out<<Nonce<<Seconds;
            Out.Serialize(Brand.Company,sizeof(Brand.Company));
        }
        if(!Out.IsError()) Transmit(Data,Index,To);
    }
    void Receive()
    {
        auto From=ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->CreateInternetAddr();
        for(int I=0;I<32;++I)
        {
            uint32 Size=0;
            if(!Socket->HasPendingData(Size)) break;
            TArray<uint8> Bytes;
            // FIONREAD on Windows may report the whole queued burst. Bound
            // the datagram that RecvFrom returned, not the pending byte count.
            Bytes.SetNumUninitialized(1201);
            int32 N=0;
            if(!Socket->RecvFrom(Bytes.GetData(),Bytes.Num(),N,*From)) break;
            uint32 Address=0;
            From->GetIp(Address);
            const bool AllowedIP=PeerIP ? (Address==PeerIP) :
                (Host && PrivateLink && !Live && (Address & 0xffc00000u)==0x64400000u && Address!=BindIP);
            if(!AllowedIP || N>1200 || N<64) continue;
            const int KeyIndex=Invites.Verify(Bytes.GetData(),N,Now);
            if(KeyIndex==INDEX_NONE) continue;
            N-=FVisitInvites::Digest;
            Bytes.SetNum(N);
            FMemoryReader R(Bytes);
            uint32 Tag,Frame;
            FGuid Who;
            FVector Eye;
            R<<Tag<<Who<<Frame<<Eye;
            if(R.IsError() || Tag!=Protocol+uint32(!Host) || !Frame || !Who.IsValid() || Eye.ContainsNaN()) continue;
            if((Live || !Host) && (Seat!=Who || Peer->GetPort()!=From->GetPort() || Frame<=Seen)) continue;
            if(Host)
            {
                uint32 Id,Base;
                uint8 A;
                R<<Id<<Base<<A;
                if(R.IsError()) continue;
                if(!Live)
                {
                    FGuid Proof;
                    uint8 Choice=255;
                    R<<Proof<<Choice;
                    if(Choice>=4) continue;
                    if(R.IsError() || R.Tell()!=N || Id || Base || Seat==Who || H.ActiveSlot<0 || H.bTitle) continue;
                    if(A==Ask) {Reply(KeyIndex,Who,*From,Offer); continue;}
                    if(!Proof.IsValid() || Proof!=Invites.Challenges[KeyIndex]) continue;
                    if(A==Decline)
                    {
                        Reply(KeyIndex,Who,*From,Declined);
                        Invites.Keys[KeyIndex].Empty();
                        UE_LOG(LogTemp,Display,TEXT("VISIT_INVITE_DECLINED"));
                        continue;
                    }
                    if(A!=Accept) continue;
                    OtherStyle=Choice;
                    Invites.Active=KeyIndex;
                    DropSample=false;
                    for(auto& Sample:SeenPoses) Sample=FSeenPose{};
                    Partner=AWorkshopPawn::SpawnOffset()+FVector(0,0,75);
                    if(!PeerIP) PeerIP=Address;
                    Peer->SetIp(Address);
                    Peer->SetPort(From->GetPort());
                    Seat=Who;
                    Seen=Frame;
                    Last=Now;
                    Accepted=0;
                    Live=true;
                    ++Joins;
                    ++Epoch;
                    UE_LOG(LogTemp,Display,TEXT("VISIT_JOIN %d"),Joins);
                    continue;
                }
                FVector Aim;
                R<<Aim;
                uint8 Tool=0,Detail=0;
                if(A==ToolAction) R<<Tool<<Detail;
                if(Tool>=uint8(Op::Count)) continue;
                if(R.IsError() || R.Tell()!=N || A>=Count || Aim.ContainsNaN()) continue;
                if(Eye.Z!=0. || Eye.SizeSquared()>1.000001 || !Aim.IsNormalized())
                {
                    if(Testing && !Probed)
                    {
                        Probed=true;
                        UE_LOG(LogTemp,Display,TEXT("VISIT_BAD_INTENT_REJECTED"));
                    }
                    continue;
                }
                if(A==Leave) {Disconnect();continue;}
                OtherLook=Aim.Rotation();
                SeenPoses[SeenPoseIndex]={Partner,Now};
                SeenPoseIndex=(SeenPoseIndex+1)%UE_ARRAY_COUNT(SeenPoses);
                Travel(Eye); // only the host can turn a direction into a position
                if(A!=Idle && Id==Accepted+1)
                {
                    Accepted=Id;
                    const bool Stand=A==ToolAction && Tool==uint8(Op::Stand);
                    if((Base==Epoch || Stand) && (A==ToolAction ? Work(Op(Tool),Detail) : Apply(Action(A),Partner,Aim)))
                    {
                        ++Epoch;
                        PriorRevision=Sim.Revision();
                        priorOpen=H.bCartonOpen;
                    }
                    else {++Denied;UE_LOG(LogTemp,Display,TEXT("VISIT_DENIED action=%d"),int(A));}
                }
                else if(A!=Idle && Id<=Accepted) ++Duplicates;
            }
            else
            {
                uint32 Ack,Rev;
                uint8 Flags;
                R<<Ack<<Rev<<Flags;
                if(R.IsError()) continue;
                if(Flags==Offer && !Entered && Decision==Ask)
                {
                    Vectra::FProductIdentity Brand;
                    uint16 Seconds=0;
                    FGuid Nonce;
                    R<<Nonce<<Seconds;
                    R.Serialize(Brand.Company,sizeof(Brand.Company));
                    if(R.IsError() || R.Tell()!=N || !Nonce.IsValid() || Seconds<1 || Seconds>180 ||
                       !Brand.Valid()) continue;
                    if(!Challenge.IsValid())
                    {
                        DecisionAt=Now+.45;
                        UE_LOG(LogTemp,Display,TEXT("VISIT_OFFER"));
                    }
                    Challenge=Nonce;
                    CompanyName=UTF8_TO_TCHAR(Brand.Company);
                    OfferDeadline=Now+Seconds;
                    Seen=Frame;
                    Last=Now;
                    continue;
                }
                if(Flags==Declined && !Entered && Decision==Decline && R.Tell()==N)
                {
                    DeclineConfirmed=true;
                    return;
                }
                if(Decision!=Accept) continue;
                if(Flags==8 && R.Tell()==N && Live)
                {
                    Ended=true;
                    Disconnect();
                    return;
                }
                FVector Location;
                uint8 Channel=0;
                uint8 Choice=255,Activity=0;
                FVector Facing;
                uint8 Mat=0;
                uint16 Heat=0;
                R<<Location<<Channel<<Choice<<Facing<<Activity<<Mat<<Heat;
                if(Mat>1 || Heat>3200) continue;
                if(R.IsError() || Choice>=4 || Activity>1 || Facing.ContainsNaN() || !Facing.IsNormalized()) continue;
                if(R.IsError() || Channel>8 || Location.ContainsNaN() || (Flags & ~119u)!=0) continue;
                uint16 Length=0;
                uint8 Index=0;
                R<<Length<<Index;
                if(R.IsError() || !Length || Length>ViewBytes || Ack>Sequence) continue;
                const int Parts=(Length+PartBytes-1)/PartBytes;
                const int Offset=Index*PartBytes;
                if(Index>=Parts || N-R.Tell()!=FMath::Min(PartBytes,int(Length)-Offset)) continue;
                FPartial& ViewParts=Views[Frame%4];
                if(ViewParts.Frame>Frame) continue;
                if(ViewParts.Frame!=Frame)
                {
                    ViewParts.Frame=Frame;
                    ViewParts.Mask=0;
                    ViewParts.Data.SetNumUninitialized(Length);
                }
                if(ViewParts.Data.Num()!=Length || (ViewParts.Mask & (1u<<Index))) continue;
                FMemory::Memcpy(ViewParts.Data.GetData()+Offset,Bytes.GetData()+R.Tell(),N-R.Tell());
                ViewParts.Mask|=uint8(1u<<Index);
                if(ViewParts.Mask!=((1u<<Parts)-1)) continue;
                const TArray<uint8>& Payload=ViewParts.Data;
                Vectra::FCompanySave View;
                if(!Vectra::DecodeVisit(Payload,View)) continue;
                if(!Entered)
                {
                    H.EnterCompany(View,false,true);
                    if(H.ActiveSlot!=INDEX_NONE) return;
                    Entered=true;
                    H.Walker->SetWalking(true);
                    H.Mode->bCompanyPaused=true;
                    UE_LOG(LogTemp,Display,TEXT("VISIT_READY job=%d cash=%d"),Sim.JobIndex(),Sim.Cash());
                }
                else if(!Sim.Restore(View.State)) continue;
                const FVector TargetBody=H.Office->GetActorLocation()+Location-FVector(0,0,75);
                const FVector TravelDelta=H.Walker->GetActorLocation()-TargetBody;
                CameraLag=Live && !Mat && !BenchLease && TravelDelta.SizeSquared()<120.*120. ?
                    (CameraLag+TravelDelta).GetClampedToMaxSize(36.) : FVector::ZeroVector;
                H.Walker->SetActorLocation(TargetBody);
                Partner=Eye;
                OtherStyle=Choice;
                OtherLook=Facing.Rotation();
                if(Activity) GestureUntil=Now+.22;
                H.Home.FollowRoom(View.HomeBits,Channel);
                H.bHarborOn=View.Work.FanOn!=0;
                H.bRiserSeated=View.Work.Riser!=0;
                if(View.Work.Positioned)
                {
                    const FVector Rug(View.Work.RugX,View.Work.RugY,View.Work.RugYaw);
                    if(!Rug.Equals(H.FreeRug,.001)) {H.FreeRug=Rug; H.ApplyRug(Rug);}
                }
                // Reconcile moved fixtures without moving the visitor's camera.
                if(H.Home.Seats!=View.Work.Seats || H.Home.Layout()!=View.Work.Layout ||
                   H.Home.bBayInset!=(View.Work.Bay!=0) || H.Home.bFreeBay!=(View.Work.HasBayPose!=0) ||
                   (View.Work.HasBayPose && H.Home.SavedBay!=FVector(View.Work.BayX,View.Work.BayY,View.Work.BayAngle)))
                {
                    H.Home.Seats=View.Work.Seats;
                    H.Home.bBayInset=View.Work.Bay!=0;
                    H.Home.bFreeBay=View.Work.HasBayPose!=0;
                    H.Home.SavedBay={View.Work.BayX,View.Work.BayY,View.Work.BayAngle};
                    H.Home.RestoreLayout(View.Work.Layout);
                }
                H.bCartonOpen=View.bCartonOpen;
                H.bRigConnected=View.bRigConnected;
                H.WaitingEquipment=View.Work.Delivery;
                if(H.MoveInBits!=View.Work.MoveInBits)
                {
                    H.MoveInBits=View.Work.MoveInBits;
                    H.Home.SetMoveIn(H.MoveInBits);
                    H.MoveInProps.Sync(H.MoveInBits);
                    H.Walker->MoveInBits=H.MoveInBits;
                }
                H.ActiveTuning=View.Work.ActiveTuning;
                H.LastPassingTuning=View.Work.LastPassingTuning;
                H.HasLastPassing=View.Work.HasLastPassing!=0;
                H.PersonalRecords=View.Work.Records;
                H.BonusEarnedUSD=View.Work.BonusEarnedUSD;
                ReadMat(View,Mat!=0,Heat,Ack);
                H.bWindowOpen=View.bWindowOpen;
                H.bPatioOpen=View.bPatioOpen;
                H.Court.SetGate((Flags&64)!=0);
                H.InstrumentSetup=View.Work.Rail;
                Printing=(Flags&4)!=0 && Sim.Dispatch()==Ship::Printed;
                HostRoomBlocked=(Flags&16)!=0;
                HostOnSofa=(Flags&32)!=0;
                HostBusy=(Flags&2)!=0 || Printing;
                Owns=(Flags&1)!=0;
                H.bRemoteHands=Holding(Sim) && !Owns;
                Epoch=Rev;
                if(Ack==Sequence) Pending=Idle;
                if(LastView!=Rev)
                {
                    H.RefreshParts(false);
                    H.UpdateCard();
                    LastView=Rev;
                }
                Live=true;
            }
            Seen=Frame;
            Last=Now;
        }
    }

    void Command(Action A)
    {
        if(!Live || Pending!=Idle) return;
        Pending=A;
        PendingEpoch=Epoch;
        ++Sequence;
        Send();
        if(Testing && (A==Unpack || A==Chip || A==ToolAction)) Send(); // same sequence, distinct datagram
    }
    void Invitation()
    {
        using namespace VectraUI;
        const float Scale=FMath::Min(H.Canvas->SizeX/1600.f,H.Canvas->SizeY/900.f);
        FStudioUI UI(H.Canvas,(H.Canvas->SizeX-1600*Scale)*.5f,(H.Canvas->SizeY-900*Scale)*.5f,Scale);
        UI.Rect(430,287,740,326,StudioInk);
        UI.Rect(430,287,4,326,StudioLime);
        UI.Type(PrivateLink ? TEXT("PRIVATE WORKSHOP    /    TAILSCALE    /    2 SEATS") : TEXT("PRIVATE WORKSHOP    /    LOCAL HOST    /    2 SEATS"),468,330,17,StudioLime);
        UI.Type(CompanyName,468,385,38,StudioWhite,700,0.f,652);
        UI.Type(TEXT("Unpack, assemble, test and pack orders together."),468,444,19,StudioBody);
        UI.Type(TEXT("The host controls spending, shipping and saves."),468,476,19,StudioMuted);
        UI.Rect(468,513,664,1,StudioRule);
        UI.Type(TEXT("Enter   Join"),468,561,20,StudioLime);
        UI.Type(TEXT("Esc   Decline"),684,561,20,StudioWhite);
        UI.Type(FString::Printf(TEXT("%d s left"),int32(FMath::CeilToInt(OfferDeadline-Now))),1128,561,18,StudioMuted,500,1.f);
    }
    bool SawOffer=false;
    void AwaitInvite()
    {
        const bool Escape=H.PlayerOwner->WasInputKeyJustPressed(EKeys::Escape);
        if(DeclineConfirmed || (Decision==Decline && Now-DecisionAt>2.))
        {
            if(Testing) Finish(DeclineConfirmed && !Entered && H.ActiveSlot==INDEX_NONE,TEXT("DECLINE"));
            else FPlatformMisc::RequestExit(false);
            return;
        }
        if(Decision==Ask && Challenge.IsValid() && Now<OfferDeadline && Now-Last<3.)
        {
            Invitation();
            if(Testing && !SawOffer)
            {
                if(FParse::Param(FCommandLine::Get(),TEXT("VisitDecline")))
                    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Invite.png"),false,false);
                SawOffer=true;
            }
            const bool Auto=Testing && Now>=DecisionAt;
            const bool No=Escape || (Auto && FParse::Param(FCommandLine::Get(),TEXT("VisitDecline")));
            if(No || Auto || H.PlayerOwner->WasInputKeyJustPressed(EKeys::Enter))
            {
                Decision=No ? Decline : Accept;
                DecisionAt=Now;
                Send();
            }
        }
        else
        {
            if(Escape) {FPlatformMisc::RequestExit(false);return;}
            const bool Expired=Challenge.IsValid() && Now>=OfferDeadline;
            const bool Waiting=Decision==Ask ? Now-Start<=20. : Now-DecisionAt<=8.;
            Notice(Expired ? TEXT("Invitation expired   /   Esc to leave") :
                !Waiting || (Challenge.IsValid() && Now-Last>=3.) ? TEXT("Host unavailable   /   Esc to leave") :
                Decision==Decline ? TEXT("Declining invitation") : TEXT("Joining workshop   /   Esc to cancel"));
            if(Expired || !Waiting) return;
        }
        if(Now>=SendAt) Send();
    }
    void PresentCargo()
    {
        if(!H.Carry || !H.Walker) return;
        auto* Camera=H.Walker->FindComponentByClass<UCameraComponent>();
        if(!Camera) return;
        // Reuse the exact inventory actors. Never duplicate a saleable card.
        const bool Tray=Live && H.bRemoteHands && Sim.Kit()==Kit::Carried;
        if(!Tray && H.Carry->GetRootComponent()->GetAttachParent()!=Camera)
        {
            H.Carry->AttachToComponent(Camera,FAttachmentTransformRules::SnapToTargetNotIncludingScale);
            H.Carry->SetActorRelativeLocation(FVector(46,0,-18.7));
        }
        if(!H.bRemoteHands || !Live || !Founder.Visible || !Founder.Body.IsValid()) return;
        AActor* Item=nullptr;
        if(Tray) Item=H.Carry.Get();
        else if(Sim.Dispatch()==Ship::Carrying) Item=H.ReferenceRig.Get();
        else if(Sim.Dispatch()==Ship::LabelInHand) Item=H.Shipping.Label.Get();
        else if(Sim.Dispatch()==Ship::Labelled) Item=H.Shipping.Parcel.Get();
        if(!Item) return;
        if(Item->GetRootComponent()->GetAttachParent()) Item->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
        const auto Root=Founder.Body->GetActorTransform();
        Item->SetActorLocationAndRotation(Root.TransformPosition(FVector(36.,0.,Tray ? 106. : 107.)),
            Root.GetRotation()*FRotator(Tray ? 4. : 11.,0.,0.).Quaternion());
        Item->SetActorHiddenInGame(false);
    }
    void Reinvite()
    {
        TArray<uint8> Secret;
        Secret.SetNumUninitialized(32);
        if(RAND_bytes(Secret.GetData(),Secret.Num())!=1 || !Invites.Replace(Secret,Now)) return;
        const FString Code=TEXT("SE2132-")+FBase64::Encode(Secret,EBase64Mode::UrlSafe).Left(43);
        FPlatformApplicationMisc::ClipboardCopy(*Code);
        FString Confirm;
        FPlatformApplicationMisc::ClipboardPaste(Confirm);
        InviteCopied=Confirm==Code;
        InviteMessageUntil=Now+6.;
    }
    void DrawFounder()
    {
        if(!Live || VisualError || !H.Office || !H.Surface) return;
        if(Founder.Style!=OtherStyle && !Founder.Create(H.GetWorld(),H.Surface,OtherStyle))
        {
            VisualError=true;
            Founder.Clear();
            UE_LOG(LogTemp,Error,TEXT("Partner model unavailable"));
            return;
        }
        const FVector Ground=H.Office->GetActorLocation()+Partner-FVector(0,0,165);
        // Only the observer sees this stance. Partner remains the reported
        // eye position for all interaction, reach and lease checks.
        const FTransform MatFrame(H.Home.BayTurn(),H.LabCenter);
        Founder.Pose(Ground,OtherLook,H.Walker->EyeLocation(),H.GetWorld()->GetDeltaSeconds(),Now,
            Holding(Sim) && (Host ? Owns : !Owns),GestureUntil>Now || (Host && BenchLease),H.bReducedMotion,
            0,Host && BenchLease,MatFrame);
        if(Testing && Watch && Founder.Visible && !SawFounder && Now-Start>1.)
        {
            H.Walker->SetLook((Ground-H.Walker->EyeLocation()).Rotation().Yaw,-23.);
            if(!FramedAt) FramedAt=Now;
            if(Now-FramedAt<.72 || !Founder.Part[0]->WasRecentlyRendered(.16f)) return;
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Partner.png"),false,false);
            SawFounder=true;
            UE_LOG(LogTemp,Display,TEXT("VISIT_VISIBLE_PASS style=%d"),int(Founder.Style));
        }
    }
    FString PartnerStatus() const
    {
        if(Owns)
        {
            if(Sim.Kit()==Kit::Carried) return TEXT("Partner bringing the tray to the mat");
            if(Sim.Dispatch()==Ship::Carrying) return TEXT("Partner packing the tested card");
            if(Sim.Dispatch()==Ship::LabelInHand) return TEXT("Partner labelling the parcel");
            return TEXT("Partner taking the parcel to the door");
        }
        if(!BenchLease) return TEXT("Partner connected");
        if(Sim.IsRunning()) return TEXT("Partner running the benchmark");
        const int D=Sim.GetOrder().Lab.Selection();
        if(H.ReflowDesign==D) return TEXT("Partner reflowing the board");
        if(Sim.Fitted()==0) return H.bStenciled[D] ? TEXT("Partner seating the GPU") : TEXT("Partner preparing the PCB");
        if(Sim.Fitted()==1) return FString::Printf(TEXT("Partner fitting memory   /   %d of %d"),Sim.ChipsFitted(),Sim.ChipsRequired());
        if(Sim.Fitted()==2 && H.Prep[D]==1)
            return FString::Printf(TEXT("Partner placing pads   /   %d of %d"),H.PlacedPads[D].Count(),Sim.ChipsRequired());
        if(Sim.Fitted()==2 && H.Prep[D]==2) return TEXT("Partner applying thermal paste");
        if(!Sim.Assembled()) return TEXT("Partner assembling the card");
        if(!H.IsSecured()) return FString::Printf(TEXT("Partner tightening screws   /   %d of 4"),int(H.ScrewCount[D]));
        return TEXT("Partner at the test rig");
    }
    void Notice(const FString& Label)
    {
        using namespace VectraUI;
        const float Scale=FMath::Min(H.Canvas->SizeX/1600.f,H.Canvas->SizeY/900.f);
        const float OriginX=(H.Canvas->SizeX-1600*Scale)*.5f;
        const float OriginY=(H.Canvas->SizeY-900*Scale)*.5f;
        FCanvasFill Fill(640);
        const float X=OriginX+1070*Scale, Y=OriginY+22*Scale, W=502*Scale, CardH=52*Scale, R=7*Scale;
        Fill.SoftRect(X,Y+2*Scale,W,CardH,R,StudioInk.CopyWithNewOpacity(.34f),4*Scale,6*Scale);
        Fill.SoftRect(X-Scale,Y-Scale,W+2*Scale,CardH+2*Scale,R+.5f*Scale,StudioRule.CopyWithNewOpacity(.82f));
        Fill.SoftRect(X,Y,W,CardH,R,StudioInk.CopyWithNewOpacity(.88f));
        Fill.SoftRect(X+10*Scale,Y+.5f*Scale,W-20*Scale,Scale,.5f*Scale,StudioWhite.CopyWithNewOpacity(.11f));
        const FLinearColor DotTint=Live ? (BenchLease || HostBusy || HostRoomBlocked ? Swatch(0xF5BE56) : StudioLime) :
            (Label.Contains(TEXT("expired")) || Label.Contains(TEXT("Lost")) || Label.Contains(TEXT("failed")) ?
                Swatch(0xF5BE56) : Label.Contains(TEXT("closed")) ? StudioMuted : StudioLime);
        Fill.SoftRect(X+18*Scale,Y+21*Scale,10*Scale,10*Scale,5*Scale,DotTint.CopyWithNewOpacity(.28f),3*Scale,3*Scale);
        Fill.SoftRect(X+20*Scale,Y+23*Scale,6*Scale,6*Scale,3*Scale,DotTint);
        FVector2D TagPos=FVector2D::ZeroVector;
        bool ShowTag=false;
        if(Live && H.View==AVectraLab::EView::Walk && !Founder.Visible)
        {
            const FVector P=H.Office->GetActorLocation()+Partner+FVector(0,0,14);
            const FVector D=P-H.Walker->EyeLocation();
            if(D.Size()>=50. && D.Dot(H.PlayerOwner->GetControlRotation().Vector())>=0. &&
               H.PlayerOwner->ProjectWorldLocationToScreen(P,TagPos))
            {
                ShowTag=true;
                const float TW=92*Scale, TH=26*Scale, TX=TagPos.X-TW*.5f, TY=TagPos.Y-TH*.5f;
                Fill.SoftRect(TX-Scale,TY-Scale,TW+2*Scale,TH+2*Scale,13*Scale,StudioRule.CopyWithNewOpacity(.82f));
                Fill.SoftRect(TX,TY,TW,TH,12.5f*Scale,StudioInk.CopyWithNewOpacity(.88f));
                Fill.SoftRect(TX+12*Scale,TY+10*Scale,6*Scale,6*Scale,3*Scale,StudioLime);
            }
        }
        Fill.Flush(H.Canvas);
        FStudioUI UI(H.Canvas,OriginX,OriginY,Scale);
        UI.Type(Label,1106,48,17,StudioWhite,600,0.f,450);
        if(ShowTag)
        {
            FStudioUI TagUI(H.Canvas,TagPos.X-46*Scale,TagPos.Y-13*Scale,Scale);
            TagUI.Type(Host ? TEXT("PARTNER") : TEXT("HOST"),25,13,12,StudioLime,600,0.f,60);
        }
    }
    int Phase=0;
    double NextTrace=0.;
    double Delay=0.;
    bool Quit=false;
    void Finish(bool Ok,const TCHAR* Reason)
    {
        if(Quit) return;
        Quit=true;
        if(Ok) {UE_LOG(LogTemp,Display,TEXT("VISIT_%s_PASS cash=%d job=%d"),Reason,Sim.Cash(),Sim.JobIndex());}
        else {UE_LOG(LogTemp,Error,TEXT("CompanyVisit failed %s phase=%d kit=%d dispatch=%d steps=%d joins=%d leaves=%d cash=%d denied=%d repeats=%d"),
            Reason,Phase,int(Sim.Kit()),int(Sim.Dispatch()),Steps,Joins,Leaves,Sim.Cash(),Denied,Duplicates);}
        FPlatformMisc::RequestExit(false);
    }
    void Pose(Action A)
    {
        const FVector Point=Target(A);
        FVector Eye=Point+FVector(-103,0,0);
        if(A==Open || A==Unpack || A==Take || A==Stage) Eye=Point+FVector(0,102,0);
        if(A==Peel || A==Box || A==Seal || A==Carry) Eye=H.Home.DeskPose().TransformPosition({-135.,24.,0.});
        // The visitor is directly in front of the mat. Watch from the
        // aisle so their body is in view and the host can still try the mat.
        if(BenchTest && (A==Lift || A==Chip)) Eye=Point+FVector(-145.,-105.,0.);
        Eye.Z=165.;
        H.Walker->SetActorLocation(H.Office->GetActorLocation()+Eye-FVector(0.,0.,75.));
        const auto Look=(Point-Eye).Rotation();
        H.Walker->SetLook(Look.Yaw,Look.Pitch);
    }
    // The scripted visitor must walk the same corridors at the same speed as a player.
    double BrakedAt=-1.;
    bool Approach(Action A)
    {
        const FVector Eye=H.Walker->EyeLocation()-H.Office->GetActorLocation();
        const FVector Point=Target(A);
        const bool Cross=Point.Y>220. ? Eye.Y<318. : Eye.Y>83.;
        FVector Goal=Point.Y>220. ? FVector(-127.,460.,165.) :
            (A==Peel || A==Box || A==Seal || A==Carry) ? FVector(-132.,22.,165.) : FVector(-261.,-94.,165.);
        if(A==Fan || A==Television) Goal=FVector(-121.,-37.,165.);
        if(Cross) Goal=FVector(-227.,Point.Y>220. ? 359. : 40.,165.);
        const FVector D=Goal-Eye;
        const auto Look=(Point-Eye).Rotation();
        H.Walker->SetLook(Look.Yaw,Look.Pitch);
        if(D.Size2D()>12.)
        {
            BrakedAt=-1.;
            Steering=FVector(D.X,D.Y,0.).GetClampedToMaxSize(56.)/56.;
            return false;
        }
        Steering=FVector::ZeroVector;
        if(BrakedAt<0.) BrakedAt=Now;
        return Now-BrakedAt>.18 && Reach(A,Eye,H.PlayerOwner->GetControlRotation().Vector());
    }
    void PressUse()
    {
        const auto K=H.Walker->Bindings.Key(EKeys::E);
        H.PlayerOwner->InputKey(FInputKeyEventArgs::CreateSimulated(K,IE_Pressed,1.f));
        H.PlayerOwner->InputKey(FInputKeyEventArgs::CreateSimulated(K,IE_Released,0.f));
    }
    // Verify the two independent actions survived a disk read, then
    // exercise a painted copy without changing either player's work.
    bool CheckHandoff()
    {
        using namespace Vectra;
        if(Joins!=1 || Leaves!=1 || H.bRemoteHands || BenchLease || !H.SaveProgress(true)) return false;
        FCompanySave Saved;
        FCompanySimulation Restored;
        if(LoadCompany(0,Saved)!=ESaveStatus::Valid || !Restored.Restore(Saved.State) ||
           Restored.Snapshot()!=Sim.Snapshot() || Restored.ChipsFitted()!=2) return false;
        auto& Samples=Saved.Work.Board37.Samples;
        if(Samples.IsEmpty()) Samples.AddDefaulted();
        auto& Board=Samples[0];
        Board.Initialized=true;
        Board.Chips=uint8(Restored.ChipsRequired());
        Board.Defects.ThermalPasteCoverage=.72f;
        Board.Alpha.Init(184,FBoardState37::Pixels);
        Board.Material.Init(1,FBoardState37::Pixels);
        TArray<uint8> Bytes;
        FCompanySave Received;
        if(!LiveView(Saved,Bytes) || !DecodeVisit(Bytes,Received) || Saved.State!=Received.State ||
           Board.Alpha.Num()!=FBoardState37::Pixels || Board.Material.Num()!=FBoardState37::Pixels ||
           Received.Work.Board37.Samples.Num()!=1) return false;
        const auto& Copy=Received.Work.Board37.Samples[0];
        if(!Copy.Alpha.IsEmpty() || !Copy.Material.IsEmpty() || Copy.Defects!=Board.Defects) return false;
        UE_LOG(LogTemp,Display,TEXT("VISIT_PAINT_VIEW_PASS bytes=%d"),Bytes.Num());
        return true;
    }
    void HostRoute()
    {
        using namespace Vectra;
        if(Phase==0)
        {
            H.OpenTitle();
            H.SelectedSlot=0;
            if(!Reload && !Watch && !Repeat && H.SlotStatus[0]!=ESaveStatus::Empty) return Finish(false,TEXT("profile not empty"));
            H.StartSlot(!Reload && !Watch && !Repeat);
            if(H.ActiveSlot!=0) return Finish(false,TEXT("host slot"));
            if(Repeat)
            {
                if(Sim.JobIndex()!=1 || Sim.Cash()!=624 || Sim.Kit()!=Kit::Empty || !Sim.BuyKit(Sim.Revision()))
                    return Finish(false,TEXT("repeat checkout"));
                Sim.Advance(FCompanySimulation::DeliverySeconds);
                H.bCartonOpen=false;
                if(Sim.ChipsRequired()!=4 || Sim.Cash()!=489 || !H.SaveProgress(true))
                    return Finish(false,TEXT("repeat kit"));
                Phase=50;
            }
            else if(Reload || Watch)
            {
                if(Sim.Cash()!=624 || Sim.JobIndex()!=1 || Sim.Kit()!=Kit::Empty ||
                   !Sim.Equipment().Complete() || Holding(Sim) || H.bRemoteHands)
                    return Finish(false,TEXT("host restore"));
                if(Watch)
                {
                    H.Walker->SetActorLocation(H.Office->GetActorLocation()+FVector(-133.,-32.,90.));
                    H.Walker->SetLook(180.,-23.);
                    Phase=30; return;
                }
                const bool Verify=FParse::Param(FCommandLine::Get(),TEXT("VisitVerify"));
                if(!Verify) H.bWindowOpen=true;
                Finish(!Socket && H.bWindowOpen && (Verify || H.SaveProgress(true)),
                    Verify ? TEXT("SOLO_VERIFY") : TEXT("SOLO_RELOAD"));
                return;
            }
            if(Repeat) return;
            if(BenchTest)
            {
                // This visit starts in a moved-in apartment, not at the key handoff.
                H.MoveInBits=0x7F;
                H.Home.SetMoveIn(H.MoveInBits);
                H.MoveInProps.Sync(H.MoveInBits);
                H.Walker->MoveInBits=H.MoveInBits;
                H.ArrivalKeys.Show(false);
                H.bDeskVisited=true;
            }
            for(int I=0;I<EquipmentCount;++I)
                if(!Sim.PurchaseEquipment(I,Sim.Revision())) return Finish(false,TEXT("equipment"));
            if(!Sim.BuyKit(Sim.Revision()) || (!BenchTest && Sim.Cash()!=435)) return Finish(false,TEXT("checkout"));
            Sim.Advance(FCompanySimulation::DeliverySeconds);
            if(!H.SaveProgress(true)) return Finish(false,TEXT("checkout save"));
            Phase=BenchTest ? 101 : 1;
            if(BenchTest)
            {
                H.Walker->SetActorLocation(H.Office->GetActorLocation()+FVector(-220.,-112.,90.));
                H.Walker->SetLook(-90.,-26.);
            }
        }
        if(BenchTest && Phase==101)
        {
            if(!H.Block48.Accessible()) return;
            if(!H.Block48.Hall.Active() || !H.Parcel || Sim.Kit()!=Kit::Delivered ||
                !(H.Parcel->GetActorLocation()-H.Office->GetActorLocation()).Equals({-234.,-273.,17.28},.05))
                return Finish(false,TEXT("landing"));
            UE_LOG(LogTemp,Display,TEXT("VISIT_LANDING_PASS"));
            Phase=1;
        }
        if(Repeat)
        {
            if(Phase==50 && H.bRiserSeated)
            {
                if(H.bRigConnected || !H.IsSecured() || Sim.IsRunning() || Sim.ChipsFitted()!=4 ||
                   H.PlacedPads[1].Count()!=4 || !BenchLease) return Finish(false,TEXT("riser only"));
                UE_LOG(LogTemp,Display,TEXT("VISIT_RISER_ONLY_PASS"));
                Phase=51;
            }
            if(Phase==51 && Sim.IsRunning())
            {
                if(!H.bRigConnected || H.bRiserSeated || !BenchLease) return Finish(false,TEXT("auxiliary"));
                UE_LOG(LogTemp,Display,TEXT("VISIT_AUX_PASS"));
                Phase=52;
            }
            if(Phase==52 && Sim.Dispatch()==Ship::Packed)
            {
                if(!Sim.PrintLabel(Sim.Revision())) return Finish(false,TEXT("repeat print"));
                Phase=53;
            }
            if(Phase==53 && Sim.Dispatch()==Ship::Staged)
            {
                if(!Sim.SchedulePickup(Sim.Revision()) || Sim.SchedulePickup(Sim.Revision()))
                    return Finish(false,TEXT("repeat pickup"));
                Phase=54;
            }
            if(Phase==54 && Sim.Dispatch()==Ship::Collected && !Live && Leaves==1)
                Finish(Sim.Cash()==738 && Sim.JobIndex()==1 && H.SaveProgress(true),TEXT("REPEAT_HOST"));
            return;
        }
        if(Watch)
        {
            if(Phase==30 && Live)
            {
                Phase=31;

                Delay=Now+2.5;
            }
            if(Phase==31 && Live && Now>=Delay)
            {
                if(FParse::Param(FCommandLine::Get(),TEXT("VisitLoss"))) return;
                if(!SawFounder) return Finish(false,TEXT("founder not rendered"));
                CloseParty();
                Finish(!Live && Invites.Closed && H.SaveProgress(true),TEXT("CLOSE"));
            }
            return;
        }
        if(Phase==1 && Owns && Sim.Kit()==Kit::Carried)
        {
            if(!H.VisitBlocksWork() || !H.bRemoteHands || Sim.TakeKit(Sim.Revision()))
                return Finish(false,TEXT("exclusive tray"));
            UE_LOG(LogTemp,Display,TEXT("VISIT_TRAY_LOCK_PASS"));
            Phase=2;
        }
        if(Phase==2 && Sim.Kit()==Kit::AtBench)
        {
            if(Owns || Sim.UnpackedCount()!=Sim.Pieces() || Denied<1 || Duplicates<1)
                return Finish(false,TEXT("unpack invariants"));
            Pose(Lift);
            if(Sim.Fitted() || H.bStenciled[0]) return Finish(false,TEXT("started prepared"));
            Phase=20;
        }
        if(Phase==20 && Sim.ChipsFitted()>0)
        {
            if(!BenchLease || !H.VisitBlocksWork() || Sim.ChipsFitted()!=1)
                return Finish(false,TEXT("bench contention"));
            InitialChips=Sim.ChipsFitted();
            Pose(Chip);
            PressUse(); // the same bench cannot open on the host
            Phase=21;Delay=H.GetWorld()->GetTimeSeconds()+.35;
        }
        if(Phase==21 && Live && !CheckedBench && H.GetWorld()->GetTimeSeconds()>Delay)
        {
            if(H.View!=AVectraLab::EView::Walk || !BenchLease || Sim.ChipsFitted()!=1)
                return Finish(false,TEXT("two bench holders"));
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("HostBench.png"),false,false);
            CheckedBench=true;
        }
        if(Phase==21 && Leaves==1 && !Live)
        {
            if(!CheckedBench || H.View!=AVectraLab::EView::Walk || InitialChips!=1 || Sim.ChipsFitted()!=1 ||
                H.VisitBlocksWork() || !Sim.FitNext(Sim.Revision()) || Sim.ChipsFitted()!=2)
                return Finish(false,TEXT("chip recovery"));
            UE_LOG(LogTemp,Display,TEXT("VISIT_BENCH_PASS"));
            if(BenchTest) return Finish(CheckHandoff(),TEXT("BENCH_HANDOFF"));
            Phase=22;
        }
        if(Phase==22 && Live && Joins==2)
        {
            Phase=23;
        }
        if(Phase==23 && Sim.IsRunning())
        {
            if(!H.bRigConnected || H.bRiserSeated || !BenchLease || H.Prep[0]!=3 || (H.ScrewOrder[0]&3)!=2 ||
                H.PlacedPads[0].Count()!=2 || !H.IsSecured()) return Finish(false,TEXT("unpowered test"));
            UE_LOG(LogTemp,Display,TEXT("VISIT_MANUAL_PASS"));
            if(!H.bHarborOn || H.Home.TVChannel()!=1) return Finish(false,TEXT("appliance state not retained"));
            H.Home.NextChannel(true);
            Phase=24;
        }
        if(Phase==24 && Sim.IsRunning() && (H.Home.Pack() & (1u<<4)))
        {
            if(!H.bHarborOn || H.Home.TVChannel()!=5) return Finish(false,TEXT("room controls"));
            UE_LOG(LogTemp,Display,TEXT("VISIT_SHARED_ROOM_PASS"));
            H.Home.NextChannel();
            H.bHarborOn=false;
            Phase=3;
        }
        if(Phase==3 && Sim.Dispatch()==Ship::Packed)
        {
            if(!Sim.PrintLabel(Sim.Revision())) return Finish(false,TEXT("print"));
            Phase=4;
        }
        if(Phase==4 && Sim.Dispatch()==Ship::LabelInHand && !Live && Leaves==2)
        {
            if(Owns || H.bRemoteHands || Sim.TakeLabel(Sim.Revision())) return Finish(false,TEXT("handoff"));
            // Exercise the same replacement path as F5. The editor and packaged
            // test receive a disposable grant from the harness, never the clipboard.
            TArray<uint8> Replacement;
            Replacement.SetNumUninitialized(32);
            if(Invites.Keys.Num()!=4 || HexToBytes(Invites.Keys[3],Replacement.GetData())!=32 ||
                !Invites.Replace(Replacement,Now) || Invites.Keys.Num()!=1 || Invites.Challenges[0].IsValid())
                return Finish(false,TEXT("invite renewal"));
            UE_LOG(LogTemp,Display,TEXT("VISIT_RENEW_PASS"));
            UE_LOG(LogTemp,Display,TEXT("VISIT_HANDOFF_PASS"));
            Pose(Seal);Phase=5; Delay=Now+.45;
        }
        if(Phase>=5 && Phase<=8 && Now>=Delay)
        {
            const Ship States[]={Ship::LabelInHand,Ship::Sealed,Ship::Labelled,Ship::Staged};
            if(Sim.Dispatch()!=States[Phase-5]) return Finish(false,TEXT("host E"));
            Pose(Phase<=6 ? Seal : Stage);
            PressUse();
            ++Phase;Delay=Now+.6;
        }
        if(Phase==9 && Now>=Delay)
        {
            if(Sim.Dispatch()!=Ship::Scheduled || Sim.SchedulePickup(Sim.Revision())) return Finish(false,TEXT("booking"));
            UE_LOG(LogTemp,Display,TEXT("VISIT_BOOKED"));
            Phase=10;
        }
        if(Phase==10 && Live && Joins==3 && Sim.Dispatch()==Ship::Collected)
        {
            if(Sim.Cash()!=624 || Sim.SchedulePickup(Sim.Revision())) return Finish(false,TEXT("payout"));
            Phase=11;Delay=Now+1.3;
        }
        if(Phase==11 && Now>=Delay)
        {
            Sim.Advance(float(Sim.EffectiveTransitDuration()+1.));
            if(!Sim.CanBeginNextOrder() || !Sim.BeginNextOrder(Sim.Revision()) || Sim.Cash()!=624 ||
                !H.SaveProgress(true)) return Finish(false,TEXT("next customer"));
            Phase=12;
        }
        if(Phase==12 && Leaves==3 && !Live)
        {
            UE_LOG(LogTemp,Display,TEXT("VISIT_TRAVEL frames=%d"),WalkFrames);
            Finish(Sim.Cash()==624 && H.SaveProgress(true) && Joins==3 && !H.bSaveFailed &&
                Probed && WalkFrames>25,TEXT("HOST"));
        }
    }
    FKey TestHeld;
    double KeyUpAt=0.,ToolTraceAt=0.;
    bool MovedPad=false, PlacedDriver=false;
    double MouseDownAt=0.;
    FVector2D TestContact(FVector Local) const
    {
        const auto V=H.ViewCamera->GetActorQuat().UnrotateVector(
            H.BenchPose().TransformPosition(Local)-H.ViewCamera->GetActorLocation());
        const double Focal=800./FMath::Tan(FMath::DegreesToRadians(
            double(H.ViewCamera->GetCameraComponent()->FieldOfView)*.5));
        return FVector2D(800.+V.Y*Focal/V.X,450.-V.Z*Focal/V.X);
    }
    void DragFixture(bool Driver)
    {
        if(!H.bTestPointer)
        {
            MouseDownAt=Now;
            H.TestPointer=Driver ? FVector2D(139,489) : FVector2D(366,156);
            H.bTestPointer=H.bTestPress=H.bTestHeld=true;
            return;
        }
        if(Now-MouseDownAt>.15)
            H.TestPointer=TestContact(Driver ? H.ScrewPosition(2) : H.MemoryPad(1)+FVector(0.,0.,-1.37));
        if(Now-MouseDownAt>.37)
        {
            H.bTestHeld=false;
            if(Driver) PlacedDriver=true;
            else MovedPad=true;
            Delay=Now+.25;
        }
    }
    bool ReleasedPad=false, TriedUndo=false, BackedOut=false, GotLive=false;
    bool SawHalf=false, SawPad=false, SawBench=false;
    void TestKey(FKey Key,double Hold=.11)
    {
        TestHeld=H.Walker->Bindings.Bench(Key);
        H.PlayerOwner->InputKey(FInputKeyEventArgs::CreateSimulated(TestHeld,IE_Pressed,1.f));
        KeyUpAt=Now+Hold;
        Delay=KeyUpAt+.20;
    }
    void MatRoute()
    {
        const int D=Sim.GetOrder().Lab.Selection();
        if(Now>=ToolTraceAt)
        {
            ToolTraceAt=Now+2.;
            UE_LOG(LogTemp,Display,TEXT("VISIT_MAT_VIEW stage=%d stencil=%d chips=%d heat=%d prep=%d pads=%d screws=%d driver=%d cable=%d"),
                Sim.Fitted(),int(H.bStenciled[D]),Sim.ChipsFitted(),H.ReflowDesign,int(H.Prep[D]),
                H.PlacedPads[D].Count(),int(H.ScrewCount[D]),int(H.bDriverPicked),int(H.bRigConnected));
        }
        if(H.GetWorld()->GetTimeSeconds()<H.StationReadyAt+.12 || H.DriverStart>=0. || TestHeld.IsValid()) return;
        const bool Worker=Repeat || FParse::Param(FCommandLine::Get(),TEXT("VisitWorker"));
        if(!Worker && Sim.ChipsFitted()==1)
        {
            if(!SawHalf)
            {
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("GuestBoard.png"),false,false);
                SawHalf=true;Delay=Now+1.1;return;
            }
            Finish(Sim.Fitted()==1 && H.ActiveSlot==INDEX_NONE && H.View==AVectraLab::EView::Lab,TEXT("CHIP_EXIT"));
            return;
        }
        if(H.View==AVectraLab::EView::Test && Sim.IsRunning())
        {
            if(!GotLive)
            {
                GotLive=true;
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("GuestLive.png"),false,false);
                Delay=Now+.5;
                return;
            }
            Phase=3;
            TestKey(EKeys::Escape);
            return;
        }
        if(H.View!=AVectraLab::EView::Lab || Sim.IsRunning()) return;
        if(H.NeedsStencil()) {TestKey(EKeys::Enter,.86);return;}
        if(H.PreparingBoard())
        {
            if(H.ReflowDesign!=INDEX_NONE) return;
            if(H.Prep[D]==0) {TestKey(EKeys::Enter,1.65);return;}
            if(H.Prep[D]==1)
            {
                if(!MovedPad) {DragFixture(false);return;}
                if(!SawPad && H.PlacedPads[D].Count()==1)
                {
                    if(!H.PlacedPads[D].Has(1)) return Finish(false,TEXT("pointer pad"));
                    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("GuestPad.png"),false,false);
                    SawPad=true;Delay=Now+.4;return;
                }
                if(SawPad && !ReleasedPad)
                {
                    ReleasedPad=true; TestKey(EKeys::U);return;
                }
                TestKey(EKeys::Enter);return;
            }
            TestKey(EKeys::Enter,.94);return;
        }
        if(!Sim.Assembled()) {TestKey(EKeys::Enter);return;}
        if(!H.IsSecured())
        {
            if(!PlacedDriver) {DragFixture(true);return;}
            if(!H.ScrewCount[D] || (H.ScrewOrder[D]&3)!=2) return Finish(false,TEXT("pointer driver"));
            if(H.ScrewCount[D]==3 && TriedUndo) BackedOut=true;
            TestKey(EKeys::Enter);return;
        }
        if(!TriedUndo) {TriedUndo=true; TestKey(EKeys::U);return;}
        if(!BackedOut || !SawPad || !ReleasedPad) return Finish(false,TEXT("rework"));
        if(!H.bRigConnected) {TestKey(EKeys::Enter);return;}
        if(!SawBench)
        {
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("GuestConnected.png"),false,false);
            SawBench=true;Delay=Now+.55;return;
        }
        TestKey(EKeys::SpaceBar);
    }

    void VisitorRoute()
    {
        if(Watch)
        {
            if(Entered && !Live)
            {
                const bool Lost=FParse::Param(FCommandLine::Get(),TEXT("VisitLoss"));
                Finish((Lost || SawFounder) && Ended!=Lost && H.ActiveSlot==INDEX_NONE && H.Mode->bCompanyPaused &&
                    !H.bRemoteHands && Pending==Idle && Sim.JobIndex()==1 && Sim.Cash()==624,
                    Lost ? TEXT("LOST_HOST") : TEXT("CLOSED_HOST"));
            }
            return;
        }
        if(H.bTestPointer && !H.bTestHeld && Now-MouseDownAt>.47) H.bTestPointer=false;
        if(TestHeld.IsValid() && Now>=KeyUpAt)
        {
            H.PlayerOwner->InputKey(FInputKeyEventArgs::CreateSimulated(TestHeld,IE_Released,0.f));
            TestHeld=FKey();
        }
        if(!Live || Pending!=Idle || Now<Delay) return;
        if(BenchLease) {MatRoute();return;}
        if(Repeat)
        {
            if(Sim.IsRunning()) return;
            if(Sim.Dispatch()==Ship::Collected)
            {
                Command(Leave);
                Finish(Phase==55 && Sim.Cash()==738 && H.ActiveSlot==INDEX_NONE,TEXT("REPEAT_GUEST"));
                return;
            }
            if(HostBusy) return;
            Action Task=Next(Owns);
            if(Task==Box && Phase==3) {Task=PutBack;}
            if(Task==Lift && Phase==54) Phase=55;
            if(Task==Idle || !Approach(Task)) return;
            if(Task==PutBack) Phase=54;
            PressUse();
            Delay=Now+.84;
            return;
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("VisitAgain")))
        {
            if(Sim.Dispatch()==Ship::Scheduled && Sim.Cash()==435) Phase=1;
            if(Phase==1 && Sim.Dispatch()==Ship::Collected && Sim.Cash()==624) Phase=2;
            if(Sim.JobIndex()==1)
            {
                Command(Leave);
                Finish(Phase==2 && Sim.Cash()==624 && H.ActiveSlot==INDEX_NONE,TEXT("REJOIN"));
            }
            return;
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("VisitWorker")))
        {
            if(Sim.IsRunning())
            {
                if(!GotLive || !SawBench) return Finish(false,TEXT("missed live monitor"));
                Phase=3;
                if(H.bHarborOn && H.Home.TVChannel()==5 && !SawRoom)
                {
                    if(!Approach(Lamp)) return;
                    PressUse();
                    SawRoom=true;
                }
                if(SawRoom && !H.bHarborOn && H.Home.TVChannel()==6 &&
                   (H.Home.Pack()&(1u<<4)) && !SawLamp)
                {
                    SawLamp=true;
                    UE_LOG(LogTemp,Display,TEXT("VISIT_ROOM_ECHO_PASS"));
                }
                return;
            }
            if(Sim.Dispatch()==Ship::Printed && !SawPrint)
            {
                if(!Approach(Peel)) return;
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("VisitorPrinter.png"),false,false);
                SawPrint=true;
            }
            if(Sim.Dispatch()==Ship::LabelInHand && Owns)
            {
                Finish(Phase==3 && SawLamp && H.ActiveSlot==INDEX_NONE && Sim.Cash()==435,TEXT("GUEST"));
                return;
            }
            const auto Work=Next(Owns);
            if(HostBusy || (Work!=WorkMat && Work!=Lift && Work!=Box && Work!=Peel && Work!=Connect && Work!=RunTest)) return;
            if(!Approach(Work)) return;
            PressUse();
            Delay=Now+.83;
            return;
        }
        if(Phase==0)
        {
            Steering=FVector(0.,500.,0.);
            for(int I=0;I<3;++I) Send();
            // Allow the invalid movement fixture to arrive before the next
            // valid sequence. Reordered stale packets are ignored by design.
            Phase=40;Delay=Now+.20;
            return;
        }
        if(Phase==40)
        {
            Steering=FVector::ZeroVector;
            H.Walker->SetLook(90.f,76.f);
            Command(Open); // facing away
            Phase=1;Delay=Now+.4;
            return;
        }
        if(Phase==1 && H.bCartonOpen) return Finish(false,TEXT("remote reach"));
        if(Phase==1 || Phase==2)
        {
            const Action Room=Phase==1 ? Fan : Television;
            if(!Approach(Room)) return;
            PressUse();
            ++Phase;Delay=Now+.60;
            return;
        }
        if(Phase==3)
        {
            if(!H.bHarborOn || H.Home.TVChannel()!=1) return Finish(false,TEXT("visitor appliances"));
            UE_LOG(LogTemp,Display,TEXT("VISIT_APPLIANCES_PASS"));
            Phase=4;
        }
        const auto A=Next(Owns);
        if(A==Idle) return;
        if(!Approach(A)) return;
        PressUse();
        Delay=Now+.83;
    }
    void CloseParty()
    {
        if(Live) {for(int I=0;I<3;++I) Send(true); Disconnect();}
        Invites.Keys.Empty();
        Invites.Closed=true;
    }
    bool Tick()
    {
        Now=FPlatformTime::Seconds();
        if(Testing && (Now-Start>195. || H.bSaveFailed)) {Finish(false,TEXT("timeout or save"));return true;}
        if(Reload) {HostRoute();return true;}

        if(Host)
        {
            if(Invites.Closed) return false;
            if(Invites.Company>=0 && (H.bTitle || H.ActiveSlot!=Invites.Company))
            {
                CloseParty();
                return false;
            }
            if(Invites.Company<0 && H.ActiveSlot>=0 && !H.bTitle)
            {
                Invites.Company=H.ActiveSlot;
                Invites.Expires=Now+180.;
                if(Testing)
                {
                    const uint8 Probe[]={1,2,3};
                    uint8 Buf[3+FVisitInvites::Digest]={1,2,3};
                    if(!Invites.Sign(0,Probe,3,Buf+3) || Invites.Verify(Buf,sizeof(Buf),Now)!=0 ||
                       Invites.Verify(Buf,sizeof(Buf),Invites.Expires)!=INDEX_NONE)
                    {Finish(false,TEXT("entry deadline"));return true;}
                    Buf[1]=4;
                    if(Invites.Verify(Buf,sizeof(Buf),Now)!=INDEX_NONE)
                    {Finish(false,TEXT("invalid proof"));return true;}
                    UE_LOG(LogTemp,Display,TEXT("VISIT_GRANT_PASS"));
                }
                UE_LOG(LogTemp,Display,TEXT("VISIT_PRIVATE_OPEN"));
            }
        }
        if(Host && PriorBits!=H.Home.Pack()) {PriorBits=H.Home.Pack(); ++Epoch;}
        if(Host && (PriorRevision!=Sim.Revision() || priorOpen!=H.bCartonOpen))
        {
            priorOpen=H.bCartonOpen;
            PriorRevision=Sim.Revision();
            ++Epoch;
        }
        if(Host && PriorHeat!=H.ReflowDesign) {PriorHeat=H.ReflowDesign; ++Epoch;}
        if(Host && BenchLease && (!AtMat() || H.bSaveFailed || H.Home.Decorating())) ReleaseBench();
        if(Host || Live || !Entered) Receive();
        if(Live && Now-Last>5.) Disconnect();
        if(Live && !Host) FollowGuest();
        if(Live) DrawFounder();
        if(Testing)
        {
            if(Host) HostRoute();
            else VisitorRoute();
            if(Quit) return true;
        }
        if(Host)
        {
            if(H.bTitle || H.ActiveSlot<0)
            {
                if(Live) Disconnect();
                return false;
            }
            if(Live && Now>=SendAt) Send();
            if(!Testing && !H.bSettings && H.View==AVectraLab::EView::Walk && !H.bPhoneOpen && !H.Home.Decorating() && H.PlayerOwner->WasInputKeyJustPressed(EKeys::F9))
            {
                CloseParty();
                return false;
            }
            if(!Live && PrivateLink && !Testing && !H.bSettings && H.View==AVectraLab::EView::Walk &&
               H.PlayerOwner->WasInputKeyJustPressed(EKeys::F5)) Reinvite();
            if(Live)
                Notice(PartnerStatus());
            else if(Now<InviteMessageUntil)
                Notice(InviteCopied ? TEXT("New invite copied (3 min)   /   Old code replaced") : TEXT("Copy failed   /   F5 to try again"));
            else if(PrivateLink && Now<Invites.Expires && !Invites.Keys.IsEmpty() && !Invites.Keys[0].IsEmpty())
                Notice(TEXT("Invite ready (F5 Copy new • F9 Solo)"));
            else if(!PrivateLink)
                Notice(TEXT("Private workshop   /   F9 to close"));
            return false;
        }
        if(!Live && Entered)
        {
            H.Walker->SetWalking(false);
            Notice(Ended ? TEXT("Host closed workshop   /   Esc to leave") :
                TEXT("Lost contact   /   Ask host for F5 invite (3 min)   /   Esc to leave"));
            if(H.PlayerOwner->WasInputKeyJustPressed(EKeys::Escape)) FPlatformMisc::RequestExit(false);
            return true;
        }
        if(!Live) {AwaitInvite();return true;}
        if(Now>=SendAt) Send();
        if(BenchLease)
        {
            // The host owns lease release. Local help, history and gestures get Esc first.
            const bool Nested54=H.bBenchGuide || H.bSettings || H.bTestLog || H.RelayPanel39.Page || H.bRelayGuide46 ||
                H.bHoldingPart || H.bPartLatched || H.bDragging || H.bToolHeld || H.Gesture40.Peeling || H.Service41.Active();
            if(H.PlayerOwner->WasInputKeyJustPressed(EKeys::Escape) && !Nested54) AwaitStand=true;
            if(AwaitStand)
            {
                Submit(Op::Stand,0);
                Notice(TEXT("Returning to workshop"));
                return true;
            }
            if(HostBusy)
            {
                Notice(TEXT("Waiting for host"));
                return true;
            }
            return false; // Same camera, tools and contact tests as the local bench.
        }
        if(H.bSettings)
        {
            // Keep heartbeats alive while the guest adjusts settings instead of timing out.
            // The normal HUD handles Esc once, including cancellation of key capture.
            return false;
        }
        if(H.PlayerOwner->WasInputKeyJustPressed(EKeys::Escape))
        {
            // Never kill the game when a guest hits Esc; open Settings to adjust audio or leave cleanly.
            H.ToggleSettings();
            return true;
        }
        H.UpdateApartment();
        H.SyncWorkshop();
        H.UpdateFans();
        H.Court.Tick(H.GetWorld()->GetDeltaSeconds(),H.Walker,H.bReducedMotion,H.bMuted,false);
        const FVector Eye=H.Walker->EyeLocation()-H.Office->GetActorLocation();
        const FVector Aim=H.PlayerOwner->GetControlRotation().Vector();
        const Action A=Focus(Owns,Eye,Aim);
        const bool RoomOnly=A==Fan || A==Lamp || A==Television;
        const bool TVBlocked=A==Television && HostOnSofa;
        const bool Block=RoomOnly ? (HostRoomBlocked || TVBlocked) : HostBusy;
        const bool Can=!Block && A!=Idle && Reach(A,Eye,Aim);
        if(Testing && Now>=NextTrace)
        {
            NextTrace=Now+4.;
            UE_LOG(LogTemp,Display,TEXT("VISIT_VIEW action=%d reach=%d phase=%d seq=%u cash=%d xy=%.1f,%.1f"),int(A),int(Can),Phase,Sequence,Sim.Cash(),Eye.X,Eye.Y);
        }
        const bool Review=Can && A==Lift && AtMat();
        if(Review && H.PlayerOwner->WasInputKeyJustPressed(H.Walker->Bindings.Key(EKeys::R))) Command(WorkMat);
        else if(Can && H.PlayerOwner->WasInputKeyJustPressed(H.Walker->Bindings.Key(EKeys::E))) Command(A);
        const TCHAR* Labels[]={TEXT("Host working"),TEXT("Open carton"),TEXT("Unpack component"),TEXT("Take organizer"),
            TEXT("Place on mat"),TEXT("Lift tested card"),TEXT("Pack card"),TEXT("Peel label"),TEXT("Apply label"),
            TEXT("Take parcel"),TEXT("Stage at door"),TEXT("Leave"),TEXT("Fit memory chip"),
            H.bRiserSeated ? TEXT("Connect power") : TEXT("Connect riser"),TEXT("Start benchmark"),TEXT("Toggle work lamp"),
            H.bHarborOn ? TEXT("Turn desk fan off") : TEXT("Turn desk fan on"),TEXT("Change TV channel"),
            Sim.IsRunning() ? TEXT("Watch benchmark") : TEXT("Work at assembly mat"), TEXT("Working"), TEXT("Return card to mat")};
        const FString Task=HostRoomBlocked && RoomOnly ? TEXT("Host in menu or build mode") :
            TVBlocked ? TEXT("Host watching TV") :
            Printing && Block ? TEXT("Printing shipping label") : Block ? TEXT("Host busy") : Can ? Labels[int(A)] : Sim.IsRunning() ? TEXT("Benchmark running") : Sim.Dispatch()==Ship::Scheduled ?
            TEXT("Pickup booked") : Sim.Dispatch()==Ship::Collected ? TEXT("Order paid") : Labels[int(A)];
        if(Review) Notice(H.Walker->Bindings.Label(EKeys::E)+TEXT("  Lift card     ")+H.Walker->Bindings.Label(EKeys::R)+TEXT("  Review on mat"));
        else Notice(FString::Printf(TEXT("$%d   /   %s%s"),Sim.Cash(),Can ? *(H.Walker->Bindings.Label(EKeys::E)+TEXT("  ")) : TEXT(""),*Task));
        H.DrawRect(FLinearColor::White,H.Canvas->SizeX*.5f-1,H.Canvas->SizeY*.5f-1,3,3);
        return true;
    }
};
#endif

void AVectraLab::StartVisit()
{
#if !UE_BUILD_SHIPPING
    const TCHAR* Args=FCommandLine::Get();
    if(!FParse::Param(Args,TEXT("VisitHost")) && !FParse::Param(Args,TEXT("VisitGuest")) &&
       !FParse::Param(Args,TEXT("VisitReload"))) return;
    CompanyVisit=MakeShared<FCompanyVisit>(*this);
    if(!CompanyVisit->Init()) {CompanyVisit->Finish(false,TEXT("bind or invalid ticket"));}
#endif
}
bool AVectraLab::TickVisit()
{
#if !UE_BUILD_SHIPPING
    return CompanyVisit->Tick();
#else
    return false;
#endif
}
bool AVectraLab::VisitBlocksWork() const
{
#if !UE_BUILD_SHIPPING
    if(CompanyVisit && CompanyVisit->BenchLease) return true;
#endif
    return bRemoteHands;
}

void AVectraLab::ShowPartnerCargo()
{
#if !UE_BUILD_SHIPPING
    if(CompanyVisit) CompanyVisit->PresentCargo();
#endif
}

bool AVectraLab::GuestMat() const
{
#if !UE_BUILD_SHIPPING
    return CompanyVisit && !CompanyVisit->Host && CompanyVisit->BenchLease;
#else
    return false;
#endif
}

bool AVectraLab::IsCoopGuest() const
{
#if !UE_BUILD_SHIPPING
    return CompanyVisit && !CompanyVisit->Host;
#else
    return false;
#endif
}

bool AVectraLab::RequestMat(EMatOp Op,int32 Detail)
{
#if !UE_BUILD_SHIPPING
    if(GuestMat()) {CompanyVisit->Submit(Op,Detail);return true;}
#endif
    return false;
}

bool AVectraLab::WaitingForMat() const
{
#if !UE_BUILD_SHIPPING
    return GuestMat() && CompanyVisit->Pending!=FCompanyVisit::Idle;
#else
    return false;
#endif
}
