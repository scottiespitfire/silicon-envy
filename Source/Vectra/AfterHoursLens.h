#pragma once
namespace Vectra::AfterHours
{
    // Retain eight prints for the current company. The player decides which
    // shots to display or export. A shutter never replaces an older photo.
    struct FLens
    {
        static constexpr int Capacity=8;
        int Zoom=2,Focus=3,Light=0,Count=0,Selected=0,Pinned=-1,Framed=-1;
        bool Reviewing=false, Grid=true, RemovePending=false;
        static int Bound(int A,int Low,int High) {return A<Low ? Low : A>High ? High : A;}
        void Adjust(int Z,int F,int E)
        {
            if(Reviewing) return;
            Zoom=Bound(Zoom+Z,0,7);
            Focus=Bound(Focus+F,0,7);
            Light=Bound(Light+E,-4,4);
        }
        float Degrees() const {constexpr int V[]={94,84,72,60,48,36,24,16}; return float(V[Zoom]);}
        float Distance() const {constexpr int V[]={35,70,120,200,350,650,1200,5000}; return float(V[Focus]);}
        bool Add()
        {
            if(Reviewing || Count==Capacity) return false;
            Selected=Count++;
            RemovePending=false;
            return true;
        }
        void Browse(int D)
        {
            if(Reviewing && Count) Selected=(Selected+Count+D)%Count;
            RemovePending=false;
        }
        void Toggle() { Reviewing=!Reviewing; RemovePending=false; }
        bool ToggleFrame()
        {
            if(!Reviewing || Selected<0 || Selected>=Count) return false;
            Framed=Framed==Selected ? -1 : Selected;
            RemovePending=false;
            return true;
        }
        bool Discard()
        {
            if(!Reviewing || Count==0) return false;
            if(!RemovePending) { RemovePending=true; return false; }
            if(Pinned==Selected) Pinned=-1;
            else if(Pinned>Selected) --Pinned;
            if(Framed==Selected) Framed=-1;
            else if(Framed>Selected) --Framed;
            if(--Count==Selected && Selected) --Selected;
            RemovePending=false;
            return true;
        }
        // Save slots use one-based photo indices, with zero for an empty display.
        bool Restore(int PhotoCount,int Fridge,int Wall)
        {
            if(PhotoCount<0 || PhotoCount>Capacity || Fridge<0 || Fridge>PhotoCount ||
                Wall<0 || Wall>PhotoCount) return false;
            Count=PhotoCount;
            Selected=Count ? Count-1 : 0;
            Pinned=Fridge-1;
            Framed=Wall-1;
            Reviewing=RemovePending=false;
            return true;
        }
    };
}
