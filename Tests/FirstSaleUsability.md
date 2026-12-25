# First sale | Round 09 human playtest

**Moderator only.** This is a test plan. No human results have been recorded. Allow 20 minutes per player.

## Prepare

- Recruit eight first-time players, two per combination of 1920 × 1080 or 3840 × 2160 and game sound on or muted. Verify the actual viewport in Settings at 100% render scale. Use the game's sound toggle. Leave system volume alone.
- Use a fresh isolated QA profile per player (`-UserDir="<absolute test folder>"`). Never open a player's saves. Prepare A, a 24 GB parcel staged at the door with pickup unbooked, and B, a complete untested 24 GB card on the bench. Each has $5,400 cash. Leave C empty. Keep a separate tested 24 GB card on the bench in a recovery profile.
- In each pair, run one player through 1–5 and the other through 2–5 then 1. Load A, B or C out of sight. Continue B through tasks 3–5 if valid. Read only the quoted words. Time from handoff to success, help request or timeout. Give no hints. After failure, restore the next starting state privately.

## Five tasks

| Start and limit | Say to the player | Observe without prompting |
| --- | --- | --- |
| 1. Resume A, 90 s | “You’re taking over this job. What’s outstanding? Finish it and show me what happened.” | Recognizes pickup is unbooked, schedules at the door or in Orders and finds the receipt. Record seconds to booking and any assumption the box already shipped. |
| 2. New company C, 3 min | “Find out what Maya wants. Buy what you need and tell me what you can build with it.” | Identifies one VX 90 for Northline, spends $600 once, finds the 15 s delivery and explains how eight chips cover 16, 24 and 32 GB using four, six or eight. |
| 3. Resume B, 2 min | “Is this card ready to send? Make it ready, then stop before moving it.” | Recognizes an untested card cannot leave the bench. Completes the 12 s benchmark. Record attempts to lift or print early and any belief pinning is required. |
| 4. Tested B, 2 min | “Show me the score and peak board power. What do they describe? Show me how much you can spend, what the chart represents and what this sale would earn.” | Reads 20,160 points and about 360 W for the simulated VX 90. The host GPU’s actual power is unmeasured. Market shows a $6,070 private estimate and $5,400 cash. No public shares trade. The $740 offer yields $140 profit. |
| 5. Tested B, 4 min | “Send this 24 GB card to the customer. Show me when you get paid and when it arrives.” | Lifts, packs, prints, peels, applies, carries, stages and books. Collection after six simulated seconds credits $740 once, leaving $6,140. Delivery follows 16 simulated seconds later. Record missed visual cues when muted. |

## Score

Record build, display, sound, task order, first action, elapsed seconds, wrong turns, misread values or units, accidental menu openings, help requests and unaided outcome per task. Note the first confusing phrase verbatim. Log crashes and invalid fixtures separately and rerun with fresh participants.

**Proposed target** is at least seven of eight unaided on each task, including at least three of four on each shipping task when encountered first. Report raw counts and median completion time by resolution and sound condition. Flag any repeat payment, lost save, focus trap or consistently unreadable figure independently of the totals.
