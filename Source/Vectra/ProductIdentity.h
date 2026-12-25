#pragma once

namespace Vectra
{
    // The names are used on small printed labels. Restrict length and alphabet at the save boundary.
    struct FProductIdentity
    {
        char Company[21]="Harbour Graphics";
        char Models[3][21]={"VX 90","VX 90","VX 90"};
        int Stripe[3]={};
        bool operator==(const FProductIdentity&) const = default;
        static constexpr bool Character(char C)
        {
            return (C>='A' && C<='Z') || (C>='a' && C<='z') || (C>='0' && C<='9') ||
                C==' ' || C=='-' || C=='.' || C=='&';
        }
        static bool Label(const char (&S)[21])
        {
            bool Named=false;
            int I=0;
            for (;I<21 && S[I];++I)
            {
                if (!Character(S[I])) return false;
                if (S[I]!=' ' && S[I]!='.' && S[I]!='-' && S[I]!='&') Named=true;
            }
            if (!Named || I==21 || S[0]==' ' || S[I-1]==' ') return false;
            for (;I<21;++I) if(S[I]) return false;
            return true;
        }
        bool Valid() const
        {
            if(!Label(Company)) return false;
            for(int I=0;I<3;++I)
                if(!Label(Models[I]) || Stripe[I]<0 || Stripe[I]>=6) return false;
            return true;
        }
    };
}
