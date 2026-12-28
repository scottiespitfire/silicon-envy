#include "YardTree.h"
#include "WorldClock.h"
#include "YardWeather.h"

#include "CoreMinimal.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

#include "KitchenGeometry.h"

namespace Vectra::YardCanopy
{
    // The downwind horizontal direction is the negative of the rain
    // streak's rise. Keep the same two gust frequencies as FWeather.
    struct FWindProfile
    {
        FName Tag;
        FVector Pivot;
        double Flex,Delay;
        int32 Ticks;
        double AnchorHeight;
    };
    static const FWindProfile Gusts[]={
        {TEXT("WindAvenue"),{410.,-235.,103.},.0052,.22,1,132.},
        {TEXT("WindGarden"),{-364.,1330.,-15.},.0043,1.18,4,168.},
        // The taller stand has a longer lever arm. Keep tip travel close
        // to that of the former saplings against the fixed branches.
        {TEXT("WindRidge"),{2350.,0.,130.},.0061,-.82,4,225.},
        {TEXT("WindBorder"),{371.,0.,-13.},.090,.31,2,22.}
    };
    static const FVector Downwind=FVector(-.073,.112,0.).GetSafeNormal();
    static const FVector Hinge=FVector::UpVector^Downwind;
    static const FQuat Rest=FQuat(Hinge,-UE_DOUBLE_PI*.25)*Downwind.Rotation().Quaternion();
    static const FVector LocalUp=Rest.UnrotateVector(FVector::UpVector);

    // Encode the mesh once with X and Z at 45 degrees to the ground.
    // With a=cos(t), b=sin(t), scaling by a+b and a-b, then tilting by
    // t maps (x,z) to (x+z*sin(2t), z*cos(2t)) in the wind plane. Every
    // point at pivot height stays fixed, even across the entire grass bed.
    static FTransform PoseFor(const FWindProfile& Wind,double Angle)
    {
        const double A=FMath::Cos(Angle),B=FMath::Sin(Angle);
        FTransform Pose(FQuat(Hinge,Angle)*Rest,Wind.Pivot,FVector(A+B,1.,A-B));
        // UE 5.9 keeps the previous LocalToWorld for each movable mesh,
        // but a tiny rotation at a fixed root can fall under the opaque
        // velocity pass's 0.0001 matrix tolerance. Put the component origin
        // on the moving plant and cancel that offset in the baked vertices.
        Pose.AddToTranslation(Pose.TransformVector(LocalUp*Wind.AnchorHeight));
        return Pose;
    }

    struct FPath
    {
        TArray<FVector> Points;
        TArray<double> Radii;

        // Interpolate through the branch junctions so smaller shoots (and the
        // robin's landing point) meet the actual wood.
        FVector At(double T) const
        {
            const int32 Last=Points.Num()-1;
            const double Key=FMath::Clamp(T,0.,1.)*Last;
            const int32 I=FMath::Min(int32(Key),Last-1);
            const double U=Key-I;
            const FVector A=Points[FMath::Max(0,I-1)],B=Points[I];
            const FVector C=Points[I+1],D=Points[FMath::Min(Last,I+2)];
            return B+((C-A)+(A*2.-B*5.+C*4.-D+(-A+B*3.-C*3.+D)*U)*U)*(.5*U);
        }
    };

    struct FPlant : KitchenGeometry::FShape
    {
        void Branch(FVector Origin,const FPath& Path,int32 Sides,int32 Steps)
        {
            const int32 Segments=Path.Points.Num()-1;
            const bool Trunk=Sides>=11;
            const double Phase=Origin.X*.31+Path.Points[0].Y*.09;
            double Distance=0.;
            FVector Previous=Origin+Path.Points[0];
            FVector Frame=FVector::ForwardVector;
            for (int32 I=0; I<=Segments*Steps; ++I)
            {
                const double T=double(I)/(Segments*Steps);
                const FVector Axis=(Path.At(T+.004)-Path.At(T-.004)).GetSafeNormal();
                if (FMath::Abs(Axis|Frame)>.96)
                    Frame=FMath::Abs(Axis.Z)<.8 ? FVector::UpVector : FVector::RightVector;
                Frame=FVector::VectorPlaneProject(Frame,Axis).GetSafeNormal();
                const FVector Cross=Axis^Frame;
                const int32 K=FMath::Min(I/Steps,Segments-1);
                const double Radius=FMath::Lerp(Path.Radii[K],Path.Radii[K+1],double(I)/Steps-K);
                const FVector Center=Origin+Path.At(T);
                Distance+=(Center-Previous).Size();
                Previous=Center;
                const double Drift=Phase+T*2.2+.24*FMath::Sin(T*13.+Phase);
                const double Flute=Trunk ? .043+.047*FMath::Square(1.-T) : (Sides>=8 ? .028 : 0.);
                for (int32 J=0;J<=Sides;++J)
                {
                    const double A=2.*UE_DOUBLE_PI*J/Sides;
                    const FVector N=Frame*FMath::Cos(A)+Cross*FMath::Sin(A);
                    const FVector Tangent=Axis^N;
                    // The angular derivative keeps the ridges lit on the correct side.
                    const double Main=5.*A+Drift, Fine=8.*A-.73*Drift;
                    const double Grain=Flute*(FMath::Sin(Main)+.48*FMath::Sin(Fine));
                    const double Slope=Flute*(5.*FMath::Cos(Main)+3.84*FMath::Cos(Fine));
                    const FVector Normal=(N-Tangent*Slope+Axis*.042).GetSafeNormal();
                    Vertex(Center+N*(Radius*(1.+Grain)),Normal,(Axis-Normal*(Normal|Axis)).GetSafeNormal(),J,Sides,I);
                    // Wind the existing wood field along the limb. One turn around
                    // the circumference closes the seam, even on a bending stem.
                    UV.Last()={Distance/94.+Phase,double(J)/Sides+.036*Drift+.058*Grain};
                }
            }
        }

        // Spend the extra edge loops on low branches visible from the path.
        // The smaller outline for the stationary shadow group keeps its
        // triangle count below the old six-sided fans across the whole tree.
        enum class EBlade { Close, Near, NearShadow, Garden, Folded, Distant, Oval, Lance };
        void Blade(FVector Stem,FRotator Pose,double Length,double Width,double Curl,EBlade Detail)
        {
            const FVector Along=Pose.Vector(), Side=Pose.RotateVector(FVector::RightVector);
            const FVector Up=Along^Side;
            const double Bend=FMath::Sin(Stem.X*.81+Stem.Y*.32+Stem.Z*.43);
            const bool Herb=Detail==EBlade::Oval || Detail==EBlade::Lance;
            const bool Broadleaf=Detail==EBlade::Close || Detail==EBlade::Near || Herb;
            const double TipTwist=Broadleaf ? .29*FMath::Sin(.43*Stem.X+.29*Stem.Z) : 0.;
            // Cup the two margins by different amounts. The shoulder of
            // a mature maple leaf folds over before the drawn-out tip.
            const double FoldDepth=Broadleaf ? .17+.09*Bend : 0.;
            for(double Sign : {1.,-1.})
            {
                const int32 BaseIndex=Points.Num();
                auto Point=[&](double T,double Edge,double Span)
                {
                    const double Arch=T*(1.-T);
                    const FVector Center=Stem+Along*(T*Length)+Up*(.31*Length*Arch-Curl*T*T)
                        +Side*(Width*Bend*T*(.78-.59*T));
                    const FVector Axis=(Along*Length+Up*(.31*Length*(1.-2.*T)-2.*Curl*T)
                        +Side*(Width*Bend*(.78-1.18*T))).GetSafeNormal();
                    // The last third twists independently of the petiole.
                    // Include it in the normals so wet leaf tips catch light
                    // on different sides without more silhouette triangles.
                    const double Twist=T*T*TipTwist;
                    const FVector Across=(Side+Up*(Bend*T*.47+Twist)).GetSafeNormal();
                    const FVector Face=(Axis^Across).GetSafeNormal();
                    const double Ruffle=Broadleaf && Edge!=0.
                        ? FoldDepth*(.71+.3*Bend*Edge+.3*FMath::Cos(14.*T+Edge)) : 0.;
                    Points.Add(Center+Across*(Edge*Span*Width)+Face*((1.-FMath::Abs(Edge))*.22-Ruffle)*Span*Width);
                    const FVector N=((Face+Across*(Edge*(.29+Ruffle)))*Sign+FVector::UpVector*.31).GetSafeNormal();
                    Normals.Add(N);
                    Tangents.Emplace((Axis-N*(Axis|N)).GetSafeNormal(),Sign<0.);
                    // Keep the vein pattern at the same physical scale across
                    // broad lobes and narrow sinuses as the blade tapers.
                    const double UVWidth=Broadleaf ? FMath::Min(1.,Span*.77) : FMath::Min(1.,Span);
                    UV.Emplace(T,.5+.5*Edge*UVWidth);
                };
                Point(0.,0.,0.);
                if(Detail==EBlade::NearShadow)
                {
                    // The stationary leaves also sit at eye level. Spend
                    // their eight triangles on four rounded pairs rather
                    // than a six-corner outline around a central vertex.
                    constexpr double Distance53[]={.102,.337,.596,.813};
                    constexpr double Shoulder53[]={.506,.957,.879,.444};
                    for(int32 Row=0;Row<4;++Row)
                    {
                        const double T=Distance53[Row];
                        for(double E:{-1.,1.})
                            Point(T+.17*E*Bend*T*(1.-T),E,Shoulder53[Row]*(1.+.069*E*Bend));
                    }
                    Point(1.,0.,0.);
                    for(int32 K=0;K<8;++K)
                    {
                        const int32 A=BaseIndex+K,B=A+1,C=A+2;
                        if((K%2==0)==(Sign>0.)) Indices.Append({A,C,B});
                        else Indices.Append({A,B,C});
                    }
                    continue;
                }
                if(Broadleaf)
                {
                    // Run clockwise around a tapered base, rounded shoulders
                    // and a fine tip. Unequal margins avoid mirrored outlines.
                    const double Camber=FMath::Sin(.53*Stem.Y-.27*Stem.X+.16*Stem.Z);
                    auto Margin=[&](double E)
                    {
                        // Both herbs share the old ten triangles per face.
                        // Move the two end pairs onto the midrib and use
                        // the freed vertices for cupping and a tapered tip.
                        if(Herb)
                        {
                            constexpr double Oval[]={.105,.268,.515,.787};
                            constexpr double Lance[]={.175,.382,.648,.844};
                            const bool Round=Detail==EBlade::Oval;
                            for(int32 J=0;J<4;++J)
                            {
                                const int32 K=E>0. ? J : 3-J;
                                const double V=Round ? Oval[K] : Lance[K];
                                const double U=V+V*(1.-V)*(.12*E*Bend-.11*Camber);
                                const double Span=FMath::Sin(UE_DOUBLE_PI*V);
                                Point(U,E,(Round ? FMath::Sqrt(Span) : Span)*(1.13-.27*V+.067*E*Camber));
                            }
                            return;
                        }
                        // Roll over each lobe before tapering to the tip.
                        // The intermediate and close leaves keep their old
                        // vertex counts, UVs follow the cupped surface.
                        constexpr double Shape[]={.070,.154,.231,.302,.397,.469,.555,.686,.847};
                        constexpr double Maple[]={.215,.644,.749,.708,.982,1.053,.943,.627,.276};
                        constexpr double NearShape[]={.109,.266,.443,.644,.822};
                        const double Lobe=.66+.19*Camber+.10*E*Bend;
                        const int32 Count=Detail==EBlade::Close ? 9 : 5;
                        for(int32 J=0;J<Count;++J)
                        {
                            const int32 K=E>0. ? J : Count-1-J;
                            const double V=Count==9 ? Shape[K] : NearShape[K];
                            const double U=V+V*(1.-V)*(.15*E*Bend-.14*Camber);
                            const double Broad=FMath::Sin(UE_DOUBLE_PI*V);
                            const double Span=FMath::Sqrt(Broad)*(1.15-.37*V+.061*E*Camber)
                                *(1.-.36*FMath::SmoothStep(.53,.94,V));
                            Point(U,E,Count==9 ? FMath::Lerp(Span,Maple[K]*1.14,Lobe) : Span);
                        }
                    };
                    Margin(1.);
                    Point(1.,0.,0.);
                    Margin(-1.);
                    const int32 Rib=Points.Num();
                    Point(.447+.035*Camber,0.,.82+.17*Bend);
                    for(int32 I=BaseIndex;I<Rib;++I)
                    {
                        const int32 Next=I+1==Rib ? BaseIndex : I+1;
                        if(Sign>0.) Indices.Append({I,Next,Rib});
                        else Indices.Append({I,Rib,Next});
                    }
                    continue;
                }
                const int32 L=BaseIndex+1, R=L+1, L2=L+2, R2=L+3;
                if(Detail==EBlade::Distant)
                {
                    // Soft lush 7-point rounded leaf silhouette replacing spiky 5-point diamonds.
                    Point(.18-.03*Bend,-1.,.64);
                    Point(.18+.03*Bend,1.,.64);
                    Point(.46-.04*Bend,-1.,1.12);
                    Point(.46+.04*Bend,1.,1.12);
                    Point(.76-.03*Bend,-1.,.82);
                    Point(.76+.03*Bend,1.,.82);
                    const int32 Tip=Points.Num();
                    Point(1.,0.,0.);
                    const int32 D0=BaseIndex+1,D1=BaseIndex+2,D2=BaseIndex+3,D3=BaseIndex+4,D4=BaseIndex+5,D5=BaseIndex+6;
                    if(Sign>0.) Indices.Append({BaseIndex,D1,D0, D0,D1,D2, D1,D3,D2, D2,D3,D4, D3,D5,D4, D4,D5,Tip});
                    else Indices.Append({BaseIndex,D0,D1, D0,D2,D1, D1,D2,D3, D2,D4,D3, D3,D4,D5, D4,Tip,D5});
                    continue;
                }
                const bool Fold=Detail==EBlade::Folded;
                for(double E : {-1.,1.}) Point(.31+.044*E*Bend,E,(Fold ? 1.06 : .91)+.074*E*Bend);
                for(double E : {-1.,1.}) Point(.63+.052*E*Bend,E,(Fold ? .69 : .77)-.083*E*Bend);
                const int32 Tip=Points.Num();
                Point(1.,0.,0.);
                if(Fold)
                {
                    // The midrib lifts out of the plane of the margins. The
                    // two sides catch the sun differently as the shoot flexes.
                    const int32 Ridge=Points.Num();
                    Point(.43+.055*Bend,0.,1.1);
                    const int32 Border[]={BaseIndex,R,R2,Tip,L2,L,BaseIndex};
                    for(int32 K=0;K<6;++K)
                    {
                        if(Sign>0.) Indices.Append({Border[K],Border[K+1],Ridge});
                        else Indices.Append({Border[K+1],Border[K],Ridge});
                    }
                    continue;
                }
                if(Sign>0.) Indices.Append({BaseIndex,R,L, L,R,L2, R,R2,L2, L2,R2,Tip});
                else Indices.Append({BaseIndex,L,R, L,L2,R, R,L2,R2, L2,Tip,R2});
            }
        }

        // Two-sided, bowed blades. Short arcs and irregular edges soften
        // the silhouette against the bright sky, with no alpha overdraw.
        void Leaf(FVector Stem,FRotator Pose,double Length,double Width,double Droop,
                  int32 Steps=3,bool Sedge=false,bool TopOnly=false)
        {
            const FVector Along=Pose.Vector();
            const FVector Side=Pose.RotateVector(FVector::RightVector);
            const FVector Up=Along^Side;
            const double Twist=.52*FMath::Sin(Stem.Y*7.+Stem.X);
            const double Sweep=Sedge ? FMath::Sin(Stem.Y*.38+Stem.X*.29) : 0.;
            const double Flex=Sedge ? .42+.33*Twist : 0.;
            for(double Sign : {1.,-1.})
            {
                if(TopOnly && Sign<0.) break;
                for(int32 K=0; K<=Steps; ++K)
                {
                    const double T=double(K)/Steps;
                    const double Curve=T*(1.-T);
                    const double Span=Sedge ? (.98-.88*T*T)*(1.2+.16*Sweep) :
                        .022+FMath::Pow(FMath::Sin(UE_DOUBLE_PI*FMath::Clamp(T,.001,.999)),.75)*(1.18-.4*T);
                    // Keep mature blades upright near the root, then bend
                    // their tips with a different spring for each tussock.
                    const double Sag=T*T*(1.-Flex+Flex*T);
                    const double Rate=T*(2.-2.*Flex+3.*Flex*T);
                    // Wind-combed clumps share a slight tip bias. The narrower
                    // upper third twists more, while every root stays planted.
                    const FVector Mid=Stem+Along*(Length*T)+Up*(Curve*.21*Length-Sag*Droop)
                        +Side*(Twist*Curve*Width*1.6+Sweep*T*T*Length*.059);
                    const FVector Axis=(Along*Length+Up*((1.-2.*T)*.21*Length-Rate*Droop)
                        +Side*(Twist*(1.-2.*T)*Width*1.6+Sweep*T*Length*.118)).GetSafeNormal();
                    const FVector Cross=(Side+Up*(Twist*T+Sweep*T*T*.31)).GetSafeNormal();
                    const FVector Face=(Axis^Cross).GetSafeNormal();
                    const int32 I=Points.Num();
                    // Merge the last 2% of blade width into one point per
                    // face. Avoid a subpixel sliver along every sedge tip.
                    const double U=Sedge ? 2.+T : T;
                    const FVector Light=Sedge ? FVector::UpVector*.56 : FVector::ZeroVector;
                    if(Sedge && K==Steps)
                    {
                        Points.Add(Mid);
                        Normals.Add((Face*Sign+Light).GetSafeNormal());
                        Tangents.Emplace(Axis,Sign<0.);
                        UV.Add({U,.5});
                        if(Sign>0.) Indices.Append({I-2,I-1,I});
                        else Indices.Append({I-2,I,I-1});
                        continue;
                    }
                    for(double E : {-1.,1.})
                    {
                        Points.Add(Mid+Cross*(E*Width*Span*(1.+.058*FMath::Sin(Stem.X+T*21.+E))));
                        const double Fold=Sedge ? .29+.27*Curve+.075*Sweep : .41;
                        Normals.Add(((Face+Cross*(E*Fold))*Sign+Light).GetSafeNormal());
                        Tangents.Emplace(Axis,Sign<0.);
                        UV.Add({U,(E+1.)*.5});
                    }
                    if(!K) continue;
                    if(Sign>0.) Indices.Append({I-2,I-1,I,I-1,I+1,I});
                    else Indices.Append({I-2,I,I-1,I-1,I,I+1});
                }
            }
        }

        void EncodeWind(const FWindProfile& Wind)
        {
            const FVector Anchor=LocalUp*Wind.AnchorHeight;
            for(int32 J=0;J<Points.Num();++J)
            {
                Points[J]=Rest.UnrotateVector(Points[J]-Wind.Pivot)-Anchor;
                Normals[J]=Rest.UnrotateVector(Normals[J]);
                Tangents[J].TangentX=Rest.UnrotateVector(Tangents[J].TangentX);
            }
        }

        struct FLayer { FPlant& Shape; UMaterialInterface* Finish; };
        UProceduralMeshComponent* Commit(AActor* Owner,UMaterialInterface* Finish,bool Shadows,int32 WindIndex=INDEX_NONE,
                    std::initializer_list<FLayer> Layers={})
        {
            auto* Mesh=NewObject<UProceduralMeshComponent>(Owner);
            Mesh->SetMobility(EComponentMobility::Movable);
            Mesh->SetupAttachment(Owner->GetRootComponent());
            Mesh->SetLightingChannels(false,false,true);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetCanEverAffectNavigation(false);
            Mesh->SetCastShadow(Shadows);
            Mesh->SetAffectDistanceFieldLighting(false);
            Mesh->SetVisibleInRayTracing(false);
            Mesh->SetMaterial(0,Finish);
            if(!Shadows && WindIndex!=INDEX_NONE)
            {
                const auto& Wind=Gusts[WindIndex];
                Mesh->ComponentTags.Add(Wind.Tag);
                EncodeWind(Wind);
                for(const auto& Layer : Layers) Layer.Shape.EncodeWind(Wind);
                Mesh->SetRelativeTransform(PoseFor(Wind,0.));
            }
            Write(Mesh);
            int32 Section=1;
            for(const auto& Layer : Layers)
            {
                const auto& S=Layer.Shape;
                Mesh->SetMaterial(Section,Layer.Finish);
                Mesh->CreateMeshSection(Section,S.Points,S.Indices,S.Normals,S.UV,TArray<FColor>(),S.Tangents,false);
                ++Section;
            }
            Mesh->RegisterComponent();
            return Mesh;
        }
    };
}

void Vectra::FYardWind::Bind(AActor* Rig)
{
    using namespace YardCanopy;
    Groups.Reset();
    LastFrame=-1;
    TArray<UProceduralMeshComponent*> Plants;
    Rig->GetComponents(Plants);
    for(auto* Plant : Plants)
    {
        for(int32 I=0;I<int32(UE_ARRAY_COUNT(Gusts));++I)
        {
            if(!Plant->ComponentHasTag(Gusts[I].Tag)) continue;
            Groups.Add(FGroup{Plant,I});
            break;
        }
    }
}

void Vectra::FYardWind::Update(const FInWorldTime& Time,bool ReducedMotion)
{
    using namespace YardCanopy;
    // Sample on the simulation clock, including after a pause, sleep or
    // reload. Reset once on Reduce Motion, then skip all transform work.
    // Spend the refresh budget on the leaves at eye level. At full density
    // 3 close layers at 120 Hz, 7 garden/ridge layers at 30 and 5 border
    // layers at 60 cap the steady rate at 870 component updates per second.
    const int64 Frame=ReducedMotion ? -1 : int64(Time.Seconds*120.);
    if(Frame==LastFrame || Groups.IsEmpty()) return;
    const int64 Previous=LastFrame;
    LastFrame=Frame;
    // A new company, time skip, comfort toggle or long stall has no
    // continuous trajectory. Seed the renderer with the new pose instead
    // of drawing a trail from the old season or a hidden layer.
    const bool Jumped=Frame<0 || Previous<0 || Frame<Previous || Frame-Previous>30;
    const double Strength=(.46+.18*Time.Overcast+.36*Time.Rain-.14*Time.Heat)
        *(.58+.61*Yard::BreezeAt(Time.Seconds));
    // Wet leaves lag the rain streaks and flutter less between gusts.
    // Use the same drying curve as the puddles so a time skip or reload
    // restores the response without integrating a spring on every plant.
    const double Wet=FMath::SmoothStep(.2,1.,double(Time.Damp));
    const double LeafTime=Time.Seconds-.17*Wet;
    const double FlutterScale=.15*(1.-.62*Wet);
    FTransform Poses[UE_ARRAY_COUNT(Gusts)];
    bool Changed[UE_ARRAY_COUNT(Gusts)]{};
    double CloseSway=0.;
    for(int32 I=0;I<int32(UE_ARRAY_COUNT(Gusts));++I)
    {
        const auto& Wind=Gusts[I];
        if(Previous>=0 && Frame>=0 && Frame/Wind.Ticks==Previous/Wind.Ticks) continue;
        Changed[I]=true;
        const double T=LeafTime-Wind.Delay;
        const double Gust=Yard::GustAt(T);
        if(I==0)
        {
            CloseSway=.29+.57*Gust;
            continue;
        }
        double Sway=.29+.57*Gust+FlutterScale*FMath::Sin(3.57*T+.41*I);
        // The flexible border grasses hold a downwind bend after a shower.
        // Blend toward a loaded pose within the existing travel envelope.
        if(I==3) Sway=FMath::Lerp(Sway,.92,.44*Wet);
        Poses[I]=PoseFor(Wind,ReducedMotion ? 0. : .5*Wind.Flex*Strength*Sway);
    }
    int32 Layer=0;
    for(FGroup& Group : Groups)
    {
        const int32 I=Group.Profile;
        if(!Changed[I]) continue;
        auto* Mesh=Group.Mesh.Get();
        const int32 LeafLayer=I==0 ? Layer++ : 0;
        if(!Mesh || (!ReducedMotion && !Mesh->GetVisibleFlag()))
        {
            Group.HasPose=false;
            continue;
        }
        if(I==0)
        {
            // One gust drives the whole crown. Only the small secondary
            // oscillation varies across the existing non-shadow sections.
            const double Phase=2.39996*LeafLayer;
            const auto& Wind=Gusts[0];
            const double Flutter=FlutterScale*FMath::Sin(3.57*(LeafTime-Wind.Delay)+Phase);
            Poses[0]=PoseFor(Wind,ReducedMotion ? 0. : .5*Wind.Flex*Strength*(CloseSway+Flutter));
        }
        const auto Teleport=Jumped || !Group.HasPose ? ETeleportType::TeleportPhysics : ETeleportType::None;
        Mesh->SetRelativeTransform(Poses[I],false,nullptr,Teleport);
        Group.HasPose=!ReducedMotion;
    }
}

void Vectra::PlantYard(AActor* Rig, UStaticMesh* Cube, UStaticMesh* Cylinder, UStaticMesh* /*Sphere*/, UMaterialInterface* Paint)
{
    // Everything here uses the exterior light rig. Batch the fixed planting
    // before registration so the renderer sees just one upload per finish.
    using FBatch = UInstancedStaticMeshComponent;
    TArray<FBatch*> Batches;
    auto Finish = [&](UStaticMesh* Shape, FLinearColor Color, bool Shadows = true)
    {
        auto* M = NewObject<FBatch>(Rig);
        M->SetMobility(EComponentMobility::Movable);
        M->SetupAttachment(Rig->GetRootComponent());
        M->SetStaticMesh(Shape);
        M->SetLightingChannels(false,false,true);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetCanEverAffectNavigation(false);
        M->SetCastShadow(Shadows);
        // Tiny leaves and grass sit below the resolution of the distance
        // field. Keep the larger shadow casters for the morning light.
        if(!Shadows) M->SetAffectDistanceFieldLighting(false);
        auto* Material = UMaterialInstanceDynamic::Create(Paint,M);
        Material->SetVectorParameterValue(TEXT("Color"),Color);
        Material->SetScalarParameterValue(TEXT("Roughness"),.87f);
        Material->SetScalarParameterValue(TEXT("Detail"),.78f);
        M->SetMaterial(0,Material);
        Batches.Add(M);
        return M;
    };
    auto Put = [](FBatch* M, FVector P, FVector Size, FRotator Rot)
    {
        M->AddInstance(FTransform(Rot,P,Size/100.),false);
    };
    // FYardScene updates seasonal color on tagged instanced materials. The
    // border sedges and canopies share four seasonal finishes.
    FBatch* Green[] = {
        Finish(Cube,{.029f,.082f,.036f},false),
        Finish(Cube,{.068f,.143f,.046f},false),
        Finish(Cube,{.128f,.217f,.071f},false),
        Finish(Cube,{.221f,.304f,.093f},false)
    };
    for (auto* Batch : Green)
    {
        Batch->ComponentTags.Add(TEXT("YardLeaves"));
        CastChecked<UMaterialInstanceDynamic>(Batch->GetMaterial(0))->SetScalarParameterValue(TEXT("SurfaceSlot"),8.f);
    }
    using namespace YardCanopy;
    FPlant Wood,Twigs,Leaves[4],Distant[4],Sedges[4],Heads,Earth;
    const FVector Root(410,-235,-15);
    FRandomStream Random(3817);
    auto Range = [&](double Low, double High) { return Low+(High-Low)*Random.FRand(); };
    auto Bark = [&](FLinearColor Color,bool Stem=false)
    {
        auto* M=UMaterialInstanceDynamic::Create(Paint,Rig);
        M->SetVectorParameterValue(TEXT("Color"),Color);
        M->SetScalarParameterValue(TEXT("Roughness"),.89f);
        M->SetScalarParameterValue(TEXT("Detail"),.92f);
        M->SetScalarParameterValue(TEXT("World"),Stem ? 0.f : 1.f);
        M->SetScalarParameterValue(TEXT("Grain"),Stem ? .73f : .24f);
        if(Stem)
        {
            M->SetScalarParameterValue(TEXT("Stone"),.29f);
            M->SetScalarParameterValue(TEXT("SurfaceSlot"),4.f);
        }
        return M;
    };

    const FVector Base(0,0,-7), Bend(-5,5,54), Fork(-1,-5,123);
    const FVector Upper(6,11,196), Neck(16,18,278), Leader(5,12,353);
    const FVector Left(-24,-36,131), LeftFork(-40,-59,209), LeftTip(-52,-72,272);
    const FVector Right(18,21,89), RightFork(29,58,135), RightTip(52,81,191);
    // Continuous, tapering stems with a shared buttress. Their slight
    // asymmetry is strongest in the fork visible directly above the desk.
    Wood.Branch(Root,{{Base,{-2,3,13},Bend,{-7,3,82},Fork,{9,-1,161},Upper,
                       {9,16,239},Neck,Leader,{1,15,373}},
                      {17.,11.6,8.1,7.1,6.3,5.8,5.3,4.9,4.5,2.84,.27}},24,5);
    Wood.Branch(Root,{{{-4,-4,-5},{-10,-8,21},{-16,-12,66},{-19,-23,96},Left,
                       {-33,-48,155},LeftFork,LeftTip,{-54,-77,284}},
                      {10.4,7.7,6.1,5.7,5.1,4.5,4.1,2.62,.31}},20,5);
    Wood.Branch(Root,{{{4,1,-7},{12,9,27},{15,15,51},Right,{20,32,108},
                       RightFork,RightTip,{59,90,200}},
                      {10.,7.3,5.8,5.2,4.4,3.7,2.65,.3}},20,5);
    for(int I=0;I<8;++I)
    {
        const FVector Out=FRotator(0,I*45.+Range(-12,12),0).Vector();
        Wood.Branch(Root,{{FVector(0,0,18),Out*13.+FVector(0,0,4),Out*Range(20,27)-FVector(0,0,5)},
                         {7.8,4.8,.5}},9,4);
    }

    // Long primary shoots alternate with short laterals. Leaf angle and tone
    // follow each shoot so that its outer, younger leaves catch the light.
    auto Flush = [&](FPlant* Colors,FVector Origin,const FPath& Shoot,double Pitch,
                     double Heading,int32 Count,double Size,bool Near,bool Lower=false)
    {
        const double Roll=Range(-27.,27.);
        const int32 Tint=Random.RandRange(0,1);
        for(int32 J=0;J<Count;++J)
        {
            const double T=.14+.86*J/(Count-1.);
            const double Side=J%2 ? 1. : -1.;
            const double Length=Size*Range(.83,1.15)*(1.-.31*T*T);
            const double Spread=Side*(97.-72.*T)+Range(-13.,13.);
            FRotator Pose(Pitch*.41+Range(-26.,14.)+T*23.,Heading+Spread,Roll+Side*Range(9.,42.));
            // Reserve one shadow-casting finish in each view. Put heavier,
            // older leaves in these groups, with dappled gaps across sprays.
            const int32 Shade=Near ? (J%4==0 ? 1 : (T>.52 ? 2+Tint : Tint*2))
                : (J==1 && Count>5 ? 0 : (T>.68 ? 2+Tint : 1+Tint));
            const FVector Stem=Origin+Shoot.At(T);
            // Keep the higher resolution on the reachable side of the
            // courtyard crown. The static shadow branches stay unchanged.
            const bool Close=Stem.X>409. && Stem.Z<267. && Length>11.5;
            auto Profile=!Lower ? FPlant::EBlade::Garden : Shade==1 ? FPlant::EBlade::NearShadow :
                Close ? FPlant::EBlade::Close : FPlant::EBlade::Near;
            // A mature leaf gets a folded shoulder. Reuse the leaner outline
            // on the two young tips to keep each garden shoot at 8 tris/leaf
            // on average. Its stationary shadow leaf is always at J == 1.
            if(!Near)
            {
                if(J==2) Profile=FPlant::EBlade::Folded;
                else if(J>=Count-2) Profile=FPlant::EBlade::Distant;
            }
            const bool Moving=Near ? Shade!=1 : Shade!=0;
            // Mature sprays sag together while the exposed tips turn up.
            // Vary the whole shoot without disturbing the seeded branch layout.
            const double Arc=Moving ? FMath::Sin(Heading*.072+Roll*.041) : 0.;
            Pose.Pitch-=Arc*(1.-T)*15.;
            Pose.Roll+=Arc*Side*14.;
            const double Fullness=Moving ? 1.+(1.-T)*(.24+.12*Arc) : 1.;
            Colors[Shade].Blade(Stem,Pose,Length,Length*Range(.19,.287)*Fullness,
                                Length*Range(.12,.34)*(1.+.19*Arc),Profile);
        }
    };

    // The branch axes stay clear of the robin's landing point. Secondary
    // forks reach toward the sky through gaps in the lower canopy.
    auto Bough = [&](FVector From,FVector End,double Width,bool Perch=false)
    {
        const FVector Delta=End-From;
        const bool Lower=End.Z<=250.;
        const FVector Turn=From+Delta*.48+FVector(Range(-8,8),Range(-7,7),Range(-13,-4));
        const FVector Rise=From+Delta*.78+FVector(Range(-5,5),Range(-5,5),Range(-6,5));
        const FPath Arc{{From,Turn,Rise,End},{Width*.75,Width*.42,Width*.27,Perch ? 1.04 : .26}};
        Wood.Branch(Root,Arc,9,Perch ? 4 : 3);
        const double Phase=Delta.Rotation().Yaw+Range(-22.,22.);
        for (int32 I=0;I<8;++I)
        {
            const double Yaw=Phase+(I%2 ? 1. : -1.)*Range(18.,109.);
            const double Pitch=I==0 ? 74. : Range(-18,48)+I*2.;
            const FVector Start=Arc.At((.20+I*.11)*(Perch ? .76 : 1.));
            FVector Axis=FRotator(Pitch,Yaw,0).Vector()*Range(31,57);
            // Keep the branch tip and its approach clear for the visitor.
            if (Perch) Axis.Y=-FMath::Abs(Axis.Y);
            const FPath Twig{{Start,Start+Axis*.53+FVector(Range(-4,4),Range(-4,4),-4.),Start+Axis},
                             {.94,.46,.096}};
            Twigs.Branch(Root,Twig,Perch ? 5 : 4,2);
            const double Heading=Axis.Rotation().Yaw;
            Flush(Leaves,Root,Twig,Pitch,Heading,6,Range(15.,21.),true,Lower);
            if(!Perch && I%2==0)
            {
                const FVector Node=Twig.At(.48);
                const double Bearing=Heading+(I%4 ? 64. : -60.);
                const double Tilt=Range(12.,66.);
                const FVector Tip=Node+FRotator(Tilt,Bearing,0).Vector()*Range(17.,34.);
                const FPath Lateral{{Node,Tip},{.46,.08}};
                Twigs.Branch(Root,Lateral,4,1);
                Flush(Leaves,Root,Lateral,Tilt,Bearing,4,Range(12.,17.),true,Lower);
            }
        }
    };
    Bough(Left,{-56,-102,160},4.6);
    Bough(Left,{-3,-98,173},4.2);
    Bough(LeftFork,{-83,-62,206},3.9);
    Bough(LeftFork,{-21,-118,243},4.5);
    Bough(LeftTip,{-42,-103,315},3.8);
    Bough(LeftTip,{-75,-44,329},3.3);
    Bough(RightFork,{22,115,160},4.7,true);
    Bough(RightFork,{-8,78,183},4.1);
    Bough(RightTip,{59,105,228},3.8);
    Bough(RightTip,{104,54,236},3.6);
    Bough(RightTip,{15,116,251},3.4);
    Bough(Fork,{-75,42,191},5.3);
    Bough(Fork,{-22,-49,168},4.3);
    Bough(Fork,{54,-21,189},4.2);
    Bough(Upper,{51,-64,242},5.2);
    Bough(Upper,{-78,15,268},5.1);
    Bough(Upper,{-29,96,260},4.8);
    Bough(Upper,{81,10,265},4.3);
    Bough(Neck,{79,48,303},4.6);
    Bough(Neck,{63,-39,343},4.1);
    Bough(Neck,{-27,89,336},4.7);
    Bough(Neck,{-14,-87,296},4.3);
    Bough(Leader,{-35,-22,389},3.5);
    Bough(Leader,{13,31,435},4.1);
    Bough(Leader,{44,77,370},3.5);
    Bough(Leader,{-65,42,367},3.1);

    // Distant crowns and ivy use larger overlapping leaf silhouettes.
    // Keep these unshadowed and batched independently of the courtyard.
    auto Spray = [&](FVector Start,FVector Tip,double Width,double Yaw,int32 Count,bool Ivy)
    {
        // Retain six draws per blade. The remaining planting and its shadows
        // depend on the same stream. Keep ivy close to the gate post.
        for (int32 J=0;J<Count;++J)
        {
            const double Heading=Yaw+J*137.51;
            const double Elevation=Range(-42.,66.);
            const FRotator R(Elevation,Heading,Range(-60,60));
            const FVector P=Ivy ? Start+R.Vector()*Range(.03,.12)*Width :
                FMath::Lerp(Start,Tip,(J+Range(.17,.96))/Count);
            const double Size=Width*(Ivy ? Range(.37,.68) : Range(.24,.445));
            const int32 Shade=Random.RandRange(0,2)+(Elevation>32. ? 1 : 0);
            Distant[Shade].Blade(P,R,Size,Size*Range(.25,.39),Size*.24,FPlant::EBlade::Distant);
        }
    };
    // A staggered row of hardwoods beyond the service lane. Taller
    // leaders rise behind the roofs while lower ones fill the gaps on
    // either side. Leave the sky behind the basket and above the sash.
    // Repartition the same 56 limbs, 2,128 leaves and 576 trunk triangles.
    // Fixed fork locations on the last two trees preserve the random
    // stream used by ivy, live planting, pots and the garden below.
    struct FHardwood
    {
        FVector Foot;
        double Height,Width,Arch;
        int32 Limbs;
    };
    const FHardwood GroveLine[]={
        {{1970,-1355,-18},1.08,1.24,.82,8}, {{2670,-945,-18},1.68,1.37,1.28,10},
        {{3020,-303,-18},1.86,1.49,1.49,9}, {{2450,1060,-18},1.32,1.33,.97,11},
        {{964,-1690,-18},1.65,1.39,1.17,10}, {{-409,2490,-18},1.74,1.54,.91,8}
    };
    for(int32 Index=0;Index<int32(UE_ARRAY_COUNT(GroveLine));++Index)
    {
        const auto& Tree=GroveLine[Index];
        const FVector BasePoint=Tree.Foot;
        const double Height=Tree.Height*(Index<4 ? Range(238,316) : 293.);
        const FVector ForkPoint=Index<4 ? FVector(Range(-15,15),Range(-13,13),Height) :
            FVector(Index==4 ? -24. : 37.,-7.,Height);
        const FVector Split=ForkPoint-FVector(0,0,62.*Tree.Height);
        const FPath LeaderPath{{FVector::ZeroVector,FVector(12,8,Height*.41),Split,ForkPoint},
                               {13.*Tree.Width,9.*Tree.Width,6.*Tree.Width,1.}};
        Twigs.Branch(BasePoint,LeaderPath,8,2);
        for(int32 I=0;I<Tree.Limbs;++I)
        {
            const double Yaw=I*137.51+BasePoint.Y*.58;
            const double Reach=Range(25.,139.);
            const FVector Offset=FRotator(0,Yaw,0).Vector()*(Tree.Width*Reach);
            const FVector Tip=ForkPoint+Offset+FVector(0,0,Tree.Arch*(146.-Reach*.68)+Range(-28,28));
            // Long, low limbs break out first. The short upper limbs join
            // higher up the leader instead of all meeting at one junction.
            const FVector Node=LeaderPath.At(.985-.46*(Reach/139.));
            const FVector Turn=(Node+Tip)*.5+FVector(8.,1.,-12.);
            const FPath Limb{{Node,Turn,Tip},{3.9*Tree.Width,2.*Tree.Width,.29}};
            Twigs.Branch(BasePoint,Limb,5,2);
            const double Width=Range(79,123)*(.39+.61*Tree.Width);
            // Attach all 38 leaves to four alternating shoots. Use the
            // actual tessellated knots so there are no floating stems.
            for(int32 J=0;J<4;++J)
            {
                const double Heading=Yaw+(J%2 ? -1. : 1.)*(96.-20.*J);
                const double Pitch=17.+J*10.+12.*FMath::Sin(Yaw+J);
                const FVector Start=Limb.At(.25*(1+J));
                const FVector End=Start+FRotator(Pitch,Heading,0).Vector()*(Width*(.55-.061*J));
                Twigs.Branch(BasePoint,{{Start,End},{.85,.085}},3,1);
                Spray(BasePoint+Start,BasePoint+End,Width,Heading,J<2 ? 10 : 9,false);
            }
        }
    }

    // Ivy trails down the solid post beside the gate without crossing its opening.
    for(int I=0; I<10; ++I)
    {
        const double Height = 176.+Range(-10,18);
        const double Y = 287.+I*14.;
        Spray({2371,Y,Height},FVector::ZeroVector,Range(41,60),I*45.,19,true);
        const int32 Steps = Random.RandRange(1,6);
        for(int J=1; J<=Steps; ++J)
            Spray({2372,Y+Range(-5,5),Height-J*12.},FVector::ZeroVector,Range(22,34),J*60.,19,true);
    }

    // Use an independent stream for accents so moving the grasses cannot
    // change the branches, the garden canopy or the herb pots below.
    FRandomStream Border(7351),Understory(6989);
    auto Drift=[&](double Low,double High) { return Low+(High-Low)*Border.FRand(); };
    // Narrow secondary tufts soften the exposed edge of the strip. A gap
    // beside the concrete keeps the plants inside the planting bed.
    FRandomStream EdgeGrowth(4213);
    for(int32 I=0;I<145;++I)
    {
        const double Y=-398.+I*5.34+EdgeGrowth.FRandRange(-6.f,6.f);
        const double Swell=.5+.5*FMath::Sin(.092*Y+.42*FMath::Sin(.371*Y));
        const double X=(I%3 ? 391. : 354.)+EdgeGrowth.FRandRange(-10.f,10.f)+5.*FMath::Sin(Y*.079);
        const double H=4.1+Swell*9.3;
        for(int32 J=0;J<5;++J)
        {
            const FVector Foot(X+EdgeGrowth.FRandRange(-3.f,3.f),Y+EdgeGrowth.FRandRange(-4.f,4.f),-13.47);
            const double Length=H*EdgeGrowth.FRandRange(.52f,1.06f);
            const FRotator Pose(EdgeGrowth.FRandRange(51.f,82.f),I*38.+J*137.5,0.);
            // Spend one extra bend on longer blades at the walkway edge.
            Sedges[(I+J/3)%3].Leaf(Foot,Pose,Length*1.12,EdgeGrowth.FRandRange(.52f,.92f),
                Length*.28,J==0 || Length>9. ? 2 : 1,true);
        }
    }
    // Clump along the bed, stepping out into the pocket around the tree.
    // Keep the same number of seed heads and the same draws from Random.
    for(int I=0; I<43; ++I)
    {
        const double Y=-388.+I*18.1+Range(-9,9)+12.*FMath::Sin(.92*I);
        FVector Foot(Range(354,383)+9.*FMath::Sin(I*.43),Y,-13.85);
        if(I==7 || I==9 || I==11)
            Foot.X=Drift(436.,451.);
        const double Height = Range(22,45)+10*FMath::Sin(I*.59);
        // Narrow the spread across the bed and at both ends of the planting.
        const double Edge=Foot.X>410. ? FMath::Min(Foot.X-410.,474.-Foot.X)
                                      : FMath::Min(Foot.X-335.,410.-Foot.X);
        const double Margin=Foot.X>410. ? FMath::Min(Y+303.,-167.-Y) : FMath::Min(Y+415.,400.-Y);
        const FVector Spread(FMath::Clamp(Edge/52.,.14,.56),FMath::Clamp(Margin/52.,.08,1.),1.);
        const double Sweep=Drift(-32.,32.);
        const double WidthScale=Drift(.71,1.22);
        // Loosened earth at each crown. Bury an irregular ring below
        // the bed, so only a low, sloping patch meets the moving roots.
        const int32 Center=Earth.Points.Num();
        const FVector Soil(Foot.X,Foot.Y,-13.);
        const double Rise=.54+.28*WidthScale;
        Earth.Points.Add(Soil+FVector::UpVector*Rise);
        Earth.Normals.Add(FVector::UpVector);
        Earth.Tangents.Emplace(FVector::ForwardVector,false);
        Earth.UV.Emplace(.5,.5);
        constexpr int32 Rim=9;
        for(int32 J=0;J<Rim;++J)
        {
            const double Angle=J*(2.*UE_DOUBLE_PI/Rim)+I*2.39996;
            const FVector Radial(FMath::Cos(Angle),FMath::Sin(Angle),0.);
            const double Radius=(7.1+FMath::Sin(Angle*3.+I)*1.9)*WidthScale;
            Earth.Points.Add(Soil+Radial*Radius-FVector::UpVector*.29);
            Earth.Normals.Add((FVector::UpVector+Radial*((Rise+.29)/Radius)).GetSafeNormal());
            Earth.Tangents.Emplace(FVector::UpVector^Radial,false);
            Earth.UV.Emplace(.5+.5*Radial.X,.5+.5*Radial.Y);
            Earth.Indices.Append({Center,Center+1+(J+1)%Rim,Center+1+J});
        }
        const int32 Blades = Random.RandRange(12,22);
        for(int J=0; J<Blades; ++J)
        {
            const double Yaw=J*137.51+I*12.+Sweep+Drift(-16.,16.);
            const FRotator Tilt(Range(43,84),Yaw,Range(-24,24));
            const FVector Dir=Tilt.Vector()*Spread;
            FRotator Pose=Dir.Rotation();
            Pose.Roll=Tilt.Roll;
            const double Length=Height*Range(.48,1.04)*Dir.Size();
            Sedges[(I+J)%4].Leaf(Foot+FVector(Range(-2.,2.),Range(-2.,2.),-.5),
                Pose,Length,Range(.42,1.07)*WidthScale,Length*Range(.18,.71),J%2 ? 5 : 4,true);
        }
        // Young runners gather just beyond the crown of each mature tuft.
        // They pivot in the same low wind group. A separate seed preserves
        // the established locations of every stem, branch and landing spot.
        for(int32 J=0;J<2;++J)
        {
            const double Angle=Sweep+I*137.51+J*114.+Understory.FRand()*42.;
            const FVector Offset=FRotator(0.,Angle,0.).Vector()*Spread*(7.+Understory.FRand()*14.);
            const FVector Start=Foot+Offset;
            for(int32 K=0;K<3;++K)
            {
                const double Length=5.4+Understory.FRand()*6.2;
                const FRotator Pose(32.+Understory.FRand()*45.,Angle+K*119.,0.);
                Sedges[(J+K)%2].Leaf(Start,Pose,Length,.69*WidthScale,Length*.19,1,true);
            }
        }
        if(Height>37.)
        {
            for(double Yaw : {58.,103.})
            {
                const FRotator Head(Range(-14,-4),Yaw+Range(-18,18)+Sweep,0);
                const FVector Stem = Head.RotateVector(FVector::UpVector)*(Height+Range(7,19));
                const double Size=Range(6,10);
                const FVector Arc=Stem*.55+FVector(1.65*FMath::Sin(I+Yaw),-.76,0.);
                const FVector Axis=(Stem-Arc).GetSafeNormal()*Size;
                // Keep the thin stems and heads in the same moving border
                // transform. The old upright cylinders stayed behind in gusts.
                Heads.Branch(Foot,{{FVector::ZeroVector,Arc,Stem},{.27,.2,.12}},4,1);
                Heads.Branch(Foot,{{Stem-Axis*.1,Stem+Axis*.21,Stem+Axis*.66,Stem+Axis},
                    {.18,.84,.63,.045}},6,1);
            }
        }
    }
    // Keep the original sapling feet independent of changes to the planting
    // stream. YardLife reads the foot of the last root collar for the climb.
    auto* Collar=Finish(Cylinder,{.084f,.057f,.038f},false);
    Collar->ComponentTags.Add(TEXT("GardenBark"));
    FPlant Grove,Brush,Canopy[4],Clay,Petals,Pollen;
    const FVector Saplings[]={{-684.,1423.11,-18.},{-387.,1473.64,-18.},{-125.,1312.43,-18.}};
    const double Heights[]={342.,416.,310.};
    for(int32 Tree=0; Tree<3; ++Tree)
    {
        const FVector Foot=Saplings[Tree];
        Put(Collar,Foot+FVector(0.,0.,4.),{15.,15.,8.},FRotator::ZeroRotator);
        const double H=Heights[Tree];
        const double Lean=Tree==1 ? -26. : Tree==0 ? 31. : -12.;
        const FVector ForkBase=Tree==2 ? FVector(3,2,98) : FVector(7,6,98);
        const FVector CrownBase=Tree==2 ? FVector(4,2,158) : FVector(Lean*.53,-3,H*.47);
        const FPath Stem{{{0,0,0},{2,1,22},ForkBase,CrownBase,
                          {Lean,14,H*.73},{Lean+13.,5,H}},
                         {13.,8.1,6.6,5.3,3.5,.22}};
        Grove.Branch(Foot,Stem,Tree==2 ? 18 : 16,Tree==2 ? 4 : 3);
        for(int32 I=0; I<5; ++I)
        {
            const FVector Dir=FRotator(0,I*72.+Tree*31.,0).Vector();
            Grove.Branch(Foot,{{{1,1,17},Dir*13.+FVector(0,0,5),Dir*26.},{5.,3.4,.3}},6,2);
        }
        // Swept, tapering limbs with alternating clusters. Vary crown depth,
        // direction and spread, leaving a clear view of the bench below.
        for(int32 I=0; I<18; ++I)
        {
            const double T=I/17.;
            const double Yaw=I*137.51+Tree*53.+Range(-19.,19.);
            // The squirrel climbs the front south face to 156 cm.
            const FVector Start=Stem.At((Tree==2 ? .61 : .405)*(1.-T)+T*.971);
            const double Spread=Tree==0 ? 1.14-.53*T*T : Tree==1 ? .98-.69*T*T : 1.02-.44*T*T;
            const FVector Reach=FRotator(0,Yaw,0).Vector()*(Range(78.,125.)*Spread);
            const FVector Bow=FRotator(0,Yaw+90.,0).Vector()*Range(-14.,14.);
            const FVector End=Start+Reach+FVector(0,0,Range(39.,88.)-T*21.);
            const FPath Limb{{Start,Start+Reach*.31+Bow*.46+FVector(0,0,Range(5.,19.)),
                              Start+Reach*.74+Bow+FVector(0,0,.55*(End.Z-Start.Z)),End},
                             {3.9-T*1.7,2.,1.1,.14}};
            Grove.Branch(Foot,Limb,6,2);
            for(int32 J=0; J<7; ++J)
            {
                const FVector Node=Limb.At(.27+.12*J);
                const double Heading=Yaw+(J%2 ? -1. : 1.)*Range(21.,88.);
                const double Pitch=Range(-7.,54.)+12.*T;
                const FVector Axis=FRotator(Pitch,Heading,0).Vector()*Range(32.,61.);
                const FPath Shoot{{Node,Node+Axis*.57+FVector(0,0,-5),Node+Axis},{.79,.36,.07}};
                Brush.Branch(Foot,Shoot,4,1);
                Flush(Canopy,Foot,Shoot,Pitch,Heading,7,Range(16.,23.),false);
                if(J%2)
                {
                    const FVector Joint=Shoot.At(.48);
                    const double Bearing=Heading+(J==3 ? 58. : -64.);
                    const double Tilt=Range(14.,66.);
                    const FVector Tip=Joint+FRotator(Tilt,Bearing,0).Vector()*Range(24.,39.);
                    const FPath Lateral{{Joint,Tip},{.42,.07}};
                    Brush.Branch(Foot,Lateral,4,1);
                    Flush(Canopy,Foot,Lateral,Tilt,Bearing,5,Range(15.,20.),false);
                }
            }
        }
    }

    // A rolled terracotta lip around recessed earth. Share four seasonal
    // finishes between the kitchen herbs and the border by the sash.
    auto Planter=[&](FVector P,double S,int32 Type)
    {
        Clay.Revolve(P,{{0.,0.},{8.*S,0.},{8.4*S,.6*S},{8.4*S,2.*S},{9.*S,2.5*S},
            {11.9*S,20.*S},{13.1*S,20.4*S},{13.4*S,21.*S},{13.6*S,24.*S},
            {13.2*S,24.7*S},{11.8*S,24.7*S},{11.4*S,24.2*S},{11.*S,21.*S}},24);
        Earth.Revolve(P,{{11.6*S,21.5*S},{10.*S,22.*S},{4.*S,22.6*S},{0.,22.5*S}},24);
        const bool Upright=Type%2!=0;
        const double Phase=P.X*2.16+P.Y*.61;
        // Offset chips in the soil, little paired leaves at the crown,
        // and a few open flowers rising through the taller patio pots.
        // Keep the planting stream and the three garden sections intact.
        for(int K=0;K<18;++K)
        {
            const double Heading=K*137.51+Phase;
            const FVector Radial=FRotator(0.,Heading,0.).Vector();
            const double Radius=3.8+.32*K;
            const FVector Bed=P+(Radial*Radius+FVector(0.,0.,22.93-.085*Radius))*S;
            Brush.Leaf(Bed,{9.,Heading+70.,0.},S*(1.15+.21*(K%6)),S*.41,S*.44,2,false,true);
            if(K%4!=0) continue;
            for(double Sign:{-1.,1.})
                Canopy[1].Blade(Bed-FVector(0.,0.,.32*S),{41.,Heading+Sign*51.,Sign*14.},
                    4.8*S,1.25*S,1.43*S,FPlant::EBlade::Oval);
        }
        if(Type==1)
        {
            for(int K=0;K<3;++K)
            {
                const double Heading=Phase+K*137.51;
                const FVector Out=FRotator(0.,Heading,0.).Vector();
                const FVector BasePoint=P+(Out*5.+FVector(0.,0.,21.7))*S;
                const FVector Tip=(Out*(6.+K)+FVector(0.,0.,23.+K*3.))*S;
                const FPath Flower{{FVector::ZeroVector,Tip*.48-Out*2.,Tip},{.19*S,.15*S,.095*S}};
                Canopy[1].Branch(BasePoint,Flower,4,3);
                const FVector Head=BasePoint+Tip;
                for(int J=0;J<7;++J)
                    Petals.Leaf(Head,{8.+(J%3)*6.,Heading+J*(360./7.),J%2 ? 8. : -7.},
                        S*(1.98+.16*(J%3)),S*.69,S*.61,2);
                Pollen.Revolve(Head,{{.71*S,-.16*S},{.63*S,.32*S},{.32*S,.59*S},{0.,.66*S}},8);
            }
        }
        for(int32 I=0; I<9; ++I)
        {
            const double Yaw=I*137.51+Phase;
            const FVector Out=FRotator(0,Yaw,0).Vector();
            const FVector Start=Out*Range(1.,7.)+FVector(0,0,21.);
            const FVector End=Start+Out*(Range(4.,11.)*(Upright ? .68 : 1.))
                +FVector(0,0,Range(9.,20.)+Type*4.);
            const FPath Shoot{{Start*S,((End+Start)*.5-FVector(0.,0.,2.))*S,End*S},{.32*S,.24*S,.09*S}};
            Brush.Branch(P,Shoot,4,2);
            for(int32 K=0; K<6; ++K)
            {
                const double Size=Range(6.,12.)*S*(1.10-.047*K);
                FRotator R(Range(9.,51.),Yaw+K*137.51,Range(-36.,36.));
                R.Pitch+=(Upright ? 11. : -9.)+K*2.;
                // The shelf is at crown-pivot height. Keep the potted herbs
                // off the much more flexible ground-level sedge batches.
                const int32 Tint=(I+K)%3;
                auto& LeafBatch=Type<2 ? Leaves[Tint ? Tint+1 : 0] : Canopy[1+Tint];
                LeafBatch.Blade(P+Shoot.At(.25+.15*K),R,Size,Size*(Upright ? .15 : .31),
                    Size*Range(.22,.53),Upright ? FPlant::EBlade::Lance : FPlant::EBlade::Oval);
            }
        }
    };
    for(int32 I=0;I<4;++I) Planter({131.+I*41.,257.,72.5},Range(.79,1.07),I%2);
    Planter({-266,771,-15},1.75,2);
    Planter({-230,789,-15},1.13,3);

    // Patchy low groundcover and bark chips break up the bare strip by
    // the patio. All share existing opaque, unshadowed mesh sections.
    for(int32 I=0; I<81; ++I)
    {
        FVector Foot(Range(347.,398.),Range(-402.,387.),-13.25);
        if(I%5==1)
        {
            const double Angle=I*2.39996;
            Foot=Root+FVector(Drift(19.,42.)*FMath::Cos(Angle),
                              Drift(21.,51.)*FMath::Sin(Angle),1.75);
        }
        for(int32 K=0; K<6; ++K)
        {
            // Soil top is -13 cm. Let the arch crest it while both ends
            // bed into the earth. No underside is visible from the path.
            const FVector Chip=Foot+FVector(Range(-5.,5.),Range(-7.,7.),.21);
            const double Size=Range(1.6,5.5);
            Brush.Leaf(Chip,{Range(4.,12.),K*60.+I*17.+Drift(-23.,23.),0.},
                Size,Size*Drift(.14,.27),Size*.22,2,false,true);
            if(I%3) continue;
            Sedges[(I+K)%3].Leaf(Foot,{Range(24.,61.),K*60.+I*13.,Range(-31.,31.)},
                Range(7.,15.),Range(.9,2.2),Range(1.,4.),4);
        }
    }

    // Reuse the 1,232 blades from the original fence strip. Concentrate
    // short shoots where the tree flares meet the turf, leaving the
    // squirrel's south-facing descent and its run to the bench clear.
    for(int32 I=0; I<154; ++I)
    {
        FVector P;
        double Height;
        if(I<42)
        {
            const int32 Tree=I%3;
            const double Angle=Tree==2 ? Drift(-.19,UE_DOUBLE_PI+.19) : Drift(0.,2.*UE_DOUBLE_PI);
            const double Radius=Drift(12.,34.);
            P=Saplings[Tree]+FVector(Radius*FMath::Cos(Angle),Radius*FMath::Sin(Angle),2.15);
            Height=Drift(6.,17.);
        }
        else if(I<68)
        {
            // Thin growth along the edges of the path and in the shade of
            // the bench. The walkable stepping stones stay clear.
            P={Drift(-556.,-174.),Drift(1062.,1074.),-15.75};
            Height=Drift(4.,10.);
        }
        else if(I<88)
        {
            P={Drift(-581.,-95.),Drift(728.,924.),-15.7};
            Height=Drift(6.,17.);
        }
        else
        {
            const bool Back=I<128;
            P=Back ? FVector(Drift(-921.,20.),Drift(1601.,1678.),-15.85)
                   : FVector(Drift(-13.,38.),Drift(1090.,1575.),-15.85);
            Height=Drift(14.,43.)*(.94+.27*FMath::Sin((P.X+P.Y)*.046));
        }
        const double Sweep=Drift(-26.,26.);
        const double Width=Drift(.34,.91);
        // Pairs of sparse and dense clumps always total sixteen blades.
        const int32 Count=I%2 ? 11 : 5;
        for(int32 K=0; K<Count; ++K)
        {
            const double Length=Height*Drift(.63,1.17);
            const FVector Start=P+FVector(Drift(-2.7,2.7),Drift(-2.9,2.9),0.);
            const double Yaw=K*137.51+I*13.+Sweep+Drift(-28.,28.);
            const FRotator Pose(Drift(37.,82.),Yaw,Drift(-31.,31.));
            const int32 Tint=1+((I+K/3)%3);
            // Reassign one bend from the distant fence strip to the
            // near grass at the sash and the earth around the sedges.
            Canopy[Tint].Leaf(Start,Pose,Length*1.12,Width*FMath::Clamp(Length*.098,.66,1.72),
                Length*Drift(.17,.53),I>=88 ? 2 : 3,true);
        }
    }
    // The turf is at -15 cm, also the WindGarden pivot height. Bury the
    // roots slightly. The two plots end before the return and cross paving.
    // Keep the squirrel's run and leap, tree flares and bench feet clear.
    FRandomStream Meadow(57613);
    auto Scatter=[&](double Low,double High) { return Low+(High-Low)*Meadow.FRand(); };
    auto ClearTurf=[&](const FVector& P)
    {
        if(P.Y<1338. && P.Y>1051. && P.X>-151. && P.X<-95.) return false;
        if(P.Y<1140. && P.Y>1051. && P.X>-331. && P.X<=-151.) return false;
        for(const FVector& Foot : Saplings)
            if(FVector::DistSquared2D(P,Foot)<26.*26.) return false;
        if(P.X>-304. && P.X<-198. && P.Y<824.) return false;
        return true;
    };
    // 2,045 jittered cells, four blades per tuft and five along the path.
    // Broad lobes of taller grass break up the even coverage among trees.
    for(int32 I=0;I<2045;++I)
    {
        const bool NearPath=I>=1850;
        const int32 N=NearPath ? I-1850 : I, Columns=NearPath ? 39 : 74;
        const double U=(N%Columns+Meadow.FRand())/Columns;
        const double V=(N/Columns+Meadow.FRand())/(NearPath ? 5. : 25.);
        FVector Foot=NearPath ? FVector(-642.+544.*U,748.+184.*V,-15.75)
                              : FVector(-838.+859.*U,1069.+566.*V,-15.75);
        if(!ClearTurf(Foot)) continue;
        // Reuse one in five accepted tufts from the far end of the lawn.
        // Feather the square clearings visible through the sash with low
        // growth. Keep the four feet and the squirrel's run free of roots.
        // Remap the existing cell jitter so subsequent planting is unchanged.
        const bool Fringe=!NearPath && Foot.X<-604. && I%5==0;
        if(Fringe)
        {
            const double ScatterU=FMath::Frac(U*3.67+V*.42);
            if(I%2)
                Foot=FVector(-284.+94.*V,1069.+64.*ScatterU,-15.75);
            else
                Foot=FVector((I%4 ? -157. : -100.)+9.*ScatterU,1069.+202.*V,-15.75);
        }
        const double Patch=FMath::Sin(.032*Foot.X+.016*Foot.Y)*FMath::Sin(.052*Foot.Y-.017*Foot.X);
        const double Height=(Scatter(6.6,12.6)+Patch*3.2)*(Fringe ? .53 : 1.);
        const double Sweep=Scatter(0.,360.);
        const int32 Count=NearPath ? 5 : (I%2 ? 5 : 3);
        const double Radius=3.7+1.55*Patch;
        for(int32 K=0;K<Count;++K)
        {
            const FVector Start=Foot+FVector(Scatter(-Radius,Radius),Scatter(-Radius,Radius),0.);
            const double Length=Height*Scatter(.68,1.27);
            const FRotator Tilt(Scatter(41.,83.),Sweep+K*137.51,Scatter(-16.,16.));
            // Keep the first blades on different layers so thin foliage
            // still reads as connected tufts. Let broad patches catch light.
            const int32 Tone=K<2 ? 1+2*((I+K)%2) : Patch>.26 ? 3 : Patch<-.26 ? 1 : 2;
            Canopy[Tone].Leaf(Start,Tilt,Length,Scatter(.48,1.02),Length*Scatter(.08,.28),
                NearPath && K<2 ? 2 : 1,true);
        }
    }

    // Loose drifts of clover and black-eyed Susans. Move two of the
    // previous patches to the sunlit strip below the patio. Their roots
    // sit within 2 cm of the Garden pivot, with stems, sepals and ray
    // florets in the same wind group and no extra shadow geometry.
    const FVector2D Patches[]={{-361.,1112.},{-65.,1149.},{-475.,1210.},{-260.,1256.},
        {371.,313.},{372.,94.},{-22.,1398.},{-396.,886.},{368.,-94.},{373.,236.}};
    for(const FVector2D& Patch : Patches)
    for(int32 I=0;I<8;++I)
    {
        const bool BorderPlant=Patch.X>0.;
        const FVector Foot(Patch.X+Scatter(-23.,23.),Patch.Y+Scatter(-19.,19.),BorderPlant ? -13.65 : -15.65);
        if(!ClearTurf(Foot)) continue;
        const bool Flower=I<3;
        const double Height=Flower ? Scatter(36.,53.) : Scatter(5.2,9.);
        const FRotator Stem(Scatter(78.,87.),Scatter(0.,360.),0.);
        const FVector Head=Foot+Stem.Vector()*Height;
        if(Flower)
        {
            Canopy[1].Branch(Foot,{{FVector::ZeroVector,Head-Foot},{.29,.15}},4,1);
            for(int J=1;J<=2;++J)
                Canopy[1].Leaf(FMath::Lerp(Foot,Head,J*.286),{33.,Stem.Yaw+174.*J,12.},
                    Height*.19,1.67,2.24,2);
        }
        else
        {
            auto& Clover=Canopy[1+I%2];
            Clover.Leaf(Foot,Stem,Height,.22,0.,1,true);
            for(int32 J=0;J<3;++J)
                Clover.Leaf(Head,{Scatter(16.,32.),Stem.Yaw+120.*J,Scatter(-14.,14.)},
                    Scatter(2.3,3.3),1.29,.49,2);
            continue;
        }
        for(int32 J=0;J<8;++J)
            Petals.Leaf(Head,{Scatter(-5.,14.),Stem.Yaw+45.*J,Scatter(-9.,9.)},
                Scatter(3.25,4.34),1.04,.87,2);
        Pollen.Revolve(Head,{{1.07,-.27},{.98,.47},{.64,.99},{0.,1.11}},9);
    }
    auto* Gold=Bark({.89f,.459f,.039f});
    Gold->SetScalarParameterValue(TEXT("Grain"),0.f);
    auto* Seed=Bark({.391f,.285f,.118f});
    Seed->SetScalarParameterValue(TEXT("Grain"),0.f);
    auto* Cone=Bark({.066f,.025f,.009f});
    Cone->SetScalarParameterValue(TEXT("Grain"),0.f);
    for(auto* M : Batches) { M->RegisterComponent(); }
    Grove.Commit(Rig,Bark({.119f,.088f,.064f},true),true);
    Brush.Commit(Rig,Bark({.082f,.068f,.032f}),false);
    auto* Terracotta=Bark({.352f,.116f,.053f});
    Terracotta->SetScalarParameterValue(TEXT("Grain"),0.f);
    Terracotta->SetScalarParameterValue(TEXT("Stone"),.55f);
    Clay.Commit(Rig,Terracotta,true)->ComponentTags.Add(TEXT("YardClay"));
    Earth.Commit(Rig,Bark({.049f,.028f,.013f}),false)->ComponentTags.Add(TEXT("YardPotSoil"));
    // Fallen maple leaves use the same lobed, cupped outline as the lowest
    // living sprays. Keep the drifts at the windward face of each kerb and
    // clear of the court, feeding dish, gate, puddles and playable surfaces.
    {
        FRandomStream Fall(48371);
        KitchenGeometry::FBuilder Maker{Rig,Paint,nullptr};
        for(int Shade=0;Shade<2;++Shade)
        {
            FPlant Litter;
            for(int I=0;I<76;++I)
            {
                const double U=Fall.FRand(),V=Fall.FRand();
                const FVector Foot=I%4==0 ? FVector(303.+U*17.,-349.+V*479.,-13.86) :
                    I%4==1 ? FVector(356.+U*38.,-375.+V*703.,-12.77) :
                    I%4==2 ? FVector(-602.+U*509.,969.+V*29.,-10.83) :
                             FVector(-319.+U*195.,790.+V*139.,-14.74);
                const double L=Fall.FRandRange(7.f,15.f);
                Litter.Blade(Foot,{Fall.FRandRange(1.f,5.f),Fall.FRandRange(-80.f,210.f),Fall.FRandRange(-9.f,9.f)},
                    L,L*Fall.FRandRange(.27f,.4f),L*.049,FPlant::EBlade::Close);
            }
            auto* Surface=Bark(Shade ? FLinearColor(.384f,.131f,.022f) : FLinearColor(.223f,.051f,.016f));
            Surface->SetScalarParameterValue(TEXT("SurfaceSlot"),8.f);
            auto* Layer=Maker.Skin(Rig->GetRootComponent(),Surface,Litter);
            Layer->SetLightingChannels(false,false,true);
            Layer->SetVisibleInRayTracing(false);
            Layer->SetAffectDistanceFieldLighting(false);
            Layer->ComponentTags.Add(TEXT("LeafFall48"));
            Layer->SetVisibility(false);
        }
    }
    Wood.Commit(Rig,Bark({.112f,.076f,.052f},true),true);
    Twigs.Commit(Rig,Bark({.089f,.063f,.043f},true),false);
    for (int32 Shade=0;Shade<4;++Shade)
    {
        auto* Color=Green[Shade]->GetMaterial(0);
        Leaves[Shade].Commit(Rig,Color,Shade==1,0);
        // Low foliage hides alternating components. Keep a blossom's
        // stem, petals and cone on the same component and wind transform.
        if(Shade==1)
            Canopy[Shade].Commit(Rig,Color,false,1,{{Petals,Gold},{Pollen,Cone}});
        else
            Canopy[Shade].Commit(Rig,Color,Shade==0,1);
        Distant[Shade].Commit(Rig,Color,false,2);
        Sedges[Shade].Commit(Rig,Color,false,3);
    }
    // Keep the existing alternating layer order on reduced foliage presets.
    Heads.Commit(Rig,Seed,false,3);
}
