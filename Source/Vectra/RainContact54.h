#pragma once
#include <cmath>
#include <cstdint>

// 48 kHz. The source is still the recorded shower. Only sharp local
// transients excite the surface, with no independent loop or event timer.
namespace Vectra::Rain54
{
    enum class ESurface : std::uint8_t { Sash, Slider, Paving, Roof };

    struct FContact
    {
        float Open=0.f,Body=0.f,Peak=0.f;
        float A=0.f,B=0.f,C=0.f,D=0.f;

        float Filter(float Sample,ESurface Source,float Exposure)
        {
            Open+=.00044f*(Exposure-Open);
            Body+=.19f*(Sample-Body);
            const float Edge=Sample-Body;
            const float Strength=std::abs(Edge);
            const float Hit=Strength>Peak ? (Edge<0.f ? Peak-Strength : Strength-Peak) : 0.f;
            Peak=Strength>Peak ? Strength : Peak*.996f;
            // Stone scatters a short, bright contact. The planting under
            // the north window absorbs the highs and bends under the hit.
            const float Paving=Sample+.27f*Edge;
            if(Source==ESurface::Paving) return Paving;
            const bool Roof=Source==ESurface::Roof;
            // Damped modes, in addition to the garage deck's lower modes.
            // Keep their memories alive across a moving pane so a brief
            // reversal doesn't restart a contact or abruptly cut the tail.
            const float X=Hit+(Roof ? 1.9816f : 1.9751f)*A-(Roof ? .991f : .980f)*B;
            const float Y=Hit+(Roof ? 1.957f : 1.932f)*C-(Roof ? .987f : .972f)*D;
            B=A; A=X; D=C; C=Y;
            if(Roof) return .93f*Sample+.018f*X+.016f*Y;
            const float Pane=.95f*Sample+.013f*X+.014f*Y;
            const float Outside=Source==ESurface::Sash ? Body+.43f*Edge : Paving;
            return Pane+Open*(Outside-Pane);
        }
    };

    // Each shoe has four takes. Alternate the pair of starting positions
    // and vary traversal independently. The previous set ends on the
    // opposite pair, even when the direction changes at a set boundary.
    constexpr std::uint32_t ContactIndex(std::uint32_t Step,std::uint32_t Floor)
    {
        const auto Set=Step/8u,Foot=Step&1u;
        const auto Hash=(Set*2654435761u+Floor*40503u+Foot*134775813u)*2246822519u;
        const auto Start=2u*Set+Floor+Foot;
        const auto Stride=(Hash>>31u) ? 3u : 1u;
        return 2u*((Start+Stride*((Step/2u)&3u))&3u)+Foot;
    }

    enum class EGround : std::uint8_t { Concrete, Paver, Grass };

    // Fold the squeeze at the heel and a smaller spray as the forefoot
    // lifts into the same stereo contact as the shoe. No independent tails
    // to keep playing through pause, effects mute or a room change.
    inline void WetSole(std::int16_t* Pairs,int Frames,const float* Water,int Length,
                        EGround Floor,std::uint32_t Step,float Wet,float Pan,float Gain,bool Quick)
    {
        if(Wet<=.025f || Frames<=0 || Gain<=0.f) return;
        std::uint32_t Seed=Step*2654435761u+35617u;
        auto Draw=[&](){
            Seed=Seed*1664525u+1013904223u;
            return float(Seed>>8)*(1.f/16777216.f);
        };
        const bool Soft=Floor==EGround::Grass;
        const bool Paver=Floor==EGround::Paver;
        const int Start=420+int(Draw()*670.f);
        const int Lift=(Quick ? 2500 : 3900)+int(Draw()*910.f);
        const int Release=(Soft ? 4060 : Paver ? 2580 : 3090)+int(Draw()*730.f);
        const float Weight=(Soft ? 7150.f : Paver ? 7150.f : 6850.f)*Wet*Gain*(Quick ? 1.17f : 1.f);
        const float Squeeze=.78f+.36f*Draw();
        const int Count=Lift+Release;
        const bool Recorded=Water && Length>Count;
        const int Offset=Recorded ? int(Draw()*(Length-Count)) : 0;
        float Low=0.f,Body=0.f;
        for(int I=0;I<Count && I+Start<Frames;++I)
        {
            const float Drop=Recorded ? Water[Offset+I] : (Draw()-.5f)*.17f;
            Low+=(Soft ? .20f : Paver ? .45f : .62f)*(Drop-Low);
            Body+=.055f*(Low-Body);
            const int Age=I<Lift ? I : I-Lift;
            const float T=float(Age)/(I<Lift ? Lift : Release);
            const float Attack=T<.08f ? T*12.5f : 1.f;
            const float Force=I<Lift ? Squeeze : (1.36f-Squeeze*.74f)*(Quick ? 1.1f : .86f);
            const float Contact=(Low-Body*(Soft ? .34f : .83f))*Weight*Force*Attack*(1.f-T)*(1.f-T);
            // Round off isolated close-mic hits before adding them to the dry shoe.
            const float Splash=Contact/(1.f+std::abs(Contact)/1460.f);
            for(int Side=0;Side<2;++Side)
            {
                auto& Value=Pairs[(I+Start)*2+Side];
                const float X=Value+Splash*(Side ? 1.f+Pan : 1.f-Pan);
                Value=std::int16_t(X>32767.f ? 32767.f : X< -32767.f ? -32767.f : X);
            }
        }
    }
}
