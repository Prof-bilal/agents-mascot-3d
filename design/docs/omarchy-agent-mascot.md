# Omarchy 3D Balloon-Physics Agent Mascot

*   **Author:** Prof-bilal
*   **Status:** Proposed (Revised after EGM Review)
*   **Date:** 2026-12-27

## Overview

A native Wayland desktop overlay for Omarchy (an Arch Linux desktop configured around the Hyprland tiling compositor). The app reads a declarative JSON catalog of AI agent CLIs, detects which binaries are installed, and maps each CLI's existing 2D icon onto a shared procedural 3D inflated pillow mesh resting along the bottom edge of the screen. Users can grab, drag, and release a mascot so it falls with balloon physics, bounces, and plays an impact-velocity-scaled hurt animation before settling back to sleep.

Clicking a mascot opens a floating chat bar that invokes the installed CLI directly as a subprocess without building a custom agent harness. The chat bar displays an editable working directory (`cwd`), streams structured responses for CLIs that expose a stable non-interactive JSONL mode, shows raw output for unstructured CLIs, and provides an `Open in Terminal` button that launches the user's terminal in the same `cwd` and session for interactive approvals, diffs, or CLIs without streaming support.

## The Problem

Users on Omarchy who run multiple AI agent CLIs currently interact with them only through tiled terminals and text launchers. That workflow has two gaps:

1.  **No native desktop mascot overlay**: Users who want an interactive desktop overlay reflecting installed agent CLIs lack a native Wayland option. Electron/WebGL-based overlays keep a Chromium runtime resident, increasing idle RAM and GPU usage on a tiling desktop.
2.  **Friction for one-off prompts**: Asking a one-off question currently requires opening a terminal, navigating to the target directory, and typing the CLI command. Building a full replacement GUI chat app duplicates the agent loop, diff viewer, and permission prompts that each CLI already implements.

This design keeps the desktop front door separate from the execution engine: a single C++/Qt Quick overlay handles the balloon mascots and prompt entry, while the installed agent CLI remains the harness.

## Goals

*   **Native Wayland compatibility & focus isolation**: Render via `wlr-layer-shell` on Hyprland with dynamic `wl_surface::set_input_region` click-through outside visible mascot bounds and the open chat bar, no focus stealing on spawn or physics animations, and resting floor alignment based on available screen geometry (`QScreen::availableGeometry()`).
*   **Measured idle footprint**: Stop physics timers and compositor frame callbacks once mascots settle for 500 ms (target: < 0.5% of one CPU core and zero idle frame wakeups over a 60-second idle period). Resting RSS targets are explicitly provisional until **Phase 1 (Spike 1)** measures baseline Qt Quick 3D + GPU driver memory on real Hyprland hardware.
*   **Single shared 3D pillow pipeline**: Map each CLI's existing 2D icon (SVG/PNG) onto one shared Signed Distance Field (SDF)-inflated rounded pillow mesh rendered in a single shared `View3D`, falling back to a color-badge monogram when no local icon exists.
*   **Direct CLI invocation without a custom harness**: Run installed CLIs directly via argv arrays with stdin closed or piped EOF after writing the prompt, option-injection validation, process-group cleanup (`-pgid`), bounded output buffers, and a one-click `Open in Terminal` handoff that preserves `cwd` and resumes the active session ID when available.
*   **Phased validation before 20-CLI expansion**: Prove one mascot's click-through, physics, and resting RSS in **Phase 1 (Spike 1)** before expanding to the 20-CLI catalog, `--doctor` diagnostic, and additional Tier A streaming adapters.

## Non-Goals

*   Sculpting or rigging 20 custom 3D character models.
*   Re-implementing an agent harness, tool-calling loop, file diff viewer, or interactive permission-approval UI inside the chat bar.
*   Maintaining 20 per-CLI JSON streaming parsers in v1.
*   Shipping two separate rendering/UI codebases (a separate 2D renderer and 3D renderer).
*   Bundling third-party trademarked vendor logos directly in the repository.
*   Adding speculative infrastructure before Phase 1 passes (no version-keyed `--help` probe cache, no multi-surface mid-grab promotion, no `/proc` stall polling, no persistent rotating `run.log` file in v1).

## Open Questions

Decisions that must be confirmed before **Phase 2 / Phase 3** (none block Phase 1 Spike 1):

*   **Question 1 (Tier A Shortlist & 20-CLI List)**: Confirm the exact list of 20 agent CLIs for `data/agents.json` and the 2–4 CLIs receiving compiled Tier A adapters (Claude Code is the Phase 2 reference adapter).
*   **Question 2 (Workspace Behavior)**: Sticky across all Hyprland workspaces, or single workspace toggled via hotkey?
*   **Question 3 (Visible Mascot Cap)**: How many pinned mascots stay visible along the bottom edge before collapsing extras into `DrawerPill.qml`?
*   **Question 4 (Default `cwd` Policy)**: Pinned directory, last-used `cwd`, or best-effort active Hyprland terminal directory?

## Critical User Journeys (CUJs)

### CUJ 1: Grab, Drop, and Hurt Reaction
*   **Given**: The app is running on Omarchy/Hyprland with at least one installed agent CLI mascot resting at the bottom available-geometry edge, and tiled windows sit behind it.
*   **When**: The user clicks outside the mascot, underlying tiled windows receive the click. The user grabs the mascot, drags it upward, and releases it.
*   **Then**: The mascot wakes from sleep, falls with air-drag gravity physics, bounces at screen edges, plays an impact-velocity-scaled hurt animation, and returns to sleep (zero frame callbacks, < 0.5% CPU) after settling for 500 ms. Keyboard focus stays on the active tiled window.

### CUJ 2: Quick Prompt via Chat Bar (Tier A CLI)
*   **Given**: A Tier A CLI (Claude Code in Phase 2) is installed and found in `PATH`.
*   **When**: The user clicks the mascot (intentionally requesting keyboard focus for the chat bar), checks or edits the `cwd` chip, types a prompt, and submits it.
*   **Then**: The chat bar runs the installed CLI directly in the selected `cwd`, streams parsed text chunks progressively into a bounded output view, preserves the active session ID for follow-up prompts, and leaves `Open in Terminal` visible throughout the turn.

### CUJ 3: Escalation to Terminal with Session Handoff
*   **Given**: A chat-bar turn is active, stalled on interactive approval/trust/auth input, or the user wants full terminal interaction.
*   **When**: The user clicks `Open in Terminal`.
*   **Then**: The runner terminates the active child's entire process group (`SIGTERM`, escalating to `SIGKILL` after 2 s) and waits for exit so no duplicate concurrent run or orphaned process remains. It then spawns the user's terminal detached in the selected `cwd` with the resume command (when a valid `session_id` was captured) or the base launch command while keeping the submitted prompt and partial tail visible in the chat bar.

### CUJ 4: Uninstalled, Missing-Icon, or Unsupported CLI Discovery (`--doctor`)
*   **Given**: The 20-CLI manifest includes a mix of installed, missing, monochrome-icon, and Tier C (terminal-only) CLIs.
*   **When**: The user runs `omarchy-mascot --doctor` (or `--doctor --json`).
*   **Then**: `--doctor` reports Wayland `zwlr_layer_shell_v1` availability plus each manifest entry's `installed`, `resolved_path`, `version`, `icon_source`, and `adapter_tier`. Missing binaries stay hidden, missing icons fall back to a monogram badge, and Tier C CLIs open directly in the terminal on submit.

## Technical Plan (Architecture)

The application is a single C++20/CMake binary built on **Qt 6 (`Core`, `Gui`, `Network`, `Quick`, `Quick3D`, `Svg`)** and **LayerShellQt**. One shared physics simulation and one shared `View3D` scene render all visible mascots. Rendering runs on demand during interaction or active streaming, dropping to zero timers and zero frame callbacks when settled.

```text
+-------------------------------------------------------------------------+
|                        Hyprland / Wayland Compositor                    |
|     wlr-layer-shell (LayerTop, no focus steal while resting/dragging)   |
+------------------------------+--------------------------+---------------+
                               |                          |
                wl_surface::set_input_region      pointer / keyboard
                               |                          |
+------------------------------v--------------------------v---------------+
|                     Omarchy Mascot App (C++ / Qt Quick)                 |
|                                                                         |
|  +------------------------+     +------------------------------------+  |
|  | OverlayController      |     | Compact Floating Chat Bar (QML)    |  |
|  | (LayerShellQt + mask)  |     | - Editable `cwd` chip              |  |
|  +-----------+------------+     | - Bounded output + Open in Terminal|  |
|              |                  +-----------------+------------------+  |
|  +-----------v------------+                       |                     |
|  | PhysicsEngine          |                       |                     |
|  | (shared dt, hurt,      |     +-----------------v------------------+  |
|  |  500 ms idle sleep)    |     | CliRunner & Session Map            |  |
|  +-----------+------------+     | - setsid + -pgid kill + PDEATHSIG  |  |
|              |                  | - stdin/EOF + line-buffered stdout |  |
|  +-----------v------------+     | - Tier A/B/C dispatch              |  |
|  | Single Shared View3D   |     +-----------------+------------------+  |
|  | SdfPillowGeometry +    |                       |                     |
|  | IconTextureProvider    |     +-----------------v------------------+  |
|  +-----------+------------+     | ManifestLoader, ThemeLoader &      |  |
|              |                  | --doctor (stderr --debug logging)  |  |
|              +------------------+------------------------------------+  |
+-------------------------------------------------------------------------+
                                                    |
                                       QProcess / terminal launcher
                                                    v
                             Installed Agent CLI (e.g., Claude Code)
```

### Core Components

#### 1. OverlayController (`LayerShellQt` & Click-Through)
*   Calls `LayerShellQt::Shell::useLayerShell()` **before** constructing `QGuiApplication`.
*   Uses a single full-output logical surface on `LayerTop` (avoiding resize-on-grab `configure` round-trip races that drop fast flicks). Fullscreen apps cover `LayerTop` naturally, avoiding interference with games, video, or `hyprlock`.
*   Focus rules: `KeyboardInteractivityNone` at rest, during drag/fall, and during hurt animations; `KeyboardInteractivityOnDemand` only while the chat bar is open. Pressing `Escape`, clicking the close button, or switching workspaces dismisses the chat bar and returns interactivity to `None`.
*   Floor height comes from `QScreen::availableGeometry()` (respecting bars/docks under logical coordinates).
*   Input mask: rebuilds `QRegion` in window-local logical pixels covering visible mascots (plus an 8 px drag margin), `DrawerPill` (when visible), and open `ChatBar`. **Empty-mask safety:** on Qt 6 Wayland, `QWindow::setMask(QRegion())` can fall back to capturing the entire surface; when zero interactive rects exist, the controller hides the window or sets `Qt::WindowTransparentForInput`.
*   Single-instance IPC at `$XDG_RUNTIME_DIR/omarchy-mascot.sock` (`QLocalServer`/`QLocalSocket`, removing stale socket files on refused connect) supports `omarchy-mascot --toggle` to hide/show the overlay immediately.

#### 2. PhysicsEngine & Idle Sleep
*   Fixed timestep (`dt = 16 ms` / 60 Hz) with frame-delta accumulator clamped to `100 ms` (prevents tunneling after suspend/resume).
*   Drag uses spring lag; release applies gravity (`1400 px/s²`), quadratic air drag (`0.0025`), horizontal damping (`0.985`), and edge restitution (`0.45`).
*   When downward floor impact exceeds `v_hurt = 350 px/s`, trigger a velocity-scaled squash/stretch and brief tint overlay (duration scaled 250–600 ms). Mascots show the CLI logo/monogram with tint/squash—no sculpted facial expressions.
*   **Idle sleep:** when speed `< 2.0 px/s` and hurt timer `== 0` for **500 ms wall-clock time**, stop the `QTimer` completely so zero CPU ticks and zero `View3D` frame callbacks fire. Pointer press, resize, or CLI state updates wake the loop.

#### 3. Shared `View3D`, SDF Pillow Mesh & Icon Pipeline
*   All visible mascots render as `Model` nodes inside **one shared `View3D`** (never one `View3D` per mascot, which allocates an offscreen 3D surface per item).
*   `SdfPillowGeometry` (`QQuick3DGeometry`) generates a rounded-square mesh with a smooth Signed Distance Field dome heightmap (corner radius ratio `0.22`, peak height ratio `0.18`, planar front UVs in `[0, 1]²`, explicit vertex normals, `setBounds()`, and `update()` on change).
*   `IconTextureProvider` (`QQuickImageProvider::Image`) resolves local icon paths from `icon_lookup` (user paths, XDG icon themes, `.desktop` files), scales by `devicePixelRatio` (256 px base, capped at 512 px) with 24 px padding, and falls back to an antialiased monogram color badge when missing or corrupt. Worker-thread safety: uses `QImage`/`QPainter`/`QSvgRenderer` only (never `QPixmap` or off-main-thread `QIcon::fromTheme()`), reading an immutable snapshot protected by a mutex.
*   **Quality mode deferral:** Phase 1 measures **one** default rendering path first. `Low`/`Full` mode knobs are added only if Phase 1 measurements justify a lower-cost shading/subdivision profile.

#### 4. Manifest Catalog, Login-Shell `PATH` & `--doctor`
*   Declarative JSON catalog (`data/agents.json`, user overrides at `${XDG_CONFIG_HOME:-~/.config}/omarchy-mascot/agents.json`, merged by matching `id` with whole-entry replacement; invalid override entries are skipped and logged to stderr).
*   Schema (`schema_version: 1`):
    *   Required for all tiers: `schema_version`, `id`, `name`, `binary`, `accent_color`, `monogram`, `icon_lookup`, `launch_cmd` (argv array), `adapter_tier` (`"A"`, `"B"`, or `"C"`).
    *   Optional: `version_args` (argv array, default `["--version"]`), `resume_cmd` (argv array with `{session_id}`), `prompt_mode` (`"stdin"` or `"arg"`, default `"stdin"`), `stream_cmd` (argv array for Tier A/B with `{prompt}` only when `prompt_mode == "arg"`), `stream_resume_args` (argv array with `{session_id}`).
*   **Login-shell `PATH` resolution:** runs once at startup (2 s timeout, stdin closed, sentinel delimiters `__OM_PATH_START__` / `__OM_PATH_END__`, killing PGID on timeout). Handles POSIX shells (`/bin/sh -lc`), `fish` (`fish -lc 'string join : $PATH'`), and `nushell`, falling back to inherited `PATH` plus `~/.local/share/mise/shims`, `~/.local/bin`, `~/.cargo/bin`, and `~/.npm-global/bin`.
*   **`--doctor [--json]`:** checks `zwlr_layer_shell_v1` via a headless `wl_display_connect()` registry query (`wayland-client`), never requiring a GUI window, and prints status for every manifest entry.

#### 5. Compact Chat Bar, Tiered `CliRunner` & Terminal Handoff
*   Only one `ChatBar` popover opens at a time, clamped within logical screen bounds (flipping below/beside if near top edge). Shows mascot name, editable `cwd` chip (canonicalized via `QFileInfo::canonicalFilePath()`; editing disabled while a turn is running), session badge, bounded scrollable output, `Send` / `Stop` / `New Session`, and an **always-visible `Open in Terminal` button** during active turns.
*   `Enter` sends, `Shift+Enter` inserts newline, `Escape` closes (without killing a background turn unless user clicks `Stop`).
*   **Tiered adapters:**
    *   **Tier A**: Looks up `id` in compiled adapter registry (`ClaudeCodeAdapter` in Phase 2; remaining shortlist after Q1). Any `adapter_tier: "A"` entry with no compiled adapter falls back to `RawTailAdapter` (Tier B) and logs a warning in `--doctor`.
    *   **Tier B**: `RawTailAdapter` strips ANSI escape sequences (chunk-safe across read boundaries) and displays raw output. Parse errors in Tier A degrade immediately to Tier B for the rest of the turn.
    *   **Tier C**: Skips subprocess execution and launches the terminal directly with `launch_cmd` in `cwd`.
*   **Subprocess safety (`CliRunner`):**
    *   Injects resolved login-shell `PATH` into `QProcessEnvironment`.
    *   **Option injection & arg limits:** validates `{session_id}` against `^[A-Za-z0-9._:-]+$` (no leading `-`). Passes prompts over stdin followed by immediate EOF when `prompt_mode == "stdin"`, or after `--` when `prompt_mode == "arg"` (rejecting prompts > 64 KB with an `Open in Terminal` suggestion).
    *   **Orphan prevention:** spawns from a long-lived thread; in async-signal-safe `setChildProcessModifier()`, calls `setsid()`, `prctl(PR_SET_PDEATHSIG, SIGTERM)`, and checks `getppid() == parentPid` (`_exit(1)` on mismatch). Stop/handoff/exit signals the entire process group via `::kill(-pgid, SIGTERM)`, waits up to 2 s, then sends `::kill(-pgid, SIGKILL)`.
    *   **No pipe deadlock & bounded memory:** reads both `stdout` and `stderr` continuously (`SeparateChannels`), buffers partial `stdout` lines before calling `parseLine()`, caps JSONL lines at 256 KB, and caps displayed tail output in a 512 KB ring buffer.
    *   **Terminal handoff:** waits for old PGID exit (avoids session-lock race), preserves the submitted prompt and partial tail in the chat bar, and spawns `$TERMINAL` (falling back to Omarchy/common terminals with an explicit flag map: `--working-directory` / `-D` / `-d` and `-e` / `--`, failing visibly if unknown).
*   **Diagnostics (v1):** logs structured diagnostics to `stderr` only when `--debug` is set (prompt text redacted unless `--log-prompts` is passed). No persistent `run.log` file or log rotation in v1.

#### 6. ThemeLoader (`Main.qml`)
*   Reads `~/.config/omarchy/current/theme/colors.toml` (watching via `QFileSystemWatcher`) for background, surface, foreground, accent, and border colors; falls back to built-in dark theme constants if missing or unreadable.

## Risks & Mitigations

| Severity | Risk | Trigger / Failure Mode | Mitigation / Fallback |
| --- | --- | --- | --- |
| **Blocker** | Qt Quick 3D + EGL baseline RSS too high | Phase 1 Spike 1 resting RSS exceeds acceptable desktop budget on Intel/AMD/NVIDIA | Measure first in Phase 1. Pivot to a 2.5D CPU-baked normal-mapped badge (`QImage`) if Qt Quick 3D is too heavy. |
| **Blocker** | Stale or empty Wayland `input_region` blocks desktop clicks | `QWindow::setMask(QRegion())` captures whole screen or masks lag during drag | Hide window / set `Qt::WindowTransparentForInput` when empty; use full-screen surface at `LayerTop` (no mid-grab resize); keep `omarchy-mascot --toggle` hotkey. |
| **Major** | Orphaned grandchildren or pipe deadlock | `QProcess::kill()` misses `setsid` children or unread `stderr` fills 64 KB buffer | Async-signal-safe `getppid()` check + `::kill(-pgid, SIGTERM/SIGKILL)` + continuous `stderr` drain + mock-stub tests. |
| **Major** | Option injection or `MAX_ARG_STRLEN` failure | Prompt or compromised `session_id` begins with `-` or exceeds 128 KB | Regex-allowlist `{session_id}`; default to `prompt_mode: "stdin"` (EOF after write); `--` separator for `"arg"` mode. |
| **Major** | Upstream CLI flag / JSONL schema churn | Agent CLI update breaks Tier A parser or Tier B/C flags | Versioned `schema_version`, golden JSONL replay tests, immediate degradation to `RawTailAdapter` + always-visible `Open in Terminal`. |
| **Major** | Non-POSIX `$SHELL` or noisy profile corrupts `PATH` | User runs `fish`/`nushell` or `.bashrc` prints MOTD | Shell-specific lookup branches, closed stdin, sentinel delimiters, 2 s PGID timeout, standard shim fallback list. |
| **Major** | Multi-monitor / fractional scaling glitches | Monitor hotplug or mixed DPI shifts mascots off-screen | Phase 1 targets primary screen; clamp mascot coordinates on `geometryChanged` / screen disconnect. |
| **Minor** | Floating mascots distract during coding | Daily use shows overlay gets in the way | Retained fallback: preserve manifest + chat bar + terminal handoff as a keybound floating popover without physics mascots. |

## Non-Functional Requirements

*   **Security & Privacy**: No shell-string command execution (`QProcess::start(program, args)` only); `{session_id}` regex validation; `prompt_mode: "stdin"` default; prompt text excluded from `--debug` stderr logs unless `--log-prompts` is set. Do not install untrusted `agents.json` overrides, as entries specify executable commands directly.
*   **Performance & Latency**: Target < 0.5% of one CPU core and zero idle `wl_surface_frame` callbacks over 60 s settled idle. Drag response begins on the next compositor frame without a resize `configure` round-trip. Login-shell `PATH` lookup times out after 2 s.
*   **Rollout & Rollback**: All user config lives in `~/.config/omarchy-mascot/`; uninstalling leaves zero edits to Hyprland or agent CLIs. `omarchy-mascot --toggle` hides/shows the overlay immediately; `pkill omarchy-mascot` exits cleanly.

## Alternatives Considered

### Alternative A: Electron / WebGL (Three.js) Overlay
*   **Pros**: Fast initial 3D prototyping with mature WebGL libraries and existing HTML/CSS chat UI tooling.
*   **Cons**: Always-on Chromium + WebGL runtime typically adds substantial idle RAM (often > 100 MB) and periodic GPU wakeups on a tiling desktop.
*   **Reason for Rejection**: Rejected by author during ideation: always-on Chromium/WebGL resource usage conflicts with the lightweight desktop constraint.

### Alternative B: Separate 2D Renderer (Low Mode) and 3D Renderer (Full Mode)
*   **Pros**: Allows a 2D sprite path for low-power hardware independent of 3D shaders.
*   **Cons**: Maintaining two rendering/UI pipelines increases visual QA effort and risks drift between hit-boxes, input regions, and physics feel.
*   **Reason for Rejection**: Rejected during ideation: a single shared simulation and geometry (with optional fidelity knobs only if Phase 1 proves necessary) avoids duplicating the UI codebase.

### Alternative C: 20 Hardcoded Custom Streaming Chat-Bar Adapters in v1
*   **Pros**: Uniform structured chat rendering for every CLI on day one.
*   **Cons**: Agent CLIs change non-interactive flags, JSON schemas, and resume commands frequently, creating high breakage and maintenance cost.
*   **Reason for Rejection**: Rejected during ideation/review synthesis: replaced with a tiered manifest (Tier A structured streaming for 2–4 CLIs with golden fixtures, Tier B `RawTailAdapter`, Tier C terminal handoff).

### Alternative D: Raw Contour Extrusion of Arbitrary 2D Icons
*   **Pros**: Distinct 3D silhouettes matching each logo's outline.
*   **Cons**: Thin monochrome SVG strokes, low-res PNGs, and wide wordmarks deform into jagged or unreadable slabs.
*   **Reason for Rejection**: Rejected during review synthesis in favor of projecting each 2D icon texture onto a shared SDF-inflated rounded pillow mesh.

### Alternative E: Rust + Raw Wayland (`smithay-client-toolkit`) + GLES2 + `wl_shm` Sleep Cache
*   **Pros**: Lowest expected idle RSS (estimated single-digit MB when dropping GPU context at rest) and direct Wayland protocol control.
*   **Cons**: Requires building text input, clipboard, IME, scrolling, font shaping, and theming manually for the chat bar.
*   **Reason for Rejection**: Rejected by author at the architecture gate in favor of C++ + Qt Quick / Qt Quick 3D + LayerShellQt to match Omarchy's native app stack.

### Alternative F: Hybrid Split (Tiny Wayland Daemon + On-Demand Chat Bar Process)
*   **Pros**: Keeps the resting mascot daemon small while using a standard toolkit for the chat bar only when open.
*   **Cons**: Adds Unix-socket IPC, two-process packaging/lifecycle coordination, and ~100–300 ms chat-bar launch latency.
*   **Reason for Rejection**: Rejected by author at the architecture gate in favor of a single C++/Qt Quick binary.

## Detailed Implementation Plan

Implementation is gated into **3 incremental phases**. Do **not** start Phase 2 or Phase 3 until the preceding phase checkpoint passes on a real Omarchy/Hyprland session.

### Phase 1: Spike 1 — 1 Mascot, Click-Through, Physics & Real RSS Gate

Goal: Prove `LayerShellQt` click-through, `SdfPillowGeometry` readability, idle sleep, and actual Qt Quick 3D resting RSS on Hyprland before building CLI integration or manifests.

1.  **`omarchy-mascot/CMakeLists.txt`** (Create): Minimum CMake `3.22`, Qt6 `6.5` (`Core`, `Gui`, `Network`, `Quick`, `Quick3D`, `Svg`, `Test`), `LayerShellQt`, `wayland-client`, C++20, `qt_standard_project_setup()`, `-Wall -Wextra -Wpedantic`, static library `omarchy_mascot_core` (so tests never link `main.cpp`), executable `omarchy-mascot`, `qt_add_qml_module(URI OmarchyMascot)` (auto-generated `qmldir`), and `GNUInstallDirs` install rules (`BINDIR`, `DATADIR/omarchy-mascot/`, `DATADIR/applications/`).
2.  **`omarchy-mascot/.clang-format`** (Create): Project formatting rules matching `clang-format --dry-run --Werror`.
3.  **`omarchy-mascot/src/main.cpp`** (Create): Call `LayerShellQt::Shell::useLayerShell()` before `QGuiApplication`. Parse `--toggle`, `--doctor`, `--json`, `--debug`, `--log-prompts`. Single-instance `QLocalServer`/`QLocalSocket` at `$XDG_RUNTIME_DIR/omarchy-mascot.sock` with stale-socket cleanup on refused connect (`--toggle` exits 0 if running, starts hidden/shown or exits 1 if absent).
4.  **`omarchy-mascot/src/OverlayController.h` & `.cpp`** (Create): Single `LayerTop` surface, `KeyboardInteractivityNone` default, `QScreen::availableGeometry()` floor `y`, `setInputRects(QVector<QRect>)` in logical pixels, empty-region safety (hide or `Qt::WindowTransparentForInput`).
5.  **`omarchy-mascot/src/PhysicsEngine.h` & `.cpp`** (Create): Fixed 16 ms step, 100 ms accumulator clamp, spring drag, gravity/air-drag/restitution, `v_hurt` squash/tint timer, 500 ms wall-clock idle sleep, screen-resize clamp.
6.  **`omarchy-mascot/src/SdfPillowGeometry.h` & `.cpp`** (Create): Shared SDF rounded-square dome mesh with vertex normals, planar UVs `[0, 1]²`, `setBounds()`, and `update()`.
7.  **`omarchy-mascot/src/IconTextureProvider.h` & `.cpp`** (Create): `QQuickImageProvider::Image` using `QImage`/`QPainter`/`QSvgRenderer` only (thread-safe, mutex-guarded snapshot), `devicePixelRatio` scaling (256 px base, 512 px cap), 24 px padding, monogram fallback.
8.  **`omarchy-mascot/src/ThemeLoader.h` & `.cpp`** (Create): Reads/watches `~/.config/omarchy/current/theme/colors.toml` with built-in dark palette fallback.
9.  **`omarchy-mascot/qml/Main.qml` & `MascotBalloon.qml`** (Create): Single shared `View3D` hosting mascot `Model` nodes, click-vs-drag threshold (`6 px`), hurt tint/squash, binds `OverlayController` input rects.
10. **`omarchy-mascot/tests/test_physics.cpp` & `test_icon_geometry.cpp`** (Create): Test drag/gravity/bounce/hurt/sleep determinism, geometry bounds/normals, and monogram fallback.

**Phase 1 Checkpoint (Pass/Pivot Gate):**
*   `cmake -S omarchy-mascot -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build`
*   `QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure`
*   On real Hyprland: run 1–3 resting mascots for 60 s. Pass: `< 0.5%` CPU of one core, zero idle frame callbacks after 500 ms sleep, zero blocked clicks outside mascot masks. Measure `VmRSS` (`/proc/<pid>/status`) and `PSS` (`smem`). Decide whether to keep Qt Quick 3D or pivot to 2.5D CPU badge.
*   Icon readability check: render 5 icons (thin monochrome SVG, wide wordmark PNG, low-res PNG, square icon, missing monogram) at 96 px and 128 px; pass: no clipping, legible silhouette/monogram at 96 px.

### Phase 2: Single-CLI Chat Bar & Terminal Handoff (Claude Code Reference)

11. **`omarchy-mascot/src/IStreamAdapter.h`** (Create): Normalized event struct (`Kind`: `Text`, `SessionId`, `Error`, `Unknown`; `QString text`, `QString sessionId`) and virtual `parseLine(QByteArrayView line)` / `reset()`.
12. **`omarchy-mascot/src/adapters/ClaudeCodeAdapter.h` & `.cpp`** (Create): Reference Tier A JSONL adapter.
13. **`omarchy-mascot/src/adapters/RawTailAdapter.h` & `.cpp`** (Create): Chunk-safe ANSI-stripping Tier B adapter used for unstructured CLIs and automatic Tier A parse-error fallback.
14. **`omarchy-mascot/src/CliRunner.h` & `.cpp`** (Create): Long-lived worker thread spawn, `setsid()` + `PR_SET_PDEATHSIG` + `getppid() == parentPid` guard, `::kill(-pgid, SIGTERM)` → 2 s → `SIGKILL`, continuous `stderr` drain, line-buffered `stdout` (256 KB line cap), 512 KB tail ring buffer, `{session_id}` allowlist regex, `prompt_mode` (`stdin` + EOF default / `arg` with `--`), `$TERMINAL` launcher map with PGID-exit wait, canonicalized `(mascot_id, cwd) -> session_id` map, `--debug` redacted stderr logging.
15. **`omarchy-mascot/qml/ChatBar.qml`** (Create): Single floating popover clamped to screen bounds, editable `cwd` chip (disabled mid-turn), `Enter`/`Shift+Enter`/`Escape` keys, bounded output view, `Send` / `Stop` / `New Session`, always-visible `Open in Terminal` button.
16. **`omarchy-mascot/tests/mock_cli.py`, `test_adapters.cpp`, `test_runner.cpp`, `tests/fixtures/claude_basic.jsonl`, `tests/fixtures/claude_malformed.jsonl`** (Create): Golden JSONL replay tests (normal turn, session extraction, malformed fallback to Tier B) and deterministic stub-CLI tests (`stdin` EOF, grandchild `-pgid` kill, unread-`stderr` safety, option injection rejection).

**Phase 2 Checkpoint:** Run a 2-turn Claude Code chat in a chosen `cwd`, click `Open in Terminal`, confirm old PGID exits before terminal spawns in the same `cwd` with the resumed session and zero orphaned processes.

### Phase 3: 20-CLI Manifest Expansion & `--doctor`

17. **`omarchy-mascot/data/agents.json`** (Create): Full 20-CLI catalog (`schema_version: 1`) once Open Question 1 confirms the exact list and Tier A shortlist. No bundled third-party logos.
18. **`omarchy-mascot/src/ManifestLoader.h` & `.cpp`** (Create): Schema validation, `${XDG_CONFIG_HOME:-~/.config}/omarchy-mascot/agents.json` override merge by `id` (skip/log invalid entries), non-POSIX-safe login-shell `PATH` probe (2 s PGID timeout, sentinel delimiters, shim fallbacks), async `version_args` probe with 2 s timeout.
19. **`omarchy-mascot/src/Doctor.h` & `.cpp`** (Create): Headless `wl_display_connect()` check for `zwlr_layer_shell_v1` (`wayland-client`), table and `--json` output for all 20 entries, exit code `0` healthy / `1` missing compositor protocol or invalid bundled manifest.
20. **`omarchy-mascot/qml/DrawerPill.qml`** (Create): Collapsed drawer for unpinned installed CLIs once Open Question 3 sets the cap.
21. **`omarchy-mascot/data/omarchy-mascot.desktop`** (Create): Freedesktop launcher with `Exec=omarchy-mascot`, `Categories=Utility;`, `[Desktop Action toggle]` (`--toggle`), and `[Desktop Action doctor]` (`Terminal=true`, `--doctor`).
22. **`omarchy-mascot/tests/test_manifest.cpp` & `test_doctor.cpp`** (Create): Validate all 20 entries in `agents.json`, override merge, malformed rejection, `PATH` timeout fallback, and `--doctor --json` schema.
23. **`omarchy-mascot/README.md`** (Create): Build/install, `--doctor`, Hyprland `--toggle` keybind, manifest schema, and how to add a CLI entry.

### Verification Commands

*   **Build:** `cmake -S omarchy-mascot -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build`
*   **Tests:** `QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure`
*   **Format:** `clang-format --dry-run --Werror omarchy-mascot/src/*.h omarchy-mascot/src/*.cpp omarchy-mascot/src/adapters/*.h omarchy-mascot/src/adapters/*.cpp omarchy-mascot/tests/*.cpp`

*Drafted and revised with EGM*
