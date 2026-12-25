#pragma once

namespace Vectra
{
    // The machine meters one existing 105 ml tank dose per 90 ml cup.
    // Grind changes resistance. Strength adjusts contact time, not stock.
    struct FCoffeeProfile
    {
        // Stable V21 digits: 0 = centre, 1 = high, 2 = low.
        constexpr unsigned char Code() const { return static_cast<unsigned char>(Digit(Burr)+3*Digit(Body)); }
        constexpr void SetCode(int Value)
        {
            if (Value<0 || Value>8) Value=0;
            Burr=Step(Value%3);
            Body=Step(Value/3);
        }
        constexpr int Grind() const { return Burr; }
        constexpr int Strength() const { return Body; }
        constexpr bool Adjust(int GrindDelta,int StrengthDelta)
        {
            const int Before=Code();
            Burr=Clamp(Burr+Clamp(GrindDelta));
            Body=Clamp(Body+Clamp(StrengthDelta));
            return Before!=Code();
        }
        constexpr double GrindEnd() const { return 1.14+.085*Burr; }
        constexpr double Start() const { return 1.57+.105*Burr+.08*Body; }
        constexpr double Duration() const { return 1.65+.15*Burr+.12*Body; }
        constexpr double Finish() const { return Start()+Duration()+.29; }
        constexpr double Concentration() const { return 1.+.18*Burr+.46*Body; }
        // Stay inside the original audio cleanup intervals, including tails.
        constexpr float GrinderPitch() const { return Burr==0 ? 1.f : Burr<0 ? 1.08f : .95f; }
        constexpr float PumpPitch() const
        {
            const double Rate=1.65/Duration();
            return static_cast<float>(Rate<.97 ? .97 : Rate>1.13 ? 1.13 : Rate);
        }

    private:
        int Burr=0,Body=0;
        static constexpr int Clamp(int N) { return N< -1 ? -1 : N>1 ? 1 : N; }
        static constexpr int Step(int N) { return N==2 ? -1 : N; }
        static constexpr int Digit(int N) { return N<0 ? 2 : N; }
    };
}
