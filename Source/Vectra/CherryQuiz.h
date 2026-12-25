#pragma once

// Channel 18. Shared by the wall set, the tabletop set and native model checks.
// A question has no clock or player state. The caller owns the round and score.
namespace Vectra::CherryQuiz
{
    struct FQuestion
    {
        const wchar_t* Category;
        const wchar_t* Prompt;
        const wchar_t* Answers[3];
        int Correct; // zero-based index into Answers
        const wchar_t* Reveal;
    };

    inline constexpr FQuestion Questions[] = {
        {L"Maryland",L"Which county is Elkton in?",
            {L"Harford",L"Cecil",L"Kent"},1,L"Cherry Hill Flats is in Cecil too."},
        {L"Home",L"What fogs a mirror after a shower?",
            {L"Water drops",L"Soap flakes",L"Dust"},0,L"Vapor cools into tiny droplets."},
        {L"Hardware",L"Where can a GPU store textures?",
            {L"Fan hub",L"Heatsink",L"VRAM"},2,L"VRAM is memory on the card."},

        {L"Maryland",L"What's Maryland's capital?",
            {L"Annapolis",L"Baltimore",L"Frederick"},0,L"The State House is in Annapolis."},
        {L"Home",L"What keeps mug rings off a table?",
            {L"Sieve",L"Whisk",L"Coaster"},2,L"A coaster catches drips."},
        {L"Hardware",L"How much memory in two 2 GB chips?",
            {L"4 GB",L"2 GB",L"8 GB"},0,L"Two 2 GB modules make 4 GB total."},

        {L"Maryland",L"Which ocean meets Ocean City, MD?",
            {L"Pacific",L"Indian",L"Atlantic"},2,L"The boardwalk faces the Atlantic."},
        {L"Home",L"What makes bread dough rise?",
            {L"Oil",L"Yeast",L"Salt"},1,L"Yeast gives off gas as it feeds."},
        {L"Hardware",L"What does a watt measure?",
            {L"Speed",L"Power",L"Voltage"},1,L"One watt is one joule per second."},

        {L"Maryland",L"Which crab is a Maryland favorite?",
            {L"Blue crab",L"King crab",L"Snow crab"},0,L"Blue crabs live in Chesapeake Bay."},
        {L"Home",L"Which tool drains cooked pasta?",
            {L"Whisk",L"Colander",L"Rolling pin"},1,L"Its holes let cooking water out."},
        {L"Hardware",L"What goes on the GPU die?",
            {L"Oil",L"Glue",L"Paste"},2,L"Paste fills gaps under the cooler."},

        {L"Maryland",L"Which state is east of Elkton?",
            {L"Ohio",L"Virginia",L"Delaware"},2,L"Dover is the capital of Delaware."},
        {L"Home",L"What makes soda fizz?",
            {L"CO2",L"Oxygen",L"Helium"},0,L"Open the can and CO2 bubbles out."},
        {L"Hardware",L"Which card needs an extra lead?",
            {L"4 GB card",L"8 GB card",L"Both"},1,L"The 4 GB card runs on slot power."},

        {L"Maryland",L"Which bay borders Annapolis?",
            {L"Hudson",L"Chesapeake",L"Monterey"},1,L"The Bay Bridge links both shores."},
        {L"Home",L"What do you tamp for espresso?",
            {L"Milk foam",L"Water",L"Ground beans"},2,L"Tamping packs the coffee grounds."},
        {L"Hardware",L"What does a fan's RPM tell you?",
            {L"Speed",L"Noise",L"Size"},0,L"One full spin is one revolution."},

        {L"Maryland",L"Which team calls Baltimore home?",
            {L"Cubs",L"Red Sox",L"Orioles"},2,L"Their fans wear orange and black."},
        {L"Home",L"Which softens an echo most?",
            {L"Glass pane",L"Thick rug",L"Floor tile"},1,L"Soft fibers absorb some sound."},
        {L"Hardware",L"What does the F in FPS mean?",
            {L"Frequency",L"Frames",L"Files"},1,L"60 FPS means 60 frames a second."},

        {L"Maryland",L"Which color is on Maryland's flag?",
            {L"Red",L"Green",L"Blue"},0,L"It has red, white, black and gold."},
        {L"Home",L"How many teaspoons in a US tbsp?",
            {L"Two",L"Four",L"Three"},2,L"Two tbsp fill six teaspoons."},
        {L"Hardware",L"What adds area to a heatsink?",
            {L"Voltage",L"Noise",L"Fins"},2,L"Air carries heat off the fins."},

        {L"Maryland",L"Maryland's two-letter postal code?",
            {L"MA",L"MD",L"ME"},1,L"Our packages say Elkton, MD."},
        {L"Home",L"Which show looks inside a GPU?",
            {L"Chip Lab",L"Cecil News",L"Replay"},0,L"Chip Lab follows heat to the fins."},
        {L"Hardware",L"A PH1 driver has which tip?",
            {L"Cross",L"Hex",L"Flat"},0,L"The tip fits a cross-shaped slot."},
    };

    inline constexpr int Count=static_cast<int>(sizeof(Questions)/sizeof(Questions[0]));

    constexpr const FQuestion& At(int Index)
    {
        const int Slot=Index%Count;
        return Questions[Slot<0 ? Slot+Count : Slot];
    }

    namespace Detail
    {
        constexpr bool Fits(const wchar_t* Text,int Limit)
        {
            if(!Text || !*Text) return false;
            for(int I=0;Text[I];++I)
                if(I>=Limit || Text[I]<32 || Text[I]>126) return false;
            return true;
        }

        constexpr bool Same(const wchar_t* A,const wchar_t* B)
        {
            while(*A && *A==*B) {++A; ++B;}
            return *A==*B;
        }

        // Every category visits all three answer positions equally often.
        // Keep the short on-set captions legible without wrapping.
        inline bool Valid()
        {
            constexpr const wchar_t* Categories[]={L"Maryland",L"Home",L"Hardware"};
            int Hits[3][3]{};
            for(int I=0;I<Count;++I)
            {
                const auto& Q=Questions[I];
                if(!Fits(Q.Category,8) || !Same(Q.Category,Categories[I%3]) ||
                   !Fits(Q.Prompt,34) || !Fits(Q.Reveal,34) || Q.Correct<0 || Q.Correct>=3)
                    return false;
                for(int A=0;A<3;++A)
                {
                    if(!Fits(Q.Answers[A],12)) return false;
                    for(int B=0;B<A;++B) if(Same(Q.Answers[A],Q.Answers[B])) return false;
                }
                for(int J=0;J<I;++J) if(Same(Q.Prompt,Questions[J].Prompt)) return false;
                ++Hits[I%3][Q.Correct];
            }
            for(const auto& Category:Hits)
                for(int N:Category) if(N*9!=Count) return false;
            return Count>0;
        }
    }

    static_assert(Count==27,"Update the Channel 18 round coverage if the deck changes.");
}
