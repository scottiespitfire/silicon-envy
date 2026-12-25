// Included inside KitchenDetail. All geometry is made once, in centimetres.
struct FToastService
{
    using T=Vectra::FCookingToast;
    USceneComponent *Skillet=nullptr,*Plate=nullptr,*Slice=nullptr,*Fried=nullptr,*Portion=nullptr;
    UMaterialInstanceDynamic* Crumb=nullptr;
    UMaterialInstanceDynamic* Crust=nullptr;
    int Shade=-1;

    // Lazy, bounded additions. A recipe shares its finishes with the lifted
    // mouthful. Pose changes do not rebuild the mesh or upload vertices.
    struct FServing
    {
        USceneComponent *Food=nullptr,*Extra=nullptr,*Bite=nullptr;
        UMaterialInstanceDynamic *Main=nullptr,*Edge=nullptr,*Accent=nullptr;
        int Brown=-1;
        double HalfHeight=0.;
        void Hide()
        {
            for(auto* Part:{Food,Extra,Bite}) if(Part) Part->SetVisibility(false,true);
        }
    };
    FServing Dishes[3];
    UMaterialInterface* Surface=nullptr;
    int32 Selected=-1;

    static void Sandwich(FBuilder& B,FServing& S)
    {
        FShape Bread,Marks,Cheddar,Melt,CrumbBite,FillingBite;
        S.HalfHeight=1.6;
        for(double Side:{-1.,1.})
        {
            const double Shift=Side*.19;
            Marks.Housing({Shift,0.,Side*.91},{10.7,10.19,1.31},1.34);
            Bread.Housing({Shift,0.,Side*.91},{9.92,9.39,1.38},1.18);
            // Shorter sear marks at the corners, on both griddled faces.
            for(int32 I=-2;I<=2;++I)
            {
                const double L=3.08-.71*FMath::Abs(I),D=I*1.13;
                Marks.Tube({{Shift+D-L,D+L,Side*1.566},{Shift+D+L,D-L,Side*1.566}},
                    .145,FVector::UpVector,6);
            }
            CrumbBite.Housing({0.,0.,Side*.51},{3.22,2.53,.7},.36);
        }
        Cheddar.Housing({0.,0.,0.},{10.94,10.69,.73},1.16);
        // Drawn edges of hot cheese droop past the front crust.
        for(int32 I=0;I<4;++I)
        {
            const double X=-3.7+2.15*I,Z=I==1 ? -.98 : -.4-.13*I;
            Melt.Tube({{X,-4.98,.02},{X,-5.32,-.1},{X+.13,-5.33,Z}},.32,
                FVector::ForwardVector,8);
            Melt.Bead({X+.13,-5.33,Z},.34,.29);
        }
        FillingBite.Housing({0.,0.,0.},{3.4,2.68,.45},.22);
        FillingBite.Bead({.85,-1.29,-.09},.3,.42);
        B.Skin(S.Food,S.Main,Bread);
        B.Skin(S.Food,S.Edge,Marks);
        B.Skin(S.Food,S.Accent,Cheddar);
        B.Skin(S.Extra,S.Accent,Melt);
        B.Skin(S.Bite,S.Main,CrumbBite);
        B.Skin(S.Bite,S.Accent,FillingBite);
    }

    static void Pancakes(FBuilder& B,FServing& S)
    {
        FShape Batter,Golden,Butter,Syrup,StackBite,PatBite,Stack,StackTops;
        S.HalfHeight=1.76;
        for(int32 I=0;I<3;++I)
        {
            const FVector At(.23*FMath::Sin(4.*I),.18*FMath::Cos(I*2.),1.13*(I-1));
            const double R=5.97-.17*I;
            // Flip only the pancake in the skillet. The two earlier cakes
            // join underneath it on the serving plate.
            (I==2 ? Batter : Stack).Revolve(At,{{0.,-.63},{R-.7,-.61},{R-.16,-.39},{R,.01},
                {R-.12,.37},{R-.46,.55},{R-1.,.59},{0.,.61}},32);
            (I==2 ? Golden : StackTops).Revolve(At,{{R-.26,.446},{R-.56,.58},{R-1.,.63},{0.,.65}},32);
            StackBite.Revolve({0.,0.,(I-1)*.56},{{0.,-.3},{1.52,-.28},
                {1.69,.02},{1.56,.29},{0.,.31}},14);
        }
        // Pale pores break up the caramelized upper face. A thin puddle
        // pools under the butter and rolls down the stack nearest the diner.
        for(int32 I=0;I<21;++I)
        {
            const double A=I*2.39996,R=2.8+2.*FMath::Sin(I*1.1)*FMath::Sin(I*1.1);
            Batter.Bead({R*FMath::Cos(A),R*FMath::Sin(A),1.757},.09+.035*(I%4),.046);
        }
        Syrup.Bead({-.25,-.42,1.78},2.62,.076);
        Syrup.Tube({{-.56,-1.6,1.71},{-.82,-3.51,1.68},{-.74,-5.05,1.61},
            {-.59,-5.66,1.25},{-.52,-5.89,.15},{-.57,-5.76,-.47}},.235,FVector::ForwardVector);
        Syrup.Bead({-.57,-5.76,-.47},.27,.34);
        Butter.Housing({-.25,-.36,2.09},{2.81,2.37,.58},.31);
        PatBite.Housing({.11,-.32,.93},{1.32,1.05,.31},.18);
        B.Skin(S.Food,S.Main,Batter);
        B.Skin(S.Food,S.Edge,Golden);
        B.Skin(S.Extra,S.Main,Stack);
        B.Skin(S.Extra,S.Edge,StackTops);
        B.Skin(S.Extra,B.Finish({.34f,.076f,.007f},.14f),Syrup);
        B.Skin(S.Extra,S.Accent,Butter);
        B.Skin(S.Bite,S.Main,StackBite);
        B.Skin(S.Bite,S.Accent,PatBite);
    }

    static void Bacon(FBuilder& B,FServing& S)
    {
        FShape Lean,Fat,White,Yolk,ProteinBite,WhiteBite,YolkBite;
        S.HalfHeight=.32;
        // Each ribbon has its own rippled silhouette, curled edges and an
        // uneven pale fat streak that follows the same surface.
        for(int32 Strip=0;Strip<2;++Strip)
        {
            constexpr int32 Rows=22;
            for(int32 I=0;I<=Rows;++I)
            {
                const double T0=I/double(Rows),A=6.*UE_DOUBLE_PI*T0+Strip*1.51;
                const double X=2.1+2.52*Strip+.24*FMath::Sin(.7*A);
                const double Y=(T0-.5)*(Strip ? 9.21 : 11.14);
                const double Z=.013+.17*FMath::Sin(A)+.082*FMath::Cos(2.1*A);
                const double W=1.07+.105*FMath::Cos(1.81*A);
                const FVector N=FVector(0.,-.32*FMath::Cos(A),1.).GetSafeNormal();
                for(int32 J=0;J<=4;++J)
                {
                    const double K=.5*(J-2);
                    const double Fold=J==0 || J==4 ? -.18 : .074*FMath::Abs(K);
                    Lean.Vertex({X+K*W,Y,Z+Fold},N,FVector::ForwardVector,J,4,I);
                }
                const double Seam=.15*FMath::Cos(.74*A);
                Fat.Vertex({X+Seam-.19,Y,Z+.061},N,FVector::ForwardVector,0,1,I);
                Fat.Vertex({X+Seam+.15+.08*FMath::Sin(A),Y,Z+.061},N,FVector::ForwardVector,1,1,I);
            }
        }
        White.Bead({},3.18,.32);
        for(int32 I=0;I<14;++I)
        {
            const double A=I*2.*UE_DOUBLE_PI/14.;
            White.Bead({2.57*FMath::Cos(A),2.68*FMath::Sin(A),-.04},1.08+.24*FMath::Sin(A*3.),.245);
        }
        Yolk.Revolve({-.2,.36,.23},{{0.,-.22},{1.53,-.17},{1.75,.05},
            {1.65,.47},{1.32,.82},{.71,1.04},{0.,1.11}},24);
        ProteinBite.Housing({0.,0.,-.2},{3.58,1.98,.36},.29);
        WhiteBite.Bead({.08,0.,.18},1.31,.37);
        YolkBite.Bead({-.14,.05,.48},.77,.33);
        auto* Gold=B.Finish({.99f,.294f,.013f},.21f);
        B.Skin(S.Food,S.Main,Lean);
        B.Skin(S.Food,S.Edge,Fat);
        B.Skin(S.Extra,S.Accent,White);
        B.Skin(S.Extra,Gold,Yolk);
        B.Skin(S.Bite,S.Main,ProteinBite);
        B.Skin(S.Bite,S.Accent,WhiteBite);
        B.Skin(S.Bite,Gold,YolkBite);
    }

    FServing& Prepare(int32 Recipe)
    {
        auto& S=Dishes[Recipe-1];
        if(!S.Food)
        {
            FBuilder B{Skillet->GetOwner(),Surface,nullptr};
            S.Food=B.Group(PanHome);
            S.Extra=B.Group(PanHome);
            S.Bite=B.Group(PanHome);
            S.Main=B.Finish(FLinearColor::White,Recipe==3 ? .33f : .76f);
            S.Main->SetScalarParameterValue(TEXT("Detail"),.54f);
            S.Edge=B.Finish(FLinearColor::White,Recipe==3 ? .24f : .68f);
            S.Accent=B.Finish(FLinearColor::White,.29f);
            if(Recipe==1) Sandwich(B,S);
            else if(Recipe==2) Pancakes(B,S);
            else Bacon(B,S);
        }
        return S;
    }

    void Build(FBuilder& B)
    {
        Surface=B.Surface;
        Skillet=B.Group(PanHome);
        Plate=B.Group(PanHome);
        Slice=B.Group(PanHome);
        Fried=B.Group(PanHome);
        Portion=B.Group(PanHome);
        FShape Iron,China,Rim,Edge,Bread,White,Yolk,Specks,Mouthful;
        Iron.Revolve({},{{0.,.02},{8.7,.02},{9.6,.64},{10.41,2.8},{10.03,2.88},{9.,.67},{0.,.67}});
        Iron.Housing({8.3,8.9,2.13},{2.4,7.3,1.33},.81);
        China.Revolve({},{{0.,.05},{6.,.05},{10.,1.7},{9.9,2.},{9.2,1.95},{6.,.52},{0.,.52}});
        Rim.Revolve({},{{9.72,2.04},{9.41,1.98}},52);
        Edge.Housing({},{11.2,10.9,1.58},1.46);
        Bread.Housing({},{10.22,9.92,1.64},1.19);
        White.Bead({},3.6,.36);
        for(int I=0;I<14;++I)
        {
            const double A=2.*UE_DOUBLE_PI*I/14.;
            White.Bead({2.71*FMath::Cos(A),2.79*FMath::Sin(A),0.},1.05+.31*FMath::Sin(4.*A),.27);
        }
        Yolk.Bead({.36,-.48,.33},1.86,.94);
        for(int I=0;I<46;++I)
        {
            const double A=I*2.399,R=2.64+1.82*FMath::Sin(1.73*I);
            Specks.Bead({R*FMath::Cos(A),R*FMath::Sin(A),.83},.06+.029*(I%4),.038);
        }
        Mouthful.Housing({},{3.71,2.9,1.42},.51);
        Crumb=B.Finish({.8f,.58f,.32f});
        Crust=B.Finish({.39f,.11f,.026f});
        B.Skin(Skillet,B.Finish({.023f,.032f,.043f},.39f,.44f),Iron);
        B.Skin(Plate,B.Finish({.88f,.77f,.65f},.25f),China);
        B.Skin(Plate,B.Finish({.02f,.23f,.2f}),Rim);
        B.Skin(Slice,Crust,Edge);
        B.Skin(Slice,Crumb,Bread);
        B.Skin(Slice,Crust,Specks);
        B.Skin(Fried,B.Finish({.95f,.91f,.73f},.29f),White);
        B.Skin(Fried,B.Finish({.99f,.32f,.006f},.18f),Yolk);
        B.Skin(Portion,Crumb,Mouthful);
        Hide();
    }
    void Hide()
    {
        for(auto* Part:{Skillet,Plate,Slice,Fried,Portion}) Part->SetVisibility(false,true);
        if(Selected>0) Dishes[Selected-1].Hide();
        Selected=-1;
    }

    void DrawDish(const T& Toast,FVector At,FQuat Angle,bool Reduced,double Eaten,double Lift,FVector Mouth)
    {
        auto& S=Prepare(Selected);
        const bool Plated=Toast.Side==T::Plated,Second=Toast.Side==T::Second;
        const bool Rashers=Selected==3;
        const int Tone=Toast.Side==T::Burnt ? 3 : Toast.Side==T::First && !Toast.Ready() ? 0 :
            !Plated && Toast.Time>Toast.BurnAt()*.75 ? 2 : 1;
        if(S.Brown!=Tone)
        {
            S.Brown=Tone;
            static const FLinearColor Bread[]={{.89f,.68f,.41f},{.75f,.347f,.073f},{.42f,.127f,.021f},{.034f,.015f,.009f}};
            static const FLinearColor Batter[]={{.93f,.776f,.487f},{.846f,.55f,.228f},{.63f,.278f,.066f},{.081f,.027f,.011f}};
            static const FLinearColor Maple[]={{.849f,.614f,.329f},{.569f,.218f,.039f},{.325f,.089f,.011f},{.027f,.009f,.003f}};
            static const FLinearColor Meat[]={{.704f,.185f,.137f},{.409f,.069f,.033f},{.24f,.028f,.009f},{.047f,.009f,.005f}};
            static const FLinearColor Fat[]={{.94f,.646f,.481f},{.772f,.361f,.128f},{.577f,.194f,.056f},{.112f,.046f,.019f}};
            S.Main->SetVectorParameterValue(TEXT("Color"),Rashers ? Meat[Tone] : Selected==2 ? Batter[Tone] : Bread[Tone]);
            S.Edge->SetVectorParameterValue(TEXT("Color"),Rashers ? Fat[Tone] : Selected==2 ? Maple[Tone] :
                Tone==3 ? FLinearColor(.009f,.004f,.003f) : FLinearColor(.244f,.054f,.008f));
            S.Accent->SetVectorParameterValue(TEXT("Color"),Rashers ? FLinearColor(.922f,.865f,.703f) :
                Selected==2 ? FLinearColor(.989f,.709f,.208f) :
                Tone==3 ? FLinearColor(.324f,.061f,.004f) : FLinearColor(1.f,.403f,.012f));
        }
        Skillet->SetVisibility(!Plated,true);
        Plate->SetVisibility(Plated,true);
        Plate->SetRelativeLocationAndRotation(At,Angle);
        const double Half=S.HalfHeight;
        const double Flight=Selected==2 ? .34 : .38;
        const double Phase=Second && !Reduced && !Rashers ? Unit(Toast.Time/Flight) : 1.;
        const double Rise=.5*Gravity*Flight*Flight*Phase*(1.-Phase);
        const double Sizzle=Rashers && !Reduced && Toast.Hot() ?
            .055*FMath::Square(FMath::Sin(Toast.Time*17.)) : 0.;
        const double BaseZ=Plated ? .53 : .68;
        const FQuat Flip=Angle*FQuat(FVector::ForwardVector,UE_DOUBLE_PI*(1.-Phase));
        const double StackLift=Selected==2 && !Plated ? 1.13 : 0.;
        const FVector Center=At+FVector(0.,0.,BaseZ+Half-StackLift+Rise+Sizzle)-
            Flip.RotateVector({0.,0.,StackLift});
        const double K=FMath::Sqrt(FMath::Max(0.,1.-Eaten));
        const bool FoodLeft=Eaten<.975;
        S.Food->SetVisibility(FoodLeft,true);
        S.Food->SetRelativeTransform(FTransform(Flip,Center,FVector(K,K,1.)));
        if(Rashers)
        {
            // Crack the egg into the space beside the bacon. It spreads as
            // it lands, without replaying the motion on a restored plate.
            S.Extra->SetVisibility((Plated || Second) && FoodLeft,true);
            const double Drop=Second && !Reduced ? 1.-Unit(Toast.Time/.19) : 0.;
            const double Spread=Second && !Reduced ? .49+.51*Ease(Toast.Time,.13,.43) : 1.;
            const FVector EggAt=At+Angle.RotateVector({-3.2*K,.3*K,BaseZ+.29+8.6*Drop*(2.-Drop)});
            S.Extra->SetRelativeTransform(FTransform(Angle,EggAt,FVector(Spread*K,Spread*K,1.+Drop*.54)));
        }
        else if(Selected==2)
        {
            S.Extra->SetVisibility(Plated && FoodLeft,true);
            S.Extra->SetRelativeTransform(FTransform(Angle,Center,FVector(K,K,1.)));
        }
        else
        {
            const double Melt=Toast.Side==T::First ? Ease(Toast.Time,.32,Toast.ReadyAt()) : 1.;
            S.Extra->SetVisibility(FoodLeft && Melt>.03,true);
            S.Extra->SetRelativeTransform(FTransform(Flip,Center,FVector(K,K,.21+.79*Melt)));
        }
        // Carry, bites on the sofa and partial servings all use the same
        // world-space plate pose and the existing bite and mouth timing.
        S.Bite->SetVisibility(Plated && Lift>.07 && Lift<.98,true);
        if(Lift>.07)
        {
            const FVector Cut=Center+Angle.RotateVector({Rashers ? -.53*K : 0.,-2.25*K,Half*.58});
            S.Bite->SetRelativeLocationAndRotation(FMath::Lerp(Cut,Mouth,Lift),Angle);
        }
    }

    void Draw(const T& Toast,FVector At,FQuat Angle,bool Reduced,double Eaten,double Lift,FVector Mouth)
    {
        if(Toast.Side==T::Off) { Hide(); return; }
        const int32 Recipe=Toast.Recipe<=3 ? int32(Toast.Recipe) : 0;
        if(Selected!=Recipe)
        {
            Hide();
            Selected=Recipe;
        }
        if(Selected)
        {
            DrawDish(Toast,At,Angle,Reduced,Eaten,Lift,Mouth);
            return;
        }
        const bool Plated=Toast.Side==T::Plated;
        constexpr double Flight=.38;
        const bool Turning=Toast.Side==T::Second && !Reduced && Toast.Time<Flight;
        const double Progress=Turning ? Toast.Time/Flight : 1.;
        const int Tone=Toast.Side==T::Burnt ? 3 : Toast.Side==T::First && !Toast.Ready() ? 0 :
            !Plated && Toast.Time>4.5 ? 2 : 1;
        if(Shade!=Tone)
        {
            Shade=Tone;
            const FLinearColor Colours[]={{.8f,.58f,.32f},{.69f,.31f,.067f},{.38f,.099f,.015f},{.036f,.017f,.01f}};
            Crumb->SetVectorParameterValue(TEXT("Color"),Colours[Tone]);
            Crust->SetVectorParameterValue(TEXT("Color"),Tone==3 ? FLinearColor(.011f,.006f,.003f) :
                FLinearColor(.29f,.077f,.011f));
        }
        Skillet->SetVisibility(!Plated,true);
        Plate->SetVisibility(Plated,true);
        Plate->SetRelativeLocationAndRotation(At,Angle);
        const double Rise=.5*980.*Flight*Flight*Progress*(1.-Progress);
        const FVector Center=At+FVector(0.,0.,(Plated ? 1.36 : 1.51)+Rise);
        const double Scale=FMath::Sqrt(FMath::Max(0.,1.-Eaten));
        Slice->SetVisibility(Eaten<.975,true);
        Slice->SetRelativeTransform(FTransform(Angle*FQuat(FVector::ForwardVector,UE_DOUBLE_PI*(1.-Progress)),
            Center,FVector(Scale,Scale,1.)));
        Fried->SetVisibility(Plated && Eaten<.975,true);
        Fried->SetRelativeTransform(FTransform(Angle,Center+FVector(0.,0.,1.),FVector(Scale,Scale,1.)));
        Portion->SetVisibility(Plated && Lift>.07 && Lift<.98,true);
        if(Lift>.07) Portion->SetRelativeLocationAndRotation(FMath::Lerp(Center,Mouth,Lift),Angle);
    }
};
