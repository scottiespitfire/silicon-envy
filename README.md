# Silicon Envy: GPU Tycoon

I'm making a first-person tycoon game where you start a graphics card company from your apartment.

Order parts, assemble GPUs by hand, diagnose faults, tune and benchmark cards, and ship them to customers. As your business grows, the plan is to move into a garage, a lab, and eventually your own manufacturing campus.

See the [keyboard and mouse controls](Docs/Controls.md).

## Play on Windows

[Download SiliconEnvy.exe](https://github.com/scottiespitfire/silicon-envy/releases/latest/download/SiliconEnvy.exe) | [Release notes and checksum](https://github.com/scottiespitfire/silicon-envy/releases/latest)

Open the EXE and choose **Play**. The first launch unpacks the game. Keep the EXE and open it again to play or check for a newer Windows build. You can play offline. Updates open on GitHub for you to download.

This unsigned solo playtest is for 64-bit Windows with DirectX 12. You don't need Unreal Editor. Saves live in `%LOCALAPPDATA%\SiliconEnvy\Player`, separate from the game files in `%LOCALAPPDATA%\SiliconEnvy\Builds`.

## What's playable

- Move into and customize your apartment and workshop.
- Build, repair, tune and test graphics cards by hand.
- Use Relay to find faulty memory, adjust the fan curve and compare runs.
- Quote builds for different buyers, see their installations and earn repeat business.
- Unlock your garage and walk to it through the neighborhood.
- Repair, salvage and reuse parts, enter competitions and build customer relationships.
- Cook, play basketball, take photos, listen to radio and TV, and care for plants.

The current source checkpoint is **0.21.55 - Controls, Save Protection and Garage Systems** on Unreal Engine 5.9. [Windows playtest 0.21.55 and patch notes](https://github.com/scottiespitfire/silicon-envy/releases/tag/v0.21.55). Co-op is on hold.

## Development

New contributor? Start with the [Windows setup and first build](REPOSITORY.md). The editor runs from this checkout with fallback sounds for private audio. Use Git LFS to retrieve the art assets.

- [Current milestone and verification](Design/StudioQueue.md)
- [Where to change the game](Design/Architecture.md)
- [How to test a change](Design/Acceptance.md)
- [Game vision](VECTRA-Player-Vision.md)
- [Playtest notes](Design/PlaytestBrief.md)
- [Co-op development](Design/Coop.md)
