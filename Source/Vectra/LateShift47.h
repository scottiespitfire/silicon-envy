#pragma once
#include "CompanySimulation.h"

namespace Vectra::LateShift47
{
    // One calendar day later, even if the review arrives near midnight.
    inline double FirstAir(double Approval,double Start,double Scale)
    {
        if(Approval<0.) return -1.;
        return ((std::floor((Approval/Scale+Start)/1440.)+1.)*1440.+1080.-Start)*Scale;
    }

    inline double LiveAge(double Now,double Air,double Scale)
    {
        const double Age=Now-Air;
        if(Air<0. || Age<0. || Age>=360.*Scale) return -1.;
        const double InBreak=std::fmod(Age,120.*Scale);
        return InBreak<9.35 ? InBreak : -1.;
    }

    struct FMessage { const char* Name; const char* Transcript; };
    inline constexpr FMessage Messages[]={
        {"Jules  /  Night Drive","It's Jules on Night Drive. Hear that? That's our new editing rig, running flat out. Thanks to the local builder who gave us our quiet studio back."},
        {"Jules  /  Night Drive","Hey, it's Jules at Night Drive. Hear that fan? Our recording mic does too. Could you build me a quieter card?"},
        {"Jules  /  Night Drive","Jules here. I left the mic open during the export. For the first time I could hear the clock on the wall. Thank you."},
        {"Jules  /  Night Drive","Jules here. The picture looks great, but that fan still comes through the mic. We'll track vocals in the other room."},
        {"Eli","Hey, it's Eli. Friday's game is at eight. Can you make this thing run without a new power supply? I owe you one."},
        {"Eli","You should've seen that last round. No stutter, no crash. We're keeping your seat for Friday."},
        {"Nora","Hi, it's Nora. Eli passed along your number. I'm after something reliable. Could you run the full test before shipping it out?"},
        {"Nora","Nora here. First run went beautifully. I left your details with a friend who needs a card."},
        {"Sam Rivera","Hi, Sam Rivera here. I edit video for the station. Jules says you're the person to call when I run out of video memory."},
        {"Hana Cho","Hey, this is Hana Cho. I heard Jules on the radio. I need something for movie nights. Quiet, and easy on my power bill."},
        {"Sam Rivera","Sam Rivera calling. I just finished my first edit on your card. Four camera angles, and the whole timeline plays smoothly."},
        {"Hana Cho","It's Hana. The kids fell asleep during the movie, and your card never woke them up. You nailed it."},
        {"Sam Rivera","It's Sam. My new edit still stutters in preview. Let's look at our memory setup before the next project."},
        {"Hana Cho","Hana here. I like the picture. The power and noise levels still need some work for my living room, though."},
        {"Nora","It's Nora. I ran a few laps on the simulator, and the card's a bit warm. Can you try a different cooler next time?"},
        {"Eli","It's Eli. We made it through Friday night, but the card didn't quite match the brief. Can we check it before the next game?"}
    };
    inline const FMessage& Message(int Clip)
    {
        return Messages[(Clip>=91 && Clip<=106 ? Clip : 91)-91];
    }

    struct FInbox
    {
        int Items[16]{}, Count=0;
        unsigned Mask=0;
        void Add(int Clip)
        {
            if(Clip<91 || Clip>106) return;
            const unsigned Bit=1u<<(Clip-91);
            if(Mask&Bit) return;
            Mask|=Bit;
            Items[Count++]=Clip;
        }
    };

    // Only link recordings that the company has actually unlocked. For a
    // repeat buyer, inbox order puts the most recent response first.
    inline int Related54(const FInbox& Box,int Clip)
    {
        if(Clip<95 || Clip>106) return 0;
        constexpr int Requests[]={95,95,97,97,99,100,99,100,99,100,97,95};
        const int Request=Requests[Clip-95];
        for(int I=0;I<Box.Count;++I)
        {
            const int Other=Box.Items[I];
            if(Other>=95 && Other<=106 && Other!=Clip && Requests[Other-95]==Request &&
                (Clip==Request || Other==Request)) return Other;
        }
        return 0;
    }

    // Rebuild from signed sales and the current draft. Replaying a message
    // never makes a new offer, grants reputation or alters company history.
    inline FInbox Inbox(const FCompanySimulation& Sim,double Air)
    {
        FInbox Box;
        const bool Aired=Air>=0. && Sim.ElapsedSeconds()>=Air+9.35;
        const int Approved=Sim.ApprovedCount();
        if(Aired) Box.Add(91);
        if(Sim.JulesMissed47()) Box.Add(94);
        else if(Sim.JulesAvailable47()) Box.Add(92);
        for(int Job=Sim.JobIndex();Job>=0;--Job)
        {
            const int Who=Sim.Foundry().Cards[Job].Buyer;
            const bool Done=Job<Approved;
            const bool Met=Done && Sim.PriorityMet(Job);
            if(Who==FEdition::Jules47)
            {
                if(Done) Box.Add(Met ? 93 : 94);
                if(Met)
                {
                    Box.Add(99);
                    if(Aired) Box.Add(100);
                }
                Box.Add(92);
            }
            else if(Who==0 && Sim.JobBoard(Job).MemoryGB==4)
            {
                if(Done) Box.Add(Met ? 96 : 106);
                Box.Add(95);
            }
            else if(Who==0 && Sim.JobBoard(Job).MemoryGB==8)
            {
                if(Done) Box.Add(Met ? 98 : 105);
                Box.Add(97);
            }
            else if(Done && Who==2) Box.Add(Met ? 101 : 103);
            else if(Done && Who==3) Box.Add(Met ? 102 : 104);
        }
        return Box;
    }
}
