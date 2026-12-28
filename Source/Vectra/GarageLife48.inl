// Print and dress once per equipment or company change. No new meshes or
// material instances are needed when a line timer advances to the next step.
namespace Vectra::GarageFurniture44
{
    inline void DressGarage48(GarageArt45::FMeshes& Art,const FCompanySimulation& Sim,
                              FBatch (&Stripe)[6])
    {
        using namespace GarageArt45;
        const FVector X=FVector::ForwardVector,Y=FVector::RightVector,Z=FVector::UpVector;
        FParts Room;
        auto& Enamel=Room[EFinish::Ink];
        auto& Chrome=Room[EFinish::Steel];
        auto& Print=Room[EFinish::Ivory];
        auto& Safety=Room[EFinish::Honey];
        auto& Trim=Room[EFinish::Glove];
        const bool Lease=Sim.InGarage43();
        const auto& Expansion=Sim.Expansion43();

        // The patio rail and the court share a real sight line to the
        // entrance. Mount this blade on the stationary post, off the gate.
        const FVector Patio49(322.-FGarageRoute49::CenterX,515.-FGarageRoute49::CenterY,142.);
        Chrome.Block(Patio49-Z*24.,{3.,4.,55.});
        Enamel.Housing(Patio49,{4.,96.,31.},1.);
        Legend(Print,Patio49-X*2.15+Z*5.,Y,9.3,"GARAGE");
        Legend(Safety,Patio49-X*2.15-Z*7.,Y,5.6,"LEFT AT COURT");
        Legend(Print,Patio49+X*2.15,-Y,8.,"PATIO");
        const FVector Sign49(-507.,0.,307.);
        Enamel.Housing(Sign49,{13.,335.,54.},2.);
        Safety.Block(Sign49-X*6.65+Z*23.,{.5,330.,2.});
        Legend(Room[EFinish::Green],Sign49-X*6.72+Z*3.,Y,15.,Lease ? Sim.Brand().Company : "CHERRY HILL");
        Legend(Room[EFinish::Light],Sign49-X*6.72-Z*14.,Y,9.,Lease ? "GARAGE 03" : "GARAGE 03   FOR LEASE");
        Enamel.Block({-504.,-85.,133.},{6.,36.,29.});
        Legend(Room[Lease ? EFinish::Green : EFinish::Light],{-507.3,-85.,136.},Y,5.5,Lease ? "AUTO" : "LOCKED");
        Legend(Room[EFinish::Green],{-507.3,-85.,125.},Y,3.,Lease ? "STEP IN" : "LEASE AT PC");
        for(int J=0;J<7;++J)
        {
            // Gold chevrons lead north on the court apron, then east.
            const FVector Start(-913.,472.-FGarageRoute49::CenterY-J*138.,1.2);
            for(double Side:{-1.,1.}) Safety.Line(Start+X*(Side*16.),Start-Y*14.,4.);
        }

        // An empty, unleased unit has only its exterior signs and markings.
        if(!Lease)
        {
            Art.Mount(Room,ERole::Fixed,TEXT("GarageSign49"));
            return;
        }

        // Axle and captive winding drums on the dispatch bench. Separate
        // strands are visible at close range. The loose ends stop at clips.
        for(double Side:{-1.,1.})
        {
            const double DX=-220.+Side*24.;
            Chrome.Block({DX,301.,98.},{2.,5.,20.});
            Enamel.Block({DX,301.,89.},{5.,35.,2.});
        }
        Chrome.Tube({{-247.,301.,108.},{-193.,301.,108.}},1.75,Z,12);
        for(int I=0;I<3;++I)
        {
            const FVector P(-235.+I*15.,301.,108.);
            auto& Cable=I==0 ? Safety : I==1 ? Trim : Enamel;
            for(int K=-3;K<=3;++K)
            {
                TArray<FVector> Loop;
                for(int J=-1;J<=25;++J)
                {
                    const double A=J*UE_DOUBLE_PI/12.;
                    Loop.Add(P+X*(K*1.6)+(Y*FMath::Cos(A)+Z*FMath::Sin(A))*10.5);
                }
                Cable.Tube(Loop,.79,X,6);
            }
            for(double Side:{-1.,1.})
            {
                const FVector Hub=P+X*(Side*6.3);
                Chrome.Tube({Hub-X*.56,Hub+X*.56},13.3,Z,24);
                for(int K=0;K<24;++K)
                {
                    const double A=K*UE_DOUBLE_PI/12.,B=(K+1)*UE_DOUBLE_PI/12.;
                    const auto U=Y*FMath::Cos(A)+Z*FMath::Sin(A);
                    const auto V=Y*FMath::Cos(B)+Z*FMath::Sin(B);
                    for(double Face:{-1.,1.})
                    {
                        const auto Disc=Hub+X*(Face*.56),L=Face>0. ? U : V,R=Face>0. ? V : U;
                        Chrome.Face(Disc+L*1.75,Disc+L*13.3,Disc+R*13.3,Disc+R*1.75);
                    }
                }
            }
            Cable.Tube({P-Y*10.,P-Y*13.-Z*10.,P-Y*20.-Z*18.,P-Y*26.-Z*19.},.8,X,8);
            Chrome.Block(P-Y*26.-Z*19.,{5.,3.,2.});
        }
        Legend(Print,{391.82,-165.,177.7},Y,3.4,"ASSEMBLY");
        Legend(Print,{391.82,165.,177.7},Y,3.4,"QUALIFICATION");

        // Supply shelf above the oven bay. Consumables and powered test
        // equipment only arrive with the corresponding purchased machine.
        for(double CY:{-278.,-120.})
        {
            Chrome.Block({477.,CY,215.},{5.,4.,59.});
            Chrome.Tube({{474.,CY,186.},{436.,CY,201.}},1.35,Y,8);
        }
        Enamel.Block({454.,-199.,202.},{44.,176.,3.});
        Chrome.Block({432.,-199.,204.},{2.,176.,3.});
        for(int I=0;I<3;++I)
        {
            const FVector P(455.,-265.+I*31.,203.5);
            Trim.Housing(P+Z*10.,{36.,29.,20.},1.6);
            Enamel.Housing(P+Z*20.,{37.,30.,2.},1.1);
            Print.Block(P-X*18.1+Z*10.,{.24,20.,6.});
            const char* Markings[]={"LEADS","BITS","FUSES"};
            Legend(Enamel,P-X*18.36+Z*10.,Y,3.,Markings[I]);
        }
        if(Lease && Expansion.Has(0))
        {
            Chrome.Housing({454.,-165.,216.},{34.,37.,25.},1.7);
            Safety.Block({436.8,-165.,217.},{.54,32.,7.});
            Legend(Enamel,{436.42,-165.,217.},Y,4.,"FLUX");
            for(int I=0;I<6;++I) Enamel.Block({436.8,-165.,206.+I},{.5,30.,.47});
        }
        if(Lease && Expansion.Has(2))
        {
            for(int I=0;I<4;++I)
            {
                const FVector P(455.,-128.,203.5+I*6.);
                Chrome.Revolve(P,{{1.,0.},{13.,0.},{13.,.8},{5.,.8},{5.,5.},{13.,5.},{13.,6.},{1.,6.}},18);
                Safety.Revolve(P,{{12.,.8},{12.,5.}},18);
            }
        }
        if(Lease && Expansion.Has(1))
        {
            // Auxiliary supply inside the free lower half of the test bay.
            Chrome.Block({424.,119.,23.},{59.,102.,4.});
            for(double DY:{77.,161.}) for(double DX:{404.,444.})
                Enamel.Block({DX,DY,12.},{4.,4.,24.});
            Enamel.Housing({424.,119.,42.},{54.,96.,34.},2.);
            Chrome.Housing({397.,119.,42.},{3.,92.,30.},.85);
            Trim.Block({395.4,104.,42.},{1.,52.,22.});
            for(int I=0;I<16;++I)
                Room[EFinish::Green].Block({394.82,83.+I*2.7,42.+5.*FMath::Sin(I*.79)},{.24,2.42,.77});
            for(double DZ:{34.,48.}) Enamel.Tube({{395.,147.,DZ},{391.,147.,DZ}},5.,Z,16);
        }
        // The rail reserves the cabinet footprint on tours, before a
        // tenant brings over their first accepted card.
        Chrome.Block({-474.,204.,120.},{11.,240.,2.});
        Enamel.Block({-468.2,204.,121.},{1.2,240.,4.});
        if(!Lease)
        {
            Art.Mount(Room,ERole::Fixed,TEXT("GarageSupplies48"));
            return;
        }

        // Same die, company spelling and stripe as the player's current card.
        const auto& Identity=Sim.Brand();
        auto& Colour=Stripe[Identity.Stripe[Sim.Tier()]];
        Enamel.Housing({475.,195.,227.},{9.,194.,51.},2.);
        Chrome.Block({470.32,195.,203.},{.52,189.,1.8});
        Colour.Block({470.31,195.,249.},{.58,184.,1.4});
        MakerGlyphs::Logo(Sim.Foundry().Logo,[&](double A,double B,double C,double D,double W){
            const FVector Center(470.19,122.,227.);
            const FVector Start=Center+Y*(A*31.)-Z*(B*31.),End=Center+Y*(C*31.)-Z*(D*31.);
            const FVector Side=((-X)^(End-Start).GetSafeNormal())*(W*15.5);
            Colour.Face(Start-Side,End-Side,End+Side,Start+Side);
        });
        const double Height=FMath::Min(15.,165./FCStringAnsi::Strlen(Identity.Company));
        Legend(Print,{470.2,214.,229.},Y,Height,Identity.Company);
        Legend(Colour,{470.2,214.,213.},Y,4.3,"CHERRY HILL");

        if(Sim.Team44().Hired)
        {
            // Sam's ruled test log, brass pencil, job slips and the edges
            // polished by the clamps. Keep the mat clear for actual work.
            const FVector Book(224.,-292.,71.77);
            Enamel.Housing(Book+Z*.4,{25.,18.,.8},.5);
            Print.Block(Book+Z*1.,{23.,16.,.5});
            for(int Row=0;Row<6;++Row)
            {
                Chrome.Block(Book+Y*(Row*2.-5.)+Z*1.28,{21.,.13,.08});
                if(Row<4) Trim.Block(Book+X*(Row-6.)+Y*(Row*2.-5.5)+Z*1.28,{7.+Row,.32,.08});
            }
            Safety.Tube({Book+X*14.-Y*7.+Z*.42,Book+X*14.+Y*8.+Z*.42},.39,X,9);
            const FVector Note(87.,-358.,126.);
            Enamel.Block(Note,{74.,2.,32.});
            Legend(Print,Note+Y*1.19+Z*7.,X,5.2,"TEST LOG");
            for(int I=0;I<3;++I)
            {
                const FVector Card=Note+X*(21.*I-21.)+Y*1.32-Z*6.;
                (I==0 ? Safety : Print).Block(Card,{18.,.5,13.});
                Trim.Block(Card+Z*5.4+Y*.45,{4.,.6,2.3});
                for(int K=0;K<4;++K) Enamel.Block(Card+Y*.34+Z*(2.-1.8*K),{13.-K,.15,.37});
            }
            for(int I=0;I<13;++I)
            {
                const FVector Mark(105.+I*2.7,-333.+(I%4)*6.,82.41);
                Chrome.Line(Mark,Mark+FVector(1.+I%3,2.4,0.),.093);
            }
        }

        // Clip real order tickets over the packing roll. Unreachable orders
        // are labelled by capacity. Active and paid flags change in place.
        Enamel.Housing({-143.,355.,191.},{237.,8.,111.},2.);
        Legend(Print,{-143.,350.83,235.},-X,8.7,"ORDER BOARD");
        for(int I=0;I<FLine45::BuyerCount;++I)
        {
            const int Count=FLine45::Qty(I);
            const FVector P(-143.,349.,214.-I*20.);
            const bool Enabled=Count<=Expansion.Capacity();
            auto& Paper=Enabled ? Print : Chrome;
            Paper.Block(P,{218.,2.,16.8});
            Enamel.Block(P+X*100.-Y*1.23,{6.,.62,7.});
            Legend(Enamel,P+X*43.-Y*1.13,-X,6.85,FLine45::Buyer(I));
            const char* Packs[]={"1 KIT","2 KITS","4 KITS","8 KITS"};
            Legend(Enamel,P-X*28.-Y*1.13,-X,6.6,Packs[I]);
            if(!Enabled) Legend(Enamel,P-X*80.-Y*1.13,-X,5.1,"LOCKED");
            else
            {
                FParts Now,Paid;
                for(auto* Tab:{&Now,&Paid}) (*Tab)[EFinish::Ink].Block(P-X*80.-Y*1.34,{50.,.9,12.});
                Legend(Now[EFinish::Light],P-X*80.-Y*1.92,-X,6.,"ACTIVE");
                Legend(Paid[EFinish::Green],P-X*80.-Y*1.92,-X,6.,"PAID");
                Art.Mount(Now,ERole::Ticket,TEXT("GarageTicket48"),I);
                Art.Mount(Paid,ERole::Complete,TEXT("GaragePaid48"),I);
            }
        }

        // Five wall-mounted samples face departing players. Only accepted
        // editions receive a plate and a board, even on a renamed company.
        const int Count=Sim.ApprovedCount();
        if(Count>0)
        {
            Enamel.Housing({-477.,204.,161.},{5.,240.,82.},2.);
            Legend(Print,{-474.3,204.,190.},-Y,9.,"ACCEPTED MODELS");
            Chrome.Block({-474.29,204.,179.},{.6,229.,1.2});
            for(int I=0;I<Count;++I)
            {
                const auto Edition=Sim.ApprovalFor47(I);
                if(Edition.ApprovedAt<0. || !Edition.Model[0]) continue;
                const FVector P(-474.,204.+(Count-1-2*I)*23.,160.);
                Chrome.Block(P+X*.52,{1.,43.,34.});
                Trim.Block(P+X*2.,{2.,34.,15.});
                Enamel.Housing(P+X*3.4,{2.,32.,13.},.65);
                auto& Band=Stripe[Edition.Stripe];
                Band.Block(P+X*4.56+Z*5.6,{.4,30.,1.2});
                for(double CY:{-8.,6.})
                {
                    const FVector Hub=P+X*4.55+Y*CY;
                    Chrome.Tube({Hub,Hub+X*1.1},5.,Z,16);
                    for(int J=0;J<8;++J)
                    {
                        const double A=J*UE_DOUBLE_PI*.25;
                        const auto U=Y*FMath::Cos(A)+Z*FMath::Sin(A),V=X^U;
                        Chrome.Face(Hub+U,Hub+U*4.8,Hub+U*4.3+V*1.42,Hub+U+V*.39);
                    }
                    Band.Tube({Hub,Hub+X*1.33},1.15,Z,10);
                }
                for(int J=0;J<18;++J) Safety.Block(P+X*3.-Z*7.82+Y*(J-8.5),{.35,.71,1.6});
                Legend(Enamel,P+X*1.12-Z*12.7,-Y,2.24,Edition.Model);
                const FString Memory=FString::FromInt(Edition.GB)+TEXT(" GB");
                Legend(Enamel,P+X*1.12+Z*12.,-Y,3.6,TCHAR_TO_ANSI(*Memory));
                if(Edition.Seller[0]) Legend(Print,P-Z*23.,-Y,2.33,Edition.Seller);
                if(Sim.Team44().Hired && Sim.Foundry().Cards[I].Buyer==FSamHistory54::Buyer)
                    Legend(Safety,P-Z*31.,-Y,2.85,"SAM RIVERA");
            }
        }
        Art.Mount(Room,ERole::Fixed,TEXT("GarageExhibit48"));
    }
}
