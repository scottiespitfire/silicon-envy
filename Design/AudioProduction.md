# Silicon Envy | Audio production

**Director's standing brief, 22 December 2026** | Sound and Narrative coordinates production. The six department leads acknowledged Round 19 and reviewed their responsibilities. This is the operating plan for Founders and later builds. The [asset register](AudioAssets.csv) tracks each source, rights evidence, credit, transformation and intended use. Update it when acquiring or changing a sound. The content folder's [recording credits](../Content/WorkshopAudio/Credits.txt) are the source-by-source annex for the older banks.

## Round 31B | Kitchen listening trial

The playtest uses the B variation from the [listening review](AudioFollowThrough.md) for both the apple and the can. Do not layer the alternate C patch over this source. Compare C separately if B still sounds hollow or masked. The apple combines short bag and cloth contacts with a series of fractures. The can uses the faucet with a filtered vessel layer and a short water impact. Juice combines a sip and pour with three neck resonances. Taking a tin uses cloth and a dish with a damped rim, avoiding the noisy tin sample. Serving adds a lower bean layer at the bowl. The source mappings in [AudioAssets.csv](AudioAssets.csv) remain subject to the original credit and distribution terms. The material was already in the private banks. No generation credits were required. Keep the prior approved picks intact. New cues still need Scott's level and recognition check at 50 percent.

## Round 23 | Active mix

Read [Apartment Audio 0.19.0](ApartmentAudio.md) before relying on the historic mix notes below. The main bank now includes edited recordings and generated effects. The in-game radio follows the camera and door, the title gain is 3 dB above the Round 21 value, and three mix sliders are live. Use [the source register](AudioAssets.csv), [audition ledger](AudioAuditions.csv) and [staging gate](HardwareStaging.md). Keep the private comparison outside the public game.

## Round 21 | Listening pass (historical)

The intro uses a fourfold gain target on its own music path, about +12 dB, with the user's music slider and mute respected. Gameplay radio gain stays separate. The procedural kitchen and breath layers are registered in AudioAssets.csv. Keep the working step surfaces. Check water, hopper fill, simmer through the waiting phase, eating and breath transitions on headphones and speakers. Automated bounces verify signal, polarity of the mute control and mix headroom. They cannot establish perceived realism or safe listening levels at any particular hardware volume. No subscription credits were used for this pass.

## Our sound

A player with the monitor turned away should hear whether a connector seated, a benchmark is still running, or a buyer paid. Keep the apartment quiet enough to hear the difference. Use material, mass and distance for physical actions. Reserve a short two-note answer for messages and a resolved cadence for earned money. Every consequential sound also needs a visible state. A quote, an order in production and a paid invoice should sound distinct.

## Six lead review

| Lead | Keep | Decision and next check |
| --- | --- | --- |
| Sound and Narrative | Existing CC0 fallback, three local radio scores and short mute-safe cues | Audition the purchased recordings in context. Start with three takes per action. Compare the six radio sketches below before authoring tracks. |
| Unreal Engineering | Existing mixer, offline test routes and graphics independence | Match fan pitch and gain to live benchmark RPM. Anchor the voice at the card. Reuse the bench socket when modular movement goes live. Measure the cost with audio enabled. |
| Game Design and Economy | Separate booking and payout cues | Notify once when production finishes. Require collection to pay. Keep frequent repeats quiet. Reserve stronger music for a first sale, research or launch. |
| Art Direction | Motion and sound at the moment of contact | Connect the harness at 240 ms, immediately with reduced motion. Watch the power connection at 380 ms. Check printer rollers against label travel and fan rotations against RPM. |
| Player Experience | Master mute, radio volume and visible progress | Add effects, ambience and notification sliders, preview with one example each and offer reduced repetition. Keep captions or visual indicators for events behind the player. |
| Quality Assurance | Separate profiles, deterministic mixer exports and old sound fallback | Check first and repeated contact latency, retunes, muted completion, paused or resumed tests, missing bank, long sessions and simultaneous room/bench sources. |

## Resources and limits

- **MGW Sound Design, PC Building SFX.** Purchased by Scott. [Publisher listing](https://mgw-sound-design.itch.io/pc-building-sfx). The separate MGW License Agreement PDF was read, copied privately and verified by SHA-256. Game incorporation and editing are permitted, credit is optional and isolated redistribution is prohibited, including edits. Keep the licensed ZIP in Downloads, license evidence under Saved/AudioSource and purchase evidence private. Never put source WAVs, an exposed PCM pack or an isolated demo of these effects into an export. Use integrated cooked game assets for release.
- **Stable Audio 3** runs locally on CPU. From VectraReal, run `python -I -B Tools/StableAudio.py check`. Use `sfx` for Small SFX, `draft` for Small Music and `music` for Medium HQ, with `--prompt`, `--seconds` and a distinct `--seed`. The 48 kHz stereo WAV and take.json under Saved/StableAudio preserve the prompt, model, revision and seed. Preview only. Confirm [registration](https://stability.ai/community-license) and applicable [model terms](https://huggingface.co/stabilityai/stable-audio-3-optimized/blob/main/LICENSE.md) before any commercial use. Store the confirmation privately. No proof of registration is on file for this review.
- **ElevenLabs Starter.** Scott authorizes using the available plan credits for this game. Read the current allowance before generating. Sound checks remaining balance, the asset register and existing takes first. Record date, feature, prompt ID, actual cost and output ID in the register for every paid generation. Pilot a short take before committing more. Coordinate rerolls with the director to avoid duplicate takes. Any additional spending or plan change requires Scott's explicit approval. Prioritize missing professional SFX, stereo ambience, notifications, approved voices, dialogue and music experiments. Verify plan rights for each intended use. No credits consumed in Round 19.
- **Other candidates.** [Sonniss GDC](https://sonniss.com/gameaudiogdc/) for natural beds and transients, [Voltz Supreme](https://voltzsupreme.itch.io/analog-ambience) for electronic beds and [Freesound](https://freesound.org/) with CC0 preferred for real surfaces and appliances. Capture creator, exact source URL, file hash, license version and proof, credits and edits before import. No implied clearance from a listing. Never upload purchased stems or private files to generation services.

## Hardware workflow

109 recordings have two source resolutions each. The audition bank uses 39 unique trimmed mono 48 kHz edits across GPU package, memory, heatsink, fan, harness, cooler removal, fan removal, pads, paste, driver, carton, tray and packing. Several are foley substitutes. Recheck the impression of weight in the game, particularly paste versus pad placement. Use the unselected 70 only when they match a real action.

1. Keep the 96 kHz / 24-bit originals and 44.1 kHz / 16-bit alternates under Saved/AudioSource/MGW, excluded from source control. Restore from the purchased ZIP with `python -B Tools/PrepareHardwareAudio.py --zip "$HOME\Downloads\PC Building SFX.zip"` if needed, using Python with NumPy.
2. Run `python -B Tools/PrepareHardwareAudio.py --check` from VectraReal. This verifies 218 source hashes and rebuilds the bank for a byte comparison. Omitting --check rebuilds the local Hardware.pcm. Do not reinitialize the register.
3. The local editor game uses the private bank automatically and cycles three variations per action. The editor supports the explicit fallback switch. The Win64 game target requires the verified UFS bank. See [Hardware staging](HardwareStaging.md). Keep the shipping pipeline separate from the audition workflow.
4. Use the launcher modes `audio`, `garden`, `fan` and `kitchen` to inspect clean mixer recordings. Check no clipping, audible contrast, no stuck loops or re-trigger on resume. Compare disabled and enabled runs on the same outdoor route. Budget the complete frame for 100 FPS at 4K at 10 ms. No performance claim follows from offline mixer tests.

## Music review 01

Private audition in Saved/StableAudio/Auditions/Silicon-Envy-Radio-Audition.mp3. Six 14-second samples, each followed by a one-second gap. Stereo, 48 kHz. Level target of -18 LUFS, high-pass at 30 Hz, 350 ms attack and 1.15 s tail. Radio-Cues.json records offsets, hashes and filters. Original 32-second takes stay separate. The radio still plays the current scores.

| Station | A | B | Listen for |
| --- | --- | --- | --- |
| Slow Current | 0:00 Window Seat / 19051 | 0:15 After Hours / 19054 | Space for footsteps and quiet work versus a stronger syncopated groove |
| Night Drive | 0:30 Overpass / 19052 | 0:45 Circuit Lights / 19055 | Broad chords versus a tighter sequencer that leaves space for tools |
| Cloud Garden | 1:00 Still Morning / 19057 | 1:15 Open Window / 19058 | A defined piano figure versus softer atmospheric layers |

**Proposed direction** - B, B, A. Confirm Scott's picks before replacing any station. The first two atmospheric alternates, seeds 19053 and 19056, leaned too heavily on held tones for the piano slot. This reel is for direction only.

**Production target** - At least 30 unique minutes for each station, then 60-90 minutes each. Plan ten distinct pieces averaging at least three minutes each per station. Count finished, cleared runtime after crossfades. Exclude repeats, stems and alternate masters of the same arrangement. Audition three contrasting full tracks per station first. Validate edits, endings, loudness and speaker translation, then expand. Stream long tracks from cooked assets, prebuffer only the incoming track, and check crossfades, pause, resume, station changes, power-off and mute. Keep a shuffled queue with recent-track exclusion. No runtime synthesis or cloud generation dependency for recorded tracks.

## Next work in order

1. **Bench and walking.** Compare hardware on consecutive chips, four screws and two repeated orders. Record heavier heel, toe, scuff and carpet layers, with separate walk, turn and stop takes. Keep existing contact masks, court bounce, weather and delivery timing as references. Avoid repeating the same contact back to back.
2. **Rooms and daily life.** Use an exterior wind and rain layer filtered by walls, doors and windows, localized leaves, quiet appliance loops, grinder tail, beans, reservoir, kettle and packet tears. Make radio level and room response follow the listener. Test wet patio to kitchen and kitchen to bench in both directions.
3. **Milestones.** Try an optional musical layer for a test ramp, a short research resolution and a launch variation after an actual sale. Reuse motifs at later company stages. Duck behind crucial sounds and suppress repeated stingers. Do not restart a song, wake a powered-off radio or override a player's mute.
4. **Release.** Require approved station direction, provenance, cooked assets, performance with sound enabled, controller and keyboard settings coverage and a long-session fatigue check. One-shot marks in the studio bank are candidates until approved in context.
