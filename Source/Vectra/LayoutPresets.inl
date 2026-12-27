#pragma once

namespace Vectra
{
    namespace LayoutDetail
    {
        inline constexpr std::uint32_t Switches=31u;

        inline bool ValidSlot(const FLayoutPreset& P)
        {
            if(!P.Used) return P==FLayoutPreset{};
            const FWorkshopEquipment Gear{P.Required};
            if(!Gear.Valid() || P.Bay>1 || P.HasBayPose>1 || P.Positioned>1) return false;
            // Mirror the apartment finish and rail encodings. Switches are live.
            const auto RugStep=(P.Bits>>20)&7u;
            if((P.Bits&Switches) || (P.Bits&(1u<<29)) || RugStep==7u || (P.Layout&3)==3 ||
                (P.Layout&12)==12 || ((P.Layout&16) && RugStep==2u)) return false;
            for(int I : {5,7,9,12,14,16,18})
                if(((P.Bits>>I)&3u)==3u) return false;

            const auto Pose=[](double X,double Y,double Yaw,double Limit=180.)
            {
                return std::isfinite(X) && std::isfinite(Y) && std::isfinite(Yaw) &&
                    std::abs(Yaw)<=Limit;
            };
            if(!Pose(P.BayX,P.BayY,P.BayAngle) || !Pose(P.RugX,P.RugY,P.RugYaw,360.)) return false;
            if((P.Bay && P.HasBayPose) || (!Gear.Has(EquipBench) && (P.Bay || P.HasBayPose))) return false;
            if(!P.HasBayPose && (P.BayX!=0. || P.BayY!=460. || P.BayAngle!=0.)) return false;
            if(!P.Positioned && (P.RugX!=-80. || P.RugY!=0. || P.RugYaw!=0.)) return false;

            const auto& S=P.Seats;
            if(!Pose(S.X,S.Y,S.Yaw) || !Pose(S.ChairX,S.ChairY,S.ChairYaw) ||
                !Pose(S.ConsoleX,S.ConsoleY,S.ConsoleYaw) || !Pose(S.DeskX,S.DeskY,S.DeskYaw)) return false;
            if(!S.CustomChair && (S.ChairX!=-80.5 || S.ChairY!=-131. || S.ChairYaw!=0.)) return false;
            if(!S.CustomDesk && (S.DeskX!=0. || S.DeskY!=0. || S.DeskYaw!=0.)) return false;
            if(!Gear.Has(EquipPrinter) && (S.PrinterX!=-20. || S.PrinterY!=53.)) return false;
            if(S.PrinterX< -20. || S.PrinterX>30.5 || std::abs(S.PrinterY)>81.) return false;
            for(int I=EquipComputer; I<EquipPrinter; ++I)
                if(!Gear.Has(I) && (S.ToolX[I]!=0. || S.ToolY[I]!=0.)) return false;
            return WorkshopMovement::ValidPots(S) && !WorkshopMovement::WorktopIssue(S);
        }

        template<class Archive> bool Flag(Archive& Ar,bool& Value)
        {
            std::uint8_t Byte=Value ? 1 : 0;
            Ar << Byte;
            if(Ar.IsError() || Byte>1) return false;
            if(Ar.IsLoading()) Value=Byte!=0;
            return true;
        }
    }

    inline bool FLayoutPresets::Valid() const
    {
        for(const auto& Slot : Slots) if(!LayoutDetail::ValidSlot(Slot)) return false;
        return true;
    }

    inline bool FLayoutPresets::Store(int Index,const FLayoutPreset& Draft,int InstalledMask)
    {
        if(Index<0 || Index>=Count || !FWorkshopEquipment{InstalledMask}.Valid()) return false;
        auto Saved=Draft;
        Saved.Used=true;
        Saved.Required=static_cast<std::uint8_t>(InstalledMask & EquipmentAll);
        Saved.Bits&=~LayoutDetail::Switches;
        if(!LayoutDetail::ValidSlot(Saved)) return false;
        Slots[Index]=Saved;
        return true;
    }

    inline bool FLayoutPresets::Recall(int Index,int InstalledMask,FLayoutPreset& InOutCurrent) const
    {
        if(Index<0 || Index>=Count || !FWorkshopEquipment{InstalledMask}.Valid()) return false;
        auto Next=Slots[Index];
        if(!Next.Used || (Next.Required&InstalledMask)!=Next.Required || !LayoutDetail::ValidSlot(Next))
            return false;
        // Keep the local pose of anything installed since this slot was taken.
        const FWorkshopEquipment Remembered{Next.Required};
        if(!Remembered.Has(EquipBench))
        {
            Next.Bay=InOutCurrent.Bay;
            Next.HasBayPose=InOutCurrent.HasBayPose;
            Next.BayX=InOutCurrent.BayX;
            Next.BayY=InOutCurrent.BayY;
            Next.BayAngle=InOutCurrent.BayAngle;
        }
        if(!Remembered.Has(EquipPrinter))
        {
            Next.Seats.PrinterX=InOutCurrent.Seats.PrinterX;
            Next.Seats.PrinterY=InOutCurrent.Seats.PrinterY;
        }
        for(int I=EquipComputer; I<EquipPrinter; ++I)
            if(!Remembered.Has(I))
            {
                Next.Seats.ToolX[I]=InOutCurrent.Seats.ToolX[I];
                Next.Seats.ToolY[I]=InOutCurrent.Seats.ToolY[I];
            }
        Next.Required=static_cast<std::uint8_t>(InstalledMask & EquipmentAll);
        // A newer printer can occupy a saved plant's spot. Reject the entire
        // recall before changing even one field in the live draft.
        if(!LayoutDetail::ValidSlot(Next)) return false;
        Next.Bits|=InOutCurrent.Bits & LayoutDetail::Switches;
        InOutCurrent=Next;
        return true;
    }

    template<class Archive> bool FLayoutPresets::Serialize(Archive& Ar)
    {
        const bool Reading=Ar.IsLoading();
        if(Ar.IsError() || (!Reading && !Valid())) return false;
        auto Staged=Reading ? FLayoutPresets{} : *this;
        for(auto& P : Staged.Slots)
        {
            if(!LayoutDetail::Flag(Ar,P.Used)) return false;
            Ar << P.Bits << P.Layout << P.Bay << P.HasBayPose << P.Positioned << P.Required;
            Ar << P.BayX << P.BayY << P.BayAngle << P.RugX << P.RugY << P.RugYaw;
            auto& S=P.Seats;
            Ar << S.X << S.Y << S.Yaw << S.ChairX << S.ChairY << S.ChairYaw;
            if(!LayoutDetail::Flag(Ar,S.CustomChair)) return false;
            Ar << S.ConsoleX << S.ConsoleY << S.ConsoleYaw;
            if(!LayoutDetail::Flag(Ar,S.CustomDesk)) return false;
            Ar << S.DeskX << S.DeskY << S.DeskYaw << S.PrinterX << S.PrinterY;
            for(int I=EquipComputer; I<EquipPrinter; ++I) Ar << S.ToolX[I] << S.ToolY[I];
            for(int I=0; I<2; ++I)
            {
                if(!LayoutDetail::Flag(Ar,S.OnDesk[I])) return false;
                Ar << S.PotX[I] << S.PotY[I];
            }
            if(Ar.IsError()) return false;
        }
        if(Reading)
        {
            if(!Staged.Valid()) return false;
            *this=Staged;
        }
        return true;
    }
}
