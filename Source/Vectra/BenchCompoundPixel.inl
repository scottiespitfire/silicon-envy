// RefreshPasteCanvasTexture. Shade the actual deposit height field. Fixed
// die-space coordinates keep the highlights stable through zoom and redraw.
const bool MetalPixel=Kind[Idx]==2;
const float Thickness=float(H)/255.f;
const float Relief=MetalPixel ? 4.7f : 3.35f;
const FVector FilmNormal=FVector(-Gx*Relief,-Gy*Relief,1.).GetSafeNormal();
const float LightDot=FMath::Max(0.f,float(FilmNormal|LightDir));
const float HalfDot=FMath::Max(0.f,float(FilmNormal|HalfDir));
const float HalfSq=HalfDot*HalfDot;
const float Half8=FMath::Square(HalfSq*HalfSq);
const float Half16=Half8*Half8;
const float EdgeBlend=FMath::SmoothStep(10.f,MetalPixel ? 53.f : 78.f,float(H));
const auto Channel=[](float Unit){return uint8(FMath::Clamp(FMath::RoundToInt(Unit*255.f),0,255));};
if(MetalPixel)
{
    // Two broad softbox reflections, a dark trough and a bright meniscus.
    // The weak dome continues through the flat interior of a completed pass.
    const float Offset=(float(X)-127.5f)*.0042f+(float(Y)-127.5f)*.0021f;
    const float Reflection=Offset+float(FilmNormal.X)*1.42f+float(FilmNormal.Y)*.77f;
    const float Sky=FMath::SmoothStep(-.52f,-.06f,Reflection);
    const float Strip=1.f-FMath::SmoothStep(.025f,.11f,FMath::Abs(Reflection+.215f));
    const float DarkBand=1.f-FMath::SmoothStep(.035f,.19f,FMath::Abs(Reflection-.244f));
    const float Rim=FMath::Clamp(1.f-float(FilmNormal.Z),0.f,1.f);
    const float Chrome=.32f+.49f*Sky+.51f*Strip-.33f*DarkBand+.45f*Rim+.78f*Half16*Half16;
    Pixels[Idx]=FColor(Channel(Chrome*.883f),Channel(Chrome*.966f+.023f),
                       Channel(Chrome+.084f),Channel(EdgeBlend*.99f));
}
else
{
    // Matte ceramic filler scatters light. Tiny stationary grain breaks up
    // wide ridges without adding another texture lookup or animation tick.
    const uint32 GrainSeed=uint32(Idx)*747796405u+2891336453u;
    const float Grain=(float((GrainSeed^(GrainSeed>>13))&255u)-127.5f)*.000235f;
    const float Paste=(.33f+.315f*LightDot)*(.77f+.23f*Thickness)+.114f*Half16+Grain;
    Pixels[Idx]=FColor(Channel(Paste*.96f),Channel(Paste*.987f),
                       Channel(Paste*1.03f),Channel(EdgeBlend*.978f));
}
