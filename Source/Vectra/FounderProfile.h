#pragma once

#include "ProductIdentity.h"
#include <cstdint>

namespace Vectra
{
    // The business name stays in the company's existing brand record.
    struct FFounderProfile
    {
        char Name[21]="Alex";
        std::uint8_t Skin=2, Hair=1, HairColor=0, Shirt=0;
        std::uint8_t Glasses=0, FacialHair=0, Story=0;
        std::uint8_t Keys=1; // Older companies already have apartment access.

        bool operator==(const FFounderProfile&) const = default;
        bool Valid() const
        {
            return FProductIdentity::Label(Name) && Skin<6 && Hair<6 && HairColor<5 &&
                Shirt<6 && Glasses<3 && FacialHair<3 && Story<3 && Keys<=1;
        }

        float AfterScorch(float Quality) const
        {
            const float Remaining=Quality-(Story==1 ? .05f : .10f);
            return Remaining<.74f ? .74f : Remaining;
        }

        static constexpr int FieldBytes=sizeof(Name)+8;
        template<class Archive> void Fields(Archive& Ar)
        {
            Ar.Serialize(Name,sizeof(Name));
            Ar << Skin << Hair << HairColor << Shirt << Glasses << FacialHair << Story << Keys;
        }
    };
}
