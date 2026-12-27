# Omarchy Mascot Arena — Tactical Movement, Defense & Clean Full-Screen Combat Plan

* **Author:** Prof-bilal
* **Date:** 2026-12-27
* **Status:** Plan Only (Not Implemented)

---

## 1. Why Fights Currently Feel Messy

1. **Bottom-edge clumping**: All mascots spawn stacked right next to each other along the bottom-right edge and rarely travel horizontally or vertically across the screen.
2. **No personal space / separation**: Fighters overlap on top of each other, stacking HP bars, damage popups, and speech bubbles into one pile.
3. **No defense or reaction AI**: Every fighter just fires on cooldown when `thinkCooldownMs` hits zero—no dodging, blocking, retreating, or protecting teammates.
4. **Too many simultaneous effects**: With `--all` (20 agents), multiple beams, bolts, and speech bubbles fire at the same time.

---

## 2. Core Upgrade: Full-Screen Tactical Movement & Spacing

Divide the desktop into logical combat zones (using `QScreen::availableGeometry()` so bars/docks stay respected):

* **Match-Start Spread (Formation Spawn)**:
  * **Team 1 vs Team 2**: Team 1 starts on the **left third** of the screen; Team 2 starts on the **right third**, vertically staggered (ground fighters + floating aerial units).
  * **Boss Raid**: Boss centers near the middle-top/right; Raid Team fans out in a wide arc across the left and bottom.
  * **Free-For-All**: Spread evenly across the full screen width with minimum spacing.
* **Continuous Steering Forces** (added inside `ArenaEngine` and fed through `PhysicsEngine`):
  1. **Separation (Anti-Stacking)**: Push any two mascots apart when closer than `1.4 × mascotSize` so sprites, HP bars, and speech bubbles stay readable.
  2. **Preferred Range**:
     * *Frontliners / Tanks* (`claude`, `kiro-cli`, `omp`) close distance to engage at melee/short range.
     * *Strikers / Rangers* (`codex`, `agy`, `grok`, `kimi`, `kilo`) orbit at mid-to-long range and jump between screen elevations.
     * *Support / Healers* (`devin`, `freebuff`, `mcode`, `amp`) hover slightly behind the healthiest ally.
  3. **Edge-Aware Roaming**: Fighters leap across the full desktop width and height (using wall-jumps and brief mid-air hovers for flying/star sprites like `agy`/`codex`/`kimi`), never staying trapped in one corner.
  4. **Click-Through Safety**: Input masks continue updating only around visible sprites + UI pills so empty screen space stays 100% click-through to your tiled windows.

---

## 3. Team Roles & Active Defense System

Every fighter gets a lightweight local tactical state machine (`idle` → `advance` | `flank` | `retreat` | `guard` | `dodge` | `ko`):

| Behavior | Trigger | Visible Action | Effect |
| :--- | :--- | :--- | :--- |
| **Dodge / Evade** | Incoming projectile within `180 px` (rolled by `spd` stat) | Quick upward hop or sideways dash + `DODGE!` popup | Avoids projectile damage and knockback |
| **Block / Shield** | Low-HP frontliner or incoming heavy `slam`/`beam` | Translucent energy dome ring around sprite for `0.6 s` | Cuts incoming damage by `50%` and halves knockback |
| **Protect Ally (Bodyguard)** | Teammate drops below `35% HP` | Nearest healthy teammate dashes between the attacker and the injured ally | Draws aggro and pops a guard bubble (`"Behind me!"`) |
| **Retreat & Regroup** | Fighter drops below `30% HP` | Back-steps toward opposite screen edge or nearest healer | Stays alive until `heal` arrives or cooldown resets |
| **Flank** | Two teammates target the same enemy | Second teammate leaps to the opposite side of the target | Sets up clean **Team Combo** crossfire without overlapping |

---

## 4. Visual Readability & Pacing Rules

To keep even a 6–20 agent battle looking crisp and cinematic instead of chaotic:

1. **Spotlight Pacing (Max Concurrent Big VFX)**:
   * Cap active `lightning` / `repulsor` beams at **2 simultaneous** on screen; extra ready beams wait briefly (`0.4–0.8 s`) so each big move reads cleanly.
2. **Bubble Budget**:
   * Max **2 visible speech bubbles** at a time on screen (prioritizing KO > Team Combo > Story hit), never stacking on overlapping coordinates.
3. **Damage Number De-Stacking**:
   * Stagger popup spawn `x/y` offsets by recent hit count on the same target so rapid hits fan out neatly instead of printing on top of each other.
4. **Optional Spectacle Focus**:
   * Keep non-fighting mascots neatly parked in a compact corner bench when **1v1** or **2v2** is selected, while active fighters use the entire screen.

---

## 5. Planned Changes (When Ready to Build)

1. **`ArenaEngine` (`src/ArenaEngine.h/.cpp`)**:
   * Add `TacticalState` (`Advance`, `Flank`, `Retreat`, `Guard`, `Dodge`), `shieldTimerMs`, `role` (`tank` | `ranger` | `support` derived from `stats`/`abilities`), formation spread helper (`arrangeTeams()`), separation force, projectile dodge check, and active-VFX / bubble throttles.
2. **`PhysicsEngine` (`src/PhysicsEngine.h/.cpp`)**:
   * Expose gentle `steerToward()` velocity clamp and wall-jump helper so fighters roam smoothly across the entire screen without jitter or flying off-bounds.
3. **QML Visuals (`qml/MascotBalloon.qml`, `qml/Main.qml`)**:
   * Add subtle translucent **Shield dome** circle when `shieldActive`, brief afterimage/hop cue on `DODGE!`, and clean **1v1 / 2v2 / Teams / FFA** quick-arrange buttons in the Arena pill.
4. **Unit Tests (`tests/test_arena.cpp`)**:
   * Verify separation keeps fighters from stacking, left/right team spread works, shield halves damage, dodge avoids projectile hit, and max-2-bubble / max-2-beam caps hold.
