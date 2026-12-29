#pragma once

#include "Async/Async.h"
#include "CompanySave.h"
#include "SiteStreaming54.h"
#include "RelayInput54.h"

namespace Vectra
{
    // Exactly one immutable snapshot in flight. Neither worker nor completion
    // owns a world, controller, menu or UObject. Only the game thread publishes
    // a verified commit to the ledger. No callbacks can outlive the session.
    class FCompanyWriter54
    {
    public:
        struct FCommit
        {
            int32 Slot;
            unsigned Revision;
            FCompanySave Record;
        };
        bool Busy() const { return Result.IsValid(); }
        bool Ready() const { return Busy() && Result.IsReady(); }
        template<class TWrite>
        void Submit(FCommit Job, TWrite Write)
        {
            check(IsInGameThread() && !Busy());
            Pending = MakeUnique<FCommit>(MoveTemp(Job));
            Result = Async(EAsyncExecution::ThreadPool,
                [Copy=*Pending, Write=MoveTemp(Write)]() { return Write(Copy.Slot,Copy.Record); });
        }
        void Begin(int32 Slot, unsigned Revision, FCompanySave Record,
                   const FCompanySave& Previous, ESaveStatus Status)
        {
            Submit({Slot, Revision, MoveTemp(Record)},
                [Expected=Previous,Status](int32 Index,const FCompanySave& Copy)
                { return SaveCompany(Index, Copy, &Expected, Status); });
        }
        TUniquePtr<FCommit> Finish()
        {
            check(IsInGameThread() && Busy());
            const bool Ok=Result.Get();
            Result=TFuture<bool>();
            if(!Ok) Pending.Reset();
            return MoveTemp(Pending);
        }
    private:
        TUniquePtr<FCommit> Pending;
        TFuture<bool> Result;
    };
}
