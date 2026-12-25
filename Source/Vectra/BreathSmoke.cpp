#include "VectraLab.h"

#include "CanvasItem.h"
#include "Engine/Canvas.h"

void AVectraLab::DrawBreath(double Now)
{
    const double Age=Now-ExhaleAt;
    if(!Canvas || bReducedMotion || Age<0. || Age>2.1 || Puff<=0.f) return;

    // A short draw emits fewer wisps. Keep the interval fixed so a brief
    // release cannot stack an entire lungful on the same pixel.
    const double Volume=FMath::Clamp(double(Puff),0.,1.);
    const double Strength=FMath::Sqrt(Volume);
    const double Duration=.13+.59*Volume;
    const double Lifetime=.79+.58*Strength;
    if(Age>Duration+Lifetime) return;

    // K2_DrawTriangle uses an opaque blend. Borrow the plain canvas tile's
    // white texture and explicitly interpolate translucency to zero at the rim.
    const FVector2D Zero=FVector2D::ZeroVector;
    const FCanvasTileItem WhiteTile(Zero,FVector2D(1.,1.),FLinearColor::White);
    FCanvasTriangleItem Mist(Zero,Zero,Zero,WhiteTile.Texture);
    Mist.BlendMode=SE_BLEND_Translucent;
    constexpr int Sides=12;
    constexpr double Interval=.022;
    Mist.TriangleList.Reset((1+FMath::FloorToInt(FMath::Min(Age,Duration)/Interval))*Sides*5);
    const double Height=Canvas->SizeY;
    const double CenterX=Canvas->SizeX*.5;

    const auto Triangle=[&](FVector2D A,FVector2D B,FVector2D C,FLinearColor CA,FLinearColor CB,FLinearColor CC)
    {
        auto& Face=Mist.TriangleList.AddDefaulted_GetRef();
        Face.V0_Pos=A; Face.V1_Pos=B; Face.V2_Pos=C;
        Face.V0_UV=Face.V1_UV=Face.V2_UV=Zero;
        Face.V0_Color=CA; Face.V1_Color=CB; Face.V2_Color=CC;
    };

    // Fast narrow stream just below eye level, then buoyant lift and lateral
    // drift. Neighbouring particles travel together before rolling apart.
    for(int I=0; I*Interval<=Duration && I*Interval<Age; ++I)
    {
        const double T=Age-I*Interval;
        if(T>=Lifetime) continue;
        const double U=T/Lifetime;
        const double Phase=I*.61+ExhaleAt*.77;
        const double Curl=Phase+T*5.;
        const double Flow=1.-FMath::Exp(-T*3.35);
        const double Lift=(.33+.084*Strength)*Flow+.108*T;
        const double Radius=Height*(.022+.112*Flow+.031*T)*(.59+.41*Strength);
        const double Spread=Height*(.004+.064*T)*(.57+.43*Strength);
        const FVector2D Center(CenterX+Height*T*(.028+.029*T)+Spread*(FMath::Sin(Curl)+.45*FMath::Sin(Phase*2.64)),
            Height*(.935-Lift)+Spread*(.55*FMath::Cos(Curl)+.42*FMath::Cos(Phase*2.2)));
        const double Fade=FMath::SmoothStep(0.,.095,T)*(1.-FMath::SmoothStep(.13,1.,U));
        const double Pulse=.77+.23*FMath::Cos(Phase*1.83);
        const float Alpha=float((.049+.078*Strength)*Fade*Pulse);
        const FLinearColor Fog(.755f,.803f,.854f,Alpha);
        const auto Mid=Fog.CopyWithNewOpacity(Alpha*.71f);
        const auto Thin=Fog.CopyWithNewOpacity(Alpha*.19f);
        const auto Clear=Fog.CopyWithNewOpacity(0.f);

        const double PlumeTilt=.74*FMath::Cos(Curl*.68);
        const FVector2D Axis(FMath::Cos(PlumeTilt),FMath::Sin(PlumeTilt));
        const FVector2D Across(-Axis.Y,Axis.X);
        const double Width=.48+.34*Flow+.17*FMath::Cos(Phase*1.74);
        FVector2D Edge[Sides];
        for(int K=0;K<Sides;++K)
        {
            const double Angle=(2.*UE_DOUBLE_PI/Sides)*K;
            const double Shape=1.+.18*FMath::Sin(3.*Angle+Curl)+.11*FMath::Cos(5.*Angle-Phase);
            Edge[K]=(Axis*(Width*FMath::Cos(Angle))+Across*(.92*FMath::Sin(Angle)))*(Radius*Shape);
        }
        for(int K=0;K<Sides;++K)
        {
            const FVector2D A=Edge[K], B=Edge[(K+1)%Sides];
            const FVector2D A1=Center+A*.27, A2=Center+A*.6, A3=Center+A;
            const FVector2D B1=Center+B*.27, B2=Center+B*.6, B3=Center+B;
            Triangle(Center,A1,B1,Fog,Mid,Mid);
            Triangle(A1,A2,B2,Mid,Thin,Thin);
            Triangle(A1,B2,B1,Mid,Thin,Mid);
            Triangle(A2,A3,B3,Thin,Clear,Clear);
            Triangle(A2,B3,B2,Thin,Clear,Thin);
        }
    }
    if(!Mist.TriangleList.IsEmpty()) Canvas->DrawItem(Mist);
}
