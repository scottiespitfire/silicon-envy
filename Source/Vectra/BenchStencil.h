#pragma once

// Same footprints as FHardware::SocketPins and FHardware::Board. Relative to
// each package so the HUD and the real socket deposits share one path.
namespace BenchStencil
{
    template<class F>
    void Sites(int32 Bank,F Visit)
    {
        int32 Index=0;
        if(Bank<0)
        {
            for(int32 Row=-9;Row<=9;++Row)
                for(int32 T=-9;T<=9;++T)
                {
                    const int32 Col=(Row%2) ? -T : T;
                    if(FMath::Abs(Row)<=3 && FMath::Abs(Col)<=3) continue;
                    Visit(Index++,FVector(Row*.274,Col*.274,.166));
                }
        }
        else for(int32 Row=-2;Row<=2;++Row)
            for(int32 T=-3;T<=3;++T)
            {
                const int32 Col=(Row%2) ? -T : T;
                if(Row==0 && FMath::Abs(Col)<2) continue;
                Visit(Index++,FVector(Bank<4 ? Row*.31 : Col*.283,Bank<4 ? Col*.283 : Row*.31,.163));
            }
    }

    // A single immutable batch per group of pads. Lift the solder through the
    // mask during transfer, leave it on the carrier until a package seats.
    template<class F>
    void Present(USceneComponent* Parent,UMaterialInterface* Paint,int32 Chips,int32 Stage,int32 Seated,double Fraction,F Position)
    {
        static const FName Tag(TEXT("BenchSolder"));
        constexpr int32 GpuStrips=5;
        USceneComponent* Groups[GpuStrips+8]{};
        for(USceneComponent* Item:Parent->GetAttachChildren())
        {
            if(!Item->ComponentHasTag(Tag)) continue;
            const int32 Id=Item->ComponentTags.Num()>1 ? int32(Item->ComponentTags[1].GetNumber())-1 : -1;
            if(Id>=0 && Id<int32(UE_ARRAY_COUNT(Groups))) Groups[Id]=Item;
        }
        for(int32 G=0;G<int32(UE_ARRAY_COUNT(Groups));++G)
        {
            const int32 Bank=G<GpuStrips ? -1 : G-GpuStrips;
            const bool Empty=Bank<0 ? Stage==0 : Stage<=1 && Bank>=Seated && Bank<Chips;
            const double Coverage=FMath::Clamp(Fraction*(Chips+GpuStrips)-G,0.,1.);
            if(!Empty || Coverage<=0.)
            {
                if(Groups[G] && Groups[G]->IsVisible()) Groups[G]->SetVisibility(false);
                continue;
            }
            if(!Groups[G])
            {
                VectraHardware::FHardware Hardware{Paint};
                VectraHardware::FMetalwork Deposits;
                Sites(Bank,[&](int32 Site,FVector Local)
                {
                    if(Bank<0 && Site*GpuStrips/312!=G) return;
                    Deposits.Revolve(Local,{{.066,-.006},{.059,.017},{.043,.029},{0.,.033}},8);
                });
                auto* Batch=Hardware.Finish(Parent,Deposits,{.51f,.555f,.59f},.32f,.67f,false);
                Batch->ComponentTags.Add(Tag);
                Batch->ComponentTags.Add(FName(TEXT("DepositGroup"),G+1));
                Groups[G]=Batch;
            }
            const FVector Base=Bank<0 ? FVector::ZeroVector : Position(Bank);
            const FVector Rest=Base-FVector(0.,0.,(1.-Coverage)*.042);
            if(Groups[G]->GetRelativeLocation()!=Rest) Groups[G]->SetRelativeLocation(Rest);
            if(!Groups[G]->IsVisible()) Groups[G]->SetVisibility(true);
        }
    }
}
