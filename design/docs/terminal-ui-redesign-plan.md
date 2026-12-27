# Terminal-First Chat & UI Redesign Plan

* **Author:** Prof-bilal
* **Date:** 2026-12-27
* **Status:** Plan Only (No Code Changes)

---

## 1. What Feels Off in the Current UI

Looking at the current popover (`ChatBar.qml`):
1. **Game controls mixed with coding chat**: `FFA`, `Boss`, and ability buttons sit inside the same box as the CLI prompt, adding visual noise when you just want to ask an agent a question.
2. **Default Qt Controls chrome**: Standard bordered `Button` and `TextField` frames look heavy and inconsistent in height/padding compared to Omarchy's flat, minimal terminal aesthetic.
3. **Not terminal-native**: Uses proportional sans-serif text, strips all ANSI colors, has a small fixed `180 px` output area, no `↑`/`↓` command history, no `Ctrl+C` / `Ctrl+L`, and cannot be dragged or resized.
4. **Tier C interactive CLIs (`mcode`, `pi`, `copilot`, etc.)**: Currently bounce out to an external terminal instead of letting you work directly inside the popup.

---

## 2. Redesigned Layout (Clean Omarchy Terminal Aesthetic)

Split the popover into **two clean tabs** (`Terminal` | `Arena`) inside a sleek, draggable, resizable dark surface styled with Omarchy's live `colors.toml` and monospace font:

```text
+-------------------------------------------------------------------+
| [icon] MCode  ●  ~/agents-mascot-3d   [Terminal | Arena]  ↗   ✕  |
+-------------------------------------------------------------------+
|                                                                   |
|  $ mcode                                                          |
|  > Ready. Type a prompt or command...                             |
|                                                                   |
|  (Full-height monospace scrollback with ANSI colors,              |
|   selectable text, auto-scroll, Ctrl+L clear, Ctrl+C stop)        |
|                                                                   |
|                                                                   |
+-------------------------------------------------------------------+
|  ❯ Message MCode...                                    [Enter ↵]  |
+-------------------------------------------------------------------+
                                                                  ◢
```

### Design Details
* **Typography**: `JetBrainsMono Nerd Font` (fallback `monospace`), `12–13 px`, clean line height (`1.35`).
* **Zero bulky Qt button boxes**: Replace default `Button` chrome with flat ghost/pill controls (`radius: 6`, subtle hover tint, active tab underline or accent pill).
* **Compact Header Bar**:
  * Mascot icon + Name + tiny live status dot (`green` ready / `amber` running / `red` error).
  * Clickable **`cwd` breadcrumb** (`~/projects/app`) — click to edit inline or pick folder, stays out of the way when not editing.
  * **`Terminal | Arena`** segmented toggle (keeps `FFA`/`Team`/`Boss`/abilities/lore cleanly in the `Arena` tab so `Terminal` is 100% pure work).
  * **`↗`** (`Open in $TERMINAL` handoff) and **`✕`** close.
* **Draggable & Resizable**: Drag the header to reposition anywhere on screen; drag the bottom-right `◢` corner to resize (`480×320` up to `900×640`), dynamically updating `OverlayController` input masks.
* **Top-Right Control Pill & Story Panel**: Apply the same flat Omarchy pill theme (consistent padding, subtle hover highlights, no mismatched button borders).

---

## 3. Terminal Behavior — Two Architecture Options

### Option A: Enhanced Monospace Terminal Console (Fast, Lightweight, Zero New Deps)
* Keep `CliRunner` subprocess streaming, and upgrade the view to feel like a real terminal:
  * **ANSI SGR Color Renderer**: Convert ANSI foreground/background/bold/dim codes into Qt rich-text (`<span style="color:...">`) instead of stripping all color—diffs (`+green` / `-red`), syntax, and errors look like a real terminal.
  * **Terminal Shortcuts**: `Enter` send, `Shift+Enter` newline, `↑`/`↓` prompt history, `Ctrl+C` stop active process, `Ctrl+L` clear output, `Ctrl+Shift+C` copy selection, `Escape` close.
  * **Command Line Prompt**: Single-line `❯` input bar that auto-expands up to 4 lines on multiline input.
  * **Zero new libraries**, keeps RSS low (~36 MB).
  * *Limitation:* Interactive full-screen TUIs (Tier C CLIs that require arrow-key menus or interactive `[y/N]` approval dialogs) still hand off to your real `$TERMINAL` via `↗`.

### Option B: True Embedded PTY Terminal (`forkpty` + `libvterm`)
* Embed a real Linux pseudo-terminal (`openpty`/`forkpty`) backed by `libvterm` (tiny C library, ~100 KB) rendered onto a Qt Quick `QQuickPaintedItem` / `Canvas` monospace cell grid:
  * **Every single one of the 20 CLIs**—including full interactive TUIs (`claude`, `codex`, `mcode`, `pi`, `omp`, `copilot`, `opencode`, `crush`)—runs **natively inside the mascot popup** with real keystrokes, colors, cursor, slash commands (`/model`, `/plan`), diffs, and `[y/N]` approvals!
  * **Zero per-CLI adapters needed** for interactive work; clicking a mascot literally opens its live terminal session right above its head.
  * *Trade-off:* Needs `libvterm` (system package on Arch) and ~400–600 lines of C++ for PTY I/O, resize (`TIOCSWINSZ`), key-to-escape mapping, scrollback, and clipboard selection.

---

## 4. Recommended Phased Rollout

1. **Phase 1 — Clean Omarchy UI & Tab Split** (works for both options):
   * Redesign `ChatBar.qml`, `Main.qml` pill, and `storyPanel` with flat custom Omarchy components (no default Qt Controls frames), `JetBrainsMono` monospace font, `Terminal | Arena` tab split, clickable `cwd` breadcrumb, drag-to-move, and corner resize.
2. **Phase 2 — Pick Your Terminal Engine**:
   * **Path A (Fastest):** Add ANSI SGR color rendering, `↑`/`↓` prompt history, `Ctrl+C`/`Ctrl+L`, and auto-expanding `❯` input on top of `CliRunner`.
   * **Path B (Full Real Terminal Inside Mascot):** Embed a real `forkpty()` + `libvterm` terminal widget so all 20 CLIs run interactively right inside the popup with zero adapter limits.
