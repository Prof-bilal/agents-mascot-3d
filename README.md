# Omarchy Agent Mascots (`agents-mascot-3d`)

Native Wayland (`wlr-layer-shell`) desktop mascots for **20 AI agent CLIs** on Omarchy/Hyprland.

- **20 unique transparent pixel-art silhouettes** (including `Clawd` for Claude Code, plus `codex`, `agy`, `grok`, `qwen`, `opencode`, `amp`, `crush`, `kiro-cli`, `copilot`, `pi`, `omp`, `kilo`, `kimi`, `devin`, `dsh`, `commandcode`, `freebuff`, `mcode`, and `muse`).
- **Zero-token local Arena battles**: Aerial full-screen fighting (`0.18x` gravity), team formations (`Teams` left vs. right), active shields (`BLOCK!`), projectile dodges (`DODGE!`), team combos (`1.35x`), **10 s KO** with `X_X` eyes, **Boss Raid**, **Low-G Space Mode**, shockwaves, and attacker-to-target lightning/repulsor VFX.
- **Unique model-based powers & lore**: Sub-agent summons (`claude` Haiku scouts, `codex` Astra drone, `mcode` Bunny, `kimi` Swarm), `codex` Persistent `1 HP`, `omp` Breakpoint freeze, `crush` stun, `muse` `/grill` shred, `commandcode` 99% Cache Parry, `devin` Fusion Tether, `amp` Orb Reflect, `qwen` MoE overdrive, and `kilo` Model Roulette.
- **Single-box 3-Act Story Director**: Type any plot premise → **Act 1** multi-turn argument using personal lore & rivals → **Act 2** Clash → **Act 3** Epilogue (all logged locally with zero tokens).
- **Direct CLI Chat Bar**: Click any mascot to send quick prompts to the real installed CLI (no custom harness) with editable `cwd`, stdin/EOF safety, `-pgid` cleanup, and one-click `Open in Terminal` session handoff.

## Install (No sudo)

```bash
chmod +x install.sh
./install.sh
```

This installs `omarchy-mascot` to `~/.local/bin/`, the 20-CLI manifest and 22 sprites to `~/.local/share/omarchy-mascot/`, and the desktop launcher entry **Omarchy Agent Mascots** to `~/.local/share/applications/`.

### Arch / Omarchy Package (`makepkg`)

```bash
makepkg -si
```

## Usage

```bash
omarchy-mascot --all                 # Launch all 20 installed mascots (Peaceful mode)
omarchy-mascot --all --arena         # Start directly in Arena mode
omarchy-mascot --toggle              # Show/hide overlay (bind to a Hyprland key)
omarchy-mascot --doctor              # Check Wayland layer-shell + all 20 CLIs
omarchy-mascot --doctor --json       # Machine-readable diagnostics
omarchy-mascot --react claude win    # Victory jump from any shell hook (0 tokens)
omarchy-mascot --react codex hurt    # Hurt shake from any shell hook (0 tokens)
```

### Hyprland Keybind Example

```ini
bind = SUPER SHIFT, M, exec, omarchy-mascot --toggle
```

## Build & Test

```bash
/usr/bin/cmake -S omarchy-mascot -B build -DCMAKE_BUILD_TYPE=Release
/usr/bin/cmake --build build -j4
QT_QPA_PLATFORM=offscreen /usr/bin/ctest --test-dir build --output-on-failure
```

All 6 test suites pass: `test_physics`, `test_icon_pillow`, `test_adapters`, `test_manifest`, `test_runner`, and `test_arena`.

## Customizing Agents & Sprites

- Override any entry in `~/.config/omarchy-mascot/agents.json` (`schema_version: 1`, merged by `id`).
- Drop `<id>.svg`, `<id>_hurt.svg`, or `<id>_ko.svg` into `omarchy-mascot/data/sprites/` to customize silhouettes.
