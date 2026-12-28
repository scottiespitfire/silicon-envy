// Include once at file scope. Geometry, lights and materials all belong to
// the visit actor. The movement controller owns the bounds and furnishing
// footprints. Entry faces +X, floor Z=0, inside faces at X=+/-480, Y=+/-360.
#include "GPUHardware.h"
#include "Components/PointLightComponent.h"

namespace Vectra
{
    inline void BuildGarageShell44(AActor* Garage,UMaterialInterface* Paint)
    {
        if(!Garage || !Garage->GetRootComponent() || !Paint) return;

        // Batch by physical finish, including fasteners and markings. Only
        // the envelope, frames and heavy structure cast directional shadows.
        using FBatch44=VectraHardware::FMetalwork;
        FBatch44 Slab,Mortar,Blockwork,Teal,Steel,Trim,Alloy,Dark,Ochre,Diffuser,Glass;
        FBatch44 Brick,Leaf49,Glazing49;
        const FVector Up=FVector::UpVector;
        const FVector XAxis=FVector::ForwardVector;
        const FVector YAxis=FVector::RightVector;
        const auto Beam=[](FBatch44& Batch,FVector A,FVector B,double Width,double Depth)
        {
            const FVector Span=B-A;
            const FVector Along=Span.GetSafeNormal();
            const FVector Across=((FMath::Abs(Along.Z)>.99 ? FVector::RightVector : FVector::UpVector)^Along).GetSafeNormal();
            const FVector V=Across*(Width*.5),W=(Along^Across)*(Depth*.5);
            Batch.Face(A-V-W,A+V-W,B+V-W,B-V-W);
            Batch.Face(A+V+W,A-V+W,B-V+W,B+V+W);
            Batch.Face(A+V-W,A+V+W,B+V+W,B+V-W);
            Batch.Face(A-V+W,A-V-W,B-V-W,B-V+W);
            Batch.Face(A-V-W,A-V+W,A+V+W,A+V-W);
            Batch.Face(B-V-W,B+V-W,B+V+W,B-V+W);
        };
        const auto Pipe=[&](FBatch44& Batch,FVector A,FVector B,double Radius,int32 Sides=10)
        {
            Batch.Tube({A,B},Radius,FMath::Abs((B-A).GetSafeNormal().Z)>.95 ? YAxis : Up,Sides);
        };

        // Poured slab, saw cuts, narrow perimeter seal and the old loading
        // lane. Shallow faces keep floor paint flush even in low-angle light.
        Slab.Block({0.,0.,-10.},{1000.,760.,20.});
        for(double X:{-240.,0.,240.})
            Mortar.Line({X,-360.,.035},{X,360.,.035},.59);
        for(double Y:{-180.,0.,180.})
            Mortar.Line({-480.,Y,.04},{480.,Y,.04},.59);
        for(double S:{-1.,1.})
        {
            Dark.Line({S*479.,-360.,.055},{S*479.,360.,.055},2.2);
            Dark.Line({-480.,S*359.,.06},{480.,S*359.,.06},2.2);
        }
        FRandomStream Wear(41448);
        for(double X:{87.,343.})
        {
            for(int32 I=0;I<5;++I)
            {
                const double Y=137.+I*44.;
                Ochre.Line({X,Y,.08},{X,Y+32.,.08},5.);
                for(int32 J=0;J<7;++J)
                {
                    const FVector Chip(X+Wear.FRandRange(-2.f,2.f),Y+Wear.FRandRange(1.f,29.f),.10);
                    Slab.Line(Chip,Chip+FVector(.28,Wear.FRandRange(.4f,3.1f),0.),Wear.FRandRange(.29f,1.25f));
                }
            }
        }
        // Recessed trench drain immediately inside the shutter.
        Dark.Block({215.,328.,.085},{226.,13.,.14});
        for(double Y:{321.7,334.3}) Alloy.Block({215.,Y,.17},{226.,1.,.2});
        for(int32 I=0;I<94;++I)
            Steel.Block({103.4+I*2.4,328.,.225},{1.35,11.7,.19});

        // Each wall is written in its own local frame. A panel's outside
        // backing closes the shell; only exposed block faces need joints.
        const auto Wall=[&](FVector Origin,FVector Along,FVector In,double L,double R,double Low,double High)
        {
            const auto P=[&](double S,double H,double Depth)
            {
                return Origin+Along*S+Up*H+In*Depth;
            };
            const FVector Size=Along*(R-L)+In.GetAbs()*19.5+Up*(High-Low);
            Mortar.Block(P((L+R)*.5,(Low+High)*.5,-10.25),Size);
            // Staggered 40 x 20 cm concrete block with a shallow mortar reveal.
            const bool Reverse=((Along^Up)|In)<0.;
            for(int32 Row=0;Row<19;++Row)
            {
                const double Z0=FMath::Max(Low,Row*20.+.31);
                const double Z1=FMath::Min(High,Row*20.+19.69);
                if(Z1-Z0<.5) continue;
                FBatch44& Finish=Z0<120. ? Teal : Blockwork;
                for(double A=-500.+(Row%2)*20.;A<R;A+=40.)
                {
                    const double Start=FMath::Max(L,A+.31);
                    const double End=FMath::Min(R,A+39.69);
                    if(End-Start<.75) continue;
                    const double U0=Reverse ? End : Start,U1=Reverse ? Start : End;
                    const double F=Wear.FRandRange(-.09f,.08f);
                    Finish.Face(P(U0,Z0,F),P(U1,Z0,F),P(U1,Z1,F),P(U0,Z1,F));
                }
            }
            if(Low<120. && High>=120.)
            {
                Ochre.Block(P((L+R)*.5,118.,.32),Along*(R-L)+In.GetAbs()*.5+Up*2.8);
                Steel.Block(P((L+R)*.5,5.,.86),Along*(R-L)+In.GetAbs()*1.8+Up*10.);
            }
        };
        const FVector East(480.,0.,0.),West(-480.,0.,0.),North(0.,-360.,0.),South(0.,360.,0.);
        Wall(East,YAxis,-XAxis,-380.,380.,0.,365.);
        Wall(West,YAxis,XAxis,-380.,-58.,0.,365.);
        Wall(West,YAxis,XAxis,58.,380.,0.,365.);
        Wall(West,YAxis,XAxis,-58.,58.,218.,365.);
        Wall(South,XAxis,-YAxis,-480.,65.,0.,365.);
        Wall(South,XAxis,-YAxis,365.,480.,0.,365.);
        Wall(South,XAxis,-YAxis,65.,365.,275.,365.);
        Wall(North,XAxis,YAxis,-480.,-312.,0.,365.);
        Wall(North,XAxis,YAxis,-18.,18.,0.,365.);
        Wall(North,XAxis,YAxis,312.,480.,0.,365.);
        for(double X:{-165.,165.})
        {
            Wall(North,XAxis,YAxis,X-147.,X+147.,0.,145.);
            Wall(North,XAxis,YAxis,X-147.,X+147.,281.,365.);
        }

        // Recessed steel factory lights. Real aperture and deep reveals
        // preserve parallax through each bay. No translucent screen in front.
        for(double X:{-165.,165.})
        {
            Trim.Block({X,-365.,144.},{307.,34.,4.});
            Alloy.Block({X,-347.6,142.8},{307.,1.6,3.8});
            for(double Z:{148.,247.,278.})
            {
                Steel.Block({X,-368.,Z},{294.,10.,6.});
                Alloy.Block({X,-362.7,Z+1.6},{294.,1.2,1.2});
            }
            for(int32 I=-2;I<=2;++I)
            {
                const double Axis=X+I*72.;
                Steel.Block({Axis,-367.,213.},{I%2 ? 4. : 6.,10.4,134.});
                Alloy.Block({Axis,-361.4,213.},{1.6,1.,133.});
            }
            for(double S:{-1.,1.})
            {
                const double H=X+S*72.;
                Alloy.Block({H,-360.,239.},{4.1,2.,9.});
                Dark.Block({H+S*3.5,-358.,240.},{9.,2.1,1.8});
                for(double Z:{158.,232.}) Alloy.Block({X+S*140.,-361.,Z},{3.,2.6,11.});
            }
        }

        // Exterior sliding leaf runs along the masonry, leaving the full
        // opening clear. Flush sill and pocket are outside the walking path.
        Alloy.Block({-490.,0.,.45},{30.,116.,.9});
        for(double S:{-1.,1.}) Steel.Block({-490.,59.*S,110.},{25.,8.,220.});
        Steel.Block({-490.,0.,219.},{25.,126.,9.});
        Steel.Block({-510.,62.,219.},{17.,255.,14.});
        Alloy.Block({-517.,62.,216.},{4.,249.,4.});
        Leaf49.Housing({-507.,0.,107.},{7.,115.,214.},1.5);
        for(double S:{-1.,1.})
        {
            Glazing49.Block({-507.+S*3.69,0.,17.},{.5,110.,30.});
            Glazing49.Block({-507.+S*3.71,0.,155.},{.65,47.,59.});
            for(int32 I=-5;I<=5;++I)
                Leaf49.Block({-507.+S*4.19,I*4.,155.},{.5,.55,58.});
            Glazing49.Block({-507.+S*4.,0.,107.},{1.1,111.,2.});
        }
        Steel.Block({-475.,0.,240.},{10.,50.,19.});
        // EXIT on a dark enamel tray, read facing -X.
        const auto ExitStroke=[&](double A,double B,double C,double D)
        {
            Beam(Diffuser,{-469.7,18.-A,245.5-B},{-469.7,18.-C,245.5-D},1.5,1.5);
        };
        ExitStroke(0.,0.,0.,11.); ExitStroke(0.,0.,7.,0.);
        ExitStroke(0.,5.5,6.,5.5); ExitStroke(0.,11.,7.,11.);
        ExitStroke(10.,0.,17.,11.); ExitStroke(17.,0.,10.,11.);
        ExitStroke(22.,0.,22.,11.); ExitStroke(27.,0.,36.,0.); ExitStroke(31.5,0.,31.5,11.);

        // Insulated sectional overhead door. The glazing row catches the
        // back lot light. Guide rails roll into overhead C channels.
        Dark.Block({215.,372.,137.5},{300.,9.,275.});
        for(int32 Panel=0;Panel<5;++Panel)
        {
            const double Z=27.5+55.*Panel;
            Trim.Block({215.,364.,Z},{298.,6.6,53.8});
            for(int32 Bay=0;Bay<4;++Bay)
            {
                const double X=102.5+75.*Bay;
                if(Panel==3)
                {
                    Steel.Block({X,360.,Z},{59.,2.4,31.});
                    Glass.Block({X,358.6,Z},{54.,1.,26.});
                    Alloy.Block({X,357.9,Z-12.6},{55.,1.,1.2});
                }
                else for(double S:{-1.,1.})
                {
                    Mortar.Block({X,360.5,Z+12.*S},{64.,.65,1.1});
                    Trim.Block({X,360.,Z+12.*S-.9},{64.,1.,1.3});
                }
            }
            if(Panel==0) continue;
            for(double X:{76.,140.,215.,290.,354.})
            {
                const double H=55.*Panel;
                Alloy.Block({X,359.5,H},{6.8,2.5,15.});
                for(double S:{-1.,1.})
                    Steel.Block({X,357.9,H+S*5.2},{1.6,1.1,1.6});
                Pipe(Steel,{X-4.,357.,H},{X+4.,357.,H},1.4);
            }
        }
        Dark.Block({215.,359.5,2.2},{300.,4.,4.4});
        Alloy.Block({215.,359.,7.},{299.,3.,5.});
        for(double X:{62.,368.})
        {
            Steel.Block({X,355.,139.},{6.,11.,278.});
            Alloy.Block({X,349.,139.},{1.75,1.4,278.});
            TArray<FVector> Track;
            Track.Add({X,354.,256.});
            for(int32 I=0;I<=10;++I)
            {
                const double A=UE_DOUBLE_PI*I/20.;
                Track.Add({X,321.+33.*FMath::Cos(A),276.+33.*FMath::Sin(A)});
            }
            Track.Add({X,62.,309.});
            Steel.Tube(Track,3.1,XAxis,8);
            Alloy.Block({X,189.,312.},{6.,262.,1.4});
            for(double Y:{63.,188.,295.})
            {
                Steel.Block({X,Y,338.},{4.2,3.8,53.});
                Alloy.Block({X,Y,311.},{9.,8.,1.8});
                Beam(Steel,{X,Y,314.},{X+19.,Y,364.},3.,2.7);
            }
            for(int32 I=0;I<5;++I)
                Ochre.Block({X,348.,12.+I*14.},{5.5,1.,7.});
        }
        Pipe(Alloy,{58.,339.,293.},{374.,339.,293.},2.3);
        for(double S:{-1.,1.})
        {
            Pipe(Dark,{215.+S*8.,339.,293.},{215.+S*72.,339.,293.},4.4,14);
            for(int32 I=0;I<18;++I)
                Pipe(Steel,{215.+S*(9.+3.5*I),339.,293.},{215.+S*(11.+3.5*I),339.,293.},4.7);
            Pipe(Ochre,{215.+S*132.,339.,293.},{215.+S*142.,339.,293.},6.4,14);
            Steel.Block({215.+S*145.,347.,294.},{3.,23.,27.});
        }
        Steel.Block({215.,349.,301.},{6.,24.,40.});
        Steel.Block({215.,182.,324.},{5.,327.,5.5});
        Alloy.Block({215.,171.,321.},{2.7,306.,2.});
        Beam(Steel,{215.,355.,255.},{215.,311.,322.},3.3,2.6);
        Steel.Housing({215.,21.,317.},{38.,52.,23.},4.);
        Trim.Housing({215.,21.,305.},{35.,48.,5.},2.);
        for(double X:{199.,231.}) Steel.Block({X,21.,345.},{2.5,16.,38.});
        // Short release cord mounted against the door, outside head space.
        Pipe(Dark,{215.,313.,321.},{215.,332.,206.},.42);
        Ochre.Housing({215.,332.,205.},{10.,2.4,3.8},1.);
        Steel.Housing({390.,355.,139.},{11.,9.,22.},1.3);
        for(double S:{-1.,1.})
            (S<0. ? Ochre : Teal).Block({390.,350.,139.+S*4.8},{6.,2.5,6.});
        Pipe(Alloy,{390.,356.,150.},{390.,356.,345.},1.2);

        // Roof deck, primary steel I sections, purlins, base plates and
        // knee braces. The open span keeps the central walk lane unobstructed.
        Slab.Block({0.,0.,376.},{1034.,790.,22.});
        for(int32 I=-19;I<=19;++I)
            Trim.Block({I*24.,0.,362.5},{6.2,720.,5.});
        for(double Y:{-317.,-152.,0.,152.,317.})
            Steel.Block({0.,Y,358.},{960.,5.,8.});
        for(double X:{-467.,-325.,0.,325.,467.})
        {
            Steel.Block({X,0.,344.},{2.5,720.,28.});
            for(double Z:{330.,356.}) Steel.Block({X,0.,Z},{14.,720.,2.9});
            for(double S:{-1.,1.})
            {
                // The shutter clears the south columns at X=0 and X=467.
                if(X==325. && S>0.) continue;
                Steel.Block({X,S*354.,165.},{10.,11.,330.});
                Steel.Block({X,S*347.7,165.},{13.,2.7,330.});
                Steel.Block({X,S*352.,1.6},{18.,15.,3.2});
                for(double D:{-1.,1.})
                {
                    Alloy.Block({X+D*6.7,S*346.,4.},{1.9,1.9,1.7});
                    Alloy.Block({X+D*4.,S*345.7,312.},{1.8,1.8,1.8});
                }
                Beam(Steel,{X,S*347.,295.},{X,S*300.,332.},6.5,6.5);
            }
        }
        // The overhead door header carries the one interrupted beam.
        Steel.Block({215.,348.,339.},{432.,16.,21.});

        // Suspended twin diffusers, captive end fittings, conduit bus and
        // short flexible feeds. Four unshadowed, local workshop light pools.
        const auto Wash=[&](FVector At,FLinearColor Color,float Power,float Reach,float Radius)
        {
            auto* Light=NewObject<UPointLightComponent>(Garage);
            Light->SetupAttachment(Garage->GetRootComponent());
            Light->SetMobility(EComponentMobility::Movable);
            Light->SetRelativeLocation(At);
            Light->SetLightingChannels(true,true,false);
            Light->SetCastShadows(false);
            Light->bUseInverseSquaredFalloff=false;
            Light->SetLightFalloffExponent(2.f);
            Light->SetSourceRadius(Radius);
            Light->SetLightColor(Color);
            Light->SetAttenuationRadius(Reach);
            Light->SetIntensity(Power);
            Light->SetIndirectLightingIntensity(0.f);
            Light->RegisterComponent();
        };
        for(double X:{-226.,295.})
        {
            Pipe(Alloy,{X,-360.,352.},{X,360.,352.},1.4);
            for(double Y:{-168.,168.})
            {
                for(double D:{-54.,54.})
                {
                    Pipe(Steel,{X,Y+D,311.},{X,Y+D,364.},.57);
                    Steel.Block({X,Y+D,356.},{6.,5.,7.});
                }
                Trim.Block({X,Y,312.},{21.,144.,6.});
                Alloy.Block({X,Y,308.5},{23.,145.,1.5});
                for(double D:{-5.9,5.9})
                    Diffuser.Block({X+D,Y,306.},{7.3,139.,3.65});
                for(double D:{-71.,71.}) Steel.Block({X,Y+D,309.8},{23.,3.,10.6});
                Dark.Tube({{X,Y,351.},{X+6.,Y,335.},{X+4.,Y,320.},{X,Y,314.}},.62,YAxis,7);
                Wash({X,Y,285.},{1.f,.93f,.814f},2.55f,502.f,52.f);
            }
        }
        Wash({0.,-340.,224.},{.66f,.84f,1.f},1.87f,428.f,89.f);

        // Wall exhaust. The seven tapered blades sit in a black collar
        // behind wire hoops and radial struts. Intake vanes flank the fan.
        Steel.Block({474.,0.,253.},{12.,93.,93.});
        Dark.Block({467.,0.,253.},{3.,87.,87.});
        const auto Hoop=[&](FBatch44& Batch,double X,double Radius,double Gauge)
        {
            TArray<FVector> Ring;
            for(int32 I=-1;I<=41;++I)
            {
                const double A=I*UE_DOUBLE_PI/20.;
                Ring.Add({X,Radius*FMath::Cos(A),253.+Radius*FMath::Sin(A)});
            }
            Batch.Tube(Ring,Gauge,XAxis,6);
        };
        Hoop(Alloy,463.,42.,1.7);
        FBatch44 Impeller;
        for(int32 I=0;I<7;++I)
        {
            const auto Blade=[I](double R,double Offset,double X)
            {
                const double A=2.*UE_DOUBLE_PI*I/7.+Offset;
                return FVector(X,R*FMath::Cos(A),253.+R*FMath::Sin(A));
            };
            for(int32 J=0;J<5;++J)
            {
                const double U=J*.2,V=(J+1)*.2;
                const auto Edge=[&](double T,double S)
                {
                    return Blade(7.+32.*T,-.3*T+S*(.31-.084*T),463.5+S*1.25);
                };
                Impeller.Face(Edge(U,-1.),Edge(U,1.),Edge(V,1.),Edge(V,-1.));
                Impeller.Face(Edge(U,-1.),Edge(V,-1.),Edge(V,1.),Edge(U,1.));
            }
        }
        for(double R:{10.,18.,26.,34.,40.}) Hoop(Alloy,461.,R,.4);
        for(int32 I=0;I<4;++I)
        {
            const double A=UE_DOUBLE_PI*I/4.;
            const FVector Center(460.4,0.,253.);
            const FVector Arm(0.,41.*FMath::Cos(A),41.*FMath::Sin(A));
            Pipe(Alloy,Center-Arm,Center+Arm,.52);
        }
        Steel.Housing({459.,0.,253.},{5.,16.,16.},2.);
        for(double Y:{-43.,43.}) for(double Z:{210.,296.})
            Alloy.Block({467.,Y,Z},{3.3,2.2,2.2});
        for(double Y:{-75.,75.})
        {
            Steel.Block({477.,Y,254.},{6.,31.,50.});
            for(int32 I=0;I<8;++I)
            {
                const double Z=234.+5.6*I;
                Alloy.Face({474.,Y-14.,Z+4.},{474.,Y+14.,Z+4.},{471.,Y+14.,Z},{471.,Y-14.,Z});
            }
        }

        // Two surface-mounted branch circuits and a boxed disconnect.
        for(double Z:{170.,175.})
            Pipe(Alloy,{478.,-360.,Z},{478.,360.,Z},1.15);
        for(int32 I=-4;I<=4;++I)
            Steel.Block({477.7,I*81.,172.5},{4.8,3.,11.8});
        Pipe(Alloy,{478.,0.,175.},{478.,0.,209.},1.25);
        for(double Y:{-220.,-70.,70.,220.})
        {
            Pipe(Alloy,{478.,Y,112.},{478.,Y,170.},1.15);
            Steel.Block({477.5,Y,170.},{5.,8.,8.});
            Steel.Block({477.,Y,108.},{5.8,16.,11.5});
            Trim.Block({473.7,Y,108.},{1.,14.4,10.});
            for(double S:{-1.,1.})
            {
                for(double D:{-1.,1.}) Dark.Block({473.,Y+S*3.6+D,109.},{.6,.42,2.5});
                Dark.Block({473.,Y+S*3.6,106.},{.6,.8,.9});
            }
        }
        Steel.Housing({-471.,-181.,149.},{17.,71.,106.},1.7);
        Alloy.Block({-461.8,-181.,149.},{1.9,66.,101.});
        Steel.Block({-460.3,-181.,149.},{1.35,32.,68.});
        for(int32 I=0;I<11;++I)
        {
            const double H=121.+I*5.6;
            for(double S:{-1.,1.})
            {
                Dark.Block({-458.8,-181.+S*7.,H},{2.,12.5,4.9});
                Trim.Block({-457.5,-181.+S*9.,H},{.8,5.,2.8});
                Steel.Block({-456.7,-181.+S*3.,H},{3.1,2.1,3.1});
            }
        }
        Ochre.Block({-460.4,-210.,149.},{3.,3.7,20.});
        for(int32 I=0;I<4;++I)
        {
            const double Y=-205.+I*14.;
            const double Z=310.+6.*I;
            Alloy.Tube({{-472.,Y,198.},{-472.,Y,Z-8.},{-472.,Y-2.3,Z-2.3},
                {-472.,Y-8.,Z},{-472.,-359.,Z}},1.65,XAxis,10);
            Steel.Block({-472.,Y,203.},{4.4,4.4,4.4});
        }
        for(double Z:{226.,283.}) Steel.Block({-473.,-185.,Z},{8.,58.,2.5});

        // The same yard and street are visible through these windows.
        // Preserve its old brick frontage, downpipes and loading apron.
        for(int Row=0;Row<39;++Row)
            for(int Cell=0;Cell<32;++Cell)
            {
                const double Left=-380.+Cell*24.+(Row%2)*12.;
                const double Right=FMath::Min(380.,Left+23.3);
                if(Left>=Right || (Row<25 && Left<58. && Right> -58.)) continue;
                Brick.Block({-500.73,(Left+Right)*.5,13.+Row*9.},{1.4,Right-Left,8.34});
            }
        Steel.Block({-507.,0.,366.},{22.,769.,16.});
        for(double S:{-1.,1.})
        {
            Pipe(Alloy,{-507.,S*355.,0.},{-507.,S*355.,360.},4.6);
            for(double H:{22.,165.,329.}) Steel.Block({-506.,S*355.,H},{12.,12.,4.});
            for(double H:{12.,339.}) Steel.Block({-503.,S*222.,H},{6.,311.,4.});
            for(double L:{-1.,1.})
                Steel.Block({-504.,S*223.+L*108.,165.},{7.,8.,118.});
            Dark.Block({-503.,S*223.,165.},{5.,211.,107.});
            for(int I=-5;I<=5;++I)
            {
                Steel.Block({-507.,S*223.,165.+I*9.},{5.,207.,7.});
                Alloy.Block({-510.,S*223.,166.+I*9.},{1.5,207.,1.1});
            }
            Beam(Steel,{-504.,89.*S,273.},{-572.,89.*S,239.},4.,5.);
        }
        Steel.Block({-540.,0.,237.},{86.,202.,6.});
        Diffuser.Block({-550.,0.,233.5},{11.,102.,1.3});
        Slab.Block({-562.,0.,-6.},{124.,760.,12.});
        for(double S:{-1.,1.})
        {
            Ochre.Line({-708.,S*100.,.35},{-528.,S*100.,.35},3.);
            for(int N=0;N<4;++N)
                Ochre.Line({-928.+N*98.,S*14.,.55},{-914.+N*98.,0.,.55},4.);
        }
        // Trolley scuffs and a worn strip just inside the threshold.
        for(int I=0;I<43;++I)
        {
            const FVector Start(Wear.FRandRange(-437.f,-300.f),Wear.FRandRange(-48.f,48.f),.13);
            Mortar.Line(Start,Start+FVector(Wear.FRandRange(2.f,18.f),Wear.FRandRange(-2.f,2.f),0.),.38);
        }

        // M_Workshop uses world projection. No per-frame geometry,
        // collision bodies or unique material instances per repeated prop.
        const KitchenGeometry::FBuilder Builder{Garage,Paint,nullptr};
        const auto Finish=[&](const FBatch44& Batch,FLinearColor Color,float Roughness,float Detail,
                              float Metal=0.f,float Stone=0.f,float Emission=0.f,bool Shadow=false)
        {
            auto* Surface=Builder.Finish(Color,Roughness,Metal,Emission);
            Surface->SetScalarParameterValue(TEXT("World"),1.f);
            Surface->SetScalarParameterValue(TEXT("Detail"),Detail);
            Surface->SetScalarParameterValue(TEXT("Stone"),Stone);
            auto* Mesh=Builder.Skin(Garage->GetRootComponent(),Surface,Batch);
            Mesh->SetCastShadow(Shadow);
            Mesh->SetVisibleInRayTracing(Shadow);
            Mesh->ComponentTags.Add(TEXT("GarageShell44"));
            if(&Batch==&Slab) Mesh->ComponentTags.Add(TEXT("GarageFloor45"));
            if(&Batch==&Teal) Mesh->ComponentTags.Add(TEXT("GarageBand45"));
            if(&Batch==&Impeller) Mesh->ComponentTags.Add(TEXT("GarageFan45"));
        };
        Finish(Slab,{.193f,.195f,.187f},.69f,.91f,0.f,.94f,0.f,true);
        Finish(Mortar,{.196f,.191f,.173f},.86f,.86f,0.f,.81f,0.f,true);
        Finish(Blockwork,{.436f,.423f,.383f},.82f,.88f,0.f,.6f);
        Finish(Teal,{.065f,.139f,.147f},.64f,.78f,0.f,.48f,0.f,true);
        Finish(Steel,{.042f,.056f,.069f},.53f,.35f,.29f,0.f,0.f,true);
        Finish(Impeller,{.135f,.162f,.173f},.45f,.27f,.38f);
        Finish(Trim,{.51f,.514f,.491f},.49f,.31f,.12f,0.f,0.f,true);
        Finish(Alloy,{.367f,.397f,.423f},.4f,.22f,.68f);
        Finish(Dark,{.013f,.018f,.022f},.72f,.43f);
        Finish(Ochre,{.82f,.394f,.043f},.56f,.41f);
        Finish(Diffuser,{1.f,.949f,.85f},.41f,.05f,0.f,0.f,2.1f);
        Finish(Glass,{.229f,.329f,.378f},.22f,.12f,.29f,0.f,.34f);
        Finish(Brick,{.233f,.115f,.074f},.84f,.83f,0.f,.65f,0.f,true);
        auto* Door49=Builder.Group(FVector::ZeroVector);
        Door49->ComponentTags.Add(TEXT("SlidingGarage49"));
        Builder.Skin(Door49,Builder.Finish({.03f,.124f,.141f},.42f,.32f),Leaf49);
        Builder.Skin(Door49,Builder.Finish({.41f,.48f,.53f},.31f,.62f),Glazing49);
    }
}
