# MHGU Iai LS Guild Style: patch notes

Based on the v1.3 build by 幼刀CDD, which is built on Akumi-xu's World Style Long Sword v1.2. This file lists everything this edition changes.

## Guild Style only (`ML_GU_PURE=1`)
- The plugin is always active for Guild Style Long Swords. There is no separate "World Style" hunting style, no menu row, no save-data hooks and no ZR layout toggle; the stock GU buttons are always used. Other hunting styles are untouched.
- Only three World additions remain: Foresight Slash, Special Sheathe (with Iai Slash and Iai Spirit Slash) and Spirit Thrust into Spirit Helm Breaker.
- GU keeps its own animations, effects, sounds and combo graph. These World changes are off: pose swaps on GU attacks, the Spirit Blade chain, idle/walk/run/roll, crouch, running sheathe, drinking while moving, the World spirit trail, World sounds/voices and turn profiles on GU attacks, spirit-gauge gain scaling and World armor flags on GU attacks.

## Combo and control fixes
- GU's own attack requests are no longer swallowed. The first attack from neutral, Overhead > Thrust > upward slash, spirit slashes, fades and quick step all go straight to GU. Only the R+A, R+B and R+X chords for the three World moves are reserved.
- After Foresight, Special Sheathe, Iai and Helm Breaker, follow-ups hand back to GU actions: X overhead, A thrust, R Spirit Blade I (including Iai to Spirit Blade I and II), and fades. The Spirit Round follow-up needs gauge 20 or more, like GU.
- Normal sheathe (Y), drawing and idle keep GU's own sword placement. The World sword-placement tracks now apply only to the three moves' own clips. This fixes the floating, wobbling sword during the normal sheathe.

## Ground effects
Played from GU's own step, roll, thrust and slash effects. Frames come from each clip's step sounds and hit events.
- Iai Slash (X): run footstep puff on each stride (frames 5 and 24).
- Iai Spirit Slash (R): thrust ground stab and fade-slash splash at frame 9 after take-off, then the Run-In Slash ground whirl at frame 37 during the crouch hold. The Run-In Slash blade trail is not played.
- Foresight: Spirit Blade II's step-back effect on the back-step (frame 20), thrust ground stab on the counter slash (frame 68).
- Spirit Thrust: nothing on the opening back-step. Footstep puffs while running in (frames 47 and 71), thrust ground stab at the end of the lunge (when speed drops after the hit, frame 104 at the latest).
- Helm Breaker touch-down: overhead-slash ground effect plus dodge-roll dust.

How the effects stay consistent:
- The plugin hooks GU's effect spawner and copies requests only from your own hunter's weapon and common effect banks. GU also spawns effects for other characters, and their requests use other handles, so they are ignored.
- A copied request is replayed only while its handle still matches the hunter's current bank (actor +0x3304 weapon, +0x1358 common) and the effect manager is unchanged (cleared on a new area or quest).
- If GU has not played an effect yet, the request is built from scratch with the hunter's handles (group 1) and the constant words seen in every GU request. The first use after loading can look slightly different.
- Effects from other effect IDs are never swapped in.
- Removed after testing: the gauge-based blade trails and a world-space thrust splash, which made the effect invisible.

## Stability and performance
- Nine places that read a clip's length or slot from `w_clip(...)` now end the move cleanly on an unknown id instead of crashing (`w_clip_end` helper, null-safe slot lookup).
- The Helm Breaker / Iai Spirit Slash streak is drawn with 32 segments instead of 56 (about 43% fewer vertices per frame). Hit detection and damage are unchanged. Tested on Khorne's Android GU Recomp port: fps stability during Helm Breaker and Iai Spirit Slash improved dramatically.
- Debug logging is compiled out unless `ML_GU_FX_LOG=1`.

## Packaging and docs
- Renamed to "MHGU Iai LS Guild Style". The zip built by `repack.py` contains the folder `MHGU_Iai_LS_Guild_Style`. Internal file names and hashes are unchanged, so the build still verifies.
- The built zip replaces the original Chinese `说明.txt` (which described the old World Style menu and ZR toggle) with an English `README.txt` for this edition (source: `PLAYER_README.txt`, wired up in `repack.py`). It keeps the credits to Akumi-xu and 幼刀CDD.
- Added the Mulan PSL v2 `LICENSE` and a `NOTICE.md` (copyright holder placeholder `[your name]`, upstream scope notes from Akumi-xu and 幼刀CDD, third-party and CAPCOM asset exclusions) to the source and to the built zip, plus a License section in the README. "Do not sell it" is now advice, matching the license.
- `build.yml`: logging off, cached toolchains and downloads, older runs cancelled on a new push. It produces `MHGU_Iai_LS_Guild_Style_CustomBuild.zip` and uploads it as a direct download (upload-artifact v7, `archive: false`), so the artifact no longer has to be extracted before installing. The plugin `.nro` is a second artifact.
- README rewritten for this edition with credits to Akumi-xu, 幼刀CDD and CAPCOM. ZR and World Style content removed. GITHUB_BUILD_GUIDE.md updated; README.en.md points to README.md.

## Unchanged
Moveset, inputs, damage and combo timing for the three moves are the same as in the source.

## Known limits
- The C code compiles cleanly (host check with and without `ML_GU_FX_LOG`). `test_equivalence.py`, `iai_fx_test.c` and `thrust_fx_test.c` pass. `helm_test.c` fails the same way on the untouched original source when built here, so it proves nothing about this edition. The Rust streak change was not compiled by the reviewer here. In-game testing was done only on Khorne's native Android GU Recomp port; nothing was tested on Windows MHGURecomp.
- If a setup doesn't detect the renamed folder `MHGU_Iai_LS_Guild_Style`, rename it to `MHGU_WORLD_STYLE`.
- The World input windows are read against GU clip frames, so a chord can feel early or late after some GU attacks.

## Hit feedback tuning
- Spirit Thrust (into Helm Breaker) hitstop: 0.30 s to 0.12 s.
- Spirit Thrust hitbox radius x1.4. Helm Breaker downward slash trace radii x1.4.
- Camera shake on each Helm Breaker slam hit (heavier on the last).

## Foresight Slash and Iai counters
- The counter window of Foresight Slash, Iai Slash and Iai Spirit Slash opens as soon as the move is triggered, not when its animation binds.
