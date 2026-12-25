#include "SecondSpinProp.h"
#include "InteriorJoinery.h"
#include "Components/PointLightComponent.h"

namespace Vectra::SecondSpinArt
{
    using FSurface=InteriorJoinery::FSurface;

    // One movable component. A finish stays in one section even on a shade
    // with forty-eight folds or a carton with ink on several faces.
    void Section(UProceduralMeshComponent* Mesh,int32 Index,const FSurface& G,UMaterialInterface* Material)
    {
        Mesh->SetMaterial(Index,Material);
        Mesh->CreateMeshSection(Index,G.Points,G.Indices,G.Normals,G.UV,TArray<FColor>(),G.Tangents,false);
    }

    void Parcel(UProceduralMeshComponent* Mesh,const KitchenGeometry::FBuilder& B)
    {
        FSurface Kraft,Seal,Paper,Ink;
        Kraft.Housing({0.,0.,16.81},{24.,23.84,33.62},.29);
        for(double S:{-1.,1.})
        {
            Kraft.Housing({S*5.985,0.,33.74},{11.84,23.84,.34},.14);
            Seal.Housing({0.,S*11.954,29.64},{4.2,.092,8.46},.04);
        }
        Seal.Housing({0.,0.,33.95},{4.2,23.97,.1},.045);
        // A small reused shipping label and compact bars on its exposed edge.
        Paper.Housing({-6.44,-2.,33.925},{7.25,13.61,.064},.24);
        const auto Stamp=[&Ink](double X,double Y,double Z,double W,double H,double TopWidth)
        {
            const auto Mark=[&Ink](double L,double V,double Height,int32 Side,int32 Row)
            {
                Ink.Vertex({L,V,Height},FVector::UpVector,FVector::ForwardVector,Side,1,Row);
            };
            Mark(X-W*.5,Y-H*.5,Z,0,0);
            Mark(X+W*.5,Y-H*.5,Z,1,0);
            Mark(X-TopWidth*.5,Y+H*.5,Z,0,1);
            Mark(X+TopWidth*.5,Y+H*.5,Z,1,1);
        };
        for(int32 I=0;I<15;++I)
        {
            const double W=I%4 ? .11 : .245;
            Stamp(-8.61+.303*I,-6.7,33.994,W,2.43,W);
        }
        // Print the lamp pictogram on top and on both wide panels.
        for(int32 I=0;I<3;++I)
        {
            const int32 First=Ink.Points.Num();
            Stamp(0.,-2.1,0.,4.7,.56,4.7);
            Stamp(0.,-.72,0.,.57,2.2,.57);
            Stamp(0.,1.67,0.,5.74,2.58,3.16);
            if(I==0) Ink.Pose(First,{-6.44,.52,33.994},{0.,-90.,0.});
            else Ink.Pose(First,{0.,I==1 ? -11.96 : 11.96,17.},
                FRotator(0.,I==1 ? 0. : 180.,-90.));
        }
        auto* Board=B.Finish({.47f,.27f,.13f},.83f);
        Board->SetScalarParameterValue(TEXT("Detail"),.72f);
        Section(Mesh,0,Kraft,Board);
        Section(Mesh,1,Seal,B.Finish({.72f,.45f,.207f},.34f));
        Section(Mesh,2,Paper,B.Finish({.88f,.82f,.68f},.74f));
        Section(Mesh,3,Ink,B.Finish({.024f,.059f,.055f},.68f));
    }

    // Fold each panel separately for a crisp alternating normal along the
    // pleats. A second, inward-facing skin is visible above the rolled rim.
    void Pleats(FSurface& Cloth,FSurface& Brass)
    {
        constexpr int32 Panels=48;
        auto Corner=[](int32 I,bool Top,double Inset)
        {
            const double A=I*(2.*UE_DOUBLE_PI/Panels);
            const double R=(Top ? 5.15 : 9.34)+(I%2 ? -.32 : .31)-Inset;
            return FVector(R*FMath::Cos(A),R*FMath::Sin(A),Top ? 29.8 : 17.36);
        };
        for(int32 I=0;I<Panels;++I)
        for(int32 Face=0;Face<2;++Face)
        {
            const double Inset=Face ? .12 : 0.;
            const FVector A=Corner(I+Face,false,Inset),B=Corner(I+1-Face,false,Inset);
            const FVector C=Corner(I+Face,true,Inset),D=Corner(I+1-Face,true,Inset);
            const FVector N=((B-A)^(C-A)).GetSafeNormal(),Axis=(B-A).GetSafeNormal();
            Cloth.Vertex(A,N,Axis,0,1,0);
            Cloth.Vertex(B,N,Axis,1,1,0);
            Cloth.Vertex(C,N,Axis,0,1,1);
            Cloth.Vertex(D,N,Axis,1,1,1);
        }
        for(bool Top:{false,true})
        {
            TArray<FVector> Binding;
            for(int32 I=-1;I<=Panels+1;++I) Binding.Add(Corner(I,Top,.06));
            Brass.Tube(Binding,.103,FVector::UpVector,6);
        }
    }

    void Avocado(FSurface& Ceramic,FSurface& Brass,FSurface& Shade)
    {
        Ceramic.Revolve({},{{0.,.53},{5.89,.53},{6.19,.89},{6.12,1.48},{4.67,1.96},
            {4.5,2.35},{5.02,3.26},{5.48,5.22},{5.35,6.84},{4.81,8.4},
            {3.7,9.87},{2.3,11.13},{1.9,12.54},{1.91,13.42},{0.,13.42}});
        Brass.Ring({0.,0.,1.04},6.15,.136);
        Brass.Revolve({},{{0.,13.18},{2.01,13.18},{2.12,13.68},{1.22,14.33},
            {1.22,18.91},{1.6,19.11},{1.6,20.3},{0.,20.3}},24);
        Pleats(Shade,Brass);
        // Harp, crossbar and turned finial.
        Brass.Tube({{0.,-1.,16.},{0.,-4.,19.3},{0.,-4.,27.4},{0.,-2.7,29.18},
            {0.,2.7,29.18},{0.,4.,27.4},{0.,4.,19.3},{0.,1.,16.}},.134,FVector::ForwardVector);
        Brass.Tube({{0.,-5.50,29.45},{0.,5.50,29.45}},.16);
        Brass.Revolve({},{{0.,29.04},{.34,29.04},{.34,29.84},{.71,30.14},
            {.64,30.73},{.36,31.13},{0.,31.17}},16);
    }

    void Library(FSurface& Brass,FSurface& Glass,FSurface& White)
    {
        Brass.Revolve({},{{0.,.55},{6.4,.55},{6.7,.88},{6.6,1.44},{5.32,1.95},
            {4.86,2.32},{3.7,2.57},{2.39,3.34},{1.68,4.28},{1.67,4.74},
            {.99,5.12},{.94,14.25},{1.35,14.74},{1.35,15.58},{0.,15.58}});
        Brass.Ring({0.,0.,4.59},1.61,.163,24);
        for(double S:{-1.,1.})
        {
            Brass.Tube({{0.,0.,15.},{0.,S*5.74,15.4},{0.,S*7.37,16.31},
                {0.,S*8.44,17.7},{0.,S*8.79,19.28},{0.,S*8.79,24.1}},
                .41,FVector::ForwardVector,10);
            Brass.Tube({{0.,S*7.71,24.},{0.,S*9.28,24.}},.79,FVector::UpVector,14);
            Brass.Bead({0.,S*9.27,24.},.47,.5);
        }
        // Rounded green glass hood. Run the crown along the Y axis with a
        // separate milk glass lining and a rolled lip around the aperture.
        constexpr int32 Facets=24;
        constexpr double R=4.68,H=6.77;
        for(int32 Row=0;Row<8;++Row)
        {
            const double Side=Row<4 ? -1. : 1.;
            const int32 Band=Row<4 ? Row : 7-Row;
            const double Round=Band==3 ? 0. : Band==2 ? .71 : 1.;
            const double Depth=Side*(7.15+.98*Round);
            const double Scale=Band==0 ? 0. : Band==1 ? .84 : Band==2 ? .956 : 1.;
            for(int32 I=0;I<=Facets;++I)
            {
                const double A=UE_DOUBLE_PI*(I/double(Facets)-.5);
                const double X=FMath::Sin(A),Z=FMath::Cos(A);
                const FVector Radial=FVector(H*X,0.,R*Z).GetSafeNormal();
                const FVector N=(Radial*(Band<2 ? 0. : 1.)+FVector(0.,Side*Round,0.)).GetSafeNormal();
                Glass.Vertex({R*X*Scale,Depth,21.56+H*Z*Scale},N,
                    FVector(R*Z,0.,-H*X).GetSafeNormal(),I,Facets,Row);
            }
        }
        White.Housing({0.,0.,21.45},{8.77,15.62,.59},2.12);
        Glass.Housing({0.,0.,21.57},{9.6,16.36,.55},1.52);
        Brass.Tube({{-1.87,-6.34,21.22},{-1.87,-6.34,14.4}},.081,FVector::ForwardVector,6);
        for(int32 I=0;I<9;++I) Brass.Bead({-1.87,-6.34,20.95-.64*I},.136,.16);
        Brass.Revolve({-1.87,-6.34,14.4},{{0.,-.9},{.4,-.72},{.36,-.21},{.19,.34},{0.,.45}},12);
    }

    void Mushroom(FSurface& Ceramic,FSurface& Brass,FSurface& Glass,FSurface& White)
    {
        Ceramic.Revolve({},{{0.,.48},{6.63,.48},{6.84,1.12},{6.62,1.87},{5.98,2.4},
            {4.7,3.1},{3.93,4.24},{3.41,6.14},{3.23,9.86},{3.28,13.54},
            {3.62,15.16},{4.66,16.14},{0.,16.18}});
        Brass.Ring({0.,0.,1.26},6.8,.11);
        Brass.Revolve({},{{0.,15.7},{4.67,15.7},{4.77,16.04},{4.76,16.49},{0.,16.49}},32);
        Glass.Revolve({},{{8.96,16.86},{9.06,16.21},{9.29,16.01},{9.65,16.11},
            {9.8,16.54},{9.81,17.28},{9.61,18.98},{8.93,20.88},{7.98,22.34},
            {6.46,23.8},{4.45,24.95},{2.69,25.53},{1.,25.85},{0.,25.89}},48);
        White.Revolve({},{{0.,16.43},{5.29,16.43},{7.44,16.28},{8.86,16.31},{9.24,16.74}},40);
    }
}

void Vectra::FSecondSpinProp::Reset()
{
    // Destroy the attached light first. Destroying only its parent would
    // leave a live, unattached light behind when switching companies.
    if(auto* OldLight=Light.Get()) OldLight->DestroyComponent();
    if(auto* OldMesh=Body.Get()) OldMesh->DestroyComponent();
    Light.Reset();
    Body.Reset();
    Shade.Reset();
    Bulb.Reset();
    Model=0;
    Powered=false;
}

void Vectra::FSecondSpinProp::Update(AActor* Office,int32 Style,bool Box,bool Lit,const FTransform& LocalPose)
{
    using namespace SecondSpinArt;
    if(!IsValid(Office) || !Office->GetRootComponent() || Style<1 || Style>3)
    {
        if(Model) Reset();
        return;
    }
    const int32 Requested=Box ? -1 : Style;
    if(Model!=Requested || !Body.IsValid() || Body->GetAttachParent()!=Office->GetRootComponent() ||
        (!Box && (!Light.IsValid() || !Shade.IsValid() || !Bulb.IsValid())))
    {
        Reset();
        auto* Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Vectra/Art/M_Envy.M_Envy"));
        if(!Surface) Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
        if(!Surface) return;
        KitchenGeometry::FBuilder Builder{Office,Surface,nullptr};
        auto* Mesh=NewObject<UProceduralMeshComponent>(Office);
        Body=Mesh;
        Builder.Configure(Mesh,Office->GetRootComponent(),Surface);
        Mesh->ComponentTags.Add(TEXT("SecondSpinProp"));
        Mesh->SetRelativeTransform(LocalPose);
        Mesh->SetAffectDynamicIndirectLighting(false);
        Mesh->SetVisibleInRayTracing(false);
        if(Box) Parcel(Mesh,Builder);
        else
        {
            const bool Pleated=Style==1,Reading=Style==2;
            SecondSpinArt::FSurface Shell,Metal,Diffuser,Opal;
            // Weighted contact foot. Polished brass rings and thumb switch
            // share the hardware section rather than adding material slots.
            Shell.Revolve({},{{0.,.21},{4.84,.21},{5.1,0.},{5.82,0.},
                {6.01,.29},{6.03,.64},{0.,.64}},32);
            if(Pleated)
            {
                Avocado(Shell,Metal,Diffuser);
                Opal.Revolve({},{{0.,20.13},{1.27,20.13},{1.56,21.06},{2.13,22.61},
                    {2.19,23.4},{1.82,24.33},{1.,25.01},{0.,25.26}},24);
            }
            else if(Reading) Library(Metal,Diffuser,Opal);
            else Mushroom(Shell,Metal,Diffuser,Opal);
            if(!Reading)
            {
                Metal.Tube({{-5.56,0.,1.15},{-6.76,0.,1.15}},.49,FVector::UpVector,12);
                Metal.Bead({-6.72,0.,1.15},.52,.52);
            }
            auto* Foot=Builder.Finish(Pleated ? FLinearColor(.183f,.245f,.034f) :
                Reading ? FLinearColor(.044f,.038f,.027f) : FLinearColor(.73f,.44f,.23f),Reading ? .83f : .23f);
            auto* Patina=Builder.Finish({.62f,.333f,.098f},.34f,.84f);
            Patina->SetScalarParameterValue(TEXT("Detail"),.32f);
            auto* Cover=Builder.Finish(Pleated ? FLinearColor(.575f,.61f,.154f) :
                Reading ? FLinearColor(.015f,.231f,.099f) : FLinearColor(.829f,.213f,.029f),Pleated ? .82f : .185f);
            if(Pleated)
            {
                Cover->SetScalarParameterValue(TEXT("Fabric"),1.f);
                Cover->SetScalarParameterValue(TEXT("Detail"),.52f);
            }
            auto* Inner=Builder.Finish({.93f,.785f,.58f},.33f);
            Section(Mesh,0,Shell,Foot);
            Section(Mesh,1,Metal,Patina);
            Section(Mesh,2,Diffuser,Cover);
            Section(Mesh,3,Opal,Inner);
            Shade=Cover;
            Bulb=Inner;
        }
        Mesh->RegisterComponent();
        if(!Box)
        {
            auto* Glow=NewObject<UPointLightComponent>(Office);
            Glow->SetupAttachment(Mesh);
            Glow->SetMobility(EComponentMobility::Movable);
            Glow->SetRelativeLocation({0.,0.,Style==1 ? 20.5 : Style==2 ? 20. : 15.5});
            Glow->SetCastShadows(false);
            Glow->SetIndirectLightingIntensity(0.f);
            Glow->SetSourceRadius(6.f);
            Glow->SetAttenuationRadius(97.f);
            Glow->SetIntensity(8.f);
            Glow->SetLightColor(Style==3 ? FLinearColor(1.f,.408f,.12f) : FLinearColor(1.f,.6f,.29f));
            Glow->SetVisibility(false);
            Glow->RegisterComponent();
            Light=Glow;
        }
        Model=Requested;
    }
    if(!Body->GetRelativeTransform().Equals(LocalPose)) Body->SetRelativeTransform(LocalPose);
    if(!Box && Powered!=Lit)
    {
        Powered=Lit;
        Light->SetVisibility(Lit);
        Shade->SetScalarParameterValue(TEXT("Emission"),Lit ? (Style==2 ? .88f : .33f) : 0.f);
        Bulb->SetScalarParameterValue(TEXT("Emission"),Lit ? 2.1f : 0.f);
    }
}
