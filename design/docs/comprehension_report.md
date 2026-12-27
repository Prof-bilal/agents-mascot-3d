# Stage 6: Comprehension Test (`comprehension_report.md`)

**Target:** `/home/abullah/agents-mascot-3d/design/docs/omarchy-agent-mascot.md` (`FeatureRange`: 1–248, `DetailedRange`: 249–340)  
**Reviewer:** `egm-comprehension` (no document standard, no `GoldfishContext`)

---

### High-Level Design (`FeatureRange`, lines 1–248)

This document proposes a lightweight native Wayland desktop overlay for Omarchy (a Hyprland-based desktop environment, not defined in the document) that displays installed AI agent CLIs as interactive, inflatable 3D pillow/badge mascots resting along the bottom edge of the screen. The app reads a declarative JSON catalog (`agents.json`) of 20 agent CLIs, resolves which binaries are installed using a one-time login-shell `PATH` lookup, projects each CLI's existing local 2D icon (or a generated monogram fallback) onto a single shared rounded-square pillow mesh, and lets users grab, drag, and drop the mascots with balloon physics and impact-velocity hurt reactions before settling back to zero-CPU sleep. Clicking a mascot opens a compact floating chat bar that runs the installed CLI directly as a subprocess (no custom agent harness), supporting structured JSONL streaming for 2–4 "Tier A" CLIs, raw stdout/stderr tail for "Tier B", and direct terminal launch for "Tier C", with a one-click `Open in Terminal` handoff that kills any active streaming run and resumes the session in the same working directory (`cwd`). To avoid blocking underlying tiled windows or stealing keyboard focus, the overlay uses `wlr-layer-shell` with a dynamic click-through input region mask and `KeyboardInteractivityNone` except when the chat bar is focused.

**How the existing system works, per this document:** There is no existing mascot codebase; Omarchy/Hyprland users currently run AI agent CLIs solely inside tiled terminals and text launchers, which lacks a lightweight desktop presence and adds directory-navigation friction for quick prompts. Existing 3D desktop mascot approaches rely on Electron/WebGL, which the author considers too heavy in idle memory and GPU usage.

### Detailed Implementation Plan (`DetailedRange`, lines 249–340)

The implementation plan creates a new standalone C++20/CMake project (`omarchy-mascot/`) linking Qt 6 (`Core`, `Gui`, `Quick`, `Quick3D`, `Svg`, `Test`) and `LayerShellQt::Interface`, without modifying any existing Omarchy system files. It organizes the app into a single binary with `main.cpp` (CLI flags and single-instance `QLocalServer`/`QLocalSocket` `--toggle` kill switch), `OverlayController` (layer-shell surface and `QWindow::setMask`), `PhysicsEngine` (shared drag/fall/bounce/hurt/sleep simulation for both `Low` and `Full` modes), `IconTextureProvider` and `SdfPillowGeometry` (2D icon/monogram rasterization onto a procedural 3D pillow mesh), `ManifestLoader` and `Doctor` (catalog validation, login-shell `PATH` lookup, and `--doctor` diagnostics), `IStreamAdapter`/`ClaudeCodeAdapter`/`CliRunner` (subprocess management, stall timer, in-memory session map, and terminal handoff), `Logger` (redacted JSONL logging), and four QML views (`Main.qml`, `MascotBalloon.qml`, `ChatBar.qml`, `DrawerPill.qml`). Verification covers unit tests (`test_physics.cpp`, `test_manifest.cpp`, `test_adapters.cpp` with golden JSONL fixtures, `test_runner.cpp`), compiler warnings and `clang-format --dry-run --Werror`, and three manual validation spikes on a real Omarchy/Hyprland session measuring idle footprint/RSS, icon inflation readability, and streaming-to-terminal handoff.

---

## Findings

1. **[Major]** Memory target, `wl_shm` resting cache, and `concepts_brief.md` reference (lines 29, 144, 147–148, 223–226, 274–285, 313, 334): Goals state `< 25 MB RSS` in `Low` mode with `wl_shm` resting bitmaps and released GPU context, yet Alternative E rejects raw Wayland/`wl_shm` sleep caching and the Detailed Plan specifies no mechanism for `wl_shm` or releasing Qt Quick 3D's EGL context. Line 148 references `concepts_brief.md` with no link or summary.
2. **[Major]** `agents.json` schema & Tier B execution contract (lines 151–169, 179, 258, 289–290): Example schema includes `schema_version`, `stream_cmd`, and `stream_resume_args`, while Detailed Plan item #2 omits them. Neither defines how Tier B's non-interactive flag is represented or where `{prompt}`/`{session_id}` placeholders are valid.
3. **[Major]** Missing list of the 20 agent CLIs (lines 11, 30, 50, 72, 151, 258, 296, 323): Commits to a 20-CLI catalog, yet only names Claude Code and `codex`; the other 18 are unlisted and Tier A shortlist remains open.
4. **[Major]** Adapter registry mapping & `unknown` chunk event (lines 178, 298–300): Never explains how manifest `id` maps to compiled C++ adapters, what happens if a user override sets `adapter_tier: "A"` for an unknown `id`, or how `unknown` events differ from parse errors degrading to Tier B.
5. **[Major]** Layer-shell surface resizing & `set_input_region` mapping (lines 125–128, 269–271): Detailed Plan never describes the expand-on-drag/shrink-on-rest resize lifecycle or whether `QWindow::setMask(QRegion)` maps cleanly to `wl_surface::set_input_region` under `LayerShellQt` on Hyprland.
6. **[Major]** `--toggle` IPC contract & `--mode` default (lines 129, 265–266): No socket path/name, wire message, or behavior when `--toggle` runs with no instance alive. `--mode=<low|full>` has no stated default or persistence rule.
7. **[Major]** Subprocess isolation (`setsid` / `PR_SET_PDEATHSIG`) & `$TERMINAL` handoff invocation (lines 183, 185, 303): Does not specify how `QProcess` configures `setsid`/`PR_SET_PDEATHSIG`, which signal fires, how whole-process-group termination works, what the Omarchy default terminal is, or how differing terminal flag syntaxes (`--working-directory`, `-e`, `--`) are handled.
8. **[Major]** User manifest override merge rules (lines 151, 289–290): Undefined whether user override merges per-entry by `id`, per-field, or full-file, whether users can add/disable entries, or how invalid user files are handled.
9. **[Major]** Unstated `--json` flag & headless `--doctor` behavior (lines 171, 265–266, 294): `main.cpp` omits `--json`, and running `--doctor` without a GUI window leaves unclear how `wlr-layer-shell` capability is probed outside Wayland.
10. **[Major]** Multi-monitor behavior (lines 117, 121, 270): Undefined how active screen is picked, whether mascots cross monitors, or how hotplug/unplug is handled.
11. **[Major]** Unresolved Open Questions assumed implemented in Detailed Plan (lines 46–48, 60, 124, 303, 314–315): `cwd` chip and `DrawerPill.qml` are designed before Open Questions 2–4 are resolved; no cap number, pinning mechanism, or mid-chat `cwd`-edit behavior is defined.
12. **[Major]** Undefined Omarchy-specific concepts (lines 11, 79, 121, 141, 185, 226, 312): Omarchy, live theme binding mechanism, Omarchy bar, Omarchy native stack, and Omarchy default terminal are never defined or linked.
13. **[Major]** "Hurt expression" & idle frame suppression in Qt Quick 3D (lines 29, 136–137, 275, 313): Unclear whether mascots have facial expressions or only tint overlays, and unclear how `View3D` stops scheduling compositor frame callbacks when resting.
14. **[Nit]** `SDF` acronym used before expansion (lines 31, 69, 139).
15. **[Nit]** Forward reference to "Spike 1" (lines 147, 200, 237, 333–334).
16. **[Nit]** `version_args` vs. `--version` wording mismatch (lines 158, 258, 290).
17. **[Nit]** Unlisted `.clang-format` file; unit tests omit `IconTextureProvider`, `SdfPillowGeometry`, `OverlayController`, `Doctor`, and `Logger`; `fixtures/*.jsonl` sourcing/sanitization unstated (lines 249–331).
18. **[Nit]** Missing links for `wlr-layer-shell` and `LayerShellQt`; unquantified physics constants (lines 28, 79, 135–136).
19. **[Nit]** Focus behavior wording in CUJ 2 should clarify that clicking to open the chat bar intentionally requests keyboard focus (lines 28, 60–61, 119).
