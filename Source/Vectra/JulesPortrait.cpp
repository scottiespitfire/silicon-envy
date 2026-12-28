#include "JulesPortrait.h"

#include "StudioRecordings.h"
#include "Layout/Geometry.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateResourceHandle.h"

namespace Vectra::JulesPortrait
{
void FFace::VisitMetaHuman(TFunctionRef<void(const TCHAR*, float)> Set) const
{
    Set(TEXT("CTRL_expressions_jawOpen"), Jaw);
    Set(TEXT("CTRL_expressions_mouthFunnelUL"), Funnel);
    Set(TEXT("CTRL_expressions_mouthFunnelUR"), Funnel);
    Set(TEXT("CTRL_expressions_mouthFunnelDL"), Funnel);
    Set(TEXT("CTRL_expressions_mouthFunnelDR"), Funnel);
    Set(TEXT("CTRL_expressions_mouthStretchL"), Stretch);
    Set(TEXT("CTRL_expressions_mouthStretchR"), Stretch);
    Set(TEXT("CTRL_expressions_mouthCornerPullL"), Smile);
    Set(TEXT("CTRL_expressions_mouthCornerPullR"), Smile);
    Set(TEXT("CTRL_expressions_mouthCornerDepressL"), Concern);
    Set(TEXT("CTRL_expressions_mouthCornerDepressR"), Concern);
    Set(TEXT("CTRL_expressions_eyeBlinkL"), Blink);
    Set(TEXT("CTRL_expressions_eyeBlinkR"), Blink);
    Set(TEXT("CTRL_expressions_browRaiseInL"), Concern);
    Set(TEXT("CTRL_expressions_browRaiseInR"), Concern);
    Set(TEXT("CTRL_expressions_eyeLookRightL"), FMath::Max(0.f, Glance));
    Set(TEXT("CTRL_expressions_eyeLookRightR"), FMath::Max(0.f, Glance));
    Set(TEXT("CTRL_expressions_eyeLookLeftL"), FMath::Max(0.f, -Glance));
    Set(TEXT("CTRL_expressions_eyeLookLeftR"), FMath::Max(0.f, -Glance));
}

FFace Sample(TConstArrayView<int16> Voice, int32 Clip, int32 Frame, bool Reduced, int32 Pose)
{
    FFace Face;
    const bool Pleased = Pose == 3 || (Pose == 2 && (Clip == 91 || Clip == 93));
    const bool Concerned = Pose == 4 || (Pose == 2 && Clip == 94);
    Face.Smile = Pleased ? .61f : Concerned ? 0.f : .13f;
    Face.Concern = Concerned ? .51f : 0.f;
    const float T = FMath::Max(0, Frame) / 24.f;
    if (!Reduced)
    {
        // Irregular blink spacing, eyes move first toward the console.
        const float Phase = FMath::Fmod(T, 11.4f);
        for (float At : {1.73f, 5.38f, 7.76f, 8.12f})
            Face.Blink = FMath::Max(Face.Blink, FMath::SmoothStep(0.f, 1.f,
                1.f - FMath::Abs(Phase - At) / (Phase < At ? .062f : .122f)));
        const float Side = FMath::SmoothStep(3.02f, 3.16f, Phase) - FMath::SmoothStep(3.71f, 3.87f, Phase);
        Face.Glance = .08f * FMath::Sin(3.3f * T) + .55f * Side;
        Face.Lean = (Pose == 1 || Pose == 2 ? 3.4f : 0.f) + .9f * FMath::Sin(T * 1.8f) + .8f * Side;
        Face.Nod = .77f * FMath::Sin(T * 2.14f) + 1.5f * Side;
        Face.Tilt = .018f * FMath::Sin(1.52f * T) + .037f * Face.Concern - .039f * Face.Smile;
    }

    // One 83 ms window in the resident take. Amplitude opens the jaw,
    // brightness separates sibilants from round vowels. These are acoustic
    // approximations, not a phoneme recognizer. No microphone or model.
    constexpr int32 Step = 48000 / 24;
    if (Clip < 91 || Clip > 94 || Frame < 0 || int64(Frame) * Step >= Voice.Num()) return Face;
    const int32 Begin = FMath::Max(0, Frame * Step - Step / 2);
    const int32 End = FMath::Min(Voice.Num(), Frame * Step + 3 * Step / 2);
    float Power = 0, Edge = 0, Last = Voice[Begin];
    for (int32 I = Begin; I < End; ++I)
    {
        const float V = Voice[I];
        Power += V * V;
        Edge += (V - Last) * (V - Last);
        Last = V;
    }
    const float Rms = FMath::Sqrt(Power / (2.f * Step));
    const float Brightness = FMath::Sqrt(Edge / FMath::Max(Power, 1.f));
    const float Voiced = FMath::SmoothStep(135.f, 970.f, Rms);
    Face.Stretch = Voiced * FMath::SmoothStep(.12f, .44f, Brightness) * .63f;
    Face.Funnel = Voiced * (1.f - FMath::SmoothStep(.05f, .105f, Brightness)) * .72f;
    Face.Jaw = Voiced * (.12f + .59f * FMath::Min(Rms / 5450.f, 1.f)) * (1.f - Face.Stretch);
    if (!Reduced) Face.Nod += .86f * Face.Jaw;
    return Face;
}

bool Check()
{
    if (!IsInGameThread()) return false;
    for (int32 Clip = 91; Clip <= 94; ++Clip)
    {
        const auto* Take = StudioMaster(*FString::Printf(TEXT("Report%d"), Clip));
        if (!Take || Take->IsEmpty()) return false;
        const TConstArrayView<int16> Source(*Take);
        const int32 Frames = FMath::DivideAndRoundUp(Source.Num(), 2000);
        bool Closed = false, Opened = false, Round = false, Wide = false, Blink = false;
        for (int32 I = 0; I < Frames; ++I)
        {
            const FFace A = Sample(Source, Clip, I, false, 2);
            const FFace B = Sample(Source, Clip, I, true, 2);
            if (B.Lean || B.Tilt || B.Nod || B.Glance || B.Blink ||
                A.Jaw != B.Jaw || A.Stretch != B.Stretch || A.Funnel != B.Funnel) return false;
            int32 Count = 0;
            A.VisitMetaHuman([&](const TCHAR*, float V) { if (V >= 0.f && V <= 1.f) ++Count; });
            if (Count != 19) return false;
            Closed |= A.Jaw == 0.f;
            Opened |= A.Jaw > .25f;
            Round |= A.Funnel > .25f;
            Wide |= A.Stretch > .25f;
            Blink |= A.Blink > .8f;
        }
        if (!Closed || !Opened || !Round || !Wide || !Blink ||
            Sample(Source, Clip, Frames, false, 2).Jaw != 0.f ||
            Sample(Source, Clip, -1, false, 2).Jaw != 0.f ||
            Sample(Source, 95, 12, false, 2).Jaw != 0.f) return false;
    }
    const auto Pleased = Sample({}, 93, 7, false, 3);
    const auto Concerned = Sample({}, 94, 7, false, 4);
    return Pleased.Jaw == 0.f && Concerned.Jaw == 0.f && Pleased.Smile > Concerned.Smile &&
        Pleased.Concern < Concerned.Concern;
}

namespace
{
using FPoint = FVector2f;

// Painter's order, one untextured triangle batch at the phone's existing
// render resolution. Coordinates are local to the 324 x 158 studio window.
struct FStudioIllustration
{
    const FSlateRenderTransform& Transform;
    TArray<FSlateVertex> Verts;
    TArray<SlateIndex> Indices;
    FFace Face;
    bool Head = false;

    FStudioIllustration(const FGeometry& Geo, const FFace& Pose)
        : Transform(Geo.GetAccumulatedRenderTransform()), Face(Pose)
    {
        Verts.Reserve(2400);
        Indices.Reserve(6600);
    }

    void Point(FPoint P, uint32 Tint)
    {
        if (Head)
        {
            const float U = P.X - 144.f, V = P.Y - 92.f;
            P.X += Face.Lean - V * Face.Tilt;
            P.Y += Face.Nod + U * Face.Tilt;
        }
        P += FPoint(18, 121);
        const FColor Ink(uint8(Tint >> 16), uint8(Tint >> 8), uint8(Tint), 255);
        Verts.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(
            Transform, P, FPoint(.5f,.5f), Ink));
    }

    void Fan(int32 First)
    {
        for (int32 I = First + 2; I < Verts.Num(); ++I)
        {
            Indices.Add(SlateIndex(First));
            Indices.Add(SlateIndex(I-1));
            Indices.Add(SlateIndex(I));
        }
    }

    void Fill(uint32 Tint, std::initializer_list<FPoint> Points)
    {
        const int32 First = Verts.Num();
        for (FPoint P : Points) Point(P, Tint);
        Fan(First);
    }

    void Panel(float X, float Y, float W, float H, uint32 Top, uint32 Bottom = 0)
    {
        const int32 First = Verts.Num();
        Point({X,Y}, Top); Point({X+W,Y}, Top);
        Point({X+W,Y+H}, Bottom ? Bottom : Top); Point({X,Y+H}, Bottom ? Bottom : Top);
        Fan(First);
    }

    void Oval(float X, float Y, float RX, float RY, uint32 Tint)
    {
        static const FPoint Ring[] = {
            {1,0},{.951f,.309f},{.809f,.588f},{.588f,.809f},{.309f,.951f},{0,1},
            {-.309f,.951f},{-.588f,.809f},{-.809f,.588f},{-.951f,.309f},{-1,0},
            {-.951f,-.309f},{-.809f,-.588f},{-.588f,-.809f},{-.309f,-.951f},{0,-1},
            {.309f,-.951f},{.588f,-.809f},{.809f,-.588f},{.951f,-.309f}};
        const int32 First = Verts.Num();
        for (FPoint P : Ring) Point({X+RX*P.X,Y+RY*P.Y}, Tint);
        Fan(First);
    }

    void Booth()
    {
        Panel(0,0,324,158,0x161931,0x30283d);
        // Late shift city lights through the control room glass.
        Panel(0,0,102,102,0x193857,0xb77477);
        Oval(36,30,14,14,0xffdfbf);
        Oval(41,26,12,12,0x41506b);
        for (int32 I=0; I<9; ++I)
        {
            const float X=11.f*I, Y=46.f + float((I*37)%29);
            Panel(X,Y,12,101-Y,0x37405d,0x24223b);
            for (int32 J=0; J<3; ++J)
                Panel(X+2+3.f*J,Y+4.f+float((I+J)%3)*4.f,1.8f,2.5f,(I+J)%2 ? 0xffba85 : 0x70bbcd);
        }
        Panel(0,88,102,16,0x101c2e);
        Panel(62,0,5,93,0x12182b);
        Panel(63,0,1,89,0x3b5368);
        Panel(0,104,103,4,0x885761,0x1d1a2f);
        // Acoustic fins and rack metering. No motion on silence.
        for (int32 I=0; I<12; ++I)
        {
            Panel(221+8.f*I,0,5,89,0x493451,0x2d3e50);
            Panel(221+8.f*I,0,1,89,0x826067,0x3d5860);
        }
        Panel(313,0,3,91,0xf09867,0xffce79);
        Panel(247,88,77,70,0x405267,0x101426);
        Panel(251,92,73,66,0x0b1623);
        for (int32 I=0; I<11; ++I)
        {
            const float Height = 4.f + Face.Jaw * (15.f + float((I*13)%26));
            Panel(257+5.f*I,129-Height,3,Height,Height>24 ? 0xffbb6e : 0x53ecc4,0x286b78);
        }
        Panel(0,133,68,25,0x0c1625);
        for(int32 I=0; I<8; ++I)
            Panel(3+6.f*I,140+float(I%3)*2,4,3, I%2 ? 0xffae67 : 0x64d3cb);
    }

    void Eyes(float X, float Y, float Side)
    {
        const float Openness = 1.f - Face.Blink;
        const float Lift = -4.3f * Face.Concern;
        const float Gaze = X + 1.f + Face.Glance*3.3f;
        Oval(X,Y-1.2f,10.2f,4.1f,0xba6551);
        if (Openness > .13f)
        {
            Oval(X,Y,8.4f,3.55f*Openness,0xffead1);
            Oval(Gaze,Y,3.65f,3.8f*Openness,0x372235);
            Oval(Gaze,Y+.45f,2.6f,2.85f*Openness,0x766037);
            Oval(Gaze,Y,1.75f,2.35f*Openness,0x171a2b);
            Oval(Gaze+.9f,Y-1.25f*Openness,.93f,.94f*Openness,0xfff6de);
        }
        const float Lid = Y-3.9f*Openness;
        Fill(0x412337,{{X-10*Side,Y},{X-4*Side,Lid},{X+3*Side,Lid-.46f},
            {X+11*Side,Y-1.8f},{X+8*Side,Y+.47f},{X+3*Side,Lid+1.25f},{X-4*Side,Lid+1.5f}});
        Fill(0x482537,{{X-10*Side,Y-8+Lift},{X-9*Side,Y-11+Lift},
             {X+4*Side,Y-13},{X+11*Side,Y-8},{X+4*Side,Y-9}});
    }

    void Mouth()
    {
        const float X = 150, Y = 95 + Face.Jaw * 1.35f;
        const float R = 10.f + 4*Face.Stretch - 5.5f*Face.Funnel + 2.f*Face.Smile;
        const float Edge = Y - Face.Smile*4.3f + Face.Concern*3.65f;
        const float Open = Face.Jaw * 9.f;
        Oval(X,Y+2+Open*.72f,6.2f,2.15f,0xd36d66);
        Fill(0x893b47,{{X-R,Edge},{X-3,Y-2},{X,Y-1.3f},{X+3,Y-2},{X+R,Edge},
                       {X+4,Y+2+Open*.52f},{X-4,Y+2+Open*.52f}});
        Fill(0x471f34,{{X,Y+.12f},{X-R,Edge},{X-4,Y-.6f},{X+4,Y-.6f},{X+R,Edge},
                       {X+R*.58f,Y+1+Open*.72f},{X,Y+1+Open},{X-R*.58f,Y+1+Open*.72f},{X-R,Edge}});
        if (Open>.89f)
            Fill(0xffe0c2,{{X-R*.73f,Y-.55f},{X+R*.73f,Y-.55f},
                           {X+R*.49f,Y+Open*.32f},{X-R*.49f,Y+Open*.32f}});
    }

    void Host()
    {
        // The jacket stays planted while the head and headphones move as a unit.
        Fill(0x142737,{{65,158},{73,136},{91,122},{128,110},{167,112},{204,126},{222,144},{227,158}});
        Fill(0x32646a,{{66,158},{72,136},{90,122},{115,113},{110,124},{86,135}});
        Fill(0x95e4d6,{{67,158},{72,136},{90,122},{109,116},{86,128},{75,138}});
        Fill(0x314556,{{227,158},{192,135},{171,127},{173,114},{205,126},{221,140}});
        Fill(0x091b2b,{{109,117},{129,115},{174,114},{187,125},{172,158},{117,158}});
        Fill(0xbd664f,{{122,95},{166,95},{166,123},{151,135},{119,124}});
        Fill(0x853e40,{{122,100},{164,100},{161,115},{133,122},{122,116}});
        Fill(0x223a48,{{119,109},{135,132},{142,158},{116,146},{100,120}});
        Fill(0x436975,{{100,120},{116,108},{135,131},{114,119},{120,134}});
        Fill(0x436975,{{161,136},{178,111},{191,121},{180,123},{166,140}});
        Fill(0x71cbc0,{{119,130},{132,143},{139,158},{136,158}});
        Fill(0xf4ab66,{{180,129},{167,146},{164,158},{167,158}});
        Panel(139,148,4,7,0xffc87e);

        Head = true;
        // Backlight, tousled bob, over-ear monitor band.
        Oval(142,63,54,57,0x121729);
        Oval(143,62,50,53,0x607180);
        Oval(142,63,48,51,0x1a192b);
        Oval(138,69,45,53,0x332036);
        Oval(114,90,19,34,0x301d32);
        Oval(179,80,14,34,0x462637);
        Oval(186,71,14,22,0x0c1825);
        Oval(191,71,10,18,0x6a4a48);
        Oval(190,72,9,16,0x223242);
        Fill(0xffba6b,{{195,55},{200,63},{201,77},{198,81},{198,65}});

        // Warm key, cool left edge. Separate cheek planes follow the jaw.
        const float Chin = 111 + Face.Jaw * 3.9f;
        Fill(0xc27455,{{107,57},{117,34},{144,25},{169,32},{182,50},{179,81},
                       {169,99},{154,Chin},{141,Chin-1},{122,99},{111,82}});
        Fill(0xf2a26e,{{121,57},{140,32},{167,31},{181,50},{178,80},{166,99},
                       {153,Chin-.3f},{140,Chin-2},{125,92}});
        Fill(0xffc581,{{167,32},{181,48},{180,69},{176,56}});
        Fill(0xfeb679,{{161,82},{172,75},{177,75},{171,87},{166,91}});
        Fill(0xe88b61,{{126,77},{136,80},{141,86},{131,87}});
        Fill(0xdc8359,{{150,63},{155,78},{157,83},{150,86},{146,84}});
        Fill(0xa05348,{{144,83},{152,84},{156,82},{154,85},{150,86}});
        Fill(0xffca8d,{{152,69},{157,81},{153,80}});
        Oval(119,77,5,11,0xd77b58);
        Oval(117,88,2.7f,3.9f,0xffdb82);
        Eyes(132,67,-1);
        Eyes(165,66,1);
        Mouth();
        Oval(133,85,1.1f,.9f,0x954c46);
        Oval(161,79,.8f,.7f,0x954c46);

        // Side sweep broken into layered locks, with a warm rim from the desk.
        Fill(0x4a2538,{{103,65},{102,43},{116,25},{137,15},{154,16},{165,26},{152,39},{125,54}});
        Fill(0x70404b,{{104,48},{115,28},{137,17},{152,18},{132,24},{113,40}});
        Fill(0x9a5652,{{108,39},{118,26},{139,18},{128,24}});
        Fill(0x341e31,{{112,47},{135,40},{157,27},{153,37},{141,45},{121,52},{118,78},{110,70}});
        Fill(0x52283a,{{154,25},{163,18},{179,30},{187,51},{183,68},{176,51}});
        Fill(0xbc6450,{{163,21},{177,29},{184,44},{172,32}});
        Fill(0x7d4145,{{163,31},{170,47},{181,56},{171,43}});
        Fill(0x542633,{{124,45},{121,57},{122,66},{118,59}});
        Oval(100,72,16,24,0x101a2a);
        Oval(97,72,13,20,0x54888e);
        Oval(99,73,12,18,0x213948);
        Oval(98,73,8,13,0x132439);
        Fill(0x7ce8c0,{{94,76},{96,69},{98,75},{101,66},{100,74},{98,79},{96,74}});
        Panel(94,48,7,8,0xdcb27c,0x8e634d);
        Fill(0x0b192d,{{98,89},{102,89},{102,109},{109,134},{110,150},{106,150},{104,130},{98,109}});
        Head = false;
    }

    void Microphone()
    {
        // Fixed cantilever and broadcast mic in front of the host.
        Fill(0x0d1422,{{232,114},{320,21},{324,26},{324,40},{243,122}});
        Fill(0x6b7f8b,{{228,110},{319,19},{321,22},{230,114}});
        Fill(0x2a414f,{{235,117},{324,29},{324,35},{239,120}});
        Oval(237,114,10,10,0x0b1626);
        Oval(237,114,5.6f,5.6f,0x5b747b);
        Oval(237,114,2.5f,2.5f,0x182236);
        Fill(0x0e1927,{{204,109},{213,107},{222,124},{232,114},{238,118},{223,136},{216,134}});
        Fill(0x1b3540,{{192,89},{237,101},{230,122},{184,108}});
        Fill(0x668691,{{192,89},{237,101},{236,104},{191,93}});
        Fill(0xf4ba73,{{209,93},{213,94},{205,115},{202,114}});
        Oval(192,100,16.5f,14,0x0b1624);
        Oval(191,98,14,11.6f,0x233244);
        Oval(187,97,8.7f,11.5f,0x344655);
        for (int32 I=0; I<4; ++I)
        {
            const float U=182+3.3f*I;
            Fill(0x162636,{{U,92},{U+1.3f,92},{U-1,102},{U-2.3f,102}});
        }
        Panel(226,106,4,2,0x8eedab);
    }
};
} // namespace

void Paint(const FGeometry& Geometry, FSlateWindowElementList& Out, int32 Layer,
           int32 Clip, int32 Frame, bool Playing, bool Reduced, int32 Pose,const TArray<int16>* Reply54)
{
    TConstArrayView<int16> Voice;
    // PhoneAction already checked this immutable take before starting audio.
    // Avoid a bank request entirely for listening, muted or transcript-only use.
    if (Playing && Reply54) Voice=MakeArrayView(*Reply54);
    else if (Playing && IsInGameThread() && Clip >= 91 && Clip <= 94)
    {
        constexpr const TCHAR* Labels[] = {TEXT("Report91"),TEXT("Report92"),TEXT("Report93"),TEXT("Report94")};
        if (const auto* Take = StudioMaster(Labels[Clip - 91])) Voice = MakeArrayView(*Take);
    }
    FStudioIllustration Art(Geometry, Sample(Voice, Clip, Frame, Reduced, Pose));
    Art.Booth();
    Art.Host();
    Art.Microphone();
    FSlateDrawElement::MakeCustomVerts(Out, Layer, FSlateResourceHandle(), Art.Verts, Art.Indices, nullptr, 0, 0);
}
}
