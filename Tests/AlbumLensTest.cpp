#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/Vectra/AfterHoursLens.h"
#include <cassert>
#include <cstdio>
#include <limits>

using Vectra::AfterHours::FLens;

static FLens ReviewingAlbum()
{
    FLens Lens;
    Lens.Adjust(2,-1,3);
    Lens.Grid=false;
    assert(Lens.Restore(4,2,3));
    Lens.Toggle();
    assert(!Lens.Discard() && Lens.RemovePending);
    return Lens;
}

static void SameState(const FLens& Lens,const FLens& Prior)
{
    assert(Lens.Count==Prior.Count && Lens.Selected==Prior.Selected &&
        Lens.Pinned==Prior.Pinned && Lens.Framed==Prior.Framed);
    assert(Lens.Reviewing==Prior.Reviewing && Lens.RemovePending==Prior.RemovePending);
    assert(Lens.Zoom==Prior.Zoom && Lens.Focus==Prior.Focus &&
        Lens.Light==Prior.Light && Lens.Grid==Prior.Grid);
}

static void RestoreAllDisplayCombinations()
{
    const FLens Prior=ReviewingAlbum();
    for (int Count=-1;Count<=FLens::Capacity+1;++Count)
    {
        for (int Fridge=-1;Fridge<=FLens::Capacity+1;++Fridge)
        {
            for (int Wall=-1;Wall<=FLens::Capacity+1;++Wall)
            {
                FLens Lens=Prior;
                const bool Valid=Count>=0 && Count<=FLens::Capacity &&
                    Fridge>=0 && Fridge<=Count && Wall>=0 && Wall<=Count;
                assert(Lens.Restore(Count,Fridge,Wall)==Valid);
                if (Valid)
                {
                    assert(Lens.Count==Count && Lens.Selected==(Count ? Count-1 : 0));
                    assert(Lens.Pinned==Fridge-1 && Lens.Framed==Wall-1);
                    assert(!Lens.Reviewing && !Lens.RemovePending);
                    assert(Lens.Zoom==Prior.Zoom && Lens.Focus==Prior.Focus &&
                        Lens.Light==Prior.Light && Lens.Grid==Prior.Grid);
                }
                else SameState(Lens,Prior);
            }
        }
    }
    FLens Lens=Prior;
    assert(!Lens.Restore(std::numeric_limits<int>::max(),0,0));
    assert(!Lens.Restore(0,std::numeric_limits<int>::min(),0));
    assert(!Lens.Restore(FLens::Capacity,0,std::numeric_limits<int>::max()));
    SameState(Lens,Prior);
}

static void FrameOnlyFromAValidReviewSelection()
{
    FLens Lens;
    assert(!Lens.ToggleFrame() && Lens.Framed==-1);
    Lens.Toggle();
    assert(!Lens.ToggleFrame() && Lens.Framed==-1);
    Lens.Toggle();
    assert(Lens.Add() && !Lens.ToggleFrame() && Lens.Framed==-1);
    for (int I=1;I<FLens::Capacity;++I) assert(Lens.Add() && Lens.Selected==I);
    assert(!Lens.Add());
    Lens.Pinned=1;
    Lens.Toggle();

    assert(!Lens.Discard() && Lens.RemovePending);
    assert(Lens.ToggleFrame() && Lens.Framed==FLens::Capacity-1 && !Lens.RemovePending);
    assert(!Lens.Discard() && Lens.RemovePending);
    assert(Lens.ToggleFrame() && Lens.Framed==-1 && !Lens.RemovePending);
    Lens.Browse(1);
    assert(Lens.Selected==0 && Lens.ToggleFrame() && Lens.Framed==0);
    Lens.Browse(1);
    assert(Lens.Selected==1 && Lens.ToggleFrame() && Lens.Framed==1 && Lens.Pinned==1);

    Lens.Selected=-1;
    assert(!Lens.ToggleFrame() && Lens.Framed==1);
    Lens.Selected=Lens.Count;
    assert(!Lens.ToggleFrame() && Lens.Framed==1);
}

static int RemainingDisplayIndex(int SavedIndex,int RemovedIndex)
{
    if (SavedIndex==0 || SavedIndex==RemovedIndex+1) return -1;
    if (SavedIndex>RemovedIndex+1) return SavedIndex-2;
    return SavedIndex-1;
}

static void DeleteEveryPositionWithEitherDisplay()
{
    for (int Count=1;Count<=FLens::Capacity;++Count)
    {
        for (int Fridge=0;Fridge<=Count;++Fridge)
        {
            for (int Wall=0;Wall<=Count;++Wall)
            {
                for (int Removed=0;Removed<Count;++Removed)
                {
                    FLens Lens;
                    assert(Lens.Restore(Count,Fridge,Wall));
                    const FLens BeforeReview=Lens;
                    assert(!Lens.Discard());
                    SameState(Lens,BeforeReview);
                    Lens.Toggle();
                    Lens.Browse(Removed+1);
                    assert(Lens.Selected==Removed);
                    assert(!Lens.Discard() && Lens.RemovePending);
                    assert(Lens.Count==Count && Lens.Selected==Removed &&
                        Lens.Pinned==Fridge-1 && Lens.Framed==Wall-1);
                    assert(Lens.Discard() && !Lens.RemovePending && Lens.Reviewing);
                    assert(Lens.Count==Count-1);
                    assert(Lens.Selected==(Removed && Removed==Count-1 ? Removed-1 : Removed));
                    assert(Lens.Pinned==RemainingDisplayIndex(Fridge,Removed));
                    assert(Lens.Framed==RemainingDisplayIndex(Wall,Removed));
                    if (!Lens.Count)
                        assert(!Lens.Discard() && !Lens.ToggleFrame() && !Lens.RemovePending);
                }
            }
        }
    }
}

int main()
{
    RestoreAllDisplayCombinations();
    FrameOnlyFromAValidReviewSelection();
    DeleteEveryPositionWithEitherDisplay();
    std::puts("PASS album restore validation, bounded capture, independent fridge and wall displays, and deletion");
}
