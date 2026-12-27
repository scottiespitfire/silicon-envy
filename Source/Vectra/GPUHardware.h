#pragma once

#include "KitchenGeometry.h"
#include "MakerGlyphs.h"

// Centimetres in the existing assembly frames. The PCB, removable parts,
// impellers and tool each own their sections. No ticking mesh generation.
namespace VectraHardware
{
    inline const FName StripeTag(TEXT("VX90BrandStripe"));
    inline const FName ShellTag(TEXT("MakerShell"));
    inline const FName InteriorTag(TEXT("MakerRecess"));
    inline const FName TrimTag(TEXT("MakerTrim"));
    inline const FName ChromeTag(TEXT("MakerChrome"));
    inline const FName FrameTag(TEXT("MakerFrame"));
    inline const FName RotorTags[]={TEXT("MakerRotorA"),TEXT("MakerRotorB"),TEXT("MakerRotorC")};
    inline const FName PackTag(TEXT("MakerCarton"));
    inline const FName BandTag(TEXT("MakerBand"));
    inline const FName DieTag(TEXT("MakerDie"));

    struct FMetalwork : KitchenGeometry::FShape
    {
        // A,B,C,D in positive mathematical order. Reverse for UE rasterization.
        void Face(FVector A,FVector B,FVector C,FVector D)
        {
            const FVector T=(B-A).GetSafeNormal();
            const FVector N=(T^(D-A)).GetSafeNormal();
            const int32 Base=Points.Num();
            for (const FVector& P : {A,B,C,D})
            {
                Points.Add(P);
                Normals.Add(N);
                Tangents.Emplace(T,false);
                UV.Emplace(((P-A)|T)*.2,((P-A)|(N^T))*.2);
            }
            Indices.Append({Base,Base+2,Base+1,Base,Base+3,Base+2});
        }

        void Block(FVector P,FVector Size,double Angle=0.)
        {
            const FRotator R(0.,Angle,0.);
            const FVector X=R.RotateVector({Size.X*.5,0,0}),Y=R.RotateVector({0,Size.Y*.5,0});
            const FVector Z(0.,0.,Size.Z*.5);
            auto Pair=[&](FVector U,FVector V,FVector W)
            {
                Face(P+W-U-V,P+W+U-V,P+W+U+V,P+W-U+V);
                Face(P-W-U-V,P-W-U+V,P-W+U+V,P-W+U-V);
            };
            Pair(X,Y,Z);
            Pair(Y,Z,X);
            Pair(Z,X,Y);
        }

        void Line(FVector A,FVector B,double Width)
        {
            const FVector V=FVector::UpVector^(B-A).GetSafeNormal();
            const FVector D=V*(Width*.5);
            Face(A-D,B-D,B+D,A+D);
        }

        // Low-profile wetting fillet. The larger footprint disappears into
        // the land, so no bottom triangles are needed under the solder.
        void Joint(FVector Base,double W,double L,double Rise,double Inset)
        {
            const FVector X(W*.5,0,0),Y(0,L*.5,0);
            const FVector U=X-FVector(Inset,0,0),V=Y-FVector(0,Inset,0);
            const FVector Top=Base+FVector(0,0,Rise);
            Face(Top-U-V,Top+U-V,Top+U+V,Top-U+V);
            for (double S:{-1.,1.})
            {
                Face(Base+(X-Y)*S,Base+(X+Y)*S,Top+(U+V)*S,Top+(U-V)*S);
                Face(Base+(X+Y)*S,Base+(Y-X)*S,Top+(V-U)*S,Top+(V+U)*S);
            }
        }

        // A plated pad needs only one centre vertex. The previous lathe
        // repeated the centre once per segment and made zero-area faces.
        void PadFace(FVector P,double Radius,int32 Count=8)
        {
            const int32 Base=Points.Num();
            for(int32 I=-1;I<Count;++I)
            {
                const double A=2.*UE_DOUBLE_PI*I/Count;
                const FVector Delta=I<0 ? FVector::ZeroVector :
                    FVector(Radius*FMath::Cos(A),Radius*FMath::Sin(A),0.);
                Points.Add(P+Delta);
                Normals.Add(FVector::UpVector);
                Tangents.Emplace(FVector::ForwardVector,false);
                UV.Emplace(Delta.X,Delta.Y);
                if(I>=0) Indices.Append({Base,Base+1+(I+1)%Count,Base+1+I});
            }
        }

        // Shared VX tooling. The edition belongs on the label and in Studio.
        void Stamp(FVector P,double H)
        {
            auto Pen=[&](double X,double Y,double U,double V)
            {
                Line(P+FVector(.5-Y,X-.75,0.)*H,P+FVector(.5-V,U-.75,0.)*H,.145*H);
            };
            Pen(0,0,.32,.98); Pen(.32,.98,.65,0);
            Pen(.85,0,1.5,1); Pen(.85,1,1.5,0);
        }

        // A swept, twisted airfoil. Both faces and the perimeter are closed
        // so the blades remain readable when tilted or viewed from below.
        void Rotor()
        {
            constexpr int32 Rows=12,Cols=6;
            for (int32 Blade=0; Blade<11; ++Blade)
            {
                auto Point=[Blade](double T,double U,double Side)
                {
                    const double Sweep=-.22*T+.62*T*T;
                    const double Angle=2.*UE_DOUBLE_PI*Blade/11.+Sweep+(U-.5)*(.47+.05*T);
                    const double R=1.30+T*3.80-.16*T*T*FMath::Square(2.*U-1.);
                    const double Z=.55+(.5-U)*(.55+.28*T)+.14*FMath::Sin(UE_DOUBLE_PI*U)+Side*.039;
                    return FVector(R*FMath::Cos(Angle),R*FMath::Sin(Angle),Z);
                };
                for (double Side : {-1.,1.})
                {
                    for (int32 I=0; I<=Rows; ++I)
                    {
                        const double T=double(I)/Rows;
                        for (int32 J=0; J<=Cols; ++J)
                        {
                            const double U=Side>0 ? 1.-double(J)/Cols : double(J)/Cols;
                            const FVector X=Point(T+.001,U,Side)-Point(T-.001,U,Side);
                            const FVector Y=Point(T,U+.001,Side)-Point(T,U-.001,Side);
                            const FVector N=(X.GetSafeNormal()^Y.GetSafeNormal()).GetSafeNormal()*Side;
                            Vertex(Point(T,U,Side),N,Y.GetSafeNormal()*(-Side),J,Cols,I);
                        }
                    }
                }
                for (int32 I=0;I<Rows;++I)
                {
                    const double A=double(I)/Rows,B=double(I+1)/Rows;
                    Face(Point(A,0,-1),Point(B,0,-1),Point(B,0,1),Point(A,0,1));
                    Face(Point(A,1,1),Point(B,1,1),Point(B,1,-1),Point(A,1,-1));
                }
                for (int32 I=0;I<Cols;++I)
                {
                    const double A=double(I)/Cols,B=double(I+1)/Cols;
                    Face(Point(1,A,-1),Point(1,B,-1),Point(1,B,1),Point(1,A,1));
                }
            }
        }
    };

    // Small physical print die, shared by the shroud and both mailer poses.
    // Rewrite this section only when a company, design or generation changes.
    inline void Imprint(UProceduralMeshComponent* Mesh,int32 Design,int32 Generation,
                        FVector LogoAt,double Width,FVector SeriesAt,double Height)
    {
        if(!Mesh) return;
        FMetalwork Print;
        const auto Stroke=[&](FVector Center,double Size)
        {
            return [Center,Size,&Print](double X,double Y,double U,double V,double W)
            {
                Print.Line(Center+FVector(-Y,X,0.)*Size,Center+FVector(-V,U,0.)*Size,W*Size);
            };
        };
        Vectra::MakerGlyphs::Logo(Design,Stroke(LogoAt,Width));
        Vectra::MakerGlyphs::Generation(FMath::Clamp(Generation,1,99),Stroke(SeriesAt,Height));
        Mesh->SetMaterial(1,Mesh->GetMaterial(0));
        Mesh->CreateMeshSection(1,Print.Points,Print.Indices,Print.Normals,Print.UV,
            TArray<FColor>(),Print.Tangents,false);
    }

    struct FHardware
    {
        UMaterialInterface* Surface;
        const FLinearColor Carbon{.008f,.011f,.014f}, Graphite{.035f,.044f,.053f};
        const FLinearColor Aluminium{.52f,.57f,.61f}, Titanium{.22f,.255f,.285f};
        UMaterialInstanceDynamic* Stripe = nullptr;

        UProceduralMeshComponent* Finish(USceneComponent* Parent,const FMetalwork& Shape,FLinearColor Color,
                                         float Rough,float Metal,bool Shadows=false,UMaterialInstanceDynamic* Shared=nullptr,
                                         bool Reflect=false) const
        {
            auto* Mesh=NewObject<UProceduralMeshComponent>(Parent->GetOwner());
            Mesh->SetupAttachment(Parent);
            Mesh->SetMobility(EComponentMobility::Movable);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetCanEverAffectNavigation(false);
            Mesh->SetCastShadow(Shadows);
            // Only the large, once-built surfaces take part if the renderer
            // has hardware RT. Keep printing and small contacts raster-only.
            Mesh->SetVisibleInRayTracing(Reflect);
            auto* Material=Shared;
            if (!Material)
            {
                Material=UMaterialInstanceDynamic::Create(Surface,Mesh);
                Material->SetVectorParameterValue(TEXT("Color"),Color);
                Material->SetScalarParameterValue(TEXT("Detail"),Metal>.5f ? .15f : .14f);
                Material->SetScalarParameterValue(TEXT("Grain"),0.f);
                Material->SetScalarParameterValue(TEXT("Metallic"),Metal);
                Material->SetScalarParameterValue(TEXT("Roughness"),Rough);
            }
            Mesh->SetMaterial(0,Material);
            Shape.Write(Mesh);
            Mesh->RegisterComponent();
            return Mesh;
        }

        // The 312 contacts are entirely inside the seated package's outline.
        // Keep them separate from the exposed gold fingers and memory seats.
        UProceduralMeshComponent* SocketPins(USceneComponent* Parent) const
        {
            FMetalwork Pins;
            for (int32 X=-9; X<=9; ++X)
                for (int32 Y=-9; Y<=9; ++Y)
                    if (FMath::Abs(X)>3 || FMath::Abs(Y)>3)
                    {
                        Pins.Revolve({X*.274,Y*.274,.153},{{.070,0.},{.056,.013}},8);
                        Pins.PadFace({X*.274,Y*.274,.166},.056);
                    }
            return Finish(Parent,Pins,{.90f,.56f,.166f},.23f,.72f);
        }

        void Processor(USceneComponent* Parent) const
        {
            FMetalwork Carrier,Nickel,Die,Print;
            Carrier.Housing({0,0,.249},{5.6,5.6,.16},.12);
            Nickel.Housing({0,0,.357},{3.81,3.81,.064},.10);
            Die.Housing({0,0,.435},{3.62,3.62,.103},.053);
            Print.Stamp({0,0,.489},.52);
            // Laser-etched orientation corner and wafer trace on the die.
            // Leave the middle strip free for compound and the player mark.
            Print.PadFace({-1.41,-1.41,.490},.079,12);
            for (int32 I=0;I<24;++I)
            {
                const double Y=-.92+I*.08;
                Print.Line({.95,Y,.490},{I%5==0 ? 1.35 : 1.27,Y,.490},I%3==1 ? .056 : .026);
            }
            for (int32 I=0;I<6;++I)
                for (int32 J=0;J<6;++J)
                    if(I==0 || J==0 || ((0x5B937U>>((I*7+J)%19))&1U))
                        Print.Line({-1.45+I*.081,.92+J*.081,.490},
                                   {-1.39+I*.081,.92+J*.081,.490},.060);
            for (double S : {-1.,1.})
            {
                for (int32 I=-5; I<=5; ++I)
                {
                    Nickel.Joint({S*2.28,I*.41,.329},.31,.161,.068,.028);
                    Nickel.Joint({I*.41,S*2.28,.329},.161,.31,.068,.028);
                    Carrier.Block({S*2.28,I*.41,.397},{.141,.138,.039});
                    Carrier.Block({I*.41,S*2.28,.397},{.138,.141,.039});
                }
                Print.Line({S*.54,-.95,.490},{S*.54,.95,.490},.032);
                Print.Line({S*1.71,-1.64,.490},{S*1.71,1.64,.490},.017);
                Print.Line({-1.64,S*1.71,.490},{1.64,S*1.71,.490},.017);
                // Corner fiducials and exposed substrate test points.
                for(double T:{-1.,1.})
                {
                    Print.Line({S*2.34,T*2.6,.334},{S*2.6,T*2.6,.334},.035);
                    Print.Line({S*2.6,T*2.6,.334},{S*2.6,T*2.34,.334},.035);
                    for(int I=0;I<4;++I) Nickel.PadFace({S*2.58,T*(.21+.185*I),.332},.055);
                }
            }
            Print.PadFace({-2.51,-2.51,.331},.109,12);
            Finish(Parent,Carrier,{.011f,.044f,.045f},.44f,.10f);
            Finish(Parent,Nickel,Aluminium,.24f,.86f);
            Finish(Parent,Die,{.025f,.052f,.078f},.085f,.68f,false,nullptr,true);
            Finish(Parent,Print,{.36f,.55f,.58f},.28f,.55f);
        }

        void Memory(USceneComponent* Parent,bool Turn) const
        {
            FMetalwork Package,Etch;
            Package.Housing({0,0,.29},Turn ? FVector(2.12,1.64,.24) : FVector(1.64,2.12,.24),.096);
            // A1 stays at the same corner as the L on the solder mask.
            Etch.PadFace({Turn ? -.81 : -.57,Turn ? -.57 : -.81,.412},.089,12);
            Etch.Stamp({.23,0,.412},.32);
            for (int32 I=0;I<14;++I)
            {
                const double Y=-.524+I*.081;
                Etch.Line({-.278,Y,.412},{-.099,Y,.412},I%3==1 ? .068 : .036);
            }
            Finish(Parent,Package,{.022f,.026f,.029f},.62f,.055f);
            Finish(Parent,Etch,{.32f,.34f,.355f},.57f,.03f);
        }

        void BoardParts(USceneComponent* Parent,const TArray<TObjectPtr<USceneComponent>>& Banks) const
        {
            FMetalwork Substrate,Mask,Gold,Socket,Solder,Ferrite,Silk,Porcelain;
            Substrate.Housing({0,0,0},{11.6,29.6,.22},.245);
            Substrate.Housing({-6.19,-7.88,0},{1.02,1.66,.209},.055);
            Substrate.Housing({-6.19,-2.24,0},{1.02,9.08,.209},.055);
            for (int32 I=0;I<82;++I)
            {
                // Keep both banks clear of the routed key at -7.05..-6.78.
                // Retain the two short sense fingers and the riser's outer span.
                const double Y=I<12 ? -8.57+I*.130 : -6.689+(I-12)*(8.888/69.);
                const double L=(I==11 || I==80) ? .61 : .784;
                Gold.Block({-5.832-L*.5,Y,0},{L,.088,.222});
                if (I%3!=1)
                {
                    // Masked escape tracks continue past the bevel.
                    Mask.Line({-5.825,Y,.114},{-5.43,Y,.114},.036);
                    Mask.Line({-5.43,Y,.114},{-5.24,Y+.19,.114},.036);
                }
            }

            // Plated evaluation socket and pin-one alignment. Tighter
            // pitch than the earlier design, keeping each seat unobstructed.
            Socket.Housing({0,0,.131},{5.89,5.89,.042},.12);
            Gold.Block({-2.687,-2.687,.162},{.193,.193,.020},45.);
            for (int32 I=0;I<Banks.Num();++I)
            {
                const FVector P=Banks[I]->GetRelativeLocation();
                const FVector Seat=I<4 ? FVector(1.81,2.27,.045) : FVector(2.27,1.81,.045);
                Socket.Housing(P+FVector(0,0,.133),Seat,.106);
                const FVector A1=P+FVector(-Seat.X*.5-.064,-Seat.Y*.5-.064,.121);
                Silk.Line(A1,A1+FVector(.49,0,0),.068);
                Silk.Line(A1,A1+FVector(0,.49,0),.068);
                for (int32 Row=-2; Row<=2; ++Row)
                    for (int32 Col=-3; Col<=3; ++Col)
                    {
                        if (Row==0 && FMath::Abs(Col)<2) continue;
                        Gold.Joint(P+FVector(I<4 ? Row*.31 : Col*.283,I<4 ? Col*.283 : Row*.31,.1555),
                            .139,.139,.0135,.014);
                    }
                Memory(Banks[I],I>=4);
            }

            for (double S : {-1.,1.})
            {
                Silk.Line({3.01*S,-3.,.119},{3.01*S,3.,.119},.049);
                Silk.Line({-3.,3.01*S,.119},{3.,3.01*S,.119},.049);
                Silk.Line({5.55*S,-13.44,.118},{5.55*S,13.44,.118},.029);
                Silk.Line({-4.51,14.51*S,.118},{4.51,14.51*S,.118},.029);
                for (double E : {-1.,1.})
                {
                    for (double Y : {3.94,13.97})
                    {
                        const FVector P(E*(Y>4. ? 5.04 : 3.94),S*Y,0.);
                        Gold.Revolve(P,{{.30,.11},{.307,.124},{.30,.14},{.192,.14},{.17,.115}},24);
                        Socket.PadFace(P+FVector(0.,0.,.118),.177,20);
                        Silk.Revolve(P,{{.409,.114},{.364,.114}},24);
                        // Exposed drill annulus and mask keepout on the back.
                        Gold.Revolve(P,{{.169,-.115},{.30,-.115}},16);
                    }
                    // Trace groups route around the mounting holes. Offset
                    // vias, paired decoupling parts and their plated ends.
                    for (int32 I=0;I<26;++I)
                    {
                        const double X=E*(.135+I*.162);
                        const double Start=I<15 ? 5.27 : 4.61;
                        const double Bend=5.88-I*.042;
                        Mask.Line({X,S*Start,.114},{X,S*Bend,.114},.06);
                        Mask.Line({X,S*Bend,.114},{X+E*.49,S*(Bend+.49),.114},.057);
                        Mask.Line({X+E*.49,S*(Bend+.49),.114},{X+E*.49,S*7.14,.114},.060);
                        Mask.Line({X,S*9.33,.115},{X,S*12.58,.115},.046);
                        Mask.Line({X,S*12.58,.115},{X+E*.53,S*13.11,.115},.045);
                        Mask.Line({X+E*.53,S*13.11,.115},{X+E*.53,S*13.49,.115},.045);
                        if (I%2==0)
                        {
                            Gold.PadFace({X+E*.53,S*13.49,.12},.062);
                            Socket.PadFace({X+E*.53,S*13.49,.125},.028,6);
                        }
                        // Back-side paired fanout with chamfered turns.
                        const double Channel=E*(.24+.169*I);
                        const double EndY=S*(11.22-.084*I);
                        Mask.Line({Channel,S*5.25,-.114},{Channel,EndY,-.114},-.054);
                        Mask.Line({Channel,EndY,-.114},{Channel+E*.62,EndY+S*.62,-.114},-.054);
                        Mask.Line({Channel+E*.62,EndY+S*.62,-.114},{Channel+E*.62,S*13.05,-.114},-.054);
                    }
                    for (int32 I=0;I<13;++I)
                    {
                        const FVector P(E*(.35+I*.361),S*6.61,.159);
                        Solder.Joint(P-FVector(0,0,.047),.206,.389,.092,.029);
                        Porcelain.Block(P+FVector(0,0,.029),{.168,.197,.112});
                    }
                    const FVector Q(E*2.32,S*11.45,0.);
                    Socket.Housing(Q+FVector(0,0,.247),{1.64,1.72,.24},.082);
                    Silk.Stamp(Q+FVector(0,0,.370),.296);
                    for (int32 K=-3;K<=3;++K)
                    {
                        for (double D : {-1.,1.})
                        {
                            Solder.Joint(Q+FVector(.927*D,K*.18,.114),.276,.107,.085,.022);
                            Solder.Joint(Q+FVector(K*.18,.977*D,.114),.107,.267,.085,.022);
                        }
                    }
                    for (int32 I=0;I<5;++I)
                    {
                        const FVector P(4.35*E, S*(10.35+I*.474),.193);
                        Solder.Joint(P-FVector(0.,0.,.079),.69,.323,.15,.043);
                        Ferrite.Block(P+FVector(0,0,.073),{.441,.31,.158});
                    }
                }
                // Ten power stages per bank. Low-profile chokes, controller
                // packages and aluminium can capacitors with polarity bands.
                for (int32 I=0;I<10;++I)
                {
                    const double X=I-4.5;
                    Socket.Block({X,S*7.46,.239},{.774,.72,.233});
                    for (int32 K=-2;K<=2;++K)
                        Solder.Joint({X+K*.123,S*7.46,.112},.092,.936,.075,.017);
                    Solder.Joint({X,S*8.54,.112},.95,1.026,.15,.048);
                    Ferrite.Housing({X,S*8.54,.464},{.89,.891,.574},.082);
                    Silk.Line({X+.14,S*8.54-.24,.754},{X+.14,S*8.54+.24,.754},.063);
                    Silk.Line({X,S*8.54-.24,.754},{X,S*8.54+.13,.754},.052);
                    const FVector Can(X,S*9.62,0.);
                    Socket.Revolve(Can,{{.36,.12},{.36,.20},{.31,.22}},16);
                    Solder.Revolve(Can,{{.315,.20},{.315,.628},{.30,.653},{.315,.679},
                        {.315,.695},{.28,.748},{.244,.748},{.226,.735}},16);
                    Solder.PadFace(Can+FVector(0.,0.,.735),.226,16);
                    Ferrite.Line(Can+FVector(.188,-.169,.754),Can+FVector(.188,.169,.754),.091);
                    Socket.Line(Can+FVector(-.08,-.146,.739),Can+FVector(-.08,.146,.739),.037);
                    Socket.Line(Can+FVector(-.183,0,.739),Can+FVector(.023,0,.739),.038);
                }
            }
            // Shared auxiliary footprint. The low-power SKU leaves these
            // exposed. The harness encloses them when the lead is attached.
            for (int32 I=0;I<6;++I)
            {
                const double Y=4.58+.48*I;
                Mask.Line({4.7,Y,.119},{5.37,Y,.119},.096);
                Gold.Joint({5.51,Y,.115},.425,.269,.048,.03);
                Silk.Line({5.085,Y-.12,.121},{5.085,Y+.12,.121},.043);
            }
            // Stamp through-slots in the bracket and leave real clearance
            // around the four recessed tongues. All strips share one section.
            const auto Strip=[&](double Left,double Right,double Low,double High)
            {
                Solder.Block({(Left+Right)*.5,-14.93,(Low+High)*.5},
                    {Right-Left,.192,High-Low});
            };
            Strip(-6.015,6.015,-.36,.20);
            Strip(-6.015,6.015,.82,1.115);
            Strip(-6.015,6.015,1.723,1.88);
            Strip(-6.015,-5.145,1.115,1.723);
            Strip(5.145,6.015,1.115,1.723);
            for (int32 I=-10;I<10;++I)
                Strip(I*.50+.145,I*.50+.355,1.115,1.723);
            Solder.Block({5.91,-14.58,.76},{.21,.76,2.24});
            double Left=-6.015;
            for (int32 I=0;I<4;++I)
            {
                const double X=-4.16+I*2.70;
                Strip(Left,X-.85,.20,.82);
                Left=X+.85;
                Solder.Housing({X,-13.87,.51},{1.93,1.89,.77},.13);
                Socket.Block({X,-14.827,.51},{1.74,.030,.64});
                // Splayed lip with dark side walls, then two combs of
                // contacts folded over the insert just inside the mouth.
                for(double D:{-1.,1.})
                {
                    const FVector A(X-.85*D,-15.026,.51-.31*D);
                    const FVector B(X+.85*D,-15.026,.51-.31*D);
                    const FVector C(X+.85*D,-15.026,.51+.31*D);
                    const FVector U(X-.78*D,-14.967,.51-.25*D);
                    const FVector V(X+.78*D,-14.967,.51-.25*D);
                    const FVector W(X+.78*D,-14.967,.51+.25*D);
                    const FVector Back(0,.136,0);
                    Solder.Face(A,B,V,U);
                    Solder.Face(B,C,W,V);
                    Socket.Face(U,V,V+Back,U+Back);
                    Socket.Face(V,W,W+Back,V+Back);
                    for(int32 Pin=0;Pin<10;++Pin)
                        Gold.Block({X+(Pin-4.5)*.130,-14.928,.51+D*.049},{.066,.18,.028});
                }
                Ferrite.Block({X,-14.92,.51},{1.35,.17,.084});
                Solder.Line({X-.70,-14.73,.91},{X+.70,-14.73,.91},.05);
                for(double D:{-1.,1.})
                    Socket.Block({X+.478*D,-13.39,.897},{.21,.42,.031});
            }
            Strip(Left,6.015,.20,.82);
            Silk.Stamp({.10,11.56,.122},.497);
            Finish(Parent,Substrate,{.008f,.040f,.035f},.38f,.05f,true,nullptr,true);
            Finish(Parent,Mask,{.019f,.088f,.068f},.24f,.18f);
            Finish(Parent,Gold,{.98f,.69f,.22f},.16f,.96f);
            Finish(Parent,Socket,Carbon,.529f,.04f);
            Finish(Parent,Solder,Aluminium,.28f,.90f,false,nullptr,true);
            Finish(Parent,Ferrite,{.076f,.082f,.091f},.58f,.082f);
            Finish(Parent,Silk,{.56f,.59f,.54f},.55f,.03f);
            Finish(Parent,Porcelain,{.275f,.143f,.066f},.36f,.1f);
        }

        // Board-local, not a cable accessory. The outer rail of the heatsink
        // ends at X 5.27. The receptacle is soldered immediately outboard.
        // The mating face lies at 6.45 and the cable approaches along -X.
        UProceduralMeshComponent* PowerSocket(USceneComponent* Parent) const
        {
            FMetalwork Shell,Terminals;
            const auto Wall=[&](double X,double Y,double Z,double L,double W,double H)
            {
                Shell.Block({X,5.78+Y,1.01+Z},{L,W,H});
            };
            Wall(5.53,0.,-.005,.39,3.29,1.47);
            Wall(5.92,0.,-.704,1.06,3.31,.19);
            Wall(5.92,0., .714,1.06,3.31,.112);
            for (double S : {-1.,1.})
            {
                Wall(6.075,1.537*S,.02,.75,.202,1.267);
                Wall(6.075,1.028*S,.57,.75,.804,.172);
                Wall(5.68,1.476*S,-.812,.60,.22,.134);
                Wall(5.976,1.616*S,-.06,.492,.148,.68);
            }
            // Six columns of paired current contacts. The thin top pocket
            // takes only the four sense contacts and keys the orientation.
            Wall(6.069,0.,0.,.75,2.9,.071);
            Wall(6.069,0.,.477,.75,2.9,.052);
            for(int32 I=0; I<6; ++I)
            {
                const double Y=(I-2.5)*.49;
                if(I<5) Wall(6.069,Y+.245,0.,.75,.069,.978);
                for(double Sign : {-1.,1.})
                    Terminals.Block({5.970,5.78+Y,1.01+Sign*.245},{.542,.104,.104});
                Terminals.Joint({5.502,5.78+Y,.152},.365,.204,.18,.039);
            }
            for(int32 I=0; I<4; ++I)
                Terminals.Block({5.98,5.78+(I-1.5)*.278,1.585},{.533,.086,.062});
            // Moulded latch stop and alignment chevron visible past the fins.
            Wall(6.13,0.,.828,.25,.74,.131);
            for(double S : {-1.,1.})
                Terminals.Line({6.02,5.78+S*.94,1.786},{6.303,5.78+S*.94,1.786},.086);
            auto* Body=Finish(Parent,Shell,Graphite,.47f,.05f);
            Finish(Body,Terminals,{.83f,.54f,.181f},.25f,.79f);
            return Body;
        }

        // Captive PH1 head with sloping walls down to the actual cross recess.
        // The bit engages .055 cm below the top. Screw and coil have distinct
        // transforms so driving never resizes the head or shifts its axis.
        static void ScrewHead(FMetalwork& Steel,FMetalwork& Recess,FVector P)
        {
            Steel.Revolve(P,{{.132,-.199},{.134,-.114},{.259,-.105},
                {.269,-.09},{.251,-.035},{.215,0.}},24);
            const auto Polar=[&](int32 I)
            {
                const double A=I*UE_DOUBLE_PI/12.;
                return P+FVector(.215*FMath::Cos(A),.215*FMath::Sin(A),0.);
            };
            for(int32 Quadrant=0;Quadrant<4;++Quadrant)
            {
                const FRotator R(0.,Quadrant*90.,0.);
                const FVector Groove[]={{.161,0.,0.},{.161,.044,0.},{.093,.044,0.},
                    {.059,.059,0.},{.044,.093,0.},{.044,.161,0.},{0.,.161,0.}};
                const FVector Depth(0.,0.,-.076);
                for(int32 J=0;J<6;++J)
                {
                    const FVector A=R.RotateVector(Groove[J]),B=R.RotateVector(Groove[J+1]);
                    const int32 K=Quadrant*6+J;
                    Steel.Face(P+A,Polar(K),Polar(K+1),P+B);
                    Steel.Face(P+A,P+B,P+B*.75+Depth,P+A*.75+Depth);
                }
            }
            Recess.PadFace(P+FVector(0.,0.,-.075),.179,20);
        }

        static void ScrewSpring(FMetalwork& Steel)
        {
            TArray<FVector> Path;
            Path.Reserve(41);
            for(int32 I=0;I<=40;++I)
            {
                const double A=I*UE_DOUBLE_PI/10.;
                Path.Add({.217*FMath::Cos(A),.217*FMath::Sin(A),.008+.307*I/40.});
            }
            Steel.Tube(Path,.022,FVector::UpVector,7);
        }

        void Radiator(USceneComponent* Parent) const
        {
            FMetalwork Foil,Fold,Nickel,Copper,Insulator;
            // Board Z -1.90 plus the upper faces of the installed paste
            // (.509 + .017) and pads (.590 + .175), from VectraLab.cpp.
            Copper.Housing({0,0,-1.261},{5.61,5.61,.226},.18);
            Nickel.Housing({0,0,-1.118},{6.14,6.14,.14},.16);
            for (double Side : {-1.,1.})
            {
                // Cold plate seam and milled registration lands beside
                // the exposed copper, clear of the flat TIM contact face.
                Insulator.Block({2.843*Side,0.,-1.165},{.08,5.61,.065});
                Insulator.Block({0.,2.843*Side,-1.165},{5.61,.08,.065});
                for (int32 I=0; I<53; ++I)
                {
                    const double Y=Side*(.38+I*.259);
                    const double Width=I%4==0 ? 10.40 : 10.53;
                    Foil.Block({0,Y,.182},{Width,.077,2.08});
                    // Roll the bright leading lip into a satin return. Two
                    // quads per fin replace the six-sided decorative box.
                    const double L=Width*.5-.064;
                    Fold.Face({-L,Y-.038,1.208},{L,Y-.038,1.208},
                              {L,Y-.01,1.231},{-L,Y-.01,1.231});
                    Fold.Face({-L,Y-.01,1.231},{L,Y-.01,1.231},
                              {L,Y+.087,1.231},{-L,Y+.087,1.231});
                }
                for (double Edge : {-1.,1.})
                {
                    const double X=Edge*3.94,Y=Side*3.94;
                    Nickel.Revolve({X,Y,0},{{.34,-1.71},{.35,-1.65},{.35,-.73},{.43,-.72}},20);
                    Insulator.Revolve({X,Y,0},{{.30,-1.76},{.38,-1.71},{.25,-1.71}},20);
                    Nickel.Revolve({X,Y,0},{{.39,-1.66},{.42,-1.64},{.42,-1.56},{.35,-1.54}},16);
                    // A spring washer under the cold plate screw shoulder.
                    Insulator.Revolve({X,Y,0},{{.354,-1.53},{.379,-1.5},{.379,-1.44},{.354,-1.42}},16);
                    // Keep the capture surface clear of the impellers.
                    Nickel.Block({Edge*5.215,Side*7.1,1.119},{.085,13.55,.196});
                    for(double Track : {1.98,10.65})
                    {
                        if(Edge>0.) Fold.Block({0.,Side*Track,1.191},{10.45,.123,.105});
                        Nickel.Block({Edge*5.237,Side*Track,.45},{.056,.123,1.39});
                    }
                    // Threaded boss for the matching captive shroud screw.
                    // The chamfered rim seats against the end cap at Z 1.32.
                    const FVector Boss(Edge*5.43,Side*14.35,0.);
                    Nickel.Revolve(Boss,{{.267,.68},{.342,.71},{.362,.76},{.362,1.26},
                        {.338,1.32},{.291,1.32},{.259,1.285},{.259,.71},{.267,.68}},16);
                    Insulator.PadFace(Boss+FVector(0.,0.,.703),.264,20);
                    // The return bend keeps its radius. Lift each lower run
                    // clear of the memory pads and both banks of chokes,
                    // then rise above the taller connector shells at the end.
                    constexpr double PipeZ=-.891,BendZ=-.730;
                    for (int32 I=0;I<2;++I)
                    {
                        const double Start=Edge*(.53+I*1.04);
                        const double End=Edge*(3.32+I*1.37);
                        TArray<FVector> Path{{Start,0,PipeZ},{Start,Side*2.7,PipeZ},
                            {Start+Edge*.21,Side*3.38,PipeZ},{End-Edge*.42,Side*6.87,PipeZ},
                            {End-Edge*.10,Side*7.50,PipeZ},{End,Side*8.02,PipeZ},
                            {End,Side*12.66,BendZ}};
                        const int32 BendStart=Path.Num();
                        for (int32 K=0;K<=12;++K)
                        {
                            const double A=K*UE_DOUBLE_PI/12.;
                            Path.Emplace(End,Side*(13.66+.76*FMath::Sin(A)),BendZ+.76*(1.-FMath::Cos(A)));
                        }
                        Path.Emplace(End,0.,BendZ+1.52);
                        Copper.Tube(Path,.224,FVector::ForwardVector,14);
                        // Swaged collars follow the actual U-bend at both
                        // ends instead of projecting through the end plate.
                        for(int32 K : {1,9})
                        {
                            TArray<FVector> Neck{Path[BendStart+K],Path[BendStart+K+1],Path[BendStart+K+2]};
                            Copper.Tube(Neck,.245,FVector::ForwardVector,12);
                        }
                    }
                }
                Nickel.Block({4.16*Side,0,-.986},{1.84,5.30,.298});
                Nickel.Block({0,4.16*Side,-.986},{5.30,1.84,.298});
                Nickel.Block({5.19*Side,0,-.36},{.16,27.72,1.02});
                Nickel.Block({0,13.99*Side,.32},{10.87,.15,1.93});
            }
            // Deeper channels receive little bounce light. Retain a lighter
            // satin return on each fin, including in the exploded view.
            Finish(Parent,Foil,{.18f,.21f,.23f},.34f,.88f,false,nullptr,true);
            Finish(Parent,Fold,{.34f,.38f,.41f},.32f,.86f);
            Finish(Parent,Nickel,{.46f,.50f,.54f},.24f,.92f,false,nullptr,true);
            Finish(Parent,Copper,{.88f,.40f,.17f},.20f,.95f,false,nullptr,true);
            Finish(Parent,Insulator,{.093f,.130f,.139f},.6f,.01f);
        }

        void Driver(USceneComponent* Parent) const
        {
            FMetalwork ToolSteel,Sleeve,Rubber,Paint;
            // PH1 cross bit, hex tang, satin shaft and knurled chuck.
            for (double A : {0.,90.}) Sleeve.Block({0.,0.,.13},{.25,.069,.26},A);
            Sleeve.Revolve({},{{.079,.07},{.167,.34},{.167,1.06},{.18,1.15}},6);
            ToolSteel.Revolve({},{{.16,1.02},{.22,1.09},{.22,7.49},{.35,7.64},{.35,8.46}},28);
            Sleeve.Revolve({},{{.31,7.68},{.44,7.83},{.44,8.12},{.74,8.21},{.80,8.32},{.80,9.68}},36);
            ToolSteel.Revolve({},{{.80,8.50},{.844,8.55},{.844,9.10},{.80,9.15}},44);
            for (int32 I=0;I<40;++I)
            {
                const double A=I*9.;
                Sleeve.Block(FRotator(0.,A,0.).RotateVector({.844,0.,8.825}),{.039,.036,.43},A);
            }
            Paint.Revolve({},{{.79,9.33},{1.05,9.43},{1.21,9.72},{1.24,9.97},{1.12,10.61},
                {1.055,11.39},{1.11,13.15},{1.226,15.73},{1.22,16.41},{1.13,16.86},{1.,16.97}},48);
            for (int32 I=0;I<10;++I)
            {
                const double A=I*36.;
                TArray<FVector> Path;
                for (const FVector& P : {FVector(.92,0,10.28),FVector(1.,0,10.62),FVector(.943,0,11.39),
                                         FVector(1.,0,13.15),FVector(1.116,0,15.73),FVector(1.10,0,16.30),FVector(.99,0,16.66)})
                    Path.Add(FRotator(0.,A,0.).RotateVector(P));
                Rubber.Tube(Path,.167,FVector::ForwardVector,10);
            }
            Rubber.Revolve({},{{1.,16.85},{1.15,17.06},{1.16,17.38},{1.10,17.56},{.91,17.65}},48);
            Rubber.PadFace({0.,0.,17.65},.91,48);
            ToolSteel.Revolve({},{{.79,17.64},{.75,17.70}},40);
            ToolSteel.PadFace({0.,0.,17.70},.75,40);
            for (double A : {0.,90.}) Sleeve.Block({0,0,17.71},{.94,.17,.034},A);
            Finish(Parent,ToolSteel,Aluminium,.24f,.81f);
            Finish(Parent,Sleeve,Graphite,.33f,.61f);
            Finish(Parent,Rubber,Carbon,.64f,.015f);
            Finish(Parent,Paint,{.73f,.092f,.018f},.44f,.02f);
        }

        // Logo 03 uses the untransformed paths of SE-03-Icon.svg. Recenter
        // those coordinates on the rotor and print inside its 22.2 mm cap.
        static void ProcessorPrint(FMetalwork& Lime,FMetalwork& Ivory,FMetalwork& Ink)
        {
            const auto Point=[](double X,double Y,double Z=1.148)
            {
                return FVector((109.-Y)*.0069,(X-144.)*.0069,Z);
            };
            const auto Pad=[&](FMetalwork& Layer,double X,double Y,double W,double H)
            {
                Layer.Face(Point(X,Y),Point(X+W,Y),Point(X+W,Y+H),Point(X,Y+H));
            };
            // Mirror the three facets of the upper-left package bracket.
            for (double SX : {-1.,1.})
                for (double SY : {-1.,1.})
                {
                    const auto Corner=[&](double X,double Y)
                    {
                        return Point(144.+SX*(X-144.),109.+SY*(Y-109.));
                    };
                    const auto Band=[&](FVector A,FVector B,FVector C,FVector D)
                    {
                        if (SX==SY) Lime.Face(A,B,C,D);
                        else Lime.Face(A,D,C,B);
                    };
                    Band(Corner(22,57),Corner(22,32),Corner(33,36),Corner(33,57));
                    Band(Corner(22,32),Corner(52,2),Corner(56,13),Corner(33,36));
                    Band(Corner(52,2),Corner(84,2),Corner(84,13),Corner(56,13));
                }
            Pad(Lime,78,43,132,132);
            for (int I=0;I<3;++I)
            {
                Pad(Ivory,96+36*I,2,24,21);
                Pad(Ivory,96+36*I,195,24,21);
                Pad(Ivory,22,66+32*I,21,22);
                Pad(Ivory,245,66+32*I,21,22);
                const double Y=102.+20.*I, X=118.+18.*I;
                Pad(Lime,54,Y-5,24,10);
                // Three cut-outs printed in cap ink. Their bends and round
                // terminals are shared by the fixed and rotating views.
                constexpr double Z=1.159;
                const FVector Upper=Point(X-2.07,Y-5,Z),Lower=Point(X+2.07,Y+5,Z);
                Ink.Face(Point(78,Y-5,Z),Upper,Lower,Point(78,Y+5,Z));
                Ink.Face(Upper,Point(X+28.84,Y-35.91,Z),Point(X+35.91,Y-28.84,Z),Lower);
                Ink.PadFace(Point(X+38.5,Y-38.5,Z),.069,12);
            }
        }

        void Impeller(USceneComponent* Parent) const
        {
            FMetalwork Polymer,Black,Turned,Mark,Contacts;
            Polymer.Rotor();
            Polymer.Revolve({},{{0.,-.18},{1.32,-.18},{1.46,-.04},{1.46,.91},{1.41,1.03},{1.30,1.05}},64);
            Polymer.PadFace({0.,0.,1.05},1.30,64);
            Turned.Revolve({},{{1.12,1.05},{1.29,1.05},{1.32,1.07},{1.27,1.11},{1.12,1.11}},64);
            Black.Revolve({},{{1.18,1.05},{1.18,1.10},{1.11,1.135}},64);
            Black.PadFace({0.,0.,1.135},1.11,64);
            // Retaining groove and recessed boss on the back of the hub.
            Black.Revolve({},{{1.297,1.084},{1.288,1.10},{1.253,1.111},{1.238,1.111}},48);
            Turned.Revolve({},{{.27,-.238},{.51,-.238},{.55,-.215},{.55,-.17}},32);
            Black.Revolve({},{{.0,-.239},{.25,-.239},{.27,-.213}},24);
            ProcessorPrint(Mark,Contacts,Black);
            Finish(Parent,Polymer,{.046f,.055f,.067f},.36f,.06f,false,nullptr,true);
            Finish(Parent,Turned,Aluminium,.22f,.82f);
            Finish(Parent,Black,Carbon,.42f,.33f);
            Finish(Parent,Mark,FLinearColor::FromSRGBColor(FColor(192,246,91)),.43f,.02f);
            Finish(Parent,Contacts,FLinearColor::FromSRGBColor(FColor(251,249,240)),.43f,.02f);
        }

        // The four captive screws, fin returns and outside dimensions are
        // fixed. Change just the five existing sections on a layout switch.
        static double RotorY(int32 Layout,int32 Index)
        {
            return Layout==3 ? (Index-1)*9.30 : (Index==0 ? -8.15 : 8.15);
        }
        static double RotorScale(int32 Layout) { return Layout==3 ? .79 : 1.; }

        void Casing(USceneComponent* Parent,int32 Layout=2,bool Recut=false)
        {
            FMetalwork Body,Shadow,Edge,Bright,Paint;
            // Join a circular inlet to its square frame. These are real
            // openings with visible stator spokes and separate metal lips.
            const bool Triple=Layout==3;
            const double Factor=RotorScale(Layout);
            const double HalfBay=Triple ? 4.65 : 5.83;
            for(int32 Bay=0;Bay<Layout;++Bay)
            {
                const FVector Center(0.,RotorY(Layout,Bay),0.);
                auto Corner=[Center,HalfBay](int32 I,double Size,double Z)
                {
                    const double A=2.*UE_DOUBLE_PI*(I/96.+.125);
                    const FVector R(FMath::Cos(A),FMath::Sin(A),0.);
                    return Center+R*FVector(Size,HalfBay,0.)/FMath::Max(FMath::Abs(R.X),FMath::Abs(R.Y))+FVector(0.,0.,Z);
                };
                auto Lip=[Center,Factor](int32 I,double Z)
                {
                    const double A=2.*UE_DOUBLE_PI*(I/96.+.125);
                    return Center+FVector(5.32*Factor*FMath::Cos(A),5.32*Factor*FMath::Sin(A),Z);
                };
                for (int32 I=0;I<96;++I)
                {
                    const int32 J=I+1;
                    Body.Face(Lip(I,.41),Corner(I,5.83,.41),Corner(J,5.83,.41),Lip(J,.41));
                    Body.Face(Corner(I,5.83,-.35),Lip(I,-.35),Lip(J,-.35),Corner(J,5.83,-.35));
                    Body.Face(Corner(I,5.83,-.35),Corner(J,5.83,-.35),Corner(J,5.83,.41),Corner(I,5.83,.41));
                }
                const int32 Segments=Triple ? 64 : 96;
                Shadow.Revolve(Center,{{5.44*Factor,.43},{5.27*Factor,.42},{5.21*Factor,.32},{5.21*Factor,-.35},{5.41*Factor,-.35}},Segments);
                Edge.Revolve(Center,{{5.52*Factor,.38},{5.50*Factor,.47},{5.42*Factor,.55},{5.33*Factor,.54},{5.23*Factor,.43},{5.23*Factor,.31}},Segments);
                Bright.Revolve(Center,{{5.44*Factor,.535},{5.42*Factor,.56},{5.36*Factor,.56},{5.33*Factor,.54}},Segments);
                // Three-point motor mount below the bearing, visible when
                // separating the cooler. Stationary hardware stays on the frame.
                Shadow.Revolve(Center,{{0.,-.366},{1.20,-.366},{1.25,-.295},{1.25,-.24},{1.13,-.222}},32);
                Edge.Revolve(Center,{{.68,-.385},{.79,-.385},{.84,-.363}},24);
                for (int32 K=0;K<3;++K)
                {
                    const double A=K*120.+22.;
                    Shadow.Block(Center+FRotator(0.,A,0.).RotateVector({2.75*Factor,0,-.25}),{5.55*Factor,.34,.21},A+8.);
                    const FVector Lug=Center+FRotator(0.,A,0.).RotateVector({.99,0,0});
                    Edge.Revolve(Lug,{{0.,-.383},{.111,-.383},{.123,-.365}},12);
                }
            }
            if(Layout==1)
            {
                // The unpowered end is an open, ribbed pass-through above
                // the fin stack. Bridge the rails, leaving real gaps.
                for(double Side : {-1.,1.})
                {
                    Body.Housing({Side*5.39,8.15,0.},{.88,11.66,.78},.15);
                    Body.Housing({0.,8.15+Side*5.48,0.},{10.,.7,.78},.15);
                }
                for(int K=-8;K<=8;++K)
                {
                    Body.Block({0.,8.15+K*.55,-.01},{10.19,.21,.70},6.);
                    Edge.Block({0.,8.15+K*.55,.35},{10.19,.05,.04},6.);
                }
                Paint.Block({5.38,8.15,.402},{.25,9.62,.042});
            }
            for(double Side : {-1.,1.})
            {
                // Nineteen open slots between raked webs in each end cap.
                // The rolled lip catches the bench lamp, with the stationary
                // copper returns visible underneath when the cover seats.
                for (double End : {-1.,1.})
                {
                    Body.Housing({End*5.2775,Side*14.45,.01},{1.115,1.,.78},.22);
                    Body.Block({0.,Side*14.45+End*.4225,.01},{9.96,.155,.76});
                }
                for (int32 I=-10;I<10;++I)
                {
                    const FVector P((I+.5)*.5,Side*14.45,.38);
                    const FVector Rake(.12,.345,0.),Half(.115,0.,0.);
                    const FVector A=P-Rake-Half,B=P-Rake+Half,C=P+Rake+Half,D=P+Rake-Half;
                    const FVector LipWidth(.041,0.,0.),Roll(0.,0.,.038),Depth(0.,0.,.738);
                    Body.Face(A,B-LipWidth,C-LipWidth,D);
                    Edge.Face(B-LipWidth,B-Roll,C-Roll,C-LipWidth);
                    Shadow.Face(B-Roll,B-Depth,C-Depth,C-Roll);
                    Body.Face(A,D,D-Depth,A-Depth);
                    Body.Face(A-Depth,D-Depth,C-Depth,B-Depth);
                }
                Edge.Housing({Side*5.87,0.,-.0225},{.25,29.64,.795},.11);
                Bright.Block({Side*5.89,0.,.388},{.066,29.12,.035});
                Paint.Block({Side*6.,0.,-.09},{.016,16.,.19});
                // Bevels catch the task lamp only at a grazing angle. Keep
                // the narrow reveals clear of the 5.52 cm inlet lips.
                for(double End : {-1.,1.})
                {
                    const FVector CornerA(Side*5.66,End*12.79,.419);
                    const FVector CornerB(Side*4.57,End*13.88,.419);
                    Shadow.Line(CornerA,CornerB,.095);
                    Bright.Line(CornerA+FVector(Side*.049,End*.049,.002),
                                CornerB+FVector(Side*.049,End*.049,.002),.033);
                    if(Triple) continue;
                    Shadow.Line({Side*5.66,End*3.69,.418},{Side*4.48,End*2.51,.418},.087);
                    Edge.Line({Side*4.47,End*2.51,.42},{Side*2.84,End*2.51,.42},.107);
                    for(int K=0;K<4;++K)
                        Edge.Block({Side*5.25,End*(3.23+.252*K),.425},{.157,.083,.037},-41.*Side*End);
                }
                for (double End : {-1.,1.})
                {
                    // The HUD/PH1 bit targets Z 2.24 at a shroud offset of 1.70.
                    const FVector P(5.43*End,14.35*Side,0.);
                    // Static ferrule. The moving head and spring are cached
                    // separately and survive a change of shroud layout.
                    Shadow.Revolve(P,{{.38,.396},{.36,.418},{.143,.418}},28);
                    Shadow.PadFace(P+FVector(0,0,.417),.15,20);
                    Edge.Revolve(P,{{.344,.401},{.331,.429},{.291,.429},{.277,.414}},24);
                    // The captive guide stays inside the loose shroud's
                    // -.42 cm tray clearance. The deeper socket stays on the cooler.
                    Shadow.Revolve(P,{{.19,-.42},{.245,-.40},{.245,-.29}},16);
                }
            }
            if(Triple)
            {
                // Keep both printed lines on a fixed rail outside the rotor.
                for(double Side : {-1.,1.})
                {
                    Shadow.Housing({Side*5.06,0.,.445},{1.29,6.22,.108},.15);
                    Paint.Block({Side*5.02,Side*7.32,.445},{.36,8.14,.10});
                    Paint.Block({Side*5.02,-Side*4.52,.445},{.36,2.48,.10});
                }
            }
            else
            {
            Body.Housing({0.,0.,0.},{11.67,4.68,.78},.12);
            Edge.Housing({0.,0.,.386},{11.58,4.31,.16},.32);
            Shadow.Housing({0.,0.,.471},{11.34,3.91,.078},.26);
            // The lab prints the player-selected edition on this flat bridge.
            for (double S : {-1.,1.})
            {
                // Reserve the smooth centre for the hot-stamped maker mark,
                // the existing two name lines and the generation code.
                for (int I=4;I<11;++I)
                {
                    const double X=S*(1.4+I*.37);
                    Body.Block({X,0.,.525},{.20,3.26,.059},-9.);
                    // Narrow polished land on the raised diagonal bridge ribs.
                    const FVector Offset(.068,0.,.558);
                    const FVector Axial(.244,1.54,0.);
                    const FVector Center=FVector(X,0.,0.)+Offset;
                    Edge.Line(Center-Axial,Center+Axial,.034);
                }
                Bright.Block({S*1.04,0.,.522},{.033,3.12,.024});
                // Satin inlays straddle the bridge lips. Leave the fan rings
                // and the captive driver targets clear at every tilt.
                Paint.Block({0.,S*2.19,.427},{9.18,.32,.10});
                Paint.Block({S*4.89,S*2.19,.427},{.29,.32,.10});
            }
            }
            if(Recut)
            {
                for(const auto& Child : Parent->GetAttachChildren())
                {
                    auto* Mesh=Cast<UProceduralMeshComponent>(Child);
                    if(!Mesh) continue;
                    if(Mesh->ComponentHasTag(ShellTag)) Body.Write(Mesh);
                    else if(Mesh->ComponentHasTag(InteriorTag)) Shadow.Write(Mesh);
                    else if(Mesh->ComponentHasTag(TrimTag)) Edge.Write(Mesh);
                    else if(Mesh->ComponentHasTag(ChromeTag)) Bright.Write(Mesh);
                    else if(Mesh->ComponentHasTag(StripeTag)) Paint.Write(Mesh);
                }
                return;
            }
            Finish(Parent,Body,Graphite,.36f,.36f,true,nullptr,true)->ComponentTags.Add(ShellTag);
            Finish(Parent,Shadow,Carbon,.44f,.16f)->ComponentTags.Add(InteriorTag);
            Finish(Parent,Edge,Titanium,.30f,.83f,false,nullptr,true)->ComponentTags.Add(TrimTag);
            Finish(Parent,Bright,Aluminium,.23f,.84f)->ComponentTags.Add(ChromeTag);
            auto* Inlay=Finish(Parent,Paint,Graphite,.37f,.06f,false,Stripe);
            Inlay->ComponentTags.Add(StripeTag);
            Stripe=CastChecked<UMaterialInstanceDynamic>(Inlay->GetMaterial(0));
        }
    };
}
