#pragma once

namespace Vectra
{
    // The quote and the tool stroke are local gestures. Only the company's
    // accepted replacement changes the hardware or the account.
    struct FBenchService41
    {
        static constexpr double X=1.5, Y=7.46, Z=-1.53;
        static constexpr double Dwell=.85;
        static constexpr bool Contact(double DX,double DY)
        {
            return DX*DX+DY*DY<=1.12*1.12;
        }
        int Board=-1, Price=0;
        unsigned QuotedRevision=0;
        double Seconds=0.;
        bool Keyboard=false, Confirming=false;
        bool Active() const { return Board>=0; }
        bool Holding() const { return Active() && !Confirming; }
        bool Ready() const { return Seconds>=Dwell; }
        bool Matches(int Design,unsigned Revision,int Cost) const
        {
            return Active() && Board==Design && QuotedRevision==Revision && Price==Cost;
        }
        bool Begin(int Design,unsigned Revision,int Cost,bool Key)
        {
            if(Active() || Design<0 || Cost<0) return false;
            Board=Design;
            Price=Cost;
            QuotedRevision=Revision;
            Keyboard=Key;
            return true;
        }
        void Stroke(bool Down,bool Aimed,double Delta)
        {
            if(!Holding()) return;
            if(!Down)
            {
                if(Ready()) Confirming=true;
                else if(Keyboard || Seconds>0.) *this={};
                return;
            }
            if(Ready()) return;
            if(!Aimed) Seconds=0.;
            else if(Delta>0.) Seconds+=Delta>.08 ? .08 : Delta;
            if(Ready()) Seconds=Dwell;
        }
        bool Confirm(int Design,unsigned Revision,int Cost)
        {
            const bool Accepted=Confirming && Matches(Design,Revision,Cost);
            *this={};
            return Accepted;
        }
    };
}
