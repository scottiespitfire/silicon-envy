# Where changes belong

Start with [the queue](StudioQueue.md) and [contributor setup](../REPOSITORY.md). File names below are relative to Source/Vectra unless noted. The launcher points to the live development workspace. The active version comes from Config/DefaultGame.ini.

| Player action | Start here | Check together |
| --- | --- | --- |
| Move in, choose a path | TitleView.inl, FirstOrderScreen.cpp | Both arrival routes and a fresh company |
| Pick a job, order, unpack | MailView.inl, StoreView.inl, CompanySimulation.h, WorkshopDelivery.h | Cash, delivery, equipment and order identity |
| Fit parts and apply paste | LabView.inl, BenchMotion.inl, BenchFeel39.h, BenchContact39.inl, FirstOrderScreen.cpp | Pointer projection, tool pose, zoom, release, rotated bench |
| Power, diagnose, retest | TestMonitor.inl, TestHistory.inl, Instruments39.inl, ProbeDisplay39.inl, RelayDiagnostics39.h, GpuTuning.h | Cables, serial, fault, tune and pin validity |
| Select a buyer and quote | FoundryView.inl, BuyerEconomy39.inl, Foundry.h | Signed terms, assembly marks, resale, referrals and repeat limits |
| See a customer build | MailView.inl, Album39.inl, CustomerPrint39.inl, IdentityResources.cpp, AfterHoursPhoto.h | Approved card, edition stripe, cooling, wall mount and research |
| Ship and receive payment | WorkshopShipping.h, CompanySimulation.h | One payment, one referral, restart |
| Save and reload | CompanySession.cpp, CompanySave.h, CompanySave.cpp, CompanySaveCheck.cpp | Capture, validation, accounting, legacy handling |
| Reproduce an issue | StarterPlayback.cpp, PowerPlayback37.inl, Workflow38.inl, EngineeringPlayback39.inl | Tools/Vectra.py launches isolated Unreal profiles. Tools/Workflow.py checks the resulting evidence. |

The director integrates shared entry points, saves, release version and build. Assign one writer per path, including included .inl files. Parallelize disjoint edits and offline checks. For overlapping changes, agree on the interface first and have a single writer apply the shared hook. Close edits before compile. Recompile any translation unit whose include changed during the build. Run one Unreal or GPU workload at a time.

For changes spanning systems, record expected player action and outcome before coding. Include a negative case, such as a released syringe that still deposits paste. Ask an independent reviewer to try to invalidate the evidence. Escalate a persistent failure with the smallest reproduction and the last good revision after three unsuccessful attempts.
