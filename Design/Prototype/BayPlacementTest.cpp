#include "BayPlacement.h"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace Vectra::Bay;

namespace
{
    constexpr FLayout Loaded{Original,101,202,303,404};
    constexpr FLayout Moved{Inset,101,202,303,404};
    constexpr FRect AtOriginal{28.,32.,470.,475.};
    constexpr FRect AtInset{-63.,-60.,351.,352.};
    constexpr FRect Jamb{-164.,-160.,211.,212.};
    constexpr FRect Slider{-28.,-26.,642.,644.};
    constexpr FRect Screen{-115.,-110.,390.,392.};

    bool Marks(const FPlacementPreview& P, FRect R)
    {
        return P.Obstruction && P.Obstruction->MinX==R.MinX && P.Obstruction->MaxX==R.MaxX &&
               P.Obstruction->MinY==R.MinY && P.Obstruction->MaxY==R.MaxY;
    }

    void Rejection(FBayPlacement& Editor, FRect Obstacle, EIssue Issue, std::string_view Reason)
    {
        FRect Room[] = {AtOriginal,Obstacle};
        auto P=Editor.Select(Inset,Room);
        Room[1]=AtOriginal; // The view must not retain references to the room scan.
        assert(!P.CanApply() && P.Issue==Issue && P.Hint().find(Reason)!=std::string_view::npos);
        assert(P.Ghost==Inset && Marks(P,Obstacle) && Marks(Editor.Preview(),Obstacle));
        assert(Editor.Apply(P.Revision)==EIssue::NoPreview);
        assert(Editor.Installed()==Loaded && !Editor.HasUndo());
    }
}

int main()
{
    FBayPlacement Editor;
    assert(Editor.Restore(Loaded));
    assert(!Editor.SelectUndo().CanApply());
    assert(!Editor.Preview().Ghost && !Editor.HasUndo());
    const auto First=Editor.Select(Inset);
    assert(First.CanApply() && First.Hint()=="Move workbench");
    assert(First.Ghost==Inset && Editor.Installed()==Loaded);
    Editor.Cancel();
    assert(Editor.Apply(First.Revision)==EIssue::Stale);
    assert(!Editor.Preview().Ghost && Editor.Installed()==Loaded);

    Rejection(Editor,AtInset,EIssue::Furniture,"footprint");
    Rejection(Editor,Jamb,EIssue::TrayRoute,"tray route");
    Rejection(Editor,Slider,EIssue::Slider,"balcony");
    Rejection(Editor,Screen,EIssue::Operator,"monitor");
    const auto NearMiss=Editor.Select({0.,390.});
    assert(!NearMiss.Ghost && NearMiss.Hint().find("outlet")!=std::string_view::npos);
    const auto Invalid=Editor.Select({std::numeric_limits<double>::quiet_NaN(),460.});
    assert(Invalid.Issue==EIssue::Invalid && !Invalid.Ghost && !Invalid.Obstruction);

    // A single room scan can contain several simultaneous failures. Highlight
    // the cause of the reported issue, not merely the first object in the list.
    const FRect Multiple[]={Jamb,Screen,Slider,AtInset};
    const auto Many=Editor.Select(Inset,Multiple);
    assert(Many.Issue==EIssue::Furniture && Marks(Many,AtInset));
    const auto Ready=Editor.Select(Inset);
    assert(Editor.Apply(Many.Revision)==EIssue::Stale && Editor.Preview().CanApply());
    assert(Editor.Apply(Ready.Revision,{&Jamb,1})==EIssue::TrayRoute);
    assert(!Editor.Preview().CanApply() && Marks(Editor.Preview(),Jamb));
    assert(Editor.Installed()==Loaded && !Editor.HasUndo());

    const auto Move=Editor.Select(Inset);
    assert(Editor.Apply(Move.Revision)==EIssue::Clear);
    assert(Editor.Apply(Move.Revision)==EIssue::Stale);
    assert(Editor.Installed()==Moved && Editor.HasUndo());
    assert(Editor.Installed().Emitter(Jig)==Loaded.Emitter(Jig));
    const auto Same=Editor.Select(Inset);
    assert(Same.Intent==EIntent::Current && !Same.CanApply() && !Same.Ghost);
    assert(Editor.Apply(Same.Revision)==EIssue::NoPreview && Editor.HasUndo());

    // A new object can occupy the previous location while the bay is inset.
    // Undo must revalidate that footprint at preview and at confirmation.
    assert(Check(Inset,{&AtOriginal,1})==EIssue::Clear);
    const auto Blocked=Editor.SelectUndo({&AtOriginal,1});
    assert(Blocked.Ghost==Original && !Blocked.CanApply() && Marks(Blocked,AtOriginal));
    Editor.Cancel();
    assert(Editor.HasUndo() && Editor.Installed()==Moved);
    const auto Undo=Editor.SelectUndo();
    assert(Undo.CanApply() && Undo.Hint()=="Undo move");
    assert(Editor.Apply(Undo.Revision,{&AtOriginal,1})==EIssue::Furniture);
    assert(Editor.HasUndo() && Editor.Installed()==Moved);
    assert(Editor.Preview().Intent==EIntent::Undo && Marks(Editor.Preview(),AtOriginal));
    assert(Editor.Apply(Undo.Revision)==EIssue::Stale);
    assert(Editor.Apply(Editor.SelectUndo().Revision)==EIssue::Clear);
    assert(!Editor.HasUndo() && Editor.Installed()==Loaded);

    // A second ordinary move replaces the one-level history. Undo never
    // toggles indefinitely or crosses a successful company restore.
    assert(Editor.Apply(Editor.Select(Inset).Revision)==EIssue::Clear);
    assert(Editor.Apply(Editor.Select(Original).Revision)==EIssue::Clear);
    assert(Editor.SelectUndo().Ghost==Inset);
    const auto BeforeRestore=Editor.Preview().Revision;
    assert(!Editor.Restore({Original,0}) && Editor.HasUndo());
    assert(Editor.Preview().Revision==BeforeRestore && Editor.Preview().CanApply());
    assert(Editor.Apply(BeforeRestore)==EIssue::Clear && !Editor.HasUndo());
    assert(Editor.Installed()==Moved);
    assert(Editor.Apply(Editor.Select(Original).Revision)==EIssue::Clear);
    const auto PriorCompany=Editor.SelectUndo();
    const FLayout Other{Inset,505,606,707,808};
    assert(Editor.Restore(Other) && !Editor.HasUndo() && !Editor.Preview().Ghost);
    assert(Editor.Apply(PriorCompany.Revision)==EIssue::Stale && Editor.Installed()==Other);
    assert(!Editor.SelectUndo().CanApply());
    std::puts("BayPlacement PASS: preview, 4 obstruction types, revalidation, one-step undo, company reset");
}
