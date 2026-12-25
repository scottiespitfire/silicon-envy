# Apartment Audio | 0.19.0 | 22 December 2026

Use the normal desktop shortcut. The current development module is built with UE 5.9.0. The original 0.18.0 backup is unchanged. Start with Settings > Audio, then turn away from the desk fan, listen at the window in rain, fill the tank, make coffee, boil the pot and assemble a card. Play at a comfortable level. The audio menu has Effects, Environment and Interface sliders, M for master mute and Space for a deliberate sample. Music remains under Preferences.

## Scott’s choices

In the 0.19.0 build, a fresh process starts with ElevenLabs EL7, trimmed to 0.495 through 2.245 seconds. Two alternates reduce repetition. Scott subsequently chose RamB0 (A) for future tuning in [Round 24](PlaytestBrief.md). All nine preferences remain provisional. A candidate can win on headphones and lose on a small speaker. Preserve the precise identifier and in-game timing of each choice. The private Silicon-Envy-Sound-Review.html has 18 scenes with 40 levelled clips. Pick, reveal and copy choices. It neither uploads votes nor edits saves. The 4-pad audition uses isolated generated taps at the production cadence. Private MGW recordings stay in game.

The PC pack includes three ThermalPaste_Take and four ThermalPasteBox_OpenClose variations. There is no named thermal pad landing. Use MGW for handling. The new separate contacts land with the animation. A pad makes a soft sound as a gameplay cue, at a deliberately low level. Check the powered harness and paste on hardware before declaring perfect sync.

## What changed

| Lead | Result | Remaining check |
| --- | --- | --- |
| Sound and Narrative | Recorded kitchen water, coffee, simmer, contact, multiple sips and meals. Outdoor court gains a second bounce layer, palm and net. | Listen through a long cook. Review close breath, drinks and plate sounds for fatigue. |
| Engineering | Continuous room, rain and wind move through openings. Spatial desk fan, RPM-linked computer airflow and camera-relative radio with retained stereo spread. Title music rises 3 dB over 0.18 and eases back over 0.83 s. | Profile active mixer cost over a long session. Keep true positional sources for future shared stations. |
| Player Experience | Three independent mix controls, preview, keyboard and drag input, persistence and mute checks. | Hardware speakers and controller. |
| Game Design | 42 generic interface events differentiated. Checkout fires one receipt. Mail, research, production and payout have separate cues. | Evaluate repeated notifications over a full second order. |
| Art | 752 reshaped lower leaves and 258 short shoots, preserving wind timing. Static estimate of at least 4,468 fewer triangles. | Verify moving fur, feather alignment, hair shimmer, skin deformation, leaf backlight, grass rooting and hand to water timing. No new skin, fur, hair or feather assets in this round. |
| QA | Verified private pak round trip and added acoustic and radio waveform gates. | Complete mounted game test and live device listening. |

All six acknowledged the same Round 23 handoff. The director integrated the recordings, gain persistence, editor and game bank reads, plant watering, breaths, physical door and furniture sounds, footstep levels, pad contacts and release records. Some close actions such as the hand-held tool, footsteps and bench contacts still use authored stereo or centered playback. One-shot timing and fades depend on the mixer. Preserve original fallback sounds until package testing succeeds.

## Production record

[AudioAssets.csv](AudioAssets.csv) is the source and editing register. [AudioAuditions.csv](AudioAuditions.csv) covers 56 generated ElevenLabs choices and three Stable Audio 3 previews. Scott authorizes the available plan balance for production. The Starter page showed 40,000 credits before generation. Fourteen SFX requests returned four choices apiece. The per-generation price records total approximately 466.67 credits. The earlier estimate was 1,400. No top-up or plan change. Retain the allowance for genuinely distinct needs, under the current plan. The billing dashboard is authoritative for settlement.

Rooms.pcm holds 46 mono 48 kHz PCM16 edits from 42 sources, 9,814,916 bytes. Of these edits, 26 use Joseph SARDIN recordings, one uses paulmerlo’s CC0 coffee beans and 19 use paid ElevenLabs output. See [credits](../Content/WorkshopAudio/Credits.txt), [BigSoundBank](https://bigsoundbank.com/licenses.html), [Freesound](https://freesound.org/people/paulmerlo/sounds/539273/) and [ElevenLabs game sounds](https://elevenlabs.io/sound-effects/game). Stable Audio 3 seeds 231901, 231902 and 231903 remain private previews pending commercial registration. Public builds must not include the audition HTML, source cache, receipts or generation download links. The active game requires no cloud requests.

Keep Saved/Audio23 and Saved/AudioSource private on the workstation. The compiled Rooms bank is in Content. Tools/PrepareRoomAudio.py --check needs NumPy, FFmpeg, the local WAV edit cache, raw source files, source pages and private ElevenLabs23.json. The check validates source hashes, register metadata and the compiled bank. Use a separate check for the private MGW bank. Its 109 pairs yield 39 edited takes. See [Hardware staging](HardwareStaging.md). A regenerated bank changes the audio digest in [ArtInventory.csv](ArtInventory.csv). Refresh with Tools/Materials/AuditArt.py after reviewing the change.

## Measurements and limitations

Unreal 5.9.0 Development Editor, local offscreen DX12, RTX 5080 driver 621.47. Offline stereo 48 kHz PCM exports passed audio with and without MGW, kitchen, garden, fan, acoustics and radio. The radio test uses identical passages through the same receiver. The 4K and 1080p graphics checks include pointer, keyboard, mute and fresh-process restoration with isolated configuration. 1080p save write/read passed. The independent C++ model suite passed. The rainy 3840 by 2160 Quality route with audio passed. The development render benchmark at 100% native with audio disabled recorded 2,906 frames, 60.0 FPS average and 46.2 FPS 1% low (slowest 30 frames). GPU median 16.25 ms. Goal 100 FPS remains open. Capture in Saved/Performance/Run-abee018p. No frame generation.

| Mixer observation | Result |
| --- | --- |
| Desk fan | Left 14.2 dB and right 14.7 dB stronger on the expected side |
| Rain | Closed −59.3, open −51.1, reclosed −59.8 dBFS. First trial was too quiet through glass. Revised transmission passed the original threshold. |
| Benchmark fan | Idle −62.9, load −48.7, farther −57.9 and stopped below −100 dBFS |
| Radio | Stereo title, 10.2 and 9.8 dB of steering. Wall reduced the center reference by 10 dB. Closed patio 14.3 dB below open. |
| Four pads | 48 ms intervals, common offset −8 ms in offline capture. Real device latency is unmeasured. |
| Kitchen | Three distinct vessel sources and audible continuous simmer during the five-second refill check |

## Local Codex handoff

Run only on the licensed development machine. Keep settings, access controls, user saves and the engine installation intact. The editor target and private UnrealPak proof pass. The Development Game build failed before compiling in the installed engine when UnrealBuildTool attempted to create Engine/Intermediate/Build/Win64/x64/UnrealGame/Development/RHI/Gen. See Saved/BuildUser/UBT-Game23.log. The project workspace permits writing project intermediates. The installed engine's shared RHI step needs a writable generated-file location. Engineering checked the installed rules and found no project-only redirect. Investigate a normal permitted build environment. Do not relax ACLs. Success requires the game receipt to list the verified bank as UFS, full staged audit, actual mounted-game playback with audio and a headphone check. No shipping certification claimed.
