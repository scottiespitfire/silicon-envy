#pragma once

// Original maker marks. Normalized coordinates run right and down on the
// printing surface. The Studio proof and both physical dies share the paths.
namespace Vectra::MakerGlyphs
{
    template<class Pen>
    inline void Logo(int Design,const Pen& Stroke)
    {
        switch(Design)
        {
        case 1: // Two summits, shared valley.
            Stroke(-.46,.33,-.12,-.35,.135);
            Stroke(-.12,-.35,.23,.33,.135);
            Stroke(.085,.05,.25,-.27,.125);
            Stroke(.25,-.27,.5,.33,.125);
            break;
        case 2: // Split diamond around a square die.
            Stroke(-.49,0,-.08,-.41,.13);
            Stroke(-.49,0,-.08,.41,.13);
            Stroke(.49,0,.08,-.41,.13);
            Stroke(.49,0,.08,.41,.13);
            Stroke(-.105,0,.105,0,.21);
            break;
        default: // The original three slashes.
            for(int I=-1;I<=1;++I)
                Stroke(I*.316-.138,.33,I*.316+.138,-.33,.155);
            break;
        }
    }

    // Artwork on the bridge uses an engraved G plus two segmented digits.
    template<class Pen>
    inline void Generation(int Number,const Pen& Stroke)
    {
        Stroke(-.45,-.48,.36,-.48,.14);
        Stroke(-.40,-.48,-.40,.48,.14);
        Stroke(-.45,.48,.36,.48,.14);
        Stroke(.31,.48,.31,0.,.14);
        Stroke(-.06,0.,.36,0.,.14);
        constexpr int Masks[]={63,6,91,79,102,109,125,7,127,111};
        constexpr double Bars[][4]={
            {-.3,-.48,.3,-.48},{.3,-.45,.3,-.04},{.3,.04,.3,.45},{-.3,.48,.3,.48},
            {-.3,.04,-.3,.45},{-.3,-.45,-.3,-.04},{-.3,0,.3,0}};
        for(int I=0;I<2;++I)
        {
            const int Mask=Masks[(I ? Number : Number/10)%10];
            for(int J=0;J<7;++J)
                if(Mask&(1<<J))
                {
                    const auto& B=Bars[J];
                    Stroke(1.+I*.9+B[0],B[1],1.+I*.9+B[2],B[3],.14);
                }
        }
    }
}
