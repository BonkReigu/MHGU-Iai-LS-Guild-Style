# MHGU Iai LS Guild Style

A Guild Style–only edition of the *Monster Hunter World: Iceborne* Long Sword mod for Monster Hunter Generations Ultimate. Guild Style keeps its own animations, effects, sounds and combo graph. Only a small set of World moves is added on top, plus extra ground effects and some hit feedback tuning.

> **This is a modified version of someone else's work.** The moveset, animations, plugin and almost everything in this package were created by the original authors listed under [Credits](#credits). This edition only narrows the mod down to Guild Style, adds ground effects and tunes a few hits. Please support the original mod.

## Contents

- [What this edition changes](#what-this-edition-changes)
- [Moves](#moves)
- [Hit feedback](#hit-feedback)
- [Ground effects](#ground-effects)
- [Installation](#installation)
- [Troubleshooting](#troubleshooting)
- [Building from source](#building-from-source)
- [Credits](#credits)
- [License](#license)

## What this edition changes

Compared with the original World Style Long Sword mod, this edition:

- **Is Guild Style only.** There is no separate "World Style" hunting style and no control-layout toggle. The plugin is always active for Guild Style Long Swords, the stock GU button layout is always used, and nothing is written to your save data. Other hunting styles are untouched.
- **Keeps only these World additions:**
  - Foresight Slash
  - Special Sheathe, with its Iai Slash and Iai Spirit Slash follow-ups
  - Spirit Thrust, which launches into Spirit Helm Breaker
- **Leaves everything else as stock GU.** World pose swaps, the Spirit Blade chain, idle, walk, run and roll animations, drinking while moving, and the World spirit trail are all turned off. After the three moves above, the follow-ups return to GU's own actions.
- **Adds extra ground effects** to the three moves (see [Ground effects](#ground-effects)). They use GU's own step, roll, thrust and slash effects, so they look like the stock game and follow the terrain.

## Moves

Buttons use the in-game labels. Press buttons joined by **+** together.

| Move | Input |
| --- | --- |
| Foresight Slash | **R + A** after an attack |
| Special Sheathe | **R + B** after an attack |
| Iai Slash | **X** after Special Sheathe |
| Iai Spirit Slash | **R** after Special Sheathe |
| Spirit Thrust | **R + X** |
| Spirit Helm Breaker | Land Spirit Thrust with a white, yellow or red Spirit Gauge. Once airborne, press **X**, **A** or **R** to start the downward slash animation early, or wait and it starts automatically. |

Everything else uses the normal GU controls and moves.

## Hit feedback

| Move | Changes |
| --- | --- |
| Spirit Thrust | Shorter hitstop (0.12 s, was 0.30 s), hitbox radius 1.4 times larger, screen shake on hit |
| Spirit Helm Breaker | About 1.4 times wider blade trace on the downward slash, screen shake on each slam hit (stronger on the last) |
| Foresight Slash | Counter opens as soon as the move is triggered |
| Iai Slash | Counter opens as soon as the move is triggered |
| Iai Spirit Slash | Counter opens as soon as the move is triggered, screen shake on the slash and its delayed hits |

## Ground effects

The World clips have no ground effects of their own, so this edition plays GU's stock ones at the right moments. Nothing here changes damage, hit timing or sounds.

| Move | Effect |
| --- | --- |
| Iai Slash (X) | GU's normal run footstep puff on each of the two strides |
| Iai Spirit Slash (R) | Thrust ground stab and fade-slash splash a few frames after take-off. Then, as the hunter holds the crouch, the wide ground whirl of GU's Run-In Slash (R after a fade slash). Chaining out early skips the whirl |
| Foresight Slash | Spirit Blade II's step-back ground effect on the back-step, then the thrust ground stab on the counter slash |
| Spirit Thrust | Nothing on the opening back-step. Run-in footstep puffs, then the thrust ground stab at the end of the lunge |
| Spirit Helm Breaker | The overhead-slash ground effect plus the dodge-roll ground dust when you touch down |

How it works, and its limits:

- The plugin copies GU's own effect requests from your hunter, so size, attachment and terrain colour match the stock game. Requests from other characters are ignored.
- If GU has not played a given effect yet in the current area, the plugin reuses a similar saved effect or builds one at your feet. It can look slightly different until GU plays the real one.
- Saved effects are cleared after loading screens and area changes.
- The effect frames come from the clips' step sounds and hit events. If one feels early or late, report the move and effect.

## Installation

1. Close the game and back up your save. Remove any other Long Sword moveset mods from `mods`, **including the original World Style mod**. Do not run two versions together.
2. If an old save still has **World Style** equipped, switch to Guild Style (or any other style) before installing.
3. Put the `MHGU_Iai_LS_Guild_Style` folder into `mods`. The plugin must be at `mods/MHGU_Iai_LS_Guild_Style/romfs/nativeNX/plugins/mhw_ls_rebuild.nro`.
4. Enable the mod and start the game. Equip a Guild Style Long Sword and use the moves above. The package also contains a short English `README.txt` with these steps.

If your setup does not detect the mod, rename the folder to `MHGU_WORLD_STYLE`, the name the original package uses.

**Before uninstalling**, switch to a normal hunting style, save and exit the game, then delete the mod folder.

### Compatibility

This edition is made for Khorne's native Android GU Recomp port and loads with Forge 2.0.0. Back up your save.

## Troubleshooting

- **A ground effect is missing or looks wrong.** Make a debug build (set `ML_GU_FX_LOG` to `'1'` in `.github/workflows/build.yml`), reproduce it, and send the game log lines that start with `ML_REBUILD:`. Debug builds log every effect and run slower, so go back to `'0'` for normal play.
- **The game does not see the mod.** See the folder-name note under Installation.
- **A move feels off after another attack.** The World input windows are still read against GU's clip frames. Report the attack before it and the move that misbehaved.

## Building from source

The source is in [`01_plugins/mhw_ls_rebuild`](01_plugins/mhw_ls_rebuild/). Building needs the matching `MHGU_WORLD_STYLE_v1.3_Recomp.zip` from the original release, because the animation attachment data is recovered from it (`prepare.py`). See [BUILD.txt](BUILD.txt) (Chinese) and [GITHUB_BUILD_GUIDE.md](GITHUB_BUILD_GUIDE.md). The included GitHub workflow builds with `ML_GU_PURE=1` and produces `MHGU_Iai_LS_Guild_Style_CustomBuild.zip` (a direct download from the run's Artifacts list), which contains the `MHGU_Iai_LS_Guild_Style` folder. Keep `ML_GU_FX_LOG` at `0` for normal play, because `1` is a debug build with slower logging. [PATCH_NOTES.md](PATCH_NOTES.md) lists every change in this edition.

## Credits

**This mod is free.** If someone asks you to pay for it, please don't. That is advice, not a license restriction.

- **Akumi-xu**, the original author of the World Style Long Sword moveset for MHGU. This work is based on [*World Style Long Sword v1.2*](https://github.com/Akumi-xu/MHW-Long-Sword-Moveset-for-MHGU/releases/tag/v1.2).
- **幼刀CDD** (with assistance from GPT / Codex), who developed the v1.3 MHGURecomp version, including the plugin source (C and Rust), effects, sounds and animation work. This edition is built directly from that release: [MHGU-WORLD-STYLE-LONG-SWORD](https://github.com/CDD0321/MHGU-WORLD-STYLE-LONG-SWORD/releases). Their [gameplay demo](https://www.bilibili.com/video/BV1mTC2zKE12/) shows the original moveset.
- Everyone who tested the original mod and shared feedback.
- The game and all original assets belong to **CAPCOM**. This is a fan modification with no affiliation to CAPCOM or the original authors.

This edition only adds the Guild Style–only profile (`ML_GU_PURE`), the added ground effects, the hit feedback tuning, earlier counter windows, a few combo and sheathe fixes, and small stability and performance changes. The rest of the code and assets come from the original authors.

## License

The code in this project is under the **Mulan Permissive Software License, Version 2 (Mulan PSL v2)**. Akumi-xu's original code, 幼刀CDD's v1.3 code and this edition's changes are all offered under it. See [LICENSE](LICENSE) and [NOTICE.md](NOTICE.md). Both files are also included in the built mod zip. Anyone redistributing must include the license and keep the copyright, patent, trademark and disclaimer notices. If the English and Chinese texts of the license differ, the Chinese text prevails (section 6). **The license does not cover CAPCOM's game assets.** The source here does not include them, but the built zip contains game-derived data from the original v1.3 package, so see NOTICE.md before redistributing it.

The license covers the authors' own work. The game, its animations, sounds and other assets belong to **CAPCOM**, and nothing here grants rights to them.
