// Included inside BenchProps. A closed glove and cuff are built just once
// for each held tool. All distances below follow that tool's local +Z axis.
// The mounting component stays fixed when the plunger or heater is animated.
void PrecisionGrip(USceneComponent* Tool,int32 Id,UMaterialInterface* Surface,bool Held,double Pressure,
                   bool Driving=false,double WristYaw=0.,double Approach=0.,
                   FRotator Motion=FRotator::ZeroRotator)
{
    const int32 MountSlot=Id==3 ? 1 : 0;
    const auto& Parts=Tool->GetAttachChildren();
    if(!Parts.IsValidIndex(MountSlot)) return;
    USceneComponent* Mount=Parts[MountSlot];
    static const FName GripTag(TEXT("BenchFingerCot"));
    USceneComponent* Glove=nullptr;
    for(USceneComponent* Child:Mount->GetAttachChildren())
        if(Child->ComponentHasTag(GripTag)) {Glove=Child;break;}
    if(!Held)
    {
        if(Glove && Glove->IsVisible()) Glove->SetVisibility(false,true);
        return;
    }
    const double Unit=Id==1 ? 1./.77 : 1.;
    const double Height=Id==1 ? 7.42 : Id==2 ? 5.18 : Id==3 ? 4.84 : Id==4 ? 12.62 : 4.11;
    const double Radius=Id==1 ? 1.79 : Id==2 ? .417 : Id==3 ? .675 : Id==4 ? 1.16 : .132;
    const FVector Pinch(Id==2 ? 1.13 : 0.,0.,Height);
    if(!Glove)
    {
        VectraHardware::FMetalwork Knit,Thumb,Cloth,Support;
        struct FSection { FVector Centre; double Wide,Deep; };
        // Transport the ring frame along each finger to preserve the knit
        // through the bend. Close both ends inside neighbouring sections.
        const auto Sweep=[](VectraHardware::FMetalwork& Shape,std::initializer_list<FSection> Sections,int32 Sides=12)
        {
            const auto* Rows=Sections.begin();
            const int32 Last=int32(Sections.size())-1;
            FVector Axis=FVector::UpVector,Across=FVector::ForwardVector;
            double Length=0.;
            for(int32 I=0;I<=Last;++I)
            {
                const auto& A=Rows[FMath::Max(0,I-1)];
                const auto& B=Rows[FMath::Min(Last,I+1)];
                const auto& Row=Rows[I];
                if(I) Length+=(Row.Centre-Rows[I-1].Centre).Size();
                const FVector Direction=(B.Centre-A.Centre).GetSafeNormal();
                Across=FQuat::FindBetweenNormals(Axis,Direction).RotateVector(Across);
                Axis=Direction;
                const FVector Up=Axis^Across;
                for(int32 J=0;J<=Sides;++J)
                {
                    const double Angle=2.*UE_DOUBLE_PI*J/Sides;
                    const double C=FMath::Cos(Angle),S=FMath::Sin(Angle);
                    const FVector Offset=Across*(C*Row.Wide)+Up*(S*Row.Deep);
                    const double Slope=(C*C*(B.Wide-A.Wide)+S*S*(B.Deep-A.Deep))/(B.Centre-A.Centre).Size();
                    const FVector N=((Across*(C*Row.Deep)+Up*(S*Row.Wide)).GetSafeNormal()-Axis*Slope).GetSafeNormal();
                    Shape.Vertex(Row.Centre+Offset,N,(Axis^N).GetSafeNormal(),J,Sides,I);
                    Shape.UV.Last().Y=Length/9.;
                }
            }
        };
        const double R=Radius/Unit;
        // The index and thumb oppose across the shaft. Keep the palm behind
        // the active tip, clear of the hot end, the scale and the die markings.
        Sweep(Knit,{{{R+.55,0.,-.78},.04,.04},{{R+.56,0.,-.66},.39,.46},
            {{R+.64,0.,-.34},.64,.69},{{R+.69,.01,.19},.746,.76},
            {{R+.88,.04,.9},.71,.72},{{R+1.12,.14,1.47},.76,.77},
            {{R+1.18,.16,1.8},.81,.82},{{R+1.12,.12,2.04},.77,.76},
            {{R+.94,.04,3.36},.88,.83},{{R+.66,.01,4.23},.96,.89},
            {{1.42,.22,5.52},.92,.91},{{1.11,.34,6.65},.1,.1}});
        if(Id==3)
        {
            // The 8.81 cm plunger cap is 3.97 above the barrel grip.
            // Seat the thumb pad on its crown and arc past the collar.
            Sweep(Thumb,{{{.55,0.,4.59},.09,.08},{{.35,0.,4.56},.44,.5},
                {{-.09,0.,4.58},.79,.61},{{-.57,-.04,4.6},.82,.69},
                {{-1.42,-.19,4.83},.87,.77},{{-2.07,-.36,5.49},.98,.89},
                {{-2.24,-.47,6.31},1.06,.93},{{-2.03,-.57,7.04},1.34,1.13},
                {{-1.62,-.5,7.86},1.04,.89},{{-1.02,-.45,8.58},.28,.25}});
        }
        else if(Id==1)
        {
            // Follow the rework wand's raised trigger, then sweep around the
            // side grip and its end stop. Coordinates are in glove space,
            // before the 0.77 tool scale is cancelled by Unit.
            Sweep(Thumb,{{{-2.10,.57,-.74},.09,.08},{{-2.14,.02,-.79},.67,.62},
                {{-2.25,-.54,-.79},.75,.68},{{-2.41,-1.13,-.48},.81,.77},
                {{-2.55,-1.64,.23},.91,.82},{{-2.66,-1.82,1.31},.92,.84},
                {{-2.66,-1.85,2.43},.99,.89},{{-2.29,-1.18,4.29},1.14,1.05},
                {{-2.14,-.74,5.69},1.33,1.14},{{-1.79,-.68,7.04},1.44,1.32},
                {{-1.02,-.45,8.58},.28,.25}});
        }
        else Sweep(Thumb,{{{-R-.67,0.,-.41},.04,.04},{{-R-.72,0.,-.26},.49,.45},
            {{-R-.79,.02,.06},.76,.71},{{-R-.83,.09,.72},.89,.81},
            {{-R-.95,.08,1.57},.89,.86},{{-R-1.12,.06,1.99},.96,.91},
            {{-R-1.16,.04,2.39},.92,.9},{{-R-1.26,-.13,3.82},1.13,1.02},
            {{-2.29,-.56,5.62},1.34,1.17},{{-1.79,-.68,7.04},1.44,1.32},
            {{-1.02,-.45,8.58},.28,.25}});
        for(int32 I=0;I<3;++I)
        {
            const double S=1.-I*.089;
            const double X=R+.49+I*.21, Y=1.33+I*1.09, Z=.49+I*.85;
            Sweep(I==0 ? Knit : Support,{{{X-.68,Y,Z+.07},.06,.06},{{X-.5,Y,Z-.09},.43*S,.48*S},
                {{X,Y,Z-.09},.69*S,.66*S},{{X+.72,Y,Z+.14},.72*S,.68*S},
                {{X+1.03,Y,Z+.53},.75*S,.72*S},{{X+1.1,Y,Z+1.37},.7*S,.68*S},
                {{X+1.04,Y,Z+1.85},.78*S,.7*S},{{X+.77,Y-.16,Z+2.86},.79*S,.72*S},
                {{.92-I*.67,Y*.74,5.61+I*.48},.92*S,.88*S},{{0.,1.,8.2},.15,.13}});
        }
        // Knuckle arch into palm, gathered sleeve behind a rolled ESD cuff.
        Sweep(Knit,{{{.61,.71,4.04},.49,.36},{{.24,1.09,4.97},2.64,1.36},
            {{.01,1.18,5.91},3.24,1.83},{{-.69,.94,7.26},3.58,2.02},
            {{-1.77,.63,8.86},3.41,1.96},{{-2.72,.22,10.28},2.96,1.78},
            {{-3.22,.09,10.96},2.95,1.89},{{-3.39,.03,11.17},3.15,2.06},
            {{-3.53,.01,11.43},3.06,1.94},{{-3.72,0.,11.69},2.87,1.91},
            {{-4.2,0.,12.22},1.8,1.27}},20);
        Sweep(Cloth,{{{-3.22,.04,10.96},1.79,1.18},{{-3.72,0.,11.69},3.19,2.08},
            {{-4.2,0.,12.22},3.35,2.34},{{-4.39,0.,12.47},3.39,2.38},
            {{-4.6,0.,12.62},3.16,2.16},{{-5.19,0.,13.02},3.21,2.21},
            {{-9.4,0.,15.57},3.62,2.72},{{-19.7,0.,21.69},4.53,3.61},
            {{-34.,0.,31.78},5.05,4.11},{{-50.,0.,42.06},5.6,4.65}},20);
        VectraHardware::FHardware Hardware{Surface};
        auto* Mesh=Hardware.Finish(Mount,Knit,{.043f,.081f,.129f},.79f,0.f,false);
        Mesh->ComponentTags.Add(GripTag);
        if(auto* Paint=Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(0)))
        {
            // Keep the original tool child order. The plunger and heating
            // coil remain the first and last children of their own tool.
            Hardware.Finish(Mesh,Thumb,FLinearColor::White,.79f,0.f,false,Paint);
            Hardware.Finish(Mesh,Cloth,FLinearColor::White,.79f,0.f,false,Paint);
            Hardware.Finish(Mesh,Support,FLinearColor::White,.79f,0.f,false,Paint);
            Paint->SetScalarParameterValue(TEXT("Fabric"),.68f);
            Paint->SetScalarParameterValue(TEXT("Detail"),.09f);
        }
        Glove=Mesh;
    }
    // Keep the fingertips on the same handle rings through approach and
    // torque. The small axial motion absorbs spring load during the turn.
    // Thumb settles against the barrel as the tool takes load. Keep
    // pressure local to the grip so the tip never slides off the work.
    const double Load=FMath::SmoothStep(0.,1.,Pressure);
    const double Creep=Id==3 ? 0. : Id==2 ? .055 : .025;
    const double Tilt=Id==3 ? 0. : Load;
    const FQuat Curl=FRotator(-.85*Tilt,Id==2 ? 90. : WristYaw,Tilt*2.7).Quaternion();
    const double Press=Driving ? FMath::Clamp(Pressure-.55,0.,.45)*.28 : Creep*Load;
    // Direct painting can dispense on pickup. Settle the cuff below
    // without sliding the syringe grip away from the moving plunger.
    const double Slide=Id==3 ? 0. : Approach-Press;
    const FTransform GripPose(Curl,Pinch+FVector(0.,0.,Slide),FVector(Unit));
    if(!Glove->GetRelativeTransform().Equals(GripPose,1.e-5)) Glove->SetRelativeTransform(GripPose);
    if(Glove->GetNumChildrenComponents()==3)
    {
        const auto SetJoint=[](USceneComponent* Part,const FTransform& Pose){
            if(!Part->GetRelativeTransform().Equals(Pose,1.e-5)) Part->SetRelativeTransform(Pose);
        };
        const auto Pivot=[](FVector Joint,FRotator Bend){
            const auto Rotation=Bend.Quaternion();
            return FTransform(Rotation,Joint-Rotation.RotateVector(Joint));
        };
        if(Id==3)
        {
            // Drive the pad from the rendered plunger, including when a
            // stroke ends. The thumb web stays buried inside the palm.
            const double Stroke=FMath::Clamp(-Parts[0]->GetRelativeLocation().Z,0.,1.35);
            // The lowest point of the swept thumb pad is 3.791 cm
            // above the pinch. Map it to the cap while fixing the web.
            constexpr double Web=8.58,PadZ=3.791;
            const double CrownZ=8.81-Height-Stroke;
            const double Stretch=(Web-CrownZ)/(Web-PadZ);
            SetJoint(Glove->GetChildComponent(0),FTransform(FQuat::Identity,
                FVector(0.,0.,Web*(1.-Stretch)),FVector(1.,1.,Stretch)));
        }
        else
        {
            // Oppose the index finger without carrying the rest of the hand
            // through the handle. The web pivots inside the thenar pad.
            // On the wand the pad is already on the trigger. Only take
            // up the glove's compression as the wrist settles under load.
            const FRotator Flex=Id==1 ? FRotator(.12*Load,0.,-.31*Load) :
                FRotator(1.1*Load-.46,0.,-1.4*Load);
            SetJoint(Glove->GetChildComponent(0),Pivot({-1.79,-.68,7.04},Flex));
        }
        // The support fingers close around the handle as the thumb takes
        // pressure. Keep the index and thumb on their contact surfaces.
        const double Squeeze=FMath::SmoothStep(.04,.86,Load);
        SetJoint(Glove->GetChildComponent(2),Pivot({-.13,2.05,6.1},
            FRotator(2.7-4.1*Squeeze,0.,-1.2+2.2*Squeeze)));
        // Absorb part of the tool's inertial lean at the cuff instead of
        // swinging the entire forearm. No delay is added to the active tip.
        const FVector Local=Curl.UnrotateVector(FVector(Motion.Roll,0.,Motion.Pitch));
        SetJoint(Glove->GetChildComponent(1),Pivot({-3.72,0.,11.69},
            FRotator(-2.7*Load+.48*Approach-.36*Local.Z,Driving ? -5.*Load : -1.4*Load,
                -3.*Load-.35*Local.X)));
    }
    if(!Glove->IsVisible()) Glove->SetVisibility(true,true);
}
