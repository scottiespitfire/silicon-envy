#include "Neighborhood.h"
#include "WorkshopMovement.h"
#include "KitchenAudio.h"
#include "StudioRecordings.h"
#include "CompanySimulation.h"
#include "InteriorJoinery.h"
#include "StrayVisit.h"
#include "YardWildlife.h"
#include "Components/PointLightComponent.h"
#include "ProceduralMeshComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

namespace Vectra
{
    namespace Lot
    {
        const FVector Bowl(462.,242.,-14.);
        // Arc length in cm. Turn out around the dish, follow the clear side
        // of the planter, then turn left short of the parked ball.
        constexpr double FirstBend=24.+18.*UE_DOUBLE_PI*.5;
        constexpr double LastBend=FirstBend+339.+40.*UE_DOUBLE_PI*.5;
        constexpr double Landing=LastBend+427.;
        FVector HomePath(double Travel)
        {
            if(Travel<24.) return {462.+Travel,213.,-14.};
            if(Travel<FirstBend)
            {
                const double A=(Travel-24.)/18.;
                return {486.+18.*FMath::Sin(A),231.-18.*FMath::Cos(A),-14.};
            }
            if(Travel<FirstBend+339.)
            {
                const double Y=231.+Travel-FirstBend;
                return {504.-42.*Stray::Ease(260.,365.,Y),Y,-14.};
            }
            if(Travel<LastBend)
            {
                const double A=(Travel-FirstBend-339.)/40.;
                return {422.+40.*FMath::Cos(A),570.+40.*FMath::Sin(A),-14.};
            }
            const double X=422.-(Travel-LastBend);
            return {X,610.+5.*Stray::Ease(0.,427.,Travel-LastBend),-14.*Stray::Ease(303.,351.,X)};
        }
        using FBatch=Yard::FBatch;
        // Positions are in local centimetres on either side of the balcony.
        void Put(FBatch* B,FVector P,FVector Size,FRotator R=FRotator::ZeroRotator)
        {
            B->AddInstance(FTransform(R,P,Size*.01));
        }
        void Paw(FBatch* Ink,FVector P,double K)
        {
            Put(Ink,P,{K*1.44,.14,K});
            for(int I=0;I<4;++I)
            {
                const double DX=(I-1.5)*K*.56;
                Put(Ink,P+FVector(DX,0,K*(I==1 || I==2 ? .91 : .61)),{K*.45,.13,K*.57});
            }
        }

        // Adopted pets stay in the bedroom, clear of every delivery and the
        // doorway. The only raised segment starts alongside the fixed bed.
        // Feet, stride and sleep are presentation, never another saved pet.
        struct FLounge
        {
            WorkshopMovement::FTurned Desk{0.,0.,0.,40.,90.},Bench{0.,460.,0.};
            WorkshopMovement::FTurned Chair{0.,0.,0.,33.5,33.};
            bool HasChair=false,Editing=false,Installed=false,Enabled=false;
            bool HasPizzaBox=false,InPizzaBox=false;
            FVector PizzaBoxSpot=FVector::ZeroVector;
            FVector Foot{-5.,615.,0.};
            double Heading=180.,Distance=0.,Pause=3.,Sleep=0.,Leap=0.,Nap=0.;
            int Stop=0,Direction=1;

            bool Clear(FVector A,FVector B,double Padding) const
            {
                // Axial walks get an exact swept footprint. For a diagonal
                // sight ray use short sections instead of the whole rectangle.
                const int N=Padding>0. ? 1 : FMath::Max(1,int(FMath::CeilToInt(FVector::Dist2D(A,B)/6.)));
                const FVector Step=(B-A)/double(N);
                for(int I=0;I<N;++I)
                {
                    const FVector Mid=A+Step*(I+.5);
                    const double W=FMath::Abs(Step.X)*.5+Padding,H=FMath::Abs(Step.Y)*.5+Padding;
                    if((HasChair && Chair.Hits(Mid.X,Mid.Y,W,H)) || Desk.Hits(Mid.X,Mid.Y,W,H) || (Installed && Bench.Hits(Mid.X,Mid.Y,W,H))) return false;
                }
                return true;
            }
            FVector PetPoint() const
            {
                return Foot+FRotator(0.,Heading,0.).RotateVector({15.,0.,25.-15.*Sleep});
            }
            void Wake()
            {
                Pause=3.5;
                Nap=0.;
            }
            bool Turn(double Goal,double Dt)
            {
                Heading+=FMath::Clamp(FRotator::NormalizeAxis(Goal-Heading),-200.*Dt,200.*Dt);
                return FMath::Abs(FRotator::NormalizeAxis(Goal-Heading))<.5;
            }
            double Advance(double Dt,FVector Eye,bool Watching)
            {
                if(!Enabled || Editing || Dt<=0.) return 0.;
                // Empty open pizza box on the floor: irresistible cat magnet!
                if(HasPizzaBox)
                {
                    const FVector BoxGoal(PizzaBoxSpot.X,PizzaBoxSpot.Y,1.2);
                    const double BoxDist=FVector::Dist2D(Foot,BoxGoal);
                    if(InPizzaBox || BoxDist<14.)
                    {
                        InPizzaBox=true;
                        Foot=BoxGoal;
                        if(Nap>0.) Sleep=FMath::Min(1.,Sleep+Dt*1.4);
                        else { Sleep=FMath::Max(0.,Sleep-2.*Dt); Pause=FMath::Max(0.,Pause-Dt); if(Pause<=0.) Nap=20.; }
                        return 0.;
                    }
                    // Walk across floor toward the empty pizza box only when path is clear (never clip walls/furniture).
                    if(Foot.Z<5. && FVector::DistSquared2D(Eye,BoxGoal)>32.*32.)
                    {
                        const FVector ToBox=BoxGoal-Foot;
                        const FVector Next=Foot+ToBox.GetClampedToMaxSize(76.*Dt);
                        if(Clear(Foot,Next,26.) && FVector::DistSquared2D(Next,Eye)>=38.*38.)
                        {
                            if(!Turn(ToBox.Rotation().Yaw,Dt)) return 0.;
                            Distance+=FVector::Dist2D(Foot,Next);
                            Foot=Next;
                            Sleep=FMath::Max(0.,Sleep-2.*Dt);
                            Nap=0.;
                            return 1.;
                        }
                    }
                }
                else if(InPizzaBox)
                {
                    InPizzaBox=false;
                    Foot.Z=0.;
                    Nap=0.;
                    Sleep=0.;
                    Pause=1.5;
                }
                // Both destinations leave the patio approach open. Pause
                // before taking off if a player or a rotated worktop blocks it.
                const FVector Stops[]={{-155.,615.,0.},{-300.,615.,0.},{-300.,440.,0.},{-387.,440.,51.}};
                const FVector Goal=Stops[Stop];
                const bool OnBed=Foot.Z>50.;
                if(Nap>0.)
                {
                    if(Turn(OnBed ? 0. : -90.,Dt))
                    {
                        Sleep=FMath::Min(1.,Sleep+Dt);
                        Nap=FMath::Max(0.,Nap-Dt);
                    }
                    return 0.;
                }
                Sleep=FMath::Max(0.,Sleep-2.*Dt);
                Pause=FMath::Max(0.,Pause-Dt);
                if(Sleep>0. || Pause>0. || (Watching && Leap==0.)) return 0.;
                if((OnBed || Goal.Z>0.) && !Clear(Foot,Goal,36.))
                {
                    // Check the entire jump before leaving the floor.
                    if(Leap==0.) Nap=8.;
                    return 0.;
                }
                const FVector To=Goal-Foot;
                if(!Turn(To.Rotation().Yaw,Dt)) return 0.;
                const FVector Prior=Foot;
                if(Leap>0. || OnBed || Goal.Z>0.)
                {
                    const FVector Start=Stops[Stop-Direction];
                    const FVector Close(FMath::Clamp(Eye.X,Stops[3].X,Stops[2].X),Goal.Y,0.);
                    if(Leap==0. && FVector::DistSquared2D(Close,Eye)<45.*45.) return 0.;
                    Leap=FMath::Min(1.,Leap+Dt/.62);
                    Foot=FMath::Lerp(Start,Goal,Leap);
                    Foot.Z+=4.*41.*Leap*(1.-Leap);
                    if(Leap>=1.) Leap=0.;
                }
                else
                {
                    const FVector Next=Foot+To.GetClampedToMaxSize(62.*Dt);
                    if(FVector::DistSquared2D(Next,Eye)<45.*45.) return 0.;
                    if(!Clear(Foot,Next,36.))
                    {
                        // Use the clear part of the aisle even in an unusual
                        // layout. Rest short of the desk, then try again.
                        Nap=8.;
                        return 0.;
                    }
                    Foot=Next;
                }
                Distance+=FVector::Dist2D(Foot,Prior);
                if(Leap==0. && Foot.Equals(Goal,.01))
                {
                    if(Stop==3 || (Stop==0 && Direction<0))
                    {
                        Nap=Stop==3 ? 35. : 14.;
                        Direction=-Direction;
                    }
                    Stop+=Direction;
                }
                return Leap>0. ? 0. : 1.;
            }
        };

        // One visitor, one encounter. Only the bond and paid bowl survive a reload.
        struct FEncounter
        {
            double Begin=0.,Interest=-1.,Gesture=-1.,Reaction=-100.;
            Tabby::EContact Action=Tabby::EContact::QuietGreeting;
            bool HandsFree=false;
            double Stretch=0.,Turn=0.,Cheek=0.,CloseEyes=0.;

            Tabby::FVisit Observe(double Age,double Now,FVector Eye,FVector Aim,bool Eating) const
            {
                Tabby::FVisit Visit;
                Visit.Begin=Begin;
                Visit.Present=true;
                Visit.Settled=Age>=9.5 && Age<25.5;
                Visit.Eating=Eating;
                Visit.HandsFree=HandsFree;
                // The settled head and shoulders are just behind the dish.
                // Stay on the court side of the planter and slider. This open
                // strip contains neither a wall nor any delivery sockets.
                const FVector ToCat=FVector(462.,223.,11.)-Eye;
                const double Along=ToCat|Aim;
                Visit.ClearSight=Eye.X>=446. && Along>0. && Along<=292. &&
                    (ToCat-Aim*Along).SizeSquared()<=19.*19.;
                Visit.InReach=ToCat.SizeSquared2D()<=105.*105.;
                Visit.Consent=Interest>=0. && Now-Interest>=.7;
                return Visit;
            }

            Tabby::FVisit AtHome(double Now,FVector Eye,FVector Aim,const FLounge& Room) const
            {
                Tabby::FVisit Visit;
                Visit.Place=Tabby::EPlace::Inside;
                Visit.Begin=Begin;
                Visit.Present=Visit.Settled=true;
                Visit.HandsFree=HandsFree;
                const FVector Target=Room.PetPoint();
                const FVector ToCat=Target-Eye;
                const double Along=ToCat|Aim;
                // The interaction is on the room side (living room or bedroom), never through the glass.
                Visit.ClearSight=Eye.X<=7. && Eye.Y>=-200. && Eye.Y<=647. && Along>0. &&
                    Along<230. && Room.Leap==0. && (ToCat-Aim*Along).SizeSquared()<22.*22. &&
                    Room.Clear(Eye,Target,0.);
                Visit.InReach=ToCat.SizeSquared2D()<=105.*105.;
                Visit.Consent=Interest>=0. && Now-Interest>=.7;
                return Visit;
            }

            bool Offer(const Tabby::FBond& Bond,const Tabby::FVisit& Visit,double Now,
                bool Pressed,FString& Prompt,FString& Status)
            {
                if(!Visit.ClearSight || !Visit.HandsFree) return false;
                Prompt.Reset();
                if(Visit.Eating) Status=TEXT("The tabby is eating");
                else if(Gesture>=0.)
                    Status=Action==Tabby::EContact::HandSniff ? TEXT("Hold still for a sniff") :
                        Action==Tabby::EContact::Pet ? TEXT("A gentle stroke") : TEXT("A quiet hello");
                else if(Now-Reaction<1.6)
                {
                    if(Action==Tabby::EContact::Pet)
                        Status=FString::Printf(TEXT("%s leans into the stroke"),
                            Bond.Name[0] ? ANSI_TO_TCHAR(Bond.Name.data()) : TEXT("The tabby"));
                    else Status=Action==Tabby::EContact::HandSniff ? TEXT("A sniff, then a nudge") : TEXT("A slow blink");
                }
                else if(!Visit.Settled) return false;
                else if(Bond.LastAdvance>=Begin && Bond.Trust<Tabby::ETrust::Guest)
                    Status=Bond.Trust==Tabby::ETrust::Familiar ? TEXT("Next visit, offer your hand") :
                        TEXT("Next visit, wait for a nudge");
                else if(Bond.Trust!=Tabby::ETrust::Shy && !Visit.InReach)
                    Status=TEXT("Come a little closer");
                else if(Bond.Trust>=Tabby::ETrust::Friendly && !Visit.Consent)
                    Status=TEXT("Wait for the tabby to lean in");
                else
                {
                    const auto Choice=Bond.Trust==Tabby::ETrust::Shy ? Tabby::EContact::QuietGreeting :
                        Bond.Trust==Tabby::ETrust::Familiar ? Tabby::EContact::HandSniff : Tabby::EContact::Pet;
                    Prompt=Choice==Tabby::EContact::QuietGreeting ? TEXT("Greet the tabby quietly") :
                        Choice==Tabby::EContact::HandSniff ? TEXT("Offer an empty hand") : TEXT("Pet the tabby");
                    if(Pressed) { Action=Choice; Gesture=Now; }
                }
                return true;
            }
        };

        struct FTabby
        {
            Yard::FCoat Caramel,Cream,Stripe,Ink,Iris,Blush;
            double SampleTime=-1.;
            double LastPace=0.;
            bool bRoomLight=false;
            FVector PreviousFoot=FVector::ZeroVector;
            void Setup(const Yard::FPalette& Art)
            {
                Caramel.Mesh=Art.Create(Art.Sphere,{.413f,.173f,.062f});
                Cream.Mesh=Art.Create(Art.Sphere,{.738f,.638f,.492f});
                Caramel.Mesh->SetCastShadow(true);
                Cream.Mesh->SetCastShadow(true);
                Stripe.Mesh=Art.Create(Art.Sphere,{.182f,.061f,.021f});
                // The dark tail bands carry whole joints. Leaving the
                // stripe batch unshadowed cut daylight gaps into the tail.
                Stripe.Mesh->SetCastShadow(true);
                Ink.Mesh=Art.Create(Art.Sphere,{.016f,.012f,.009f});
                Iris.Mesh=Art.Create(Art.Sphere,{.29f,.365f,.125f});
                Blush.Mesh=Art.Create(Art.Sphere,{.482f,.169f,.121f});
                Caramel.Surface(.34f,.78f,.42f);
                Cream.Surface(.27f,.82f,.36f);
                Stripe.Surface(.31f,.77f,.41f);
                Ink.Surface(0.f,.31f,.04f);
                Iris.Surface(0.f,.22f,.11f);
                Blush.Surface(0.f,.52f,.19f);
            }
            void Finish(bool Continuous=false)
            {
                // The component stays still while the individual joints move.
                // Supply their previous pose to temporal reconstruction.
                for (auto* Coat : {&Caramel,&Cream,&Stripe,&Ink,&Iris,&Blush}) Coat->Finish(true,Continuous);
                if(!Caramel.bShowing) SampleTime=-1.;
            }
            // Inner panel of FCloth::Cover in Apartment.cpp, away from the
            // hems. Undo the lateral ripple to sample the cloth at each paw.
            static double QuiltTop(FVector P)
            {
                const double S=(P.X+426.)/1.316;
                const double Y=P.Y-.68*FMath::Sin(S*.26+(P.Y-395.)*3./147.);
                const double U=(Y-395.)*2.*UE_DOUBLE_PI/147.;
                const double Flute=FMath::Sin(Y*.31+.09*S)+.52*FMath::Cos(.51*Y-.15*S);
                const double Billow=1.2*FMath::Sin(.08*Y+.063*S)+.74*Flute;
                const double Lines=.53*FMath::Pow(.5+.5*FMath::Cos(U*8.),7.)+
                    .42*FMath::Pow(.5+.5*FMath::Cos(S*UE_DOUBLE_PI/7.),7.);
                return 50.2+.58*Billow-Lines+1.3*FMath::Cos(Y*.132+S*.081)*FMath::Sin(U);
            }
            void Pose(FVector Foot,double Yaw,double T,double Pace,double Lean,double Look,double Stride,
                const FEncounter& Greeting,bool Reduced,double Rest=0.,double Leap=0.)
            {
                const bool Inside=Foot.X<65.;
                if(Inside!=bRoomLight)
                {
                    bRoomLight=Inside;
                    for(auto* Coat : {&Caramel,&Cream,&Stripe,&Ink,&Iris,&Blush})
                        Coat->Mesh->SetLightingChannels(Inside,Inside,!Inside);
                }
                const double Elapsed=T-SampleTime;
                const bool Continuous=SampleTime>=0. && Elapsed>0. && Elapsed<.25
                    && FVector::DistSquared(Foot,PreviousFoot)<FMath::Square(3.+180.*Elapsed);
                // Settle the raised paw when a person or door stops the walk.
                // Never advance the route or the bond to finish an animation.
                if(Continuous) Pace=FMath::Max(Pace,LastPace-Elapsed*7.);
                LastPace=Pace;
                const double Motion=Reduced ? .3 : 1.;
                const double Sway=Motion*(Pace*.56*FMath::Sin(Stride*2.)+.23*FMath::Cos(T*3.2));
                const double Roll=Motion*Pace*FMath::Sin(Stride);
                // Ease the visual pose onto the soft quilt. Keep the route
                // and interaction target at their saved landing height.
                const double Bedding=Foot.Z>48. ? Stray::Ease(365.,387.,-Foot.X) : 0.;
                constexpr double Settle=1.55;
                const FTransform Body(FRotator(0,Yaw,0),Foot-FVector(0.,0.,Settle*Bedding));
                const double Back=20.+Sway-10.6*Rest;
                const double Tuck=FMath::Sin(UE_DOUBLE_PI*Leap);
                const FTransform Spine=FTransform(FRotator(-8.*Lean,1.6*Roll,2.4*Roll),{0,.36*Roll,Back})*Body;
                Caramel.Piece(Spine,{0,0,0},{40.,14.8,15.8});
                Cream.Piece(Spine,{5.,0,-4.45},{24.,12.9,8.4});
                Caramel.Piece(Spine,{-11.,0,.42},{17.,15.3,15.1});
                Caramel.Piece(Spine,{10.,0,.15},{15.,14.1,15.4});
                Stripe.Piece(Spine,{-1.,0,7.42},{29.,2.07,1.24});
                for(double S:{-1.,1.})
                {
                    // Follow each rounded flank from the spine. Two low arcs
                    // per stripe avoid the old raised bars in the overhead view.
                    for(int I=0;I<4;++I)
                    {
                        const double X=-10.24+6.69*I+S*.48;
                        const double Scale=FMath::Sqrt(1.-FMath::Square(X/20.));
                        const double Ry=I==0 ? 7.58 : I==3 ? 7. : 7.4*Scale;
                        const double Rz=I==0 ? 7.49 : I==3 ? 7.64 : 7.9*Scale;
                        const double Offset=I==0 ? .42 : I==3 ? .15 : 0.;
                        const auto Flank=[&](double Angle)
                        {
                            return FVector(X-.75*Angle+1.28*FMath::Sin(Angle*2.),
                                S*Ry*FMath::Sin(Angle),Offset+Rz*FMath::Cos(Angle));
                        };
                        const double End=1.36-.16*(I%2)+.09*S;
                        const FVector Bend=Flank(End*.52);
                        Stripe.Taper(Spine,Flank(.02),Bend,1.47-.14*(I%2),1.27);
                        Stripe.Taper(Spine,Bend,Flank(End),.95,1.15);
                        if(I==1 || I==2)
                        {
                            // A broken fork hugs each flank. It keeps the coat
                            // from reading as four identical bands in profile.
                            Stripe.Taper(Spine,Bend,Flank(End-.18)+FVector(-1.66,0.,-.06),.57,.63);
                        }
                    }
                    for(double F:{-1.,1.})
                    {
                        // The route supplies one turn per 44 cm. During
                        // stance, subtract exactly the distance travelled.
                        // Stagger hind paws to leave room for the front toes.
                        const double Phase=FMath::Fmod(Stride/(2.*UE_DOUBLE_PI)
                            +(F*S<0. ? .5 : 0.)+(F<0. ? .18 : 0.),1.);
                        const double Swing=FMath::Max(0.,Phase*2.-1.);
                        const double Reach=Pace*(Phase<.5 ? 11.-44.*Phase : -11.*FMath::Cos(UE_DOUBLE_PI*Swing));
                        const double Step=Pace*3.9*FMath::Square(FMath::Sin(UE_DOUBLE_PI*Swing));
                        const FVector Hip(F*11.+.18*Reach,S*4.6,Back-Lean*F*1.6+.22*Step);
                        FVector Toe(F*11.+Reach+1.2+Rest*5.,S*4.6,1.975+Step+Tuck*5.);
                        if(Bedding>0.)
                            Toe.Z+=Bedding*(QuiltTop(Body.TransformPosition(Toe))-51.+Settle-.32);
                        const FVector Knee=(Hip+Toe)*.5+FVector(-F*(2.1+.5*Step+Rest*5.+Tuck*2.),0,0.);
                        const auto Leg=[&](Yard::FCoat& C,FVector A,FVector B,double W){
                            C.Piece(Body,(A+B)*.5,{(A-B).Size()+W*.66,W,W},(B-A).Rotation());
                        };
                        const FVector Ankle=Toe+FVector(F<0. ? -2.35 : -.92,0.,3.45);
                        Leg(Caramel,Hip,Knee,F<0. ? 8.4 : 5.7);
                        Leg(Caramel,Knee,Ankle,4.68);
                        Leg(Cream,Ankle,Toe,3.98);
                        Cream.Piece(Body,Toe,{6.4,4.68,3.95});
                        // Rounded toe tips and shoulder blade stay in the
                        // original coat batches and share the paw velocity.
                        for(double D:{-1.,1.})
                            Cream.Piece(Body,Toe+FVector(1.85,D*.83,-.66),{3.12,2.26,2.56});
                        if(F>0.)
                            Caramel.Piece(Body,Hip+FVector(-1.1,S*.37,1.16),{7.6,5.1,10.6},
                                {21.+Reach*.9,0.,S*5.});
                    }
                }
                const double Nod=Lean*(1.+.044*FMath::Sin(T*6.5));
                const FVector Jaw(18.+Nod*5.+Greeting.Stretch*2.5-Rest*2.,Greeting.Turn*.06+Greeting.Cheek*1.7,
                    29.+Sway*.55-Nod*13.8+Greeting.Stretch*2.-Rest*17.6);
                const FVector Withers(11.,0.,Back-1.6*Lean);
                Caramel.Piece(Body,(Withers+Jaw)*.5,{(Jaw-Withers).Size()+6.,12.7,12.4},(Jaw-Withers).Rotation());
                Cream.Piece(Body,(Withers+Jaw)*.5+FVector(1.55,0,-2.9),{15.7,10.1,9.1},(Jaw-Withers).Rotation());
                const auto Head=FTransform(FRotator(9.*Look-47.*Nod+Greeting.Stretch*16.,
                    Look*28.+Greeting.Turn+Rest*24.,3.*Look+Greeting.Cheek*20.+Rest*9.),Jaw)*Body;
                Caramel.Piece(Head,{0,0,0},{15.1,16.35,14.45});
                Cream.Piece(Head,{4.,0,-2.5},{8.7,12.65,7.85});
                for(int I=-1;I<2;++I)
                    Stripe.Piece(Head,{4.39,I*2.,5.33},{5.86,1.05,1.25},{-42.,I*13.,0.});
                const double Blink=.06+.94*(1.-Rest)*(1.-Greeting.CloseEyes)*
                    FMath::SmoothStep(.015,.12,FMath::Abs(FMath::Fmod(T,4.3)-.12));
                for(double S:{-1.,1.})
                {
                    // A brief, independent ear turn while listening. Keep
                    // the whiskers, eyes and nose on the shared head pose.
                    const double Listen=FMath::Fmod(T+(S<0. ? 1.74 : 4.12),S<0. ? 6.7 : 8.9);
                    const double Flick=Motion*(1.-Lean)*(Stray::Ease(.1,.2,Listen)-Stray::Ease(.21,.47,Listen));
                    const FTransform Ear=FTransform(FRotator(10.-8.*Flick,S*(19.+5.*Look+21.*Flick),
                        S*(12.+9.*Flick)),{-1.,S*5.54,4.5})*Head;
                    Caramel.Piece(Ear,{0,0,.82},{4.22,6.65,6.54});
                    Caramel.Piece(Ear,{-.16,.94*S,2.56},{3.13,3.8,7.42},{6.,0.,S*11.});
                    Caramel.Piece(Ear,{.58,-.64*S,2.43},{2.43,2.46,8.15},{9.,0.,S*33.});
                    Blush.Piece(Ear,{1.52,.19*S,2.1},{1.21,3.52,5.1},{13.,0.,S*16.});
                    Stripe.Taper(Ear,{.6,1.91*S,2.09},{-.6,2.27*S,6.14},.84,.75);
                    Cream.Taper(Ear,{1.9,-.47*S,.56},{2.22,.44*S,3.46},.49,.36);
                    // Pale furnishings overlap the inner ear and follow its
                    // existing twitch. No extra joints or coat batches.
                    Cream.Taper(Ear,{1.69,-.86*S,1.05},{2.38,.23*S,2.51},.27,.26);
                    Cream.Taper(Ear,{1.73,1.24*S,1.21},{2.03,.92*S,3.69},.35,.28);
                    Stripe.Piece(Head,{2.57,S*7.29,.22},{6.65,1.34,1.32},{9.,-S*21.,0.});
                    // Short guard hairs sweep back from the cheek into the
                    // ruff. Keep them local to the skull through the bowl pose.
                    Caramel.Taper(Head,{2.6,S*6.5,-.86},{-3.62,S*8.64,-1.92},1.92,2.36);
                    Stripe.Taper(Head,{3.78,S*6.22,-.91},{-2.54,S*8.79,-2.27},1.1,.86);
                    Cream.Taper(Head,{4.97,S*4.77,-2.67},{-.92,S*7.3,-4.53},1.61,1.98);
                    Caramel.Taper(Head,{2.27,S*7.03,.39},{-3.48,S*8.88,-.69},.82,1.21);
                    Cream.Taper(Head,{3.21,S*5.85,-2.84},{-2.42,S*7.53,-3.62},.78,.94);
                    Cream.Taper(Head,{5.45,S*3.91,2.94},{3.38,S*5.24,5.84},.12,.094);
                    const FTransform Eye=FTransform(FRotator(0.,S*26.,-S*9.),{6.38,S*3.75,.88})*Head;
                    Ink.Piece(Eye,{0,0,0},{1.53,3.66,.24+2.67*Blink});
                    Iris.Piece(Eye,{.26,0,0},{1.34,3.14,2.43*Blink});
                    Ink.Piece(Eye,{.86,0,0},{.39,.86,2.23*Blink});
                    Cream.Piece(Eye,{1.,S*.29,.5*Blink},{.24,.38,.38*Blink});
                    Ink.Taper(Eye,{.54,-S*.39,1.2*Blink},{-.09,S*2.34,.42*Blink},.38,.25);
                    Cream.Piece(Head,{7.1,S*1.95,-2.55},{4.5,4.98,4.4});
                    Ink.Taper(Head,{8.89,0,-2.96},{9.08,S*1.23,-3.58},.16,.18);
                    for(int I=-1;I<=1;++I)
                    {
                        // A tapered pair shares one bend. Sweep the tips away
                        // from the food when leaning down to eat.
                        const FVector Follicle(9.16-.1*I*I,S*(2.85-.21*I),-2.52+I*.53);
                        const FVector Bend(8.76+.54*I,S*6.41,-2.53+I*1.02+.36*Nod);
                        const FVector Tip(6.43+.82*I,S*(10.85+.57*I),-3.39+I*1.66+1.33*Nod);
                        Stripe.Piece(Head,Follicle,{.29,.33,.31});
                        Cream.Taper(Head,Follicle,Bend,.165,.14);
                        Cream.Taper(Head,Bend,Tip,.104,.093);
                    }
                }
                Ink.Taper(Head,{9.04,0,-1.86},{8.89,0,-2.96},.19,.17);
                Blush.Piece(Head,{9.03,0,-1.42},{1.12,2.4,1.46});
                const FVector Base=Spine.TransformPosition({-14.,0.,2.});
                FVector Last=Body.InverseTransformPosition(Base);
                const FVector Root=Last;
                // Smooth 28-segment continuous silky tabby tail (eliminates bead joints).
                for(int I=0;I<28;++I)
                {
                    const double U=(I+1.)/28.;
                    const double Wave=Motion*(5.6*FMath::Sin(T*1.65-U*2.7)+
                        Pace*2.4*FMath::Sin(Stride-2.1*U)+1.7*U*FMath::Sin(T*3.1-U*4.3));
                    const FVector Raised=Root+FVector(-17.*FMath::Sin(2.8*U)-10.*U*U*Pace,
                        U*Wave,U*28.-U*U*(8.*Lean+6.*Pace));
                    const FVector Curled=Root+FVector(-8.*FMath::Sin(UE_DOUBLE_PI*U)+20.*U*U,
                        -11.*FMath::Sin(U*1.85),-9.*FMath::Sin(U*1.56));
                    const FVector Next=FMath::Lerp(Raised,Curled,Rest);
                    const double Width=4.72-U*1.78;
                    const bool TipCream=I>=24;
                    const bool Band=(I%7)<3;
                    (TipCream ? Cream : Band ? Stripe : Caramel).Piece(Body,(Last+Next)*.5,
                        {(Next-Last).Size()+Width*1.28,Width,Width},(Next-Last).Rotation());
                    Last=Next;
                }
                // Sleep, a hidden visit or a reset at the gate must never
                // project the old cat across the courtyard on reappearance.
                SampleTime=T;
                PreviousFoot=Foot;
                Finish(Continuous);
            }
        };
    }

    struct FNeighborhood::FScene
    {
        Lot::FTabby Cat;
        Lot::FLounge Lounge;
        USceneComponent* Ball=nullptr;
        double PlayAge=-1.,RestUntil=-1.;
        FVector PlayBase{},BallFrom{};
        double Roll=0.;
        // Keep the chase on one clear strip of floor or on the quilt.
        double PlayLane() const
        {
            if(PlayAge>=0. || Now<RestUntil || Lounge.Editing || Lounge.Leap>0. ||
               Lounge.Sleep>0. || Lounge.Nap>0. || Relationship.Trust!=Tabby::ETrust::Adopted) return 0.;
            for(double Side : {1.,-1.})
            {
                const FVector End=Lounge.Foot+FVector(0.,Side*78.,0.);
                if(End.Y>=-165. && End.Y<=627. && Lounge.Clear(Lounge.Foot,End,30.)) return Side;
            }
            return 0.;
        }
        void EndChase()
        {
            if(PlayAge<0.) return;
            Lounge.Foot=PlayBase;
            Lounge.Wake();
            PlayAge=-1.;
            RestUntil=Now+3.;
            Ball->SetVisibility(false,true);
        }
        double Chase(double Dt,bool Reduced)
        {
            PlayAge+=Dt;
            const double T=PlayAge;
            if(T>=4.7) {EndChase();return 0.;}
            const auto Prior=Lounge.Foot;
            const FVector Along(0.,Roll,0.);
            const double Run=Stray::Ease(.85,1.55,T)-Stray::Ease(2.85,3.65,T);
            Lounge.Foot=PlayBase+Along*(Run*36.);
            Lounge.Turn(T<1.95 ? Roll*90. : T<3.7 ? -Roll*90. : PlayBase.Z>50. ? 0. : -90.,Dt);
            const double Length=FVector::Dist2D(Prior,Lounge.Foot);
            Lounge.Distance+=Length;
            // Toss, two small bounces, then bat the ball back toward the player.
            const double Flight=FMath::Min(1.,T/.67);
            const double Back=Stray::Ease(1.8,3.45,T);
            const double Lift=Reduced ? 0. : 34.*4.*Flight*(1.-Flight)+
                (T>.67 && T<1.15 ? 10.*FMath::Abs(FMath::Sin((T-.67)*UE_DOUBLE_PI/.24))*(1.15-T)/.48 : 0.);
            const FVector Goal=PlayBase+Along*(78.-86.*Back)+FVector(15.+22.*Back,0.,4.);
            const FVector At=FMath::Lerp(BallFrom,Goal,Flight)+FVector(0.,0.,Lift);
            Ball->SetRelativeLocationAndRotation(At,FRotator(0.,0.,Reduced ? 0. : 360.*Roll*(Back-Flight)));
            Ball->SetRelativeScale3D(FVector(1.-Stray::Ease(4.3,4.7,T)));
            return FMath::Min(1.,Length/FMath::Max(.001,Dt*58.));
        }
        USceneComponent *Door=nullptr,*Tin=nullptr;
        // Shelf vacancies persist separately from the cat tins, which are
        // charged to the simulation inventory only at the bowl.
        USceneComponent* Snacks[6]{};
        USceneComponent* JuiceCaps[3]{};
        static constexpr int32 Sparkling=5;
        static constexpr double CapRelease=.96, OpenPause=1.50;
        USceneComponent* Dew[3]{};
        USceneComponent *Fizz=nullptr,*Froth=nullptr;
        uint8 Vacancies=0;
        bool EmptySlot(int32 Slot) const { return (Vacancies & (1u<<Slot))!=0; }
        int32 Serving=INDEX_NONE;
        double ServingTime=0.;
        static FVector Shelf(int32 Slot)
        {
            return {-104.+12.*(Slot%3),167.,Slot<3 ? 41.22 : 14.68};
        }
        // Flatten artwork onto a cylindrical sleeve. A tangent-aligned print
        // keeps the outside toes of the paw in contact at oblique angles.
        static void StampOval(InteriorJoinery::FSurface& Shape,FVector P,double R,
            double X,double Z,double Width,double Height,double Tilt=0.)
        {
            constexpr int32 Steps=12;
            for(int32 Row=0;Row<2;++Row)
            for(int32 J=0;J<=Steps;++J)
            {
                const double A=UE_DOUBLE_PI*J/Steps;
                const double U=-FMath::Cos(A),V=(Row ? 1. : -1.)*FMath::Sin(A);
                const double Angle=(X+Width*U)/R;
                const FVector N(FMath::Sin(Angle),-FMath::Cos(Angle),0.);
                Shape.Vertex(P+N*R+FVector(0.,0.,Z+Height*V+Tilt*U),N,{-N.Y,N.X,0.},J,Steps,Row);
            }
        }
        void ColdShelf(const Yard::FPalette& Art)
        {
            using InteriorJoinery::FSurface;
            KitchenGeometry::FBuilder Maker{Art.Owner,Art.Paint,nullptr};
            auto* Root=Art.Owner->GetRootComponent();
            auto* LabelFinish=Maker.Finish({.91f,.842f,.661f},.62f);
            auto* TrimFinish=Maker.Finish({.036f,.195f,.174f},.41f);
            auto* RimFinish=Maker.Finish({.5f,.51f,.475f},.29f,.78f);
            FSurface Board,Trim,Preserve,Relish,Lids;
            // Creased gable, folded fin, twist closure and a milk drop.
            const FVector Milk(-104.,172.,62.68);
            Board.Housing(Milk+FVector(0.,0.,7.34),{9.,9.,14.68},.19);
            Trim.Housing(Milk+FVector(0.,0.,2.22),{9.06,9.06,2.93},.18);
            for(double Side:{-1.,1.})
            {
                const int32 Start=Board.Points.Num();
                Board.Housing({},{5.89,8.98,.24},.095);
                Board.Pose(Start,Milk+FVector(2.24*Side,0.,16.44),{-38.7*Side,0.,0.});
                // Triangle tucked under the two sloping panels.
                const FVector N(0.,Side,0.);
                for(int32 Row=0;Row<2;++Row)
                for(int32 J=0;J<=1;++J)
                    Board.Vertex(Milk+FVector(Side*(1.-2.*J)*(Row?.08:4.46),Side*4.41,Row?18.28:14.62),
                        N,{-Side,0.,0.},J,1,Row);
            }
            Trim.Housing(Milk+FVector(0.,0.,18.81),{.32,9.,1.21},.10);
            const int32 CapFirst=Trim.Points.Num();
            Trim.Revolve({},{{1.45,-.14},{1.47,.12},{1.23,.19},{1.28,.32},{1.28,.89},
                {1.16,.98},{0.,.98}},20);
            Trim.Pose(CapFirst,Milk+FVector(2.24,-.67,16.55),{-38.7,0.,0.});
            for(int32 Row=0;Row<=12;++Row)
            {
                const double T=Row/12.,Span=2.12*FMath::Sin(UE_DOUBLE_PI*FMath::Sqrt(T));
                for(int32 J=0;J<=1;++J)
                    Trim.Vertex(Milk+FVector((2.*J-1.)*Span,-4.524,6.91+6.03*T),
                        -FVector::RightVector,FVector::ForwardVector,J,1,Row);
            }
            for(double Z:{4.39,5.01})
                Trim.Tube({Milk+FVector(-3.11,-4.51,Z),Milk+FVector(3.11,-4.51,Z)},.093,FVector::UpVector,5);
            // Jam and relish jars sit at different depths. Roll the glass
            // heel into a shoulder below a crimped, inset screw lid.
            for(int32 J=0;J<2;++J)
            {
                const FVector P(J ? -82. : -94.,J ? 181.6 : 176.,62.68);
                const double H=J?15.67:12.82;
                FSurface& Fill=J ? Preserve : Relish;
                Fill.Revolve(P,{{0.,.21},{3.71,0.},{4.29,.13},{4.59,.51},{4.62,1.1},
                    {4.53,1.39},{4.53,H-2.84},{4.59,H-2.53},{4.46,H-2.09},
                    {3.63,H-1.38},{3.53,H-.92},{3.64,H-.73}},24);
                Board.Revolve(P,{{4.575,2.57},{4.575,H-3.42}},24);
                Lids.Revolve(P,{{3.47,H-1.06},{3.97,H-1.06},{4.09,H-.89},{4.02,H-.69},
                    {4.02,H-.08},{3.86,H+.08},{3.44,H+.08},{3.27,H-.055},{0.,H-.055}},24);
                for(int32 K=0;K<18;++K)
                {
                    const double A=K*UE_DOUBLE_PI/9.;
                    const FVector Lip=P+FVector(4.02*FMath::Cos(A),4.02*FMath::Sin(A),H-.59);
                    Lids.Tube({Lip,Lip+FVector(0.,0.,.44)},.071,FVector::RightVector,4);
                }
                const double Mid=H*.5-.73;
                for(double Z:{2.89,H-3.76}) Fill.Revolve(P,{{4.61,Z-.11},{4.61,Z+.11}},24);
                for(double S:{-1.,1.})
                    StampOval(Fill,P,4.63,S*.93,Mid,.99,J ? 1.2 : .52,S*(J ? .24 : .72));
                StampOval(Trim,P,4.65,.22,Mid+1.57,.82,.28,.21);
            }
            Maker.Skin(Root,LabelFinish,Board);
            Maker.Skin(Root,TrimFinish,Trim);
            Maker.Skin(Root,Maker.Finish({.36f,.031f,.019f},.18f),Preserve);
            Maker.Skin(Root,Maker.Finish({.145f,.225f,.04f},.205f),Relish);
            Maker.Skin(Root,RimFinish,Lids);
            // The entire label and pull ring travel with the respective
            // stock and carry roots, including hide/show on pickup.
            for(int32 K=0;K<2;++K)
            {
                USceneComponent* Mount=K ? Tin : static_cast<USceneComponent*>(Stock);
                const FVector P=K ? FVector::ZeroVector : FVector(-84.,168.,67.25);
                const double R=K?4.25:5.35,H=K?3.55:4.43;
                FSurface Print,Metal;
                StampOval(Print,P,R+.053,0.,-.51,R*.29,H*.22);
                for(int32 J=0;J<4;++J)
                    StampOval(Print,P,R+.054,(J-1.5)*R*.218,J==1 || J==2 ? H*.31 : H*.19,
                        R*.084,H*.124,(1.5-J)*.091);
                for(double S:{-1.,1.})
                {
                    const double Z=S*H*.71;
                    Print.Revolve(P,{{R+.043,Z-.09},{R+.043,Z+.09}},32);
                    Metal.Ring(P+FVector(0.,0.,S*H),R+.025,.139,32);
                }
                Metal.Revolve(P,{{R-.06,H-.19},{R-.05,H+.04},{R-.26,H+.09},
                    {R-.48,H+.016},{R-.67,H+.05},{0.,H+.05}},32);
                Metal.Bead(P+FVector(0.,.89,H+.14),.31,.16);
                TArray<FVector> Pull;
                for(int32 J=0;J<=18;++J)
                {
                    const double A=J*UE_DOUBLE_PI/9.;
                    Pull.Add(P+FVector(.83*FMath::Cos(A),-.31+1.26*FMath::Sin(A),H+.15));
                }
                Metal.Tube(Pull,.124,FVector::UpVector,6);
                Maker.Skin(Mount,RimFinish,Metal);
                Maker.Skin(Mount,LabelFinish,Print);
            }
        }
        // The beads start just inside the sleeve. As they push through, the
        // larger ones appear first. Keep both the film and its tiny highlights
        // on the actual faceted bottle, including where the shoulder widens.
        void Chill(const KitchenGeometry::FBuilder& Maker)
        {
            using InteriorJoinery::FSurface;
            FSurface Drops,Glints,Bubbles,Collar;
            FRandomStream Seed(5221);
            for(int32 J=0;J<63;++J)
            {
                const double A=(J%9-4)*.30+Seed.FRandRange(-.106f,.106f);
                const bool Shoulder=J>=45;
                const double Z=(Shoulder ? 12.06+(J/9-5)*.96 : 3.46+(J/9)*1.57)+
                    Seed.FRandRange(-.29f,.29f);
                constexpr double HalfSide=UE_DOUBLE_PI/24.;
                const double Facet=FMath::Fmod(A+UE_DOUBLE_PI,2.*HalfSide)-HalfSide;
                const double R=(Shoulder ? 3.58 : 3.49)*FMath::Cos(HalfSide)/FMath::Cos(Facet);
                const double Size=Seed.FRandRange(.05f,.16f);
                const FVector N(FMath::Sin(A),-FMath::Cos(A),0.);
                const FVector P=N*(R-.014)+FVector(0.,0.,Z);
                const int32 First=Drops.Points.Num();
                Drops.Revolve({},{{Size,0.},{.91*Size,.35*Size},{.56*Size,.66*Size},{0.,.78*Size}},8);
                Drops.Pose(First,P,{-90.,FMath::RadiansToDegrees(A)-90.,0.});
                if(Size>.09)
                    Glints.Bead(P+N*(.70*Size)+FVector(0.,0.,.42*Size),Size*.26,Size*.18);
            }
            auto* Film=Maker.Finish({.29f,.55f,.67f,.32f},.09f);
            auto* Glint=Maker.Finish({.88f,.98f,1.f,.77f},.11f);
            for(int32 I=0;I<3;++I)
            {
                auto* Beads=Maker.Skin(Snacks[3+I],Film,Drops);
                Beads->SetTranslucentSortPriority(1);
                Maker.Skin(Beads,Glint,Glints)->SetTranslucentSortPriority(2);
                Dew[I]=Beads;
            }
            // A short head rises out of the hollow neck and settles. A
            // smaller spray separates from the surface as the lid releases.
            for(int32 J=0;J<36;++J)
            {
                const double A=J*2.4,R=1.24*FMath::Sqrt(J/36.);
                Collar.Bead({R*FMath::Cos(A),R*FMath::Sin(A),Seed.FRandRange(-.12f,.12f)},
                    Seed.FRandRange(.18f,.29f),.24);
                if(J<16) Bubbles.Bead({R*FMath::Cos(A),R*FMath::Sin(A),Seed.FRandRange(0.f,1.27f)},
                    Seed.FRandRange(.037f,.089f),.063);
            }
            Froth=Maker.Skin(Snacks[Sparkling],Maker.Finish({1.f,.76f,.38f},.19f),Collar);
            Fizz=Maker.Skin(Snacks[Sparkling],Glint,Bubbles);
        }
        void StockSnacks(const Yard::FPalette& Art)
        {
            using InteriorJoinery::FSurface;
            KitchenGeometry::FBuilder Maker{Art.Owner,Art.Paint,LoadObject<UMaterialInterface>(nullptr,
                TEXT("/Engine/EngineDebugMaterials/M_SimpleUnlitTranslucent.M_SimpleUnlitTranslucent"))};
            auto* Stem=Maker.Finish({.115f,.052f,.014f},.75f);
            auto* Green=Maker.Finish({.065f,.245f,.031f},.43f);
            auto* Juice=Maker.Finish({.97f,.322f,.022f},.22f);
            auto* Paper=Maker.Finish({.96f,.894f,.675f},.6f);
            const FLinearColor Skin[]={{.55f,.016f,.013f},{.732f,.048f,.018f},{.36f,.57f,.025f}};
            FSurface Apple,Twig,Leaf,Bottle,Wrap,Ink,Cap;
            Apple.Revolve({},{{0.,.64},{1.22,.11},{1.86,0.},{2.49,.21},{3.24,.97},
                {4.02,2.6},{4.43,4.32},{4.39,5.6},{4.02,6.57},{3.48,7.21},
                {2.66,7.62},{1.9,7.68},{1.16,7.37},{.54,6.89},{0.,6.54}},25);
            for(FVector& P:Apple.Points)
            {
                const double Lobe=FMath::Cos(5.*FMath::Atan2(P.Y,P.X));
                P.X*=1.+.032*Lobe;
                P.Y*=.97+.032*Lobe;
                P.Z+=.16*Lobe*FMath::SmoothStep(5.,7.5,P.Z);
            }
            Twig.Tube({{0.,0.,6.36},{.14,.06,7.87},{.67,.18,9.11}},.17,FVector::RightVector,7);
            Twig.Bead({.67,.18,9.11},.17,.09);
            Leaf.Bead({},1.,.11);
            for(FVector& P:Leaf.Points)
            {
                P.Z+=.24*(1.-P.X*P.X)-.21*FMath::Abs(P.Y);
                P.X*=2.15;
            }
            Leaf.Pose(0,{2.42,.05,8.86},{15.,-8.,-22.});
            Twig.Tube({{.56,.1,8.52},{2.45,.17,9.23},{4.15,.09,9.47}},.05,FVector::RightVector,5);

            // Short juice bottles with a stepped heel, a narrow open neck
            // under a removable cap and a citrus print on a paper wrap.
            Bottle.Revolve({},{{0.,.34},{2.94,0.},{3.34,.15},{3.55,.57},{3.57,1.74},
                {3.46,2.1},{3.46,11.34},{3.58,11.6},{3.58,13.61},{3.46,14.29},
                {3.14,14.84},{2.1,15.95},{1.78,16.6},{1.76,18.27},{1.95,18.39},
                {1.95,18.7},{1.76,18.78},{1.76,19.89},{1.81,20.03},{1.74,20.19},
                {1.47,20.22},{1.42,20.08},{1.42,18.14},{0.,18.14}},24);
            Wrap.Revolve({},{{3.49,2.29},{3.49,11.19}},24);
            for(double Z:{2.67,10.77}) Ink.Revolve({},{{3.525,Z-.17},{3.525,Z+.17}},24);
            // Curve two thin strips around the same label. Surface normals
            // follow the paper so the artwork doesn't read as a raised bead.
            auto PrintFruit=[](FSurface& Shape,bool Sprig)
            {
                constexpr int32 Steps=20;
                for(int32 Row=0;Row<2;++Row)
                for(int32 J=0;J<=Steps;++J)
                {
                    const double A=UE_DOUBLE_PI*J/Steps;
                    const double U=-FMath::Cos(A),V=FMath::Sin(A)*(Row ? 1. : -1.);
                    const double Angle=Sprig ? .114+.219*U : .449*U;
                    const double Height=Sprig ? 8.13+.33*U+.32*V : 6.15+1.48*V;
                    const FVector N(FMath::Sin(Angle),-FMath::Cos(Angle),0.);
                    Shape.Vertex(N*3.511+FVector(0.,0.,Height),N,{-N.Y,N.X,0.},J,Steps,Row);
                }
            };
            PrintFruit(Bottle,false);
            PrintFruit(Ink,true);
            Cap.Revolve({},{{1.77,18.86},{2.01,18.86},{2.02,20.44},{1.9,20.61},{0.,20.61}},24);
            Ink.Revolve({},{{1.93,18.39},{2.,18.46},{2.,18.69},{1.88,18.78}},24);
            for(int32 J=0;J<24;++J)
            {
                const double A=J*UE_DOUBLE_PI/12.;
                const FVector P(2.01*FMath::Cos(A),2.01*FMath::Sin(A),19.09);
                Cap.Tube({P,P+FVector(0.,0.,1.19)},.043,FVector::RightVector,4);
            }
            // A cut orange with six pale dividers printed on its curved face.
            for(int32 J=0;J<6;++J)
            {
                const double A=J*UE_DOUBLE_PI/3.+.13;
                TArray<FVector> Pith;
                for(int32 K=0;K<=4;++K)
                {
                    const double R=.32*K,Angle=R*FMath::Cos(A)/3.54;
                    Pith.Add({3.54*FMath::Sin(Angle),-3.54*FMath::Cos(Angle),6.15+R*FMath::Sin(A)});
                }
                Wrap.Tube(Pith,.047,FVector::RightVector,5);
            }
            for(int32 I=0;I<3;++I)
            {
                auto* FruitRoot=Snacks[I]=Maker.Group(Shelf(I));
                const FRotator Turn(0.,I==0 ? 132. : I==1 ? 31. : -61.,0.);
                Maker.Skin(FruitRoot,Maker.Finish(Skin[I],.315f),Apple)->SetRelativeRotation(Turn);
                Maker.Skin(FruitRoot,Stem,Twig)->SetRelativeRotation(Turn);
                Maker.Skin(FruitRoot,Green,Leaf)->SetRelativeRotation(Turn);
                auto* JuiceRoot=Snacks[I+3]=Maker.Group(Shelf(I+3));
                Maker.Skin(JuiceRoot,Juice,Bottle);
                if(I+3==Sparkling)
                {
                    // Contrasting sleeve, rising printed bubbles and a
                    // hinged closure anchored at the neck's retaining band.
                    auto* Sea=Maker.Finish({.014f,.196f,.226f},.34f);
                    for(int32 J=0;J<7;++J)
                    {
                        const double R=.095+.045*(J%3);
                        StampOval(Ink,{},3.54,(J%2 ? -1. : 1.)*(1.98+.38*(J%3)),5.1+.73*J,R,R);
                    }
                    const FVector Hinge(-1.98,0.,18.91);
                    Ink.Housing(Hinge,{.28,.85,.65},.09);
                    Cap.Revolve({},{{0.,20.38},{1.42,20.38},{1.47,20.25},{1.61,20.25},
                        {1.65,20.37},{1.85,20.32},{1.88,20.16},{1.88,18.86}},24);
                    Cap.Pose(0,-Hinge,FRotator::ZeroRotator);
                    Maker.Skin(JuiceRoot,Sea,Wrap);
                    Maker.Skin(JuiceRoot,Paper,Ink);
                    JuiceCaps[I]=Maker.Skin(JuiceRoot,Sea,Cap);
                    JuiceCaps[I]->SetRelativeLocation(Hinge);
                }
                else
                {
                    Maker.Skin(JuiceRoot,Paper,Wrap);
                    Maker.Skin(JuiceRoot,Green,Ink);
                    JuiceCaps[I]=Maker.Skin(JuiceRoot,Green,Cap);
                }
            }
            Chill(Maker);
        }
        UPointLightComponent* Cold=nullptr;
        Yard::FBatch *Stock=nullptr,*Meal=nullptr;
        bool bOpen=false,bCarry=false,bFed=false,bVisiting=false,bEating=false;
        bool InStock=true;
        double DoorAngle=0.,Now=0.,NextVisit=-1.,LastMeal=-100.,LastPose=-100.,VisitAge=0.;
        bool bWaitingForReturn=false,bMealCounted=false;
        Tabby::FBond Relationship;
        Lot::FEncounter Greeting;
        bool bBondChanged=false;
        bool GateClear=false,SliderClear=false,LandingClear=false;
        double Walked=-1.,TurnTime=0.,OfferAt=-1.;
        bool Homeward() const { return Walked>=0. || Relationship.Trust==Tabby::ETrust::Adopted; }
        bool Inside() const { return Walked>=Lot::Landing; }
        bool LandingOpen() const
        {
            return !Lounge.Editing && LandingClear &&
                Lounge.Clear(Lot::HomePath(Lot::Landing),FVector(28.,615.,0.),36.);
        }
        void Build(const Yard::FPalette& Art)
        {
            using namespace Lot;
            auto Group=[&](FVector Position)
            {
                auto* C=NewObject<USceneComponent>(Art.Owner);
                C->SetupAttachment(Art.Owner->GetRootComponent());
                C->SetRelativeLocation(Position);
                C->RegisterComponent();
                return C;
            };
            Door=Group({-114.,159.,10.});
            Tin=Group(FVector::ZeroVector);
            TArray<FBatch*> FridgeParts;
            const auto Batch=[&](UStaticMesh* Shape,FLinearColor Tone,USceneComponent* Root=nullptr,float Glow=0.f)
            {
                auto* B=Art.Create(Shape,Tone,Glow);
                B->SetLightingChannels(true,true,false);
                if(Root) B->SetupAttachment(Root);
                B->SetVisibility(true);
                FridgeParts.Add(B);
                return B;
            };
            const auto Steel=FLinearColor(.31f,.36f,.37f);
            const auto Pine=FLinearColor(.038f,.235f,.18f);
            const auto Orange=FLinearColor(.89f,.27f,.036f);
            const auto Ivory=FLinearColor(.83f,.8f,.68f);
            Ball=Group(FVector::ZeroVector);
            Put(Batch(Art.Sphere,Orange,Ball),{},{8.,8.,8.});
            auto* Bands=Batch(Art.Sphere,Ivory,Ball);
            Put(Bands,{},{8.15,8.15,1.65},FRotator(0.,0.,32.));
            Put(Bands,{},{8.12,8.12,.78},FRotator(0.,0.,-47.));
            auto* Case=Batch(Art.Cube,{.06f,.074f,.076f});
            auto* Inside=Batch(Art.Cube,{.49f,.592f,.605f},nullptr,.04f);
            auto* Front=Batch(Art.Cube,Steel,Door);
            auto* Handle=Batch(Art.Cube,{.033f,.042f,.042f},Door);
            auto* Badge=Batch(Art.Cube,{.37f,.8f,.7f},Door,.15f);
            auto* Magnet=Batch(Art.Sphere,Orange,Door);
            auto* Pawprint=Batch(Art.Sphere,Ivory,Door);
            Put(Case,{-92.,212.,49.},{44.9,4.,78.});
            for(double X:{-113.,-71.}) Put(Case,{X,186.,49.},{2.8,49.,78.});
            for(double Z:{11.5,86.5}) Put(Case,{-92.,186.,Z},{43.,49.,3.});
            Put(Inside,{-92.,209.,49.},{40.,2.,73.});
            for(double X:{-111.3,-72.7}) Put(Inside,{X,185.,49.},{.8,46.,73.});
            for(double Z:{14.,40.,62.,84.}) Put(Inside,{-92.,185.,Z},{39.,46.,1.36});
            for(double Z:{14.,40.,62.})
            {
                Put(Case,{-92.,161.94,Z},{38.5,.32,.48});
                Put(Inside,{-92.,162.1,Z+.49},{38.6,.72,.38});
                for(double X:{-110.5,-73.5}) Put(Case,{X,185.,Z-1.},{.9,42.,.67});
            }
            Put(Front,{22.,0.,39.},{44.,4.,77.});
            // Gasket and pressed liner stay within the door's original swing.
            for(double X:{2.,42.}) Put(Handle,{X,2.16,39.},{.9,.4,72.});
            for(double Z:{3.,75.}) Put(Handle,{22.,2.16,Z},{41.,.4,.9});
            Put(Front,{22.,2.25,39.},{37.,.54,68.});
            for(double Z:{10.,35.,57.}) Put(Front,{22.,2.6,Z},{35.,.55,1.5});
            Put(Handle,{22.,-2.12,72.},{43.8,.68,8.5});
            for (double X:{31.,39.}) Put(Handle,{X,-4.,51.},{1.36,4.,2.});
            Put(Handle,{35.,-6.,51.},{9.5,1.8,2.4});
            Put(Badge,{7.,-2.62,72.},{5.,.38,1.26});
            Put(Magnet,{13.,-2.4,54.},{10.,1.2,10.});
            Paw(Pawprint,{13.,-3.,53.},2.66);
            for (int I=0;I<14;++I) Put(Handle,{4.+I*2.75,-2.1,5.},{1.47,.51,4.65});
            auto* Print=Batch(Art.Cube,Pine);
            StockSnacks(Art);
            // A low lip and three recesses keep the fruit in place while
            // allowing the aiming ray to reach each individual apple.
            Put(Print,{-92.,169.,40.95},{37.5,13.,.54});
            Put(Print,{-92.,162.54,41.69},{37.5,.42,1.46});
            for(double X:{-110.,-98.,-86.,-74.})
                Put(Print,{X,169.,41.83},{.49,13.,1.59});
            Cold=NewObject<UPointLightComponent>(Art.Owner);
            Cold->SetupAttachment(Art.Owner->GetRootComponent());
            Cold->SetRelativeLocation({-91.,160.,76.});
            Cold->SetCastShadows(false);
            Cold->SetLightColor({.7f,.91f,1.f});
            Cold->SetAttenuationRadius(72.f);
            Cold->SetIntensity(6.f);
            Cold->RegisterComponent();
            Stock=Batch(Art.Cylinder,Orange);
            // Parent the shelf artwork to the stock batch so every detail
            // leaves together when the player takes the orange tin.
            Put(Stock,{-84.,168.,67.25},{10.7,10.7,8.86});
            auto* Label=Batch(Art.Cylinder,Orange,Tin);
            Put(Label,{0,0,0},{8.5,8.5,7.1});
            for(auto* B:FridgeParts) B->RegisterComponent();
            Ball->SetVisibility(false,true);
            ColdShelf(Art);

            // Sculpted hollow glazed ceramic cat bowl (matching BalconyShelf ashtray quality).
            {
                auto* BowlMesh=NewObject<UProceduralMeshComponent>(Art.Owner);
                BowlMesh->SetupAttachment(Art.Owner->GetRootComponent());
                BowlMesh->SetMobility(EComponentMobility::Movable);
                BowlMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                BowlMesh->SetCanEverAffectNavigation(false);
                BowlMesh->SetLightingChannels(true,true,false);
                BowlMesh->SetCastShadow(true);
                constexpr int32 Segs=32;
                const FVector2D Profile[]={
                    {0.,1.5},{8.8,1.5},{10.5,2.4},{11.8,4.1},{12.6,5.2},{12.9,5.5},
                    {12.1,5.6},{11.3,4.8},{10.4,3.1},{9.8,1.6},{10.6,0.2},{12.6,0.0},{0.,0.0}
                };
                constexpr int32 PN=UE_ARRAY_COUNT(Profile);
                TArray<FVector> Pts,Norms;
                TArray<FVector2D> UVs;
                TArray<int32> Tris;
                for(int32 I=0;I<PN;++I)
                {
                    const FVector2D P=Profile[I];
                    const FVector2D Prev=Profile[FMath::Max(0,I-1)];
                    const FVector2D Next=Profile[FMath::Min(PN-1,I+1)];
                    const FVector2D Tang=(Next-Prev).GetSafeNormal();
                    const FVector2D Out2(-Tang.Y,Tang.X);
                    for(int32 S=0;S<=Segs;++S)
                    {
                        const double A=(2.*UE_DOUBLE_PI*S)/Segs;
                        const double C=FMath::Cos(A), Sn=FMath::Sin(A);
                        Pts.Add(Bowl+FVector(P.X*C,P.X*Sn,P.Y));
                        Norms.Add(FVector(Out2.X*C,Out2.X*Sn,Out2.Y).GetSafeNormal());
                        UVs.Emplace(double(S)/Segs,double(I)/(PN-1));
                    }
                }
                const int32 Col=Segs+1;
                for(int32 I=0;I<PN-1;++I)
                for(int32 S=0;S<Segs;++S)
                {
                    const int32 A=I*Col+S, B=A+1, C=A+Col+1, D=A+Col;
                    Tris.Append({A,B,C, A,C,D, A,C,B, A,D,C});
                }
                BowlMesh->CreateMeshSection_LinearColor(0,Pts,Tris,Norms,UVs,{},{},false);
                auto* CeramicMat=UMaterialInstanceDynamic::Create(Art.Paint,BowlMesh);
                CeramicMat->SetVectorParameterValue(TEXT("Color"),Pine);
                CeramicMat->SetScalarParameterValue(TEXT("Roughness"),.22f);
                CeramicMat->SetScalarParameterValue(TEXT("Detail"),.12f);
                CeramicMat->SetScalarParameterValue(TEXT("Metallic"),.04f);
                BowlMesh->SetMaterial(0,CeramicMat);
                BowlMesh->RegisterComponent();
            }
            auto* Edge=Art.Create(Art.Cylinder,Ivory);
            Meal=Art.Create(Art.Sphere,{.32f,.105f,.032f});
            Put(Edge,Bowl+FVector(0,0,5.25),{25.4,25.4,.42});
            FRandomStream Seed(91);
            for(int I=0;I<64;++I)
            {
                const double A=I*2.4,R=FMath::Sqrt(I/64.)*9.2;
                Put(Meal,Bowl+FVector(R*FMath::Cos(A),R*FMath::Sin(A),5.4-R*.10),
                    {Seed.FRandRange(2.6f,3.4f),Seed.FRandRange(2.5f,3.3f),Seed.FRandRange(2.2f,3.1f)});
            }
            for(auto* B:{Edge,Meal}) {B->RegisterComponent(); B->SetVisibility(true);}
            Cat.Setup(Art);
        }

        void Refresh()
        {
            Cold->SetVisibility(bOpen);
            Tin->SetVisibility(bCarry,true);
            Stock->SetVisibility(InStock && !bCarry && !bFed,true);
            Meal->SetVisibility(bFed);
            for(int32 I=0;I<6;++I)
            {
                Snacks[I]->SetVisibility(!EmptySlot(I) || Serving==I,true);
                if(I>=3)
                {
                    JuiceCaps[I-3]->SetVisibility(!EmptySlot(I) || (I==Sparkling && Serving==I));
                    Dew[I-3]->SetVisibility(Serving==I && ServingTime>0.,true);
                }
            }
            if(Serving!=Sparkling)
                JuiceCaps[Sparkling-3]->SetRelativeRotation(FRotator::ZeroRotator);
            Fizz->SetVisibility(false);
            Froth->SetVisibility(false);
        }
        void ColdDrink(double Previous,bool Muted)
        {
            const bool Carbonated=Serving==Sparkling;
            auto* Moisture=Dew[Serving-3];
            const double Wet=.957+.043*Stray::Ease(.34,Carbonated ? 2.26 : 1.15,ServingTime);
            Moisture->SetRelativeScale3D({Wet,Wet,1.});
            if(!Moisture->IsVisible()) Moisture->SetVisibility(true,true);
            if(!Carbonated) return;
            auto* Lid=JuiceCaps[Sparkling-3];
            const double Age=ServingTime-CapRelease;
            const double Swing=142.*Stray::Ease(-.04,.25,Age)-8.*Stray::Ease(.25,.39,Age);
            Lid->SetRelativeRotation(FRotator(Swing,0.,0.));
            if(!Muted && Previous<CapRelease && Age>=0.)
                PlayFixture(Lid->GetWorld(),TEXT("Latch"),Lid->GetComponentLocation(),.18f,1.24f);
            const bool Head=Age>.08 && Age<1.08;
            Froth->SetVisibility(Head);
            if(Head)
            {
                const double Rise=Stray::Ease(.08,.31,Age)-Stray::Ease(.44,1.08,Age);
                Froth->SetRelativeLocation({0.,0.,18.42+2.04*Rise});
            }
            const bool Spray=Age>.18 && Age<.62;
            Fizz->SetVisibility(Spray);
            if(Spray)
            {
                const double T=(Age-.18)/.44;
                const double Spread=1.+2.1*T;
                Fizz->SetRelativeLocation({0.,0.,19.75+6.72*T-6.96*T*T});
                Fizz->SetRelativeScale3D({Spread,Spread,1.-.96*T*T});
            }
        }
        void Enjoy(float Delta,FVector Eye,FRotator Look,bool Reduced,bool Muted)
        {
            if(Serving==INDEX_NONE) return;
            const double Previous=ServingTime;
            ServingTime+=Delta;
            const bool Pour=Serving>=3;
            // Hold the sparkling bottle upright while its pressure releases.
            // Both regular juices and the apples keep their original timing.
            const double Pause=Serving==Sparkling ? OpenPause : 0.;
            const double T=(ServingTime-FMath::Clamp(ServingTime-.9,0.,Pause))/(Pour ? 2.06 : 1.66);
            auto* Item=Snacks[Serving];
            // Follow the lift rather than a wall-clock timer. Crossing the
            // mouth once also covers a long frame or a skipped animation.
            const double Contact=Pour ? 1.28+Pause : 1.04;
            if(!Muted && Previous<Contact && (Reduced || ServingTime>=Contact))
                PlayFridgeCue(Item->GetWorld(),Pour ? EFridgeCue::Juice : EFridgeCue::Apple);
            if(Reduced || T>=1.)
            {
                Item->SetVisibility(false,true);
                Serving=INDEX_NONE;
                return;
            }
            // The bench glove is posed specifically for the cable clip.
            // Keep the snack's grip below the walking camera instead. The
            // serving enters from the lower right, never floating across
            // the room between the fridge and the player's mouth.
            double Edge=.534;
            if(auto* Player=Item->GetWorld()->GetFirstPlayerController())
            {
                int32 W=0,H=0;
                Player->GetViewportSize(W,H);
                if(W>0 && H>0 && Player->PlayerCameraManager)
                    Edge=FMath::Tan(FMath::DegreesToRadians(double(Player->PlayerCameraManager->GetFOVAngle())*.5))*H/W;
            }
            const double Lift=FMath::SmoothStep(.13,.47,T);
            const double Taste=FMath::SmoothStep(.5,.77,T);
            const double Down=FMath::SmoothStep(.8,1.,T);
            const double Tilt=Pour ? 5.+(68.-FMath::RadiansToDegrees(FMath::Atan(Edge)))*Taste : -21.*Taste;
            const FQuat Q=Look.Quaternion()*FRotator(Tilt,0.,0.).Quaternion()*FRotator(0.,-90.,0.).Quaternion();
            const double Reach=Pour ? 33.-9.*Taste : 25.-8.*Taste;
            const double Angle=FMath::DegreesToRadians(Tilt);
            const double Rim=10.*(FMath::Cos(Angle)-Edge*FMath::Sin(Angle));
            const double Above=Pour ? FMath::Min(5.8,Rim-2.) : 1.74-.93*Taste;
            const double Lower=(1.-Lift+Down)*(Pour ? 23. : 11.);
            const FVector Grip(Reach,(Pour ? 10. : 8.)-5.*Taste,-Edge*Reach+Above-Lower);
            const FVector Held=Eye+Look.RotateVector(Grip)-Q.RotateVector({0.,0.,Pour ? 10. : 4.});
            Item->SetRelativeLocationAndRotation(Held,Q);
            if(Pour) ColdDrink(Previous,Muted);
        }
        void Respond(FVector Eye,FVector Aim,bool HandsFree,bool FinishedMeal,bool Interrupted,bool Reduced)
        {
            using Tabby::EContact;
            auto& G=Greeting;
            G.HandsFree=HandsFree && !bCarry && Serving==INDEX_NONE;
            if(Interrupted) G.Interest=G.Gesture=-1.;
            const bool Indoors=Inside();
            auto Visit=Indoors ? G.AtHome(Now,Eye,Aim,Lounge) : G.Observe(VisitAge,Now,Eye,Aim,bEating);
            const bool Near=Visit.CanGreet() && Visit.InReach;
            if(!Near || Interrupted || Now-OfferAt>6.) OfferAt=-1.;
            if(!Near) G.Interest=-1.;
            else if(G.Interest<0.) G.Interest=Now;
            if(FinishedMeal)
            {
                Visit.PaidBowlCleared=true;
                Relationship.Meet(EContact::MealFinished,Visit,Now);
                G.Action=EContact::MealFinished;
                G.Gesture=-1.;
                G.Reaction=Now;
            }
            if(G.Gesture>=0.)
            {
                const bool Hello=G.Action==EContact::QuietGreeting;
                // Losing sight or taking another item cancels the gesture, even
                // if the player was in reach when they pressed Use.
                if(!Visit.CanGreet() || (!Hello && !Near)) G.Gesture=-1.;
                else if(Now-G.Gesture>=(Hello ? .45 : .95))
                {
                    if(Hello || Visit.CanTouch())
                    {
                        if(Relationship.Meet(G.Action,Visit,Now)) bBondChanged=true;
                        G.Reaction=Now;
                    }
                    G.Gesture=-1.;
                }
            }
            const double Age=Now-G.Reaction;
            const double Response=Stray::Ease(0.,.28,Age)-Stray::Ease(.58,1.22,Age);
            const bool Offering=G.Gesture>=0. && G.Action==EContact::HandSniff;
            const bool Lean=Near && (Offering || Relationship.Trust>=Tabby::ETrust::Friendly);
            const double Interest=Offering ? G.Gesture : G.Interest;
            G.Stretch=Lean ? Stray::Ease(0.,.7,Now-Interest) : 0.;
            const double Face=Indoors ?
                FRotator::NormalizeAxis((Eye-Lounge.PetPoint()).Rotation().Yaw-Lounge.Heading) :
                FMath::RadiansToDegrees(FMath::Atan2(462.-Eye.X,Eye.Y-223.));
            G.Turn=G.Stretch*FMath::Clamp(Face,-54.,54.);
            G.Cheek=G.Action==EContact::Pet ? Response*(Reduced ? .45 : 1.) : 0.;
            G.CloseEyes=Response;
        }

        // Travel advances only in live frames. A held door, person on the
        // path, or time skip must never move a cat through a closed opening.
        void WalkHome(double Step,FVector Eye,FVector Aim,bool HandsFree,bool Reduced)
        {
            if(Walked<0.)
            {
                // The only direct placement is restoring this company's pet.
                if(Lounge.Editing) return;
                if(!LandingOpen() || (Eye-Lot::HomePath(Lot::Landing)).SizeSquared2D()<42.*42.)
                {
                    // A saved layout or the returning player can occupy the
                    // landing. Load curled up on the fixed quilt instead.
                    const FVector Quilt(-387.,440.,51.);
                    if(!Lounge.Enabled || !Lounge.Clear(Quilt,Quilt,36.) ||
                        FVector::DistSquared2D(Eye,Quilt)<45.*45.) return;
                    Lounge.Foot=Quilt;
                    Lounge.Heading=0.;
                    Lounge.Stop=2;
                    Lounge.Direction=-1;
                    Lounge.Nap=35.;
                    Lounge.Sleep=1.;
                }
                Walked=Lot::Landing;
                TurnTime=.45;
                bVisiting=true;
            }
            const double Delta=FMath::Clamp(Step,0.,.1);
            const double Before=Walked;
            if(!Inside() && LandingOpen())
            {
                const FVector Current=Lot::HomePath(Walked);
                const bool WaitGate=!GateClear && Current.X>=278. && Current.X<=380.;
                const bool WaitSlider=!SliderClear && Current.X>=20. && Current.X<=120.;
                if(TurnTime<.45) TurnTime+=Delta;
                else if(!WaitGate && !WaitSlider)
                {
                    // The planter detour and doorstep rise are not arc-length
                    // parameterized. Limit the actual stride along the curve.
                    double Next=FMath::Min(Walked+88.*Delta,Lot::Landing);
                    const double Distance=FVector::Dist(Current,Lot::HomePath(Next));
                    if(Distance>88.*Delta) Next=Walked+(Next-Walked)*(88.*Delta/Distance);
                    if((Eye-Lot::HomePath(Next)).SizeSquared2D()>=42.*42.) Walked=Next;
                }
            }
            if(Inside())
            {
                double IndoorPace=0.;
                if(Relationship.Trust==Tabby::ETrust::Adopted)
                {
                    const auto Visit=Greeting.AtHome(Now,Eye,Aim,Lounge);
                    const bool Watching=HandsFree && Visit.InReach && Visit.ClearSight;
                    if(Lounge.Editing || Step>2.) EndChase();
                    IndoorPace=PlayAge>=0. ? Chase(Delta,Reduced) : Lounge.Advance(Step>2. ? 0. : Delta,Eye,Watching);
                }
                Respond(Eye,Aim,HandsFree && !Lounge.Editing,false,Step>2.,Reduced);
                if(Lounge.Sleep>0. || PlayAge>=0.)
                {
                    Greeting.Stretch=Greeting.Turn=0.;
                    Greeting.Interest=Greeting.Gesture=-1.;
                }
                Cat.Pose(Lounge.Foot,Lounge.Heading,Now,IndoorPace,0.,0.,
                    (951.+Walked+Lounge.Distance)*2.*UE_DOUBLE_PI/44.,Greeting,Reduced,Lounge.Sleep,Lounge.Leap);
                return;
            }
            const FVector Foot=Lot::HomePath(Walked);
            const FVector Forward=Lot::HomePath(FMath::Min(Lot::Landing,Walked+1.))-
                Lot::HomePath(FMath::Max(0.,Walked-1.));
            const double Yaw=Walked>0. ? Forward.Rotation().Yaw : 90.*(1.-Stray::Ease(0.,.45,TurnTime));
            const double Pace=Walked>Before ? 1. : 0.;
            Cat.Pose(Foot,Yaw,Now,Pace,0.,0.,(951.+Walked)*2.*UE_DOUBLE_PI/44.,Greeting,Reduced);
        }

        bool GreetInside(FVector Eye,FVector Aim,bool Pressed,FString& Prompt,FString& Status,bool Play)
        {
            if(!Inside() || bCarry || Lounge.Editing) return false;
            auto Visit=Greeting.AtHome(Now,Eye,Aim,Lounge);
            if(!Visit.ClearSight || !Visit.HandsFree) return false;
            if(Relationship.Trust==Tabby::ETrust::Adopted)
            {
                if(Lounge.Sleep>0.)
                {
                    Prompt.Reset();
                    if(!Visit.InReach) Status=TEXT("Come closer to the sleeping cat");
                    else if(Lounge.Nap<=0.) Status=TEXT("Waking up");
                    else
                    {
                        Prompt=FString::Printf(TEXT("Gently wake %s"),ANSI_TO_TCHAR(Relationship.Name.data()));
                        if(Pressed) Lounge.Wake();
                    }
                    return true;
                }
                if(PlayAge>=0.) {Prompt.Reset();Status=TEXT("Playing fetch");return true;}
                if(Play && Pressed && Visit.InReach && Visit.CanTouch() && PlayLane()!=0.)
                {
                    Roll=PlayLane();
                    PlayAge=0.;
                    PlayBase=Lounge.Foot;
                    BallFrom=Eye+Aim*42.-FVector(0.,0.,12.);
                    Chase(0.,false);
                    Ball->SetVisibility(true,true);
                    Prompt.Reset();
                    return true;
                }
                if(!Greeting.Offer(Relationship,Visit,Now,Pressed,Prompt,Status)) return false;
                if(!Prompt.IsEmpty())
                {
                    Prompt=FString::Printf(TEXT("Pet %s"),ANSI_TO_TCHAR(Relationship.Name.data()));
                    if(Pressed) Lounge.Wake();
                }
                return true;
            }
            Prompt.Reset();
            if(!Visit.InReach) Status=TEXT("Come a little closer");
            else if(!Visit.CanTouch()) Status=TEXT("Wait for the tabby to lean in");
            else if(OfferAt<0.)
            {
                Prompt=TEXT("Offer a home");
                if(Pressed) OfferAt=Now;
            }
            else
            {
                Prompt=TEXT("Confirm adoption");
                Status=TEXT("Look away to cancel");
                if(Pressed && Now>OfferAt && Relationship.Adopt(Visit,true))
                {
                    OfferAt=-1.;
                    Greeting.Reaction=Now;
                    Greeting.Action=Tabby::EContact::Pet;
                    bBondChanged=true;
                }
            }
            return true;
        }

        void Animate(const FInWorldTime& Clock,FVector Eye,FVector Aim,bool HandsFree,bool Reduced)
        {
            Now=Clock.Seconds;
            if (Now==LastPose)
            {
                if(!HandsFree) { Greeting.HandsFree=false; Greeting.Interest=Greeting.Gesture=OfferAt=-1.; }
                return;
            }
            const double Step=Now-LastPose;
            LastPose=Now;
            if(Homeward())
            {
                WalkHome(Step,Eye,Aim,HandsFree,Reduced);
                return;
            }
            // A visit lasts 38 real seconds. Dry days have
            // morning and evening visits, with the time shifting each day.
            const double Local=Clock.Hour*60.;
            const double Offset=((Clock.Day*23)%43)-23.;
            const double Natural=Local-(Local<900. ? 635.+Offset : 1094.-Offset);
            double T=NextVisit>=0. ? Now-NextVisit : Natural*SecondsPerMinute;
            if(bWaitingForReturn && T>=38.)
            {
                bWaitingForReturn=false;
                NextVisit+=42.5;
                T=Now-NextVisit;
            }
            VisitAge=T;
            const bool Show=T>=0. && T<38. && Clock.Rain<.6f && (NextVisit>=0. || Now-LastMeal>=27.);
            bool FinishedMeal=false;
            if(bFed && !bWaitingForReturn && NextVisit>=0. && T>=25.)
            {
                // Wait for a dry spell if a shower kept the cat away. A long
                // sleep can still span the entire visit.
                if (!Show && T<60.) NextVisit=Now+4.5;
                else
                {
                    // Time skips may clear an already paid bowl. Only a live
                    // transition from eating can build trust.
                    FinishedMeal=Show && bVisiting && bEating && Step<Tabby::FBond::VisitSeconds;
                    bFed=bMealCounted=false;
                    bBondChanged=true;
                    LastMeal=NextVisit+25.;
                    Refresh();
                }
            }
            if(T>=38. && NextVisit>=0. && !bFed) NextVisit=-1.;
            if(!Show)
            {
                if(bVisiting) Cat.Finish();
                bVisiting=bEating=false;
                Greeting={};
                return;
            }
            if(!bVisiting || Step>=Tabby::FBond::VisitSeconds || Step<0.)
            {
                Greeting={};
                // A restored bowl can restart the walk, but the visit that
                // already earned trust still owns this serving.
                Greeting.Begin=bFed && bMealCounted ? Relationship.LastAdvance : FMath::Max(0.,Now-T);
            }
            bVisiting=true;
            const bool Arrived=T>9. && T<30.;
            bEating=Arrived && bFed && T>11. && T<25.;
            Respond(Eye,Aim,HandsFree,FinishedMeal,Step>2.,Reduced);
            if(bFed && !bWaitingForReturn && Relationship.LastAdvance>=Greeting.Begin) bMealCounted=true;
            const double Feed=bEating ? FMath::SmoothStep(11.,12.,T)-FMath::SmoothStep(24.,25.,T) : 0.;
            // A late meal can reset the visit to the start of the wait at the
            // bowl. Keep the gaze, blink, breathing and tail on continuous time.
            const double Waiting=FMath::SmoothStep(9.,9.5,T)-FMath::SmoothStep(25.5,26.,T);
            const double Glance=Waiting*(1.-Feed)*(1.-Greeting.Stretch)*FMath::Sin(Now*.94);
            const auto Path=Stray::Route(T);
            Cat.Pose({Path.X,Path.Y,-14.},Path.Yaw,Now,Path.Pace,Feed,Glance,Path.Stride,Greeting,Reduced);
            if(Relationship.Trust==Tabby::ETrust::Guest && T>=25. && T<26. &&
                !bFed && !bCarry && GateClear && SliderClear && LandingOpen())
            {
                Walked=TurnTime=0.;
                NextVisit=-1.;
                Greeting={};
            }
        }
    };

    void FNeighborhood::Setup(AActor* Owner,UStaticMesh* Cube,UStaticMesh* Cylinder,UStaticMesh* Sphere,UMaterialInterface* Paint)
    {
        if(!Owner || !Cube || !Cylinder || !Sphere || !Paint || Scene) return;
        Scene=MakeShared<FScene>();
        Scene->Build({Owner,Cube,Cylinder,Sphere,Paint});
        Reset();
    }
    void FNeighborhood::Reset(uint8 UsedMask,bool Filled,double WorldSeconds,const Tabby::FBond& SavedBond,bool MealAlreadyCounted)
    {
        if(!Scene) return;
        auto& S=*Scene;
        S.bOpen=S.bCarry=S.bVisiting=S.bEating=false;
        S.bFed=Filled;
        S.DoorAngle=0.;
        S.Now=WorldSeconds;
        S.Relationship=SavedBond.Valid(WorldSeconds) ? SavedBond : Tabby::FBond{};
        S.Greeting={};
        S.EndChase(); S.RestUntil=-1.;
        S.Lounge={};
        S.GateClear=S.SliderClear=S.LandingClear=false;
        S.Walked=S.OfferAt=-1.;
        S.TurnTime=0.;
        S.bMealCounted=Filled && MealAlreadyCounted && S.Relationship.LastAdvance>=0.;
        S.bBondChanged=false;
        S.LastPose=S.LastMeal=-100.;
        // The pantry already paid for this bowl. On reload the visitor
        // approaches again from outside the yard without spending another tin.
        S.NextVisit=Filled ? WorldSeconds+Stray::MealDelay(false,0.) : -1.;
        S.VisitAge=0.;
        S.bWaitingForReturn=false;
        S.Serving=INDEX_NONE;
        S.ServingTime=0.;
        S.Vacancies=UsedMask&0x3f;
        for(int32 I=0;I<6;++I)
        {
            S.Snacks[I]->SetRelativeLocationAndRotation(FScene::Shelf(I),FRotator::ZeroRotator);
        }
        S.Door->SetRelativeRotation(FRotator::ZeroRotator);
        S.Cat.Finish();
        S.Refresh();
    }
    bool FNeighborhood::Carrying() const {return Scene && (Scene->bCarry || Scene->Serving!=INDEX_NONE);}
    const Tabby::FBond& FNeighborhood::Bond() const
    {
        static const Tabby::FBond Empty;
        return Scene ? Scene->Relationship : Empty;
    }
    bool FNeighborhood::ConsumeBondChange()
    {
        if(!Scene || !Scene->bBondChanged) return false;
        Scene->bBondChanged=false;
        return true;
    }
    bool FNeighborhood::RenameCat(const char* Name)
    {
        if(!Scene || !Name) return false;
        const auto Before=Scene->Relationship.Name;
        if(!Scene->Relationship.Rename(Name)) return false;
        if(Before!=Scene->Relationship.Name) Scene->bBondChanged=true;
        return true;
    }
    void FNeighborhood::SetCatAccess(bool Gate,bool Slider,bool InteriorClear)
    {
        if(!Scene) return;
        Scene->GateClear=Gate;
        Scene->SliderClear=Slider;
        Scene->LandingClear=InteriorClear;
    }
    void FNeighborhood::SetCatRoom(FVector Bench,bool Installed,const FTransform& Desk,bool Editing,bool HasChair,FVector Chair)
    {
        if(!Scene) return;
        auto& Room=Scene->Lounge;
        Room.Editing=Editing;
        Room.HasChair=HasChair;
        Room.Chair=WorkshopMovement::FTurned(Chair.X,Chair.Y,Chair.Z,33.5,33.);
        if(Editing) return;
        Room.Desk=WorkshopMovement::FTurned(Desk.GetLocation().X,Desk.GetLocation().Y,Desk.Rotator().Yaw,40.,90.);
        Room.Bench=WorkshopMovement::FTurned(Bench.X,Bench.Y,Bench.Z);
        Room.Installed=Installed;
        Room.Enabled=true;
    }
    void FNeighborhood::SetEmptyPizzaBox(bool bActive,FVector Spot)
    {
        if(!Scene) return;
        auto& Room=Scene->Lounge;
        const bool ValidSpot=bActive && Spot.Z<12. &&
            Spot.X>=-395. && Spot.X<=25. && Spot.Y>=-195. && Spot.Y<=635.;
        Room.HasPizzaBox=ValidSpot;
        if(ValidSpot) Room.PizzaBoxSpot=Spot;
        else if(Room.InPizzaBox) { Room.InPizzaBox=false; Room.Foot.Z=0.; Room.Nap=0.; Room.Sleep=0.; }
    }
    bool FNeighborhood::CatInPizzaBox() const
    {
        return CatInside() && Scene->Lounge.InPizzaBox;
    }
    bool FNeighborhood::CatResting() const
    {
        return CatInside() && Scene->Lounge.Nap>0. && Scene->Lounge.Sleep>=.99;
    }
    FVector FNeighborhood::CatPetPoint() const
    {
        return CatInside() ? Scene->Lounge.PetPoint() : FVector::ZeroVector;
    }
    bool FNeighborhood::CatAtGate() const
    {
        return Scene && Scene->Walked>=0. && Scene->Cat.PreviousFoot.X>=278. && Scene->Cat.PreviousFoot.X<=370.;
    }
    bool FNeighborhood::CatAtSlider() const
    {
        return Scene && Scene->Walked>=0. && Scene->Cat.PreviousFoot.X>=20. && Scene->Cat.PreviousFoot.X<=110.;
    }
    bool FNeighborhood::CatPlaying() const {return CatInside() && Scene->PlayAge>=0.;}
    bool FNeighborhood::CanPlay() const {return CatInside() && Scene->PlayLane()!=0.;}
    bool FNeighborhood::CatInside() const {return Scene && Scene->Inside();}
    FVector FNeighborhood::CatFoot() const
    {
        return Scene && Scene->bVisiting ? Scene->Cat.PreviousFoot : FVector::ZeroVector;
    }
    uint8 FNeighborhood::SnacksUsed() const { return Scene ? Scene->Vacancies : 0; }
    void FNeighborhood::RestockSnacks()
    {
        // One successful grocery collection supplies one of each, where
        // space allows. No refill for sleeping, loading or opening the door.
        if(!Scene || Carrying() || !Scene->Vacancies) return;
        for(int32 Row:{0,3})
        {
            for(int32 I=Row;I<Row+3;++I)
            {
                if(!Scene->EmptySlot(I)) continue;
                Scene->Snacks[I]->SetRelativeLocationAndRotation(FScene::Shelf(I),FRotator::ZeroRotator);
                Scene->Vacancies&=uint8(~(1u<<I));
                break;
            }
        }
        Scene->Refresh();
    }
    int FNeighborhood::SnacksLeft(bool Juice) const
    {
        if(!Scene) return 0;
        const int32 I=Juice ? 3 : 0;
        return int(!Scene->EmptySlot(I))+int(!Scene->EmptySlot(I+1))+int(!Scene->EmptySlot(I+2));
    }
    bool FNeighborhood::Open() const {return Scene && Scene->bOpen;}
    bool FNeighborhood::Food() const {return Scene && Scene->bFed;}
    bool FNeighborhood::MealAlreadyCounted() const {return Food() && Scene->bMealCounted;}
    bool FNeighborhood::Visiting() const {return Scene && Scene->bVisiting;}
    bool FNeighborhood::Eating() const {return Scene && Scene->bEating;}

    void FNeighborhood::Tick(float Delta,const FInWorldTime& Clock,FVector Eye,FRotator Look,bool Reduced,bool Muted,bool HandsFree)
    {
        if(!Scene) return;
        auto& S=*Scene;
        const double Target=S.bOpen ? -101. : 0.;
        if(S.DoorAngle!=Target)
        {
            S.DoorAngle=Reduced ? Target : FMath::FInterpConstantTo(S.DoorAngle,Target,double(Delta),224.);
            S.Door->SetRelativeRotation(FRotator(0,S.DoorAngle,0));
        }
        if(S.bCarry)
        {
            const double Sway=Reduced ? 0. : .28*FMath::Sin(Clock.Seconds*3.6);
            S.Tin->SetRelativeLocationAndRotation(Eye+Look.RotateVector({32.,12.,-9.+Sway}),
                Look.Quaternion()*FRotator(0,-90,9).Quaternion());
        }
        S.Enjoy(Delta,Eye,Look,Reduced,Muted);
        S.Animate(Clock,Eye,Look.Vector(),HandsFree,Reduced);
    }

    void FNeighborhood::FoodAvailable(bool Available)
    {
        if(Scene && Scene->InStock!=Available) { Scene->InStock=Available; Scene->Refresh(); }
    }
    bool FNeighborhood::Interact(FVector Eye,FVector Aim,bool Pressed,FString& Prompt,FString& Status,FCompanySimulation& Sim,bool Play)
    {
        if(!Scene) return false;
        auto& S=*Scene;
        if(S.Serving!=INDEX_NONE)
        {
            Prompt.Reset();
            Status=S.Serving<3 ? TEXT("Eating an apple") :
                S.Serving!=FScene::Sparkling ? TEXT("Drinking orange juice") :
                S.ServingTime<2.4 ? TEXT("Opening sparkling orange juice") : TEXT("Drinking sparkling orange juice");
            return true;
        }
        if(Eye.Y<158. && Eye.X<10. && Aim.Y>.05)
        {
            const double Range=(159.-Eye.Y)/Aim.Y;
            const FVector Hit=Eye+Range*Aim;
            // The counter hides the top shelf from straight above.
            if (Range<211. && FMath::Abs(Hit.X+92.)<22.6 && Hit.Z>=9. && Hit.Z<87.)
            {
                const FVector Row=Eye+((167.-Eye.Y)/Aim.Y)*Aim;
                const int32 Column=FMath::RoundToInt((Row.X+104.)/12.);
                const bool Apple=Row.Z>=40. && Row.Z<51.5;
                const bool Juice=Row.Z>=14. && Row.Z<=36.;
                const int32 Slot=Column+(Apple ? 0 : 3);
                const bool OnSnack=S.bOpen && !S.bCarry && S.DoorAngle<-74. &&
                    (Apple || Juice) && Column>=0 && Column<3;
                if(OnSnack)
                {
                    if(S.EmptySlot(Slot))
                    {
                        Prompt.Reset();
                        Status=TEXT("Each grocery bag brings an apple and a juice");
                        return true;
                    }
                    Prompt=Apple ? TEXT("Eat apple") :
                        Slot==FScene::Sparkling ? TEXT("Open sparkling orange juice") : TEXT("Drink orange juice");
                    if(Pressed)
                    {
                        // Commit on pickup, so a reload during the hand
                        // animation cannot create a second serving.
                        S.Vacancies|=uint8(1u<<Slot);
                        S.Serving=Slot;
                        S.ServingTime=0.;
                        S.Refresh();
                    }
                    return true;
                }
                const bool Take=S.bOpen && !S.Homeward() && !S.bFed && S.InStock && (S.bCarry || Row.Z>=51.5);
                Prompt=S.bCarry ? TEXT("Return cat food") : Take ? TEXT("Take cat food") :
                    S.bOpen ? TEXT("Close fridge") : TEXT("Open fridge");
                if (S.bOpen && !Take && !S.bFed) Status=S.Homeward() ? TEXT("The tabby is staying inside") :
                    S.InStock ? TEXT("Cat food on the top shelf") : TEXT("No tins left    /    Browser   Groceries & plants");
                if(Pressed)
                {
                    if(S.bCarry) { S.bCarry=false; S.bOpen=false; }
                    else if(Take) { S.bCarry=true; S.bOpen=false; }
                    else S.bOpen=!S.bOpen;
                    S.Refresh();
                }
                return true;
            }
        }
        if(S.Homeward())
        {
            if(S.GreetInside(Eye,Aim,Pressed,Prompt,Status,Play)) return true;
        }
        else if(S.bVisiting && !S.bCarry && S.Greeting.Offer(S.Relationship,
            S.Greeting.Observe(S.VisitAge,S.Now,Eye,Aim,S.bEating),S.Now,Pressed,Prompt,Status)) return true;
        if(Eye.X<388. || Aim.Z>-.18) return false;
        const double Along=(Lot::Bowl.Z+6.-Eye.Z)/Aim.Z;
        if(Along>235. || (Eye+Aim*Along-Lot::Bowl).Size2D()>28.) return false;
        if(S.Homeward()) Status=TEXT("The tabby is staying inside");
        else if(S.bCarry)
        {
            Prompt=TEXT("Fill the cat bowl");
            if(Pressed && Sim.Consume(GoodCatFood,Sim.Revision()))
            {
                S.bCarry=false;
                S.bFed=true;
                S.bBondChanged=true;
                // Keep the approach in progress. A cat already on its way out
                // finishes the walk before making a fresh trip for food.
                const double Delay=Stray::MealDelay(S.bVisiting,S.VisitAge);
                S.bWaitingForReturn=S.bVisiting && S.VisitAge>=26.;
                S.bMealCounted=S.bVisiting && !S.bWaitingForReturn && S.Relationship.LastAdvance>=S.Greeting.Begin;
                S.NextVisit=S.Now+Delay;
                S.LastMeal=-100.;
                S.Refresh();
            }
        }
        else Status=S.bEating ? TEXT("Tabby eating happily") : S.bFed ? TEXT("Bowl full — waiting for the tabby") :
            TEXT("Empty bowl    /    Grab cat food from the fridge");
        return true;
    }
}
