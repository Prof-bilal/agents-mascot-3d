# Consolidated EGM Review Report (`consolidated_review_report.md`)

**Target Document:** [omarchy-agent-mascot.md](file:///home/abullah/agents-mascot-3d/design/docs/omarchy-agent-mascot.md)  
**Mode:** Uninterrupted Full Flow (Stages 5 → 6 → 7 → 8 → 9)  
**GoldfishContext:** `[]`  
**Stage Reports:**
* Stage 5: [zoom_out_report.md](file:///home/abullah/agents-mascot-3d/design/docs/zoom_out_report.md)
* Stage 6: [comprehension_report.md](file:///home/abullah/agents-mascot-3d/design/docs/comprehension_report.md)
* Stage 7: [critic_report.md](file:///home/abullah/agents-mascot-3d/design/docs/critic_report.md)
* Stage 8: [intermediate_zoom_out_report.md](file:///home/abullah/agents-mascot-3d/design/docs/intermediate_zoom_out_report.md)
* Stage 9: [implementation_readiness_report.md](file:///home/abullah/agents-mascot-3d/design/docs/implementation_readiness_report.md)

---

## Executive Verdict

**Hold full implementation — run a minimal Spike 1 first and resolve the core contradictions.**

The design's central problem (separating a lightweight Omarchy desktop mascot overlay from the installed agent CLI harness) is clear, but **all five review stages converged on the same structural flaw**: the document specifies a 16-file, 20-CLI, multi-tier architecture *before* proving that one Qt Quick 3D + LayerShellQt mascot meets idle RSS and Hyprland click-through safety requirements. Meanwhile, Stage 8 flagged a **spec-inflation trap**—do *not* fix Stages 6/7/9 by writing a bigger enterprise spec for deferred v1 features. Cut scope to a gated Spike 1 + small v1 slice, and fix the real correctness/security bugs that apply even with 1 CLI.

---

## Prioritized Action Items

### 🔴 Blockers (Must Fix Before Coding)

| ID | Action Item | Why It Blocks |
| --- | --- | --- |
| **B1** | **Reconcile `< 25 MB RSS` / `wl_shm` goal with Qt Quick 3D + EGL** | Goals promise `< 25 MB RSS` via `wl_shm` and released GPU context, while Alternative E rejected raw `wl_shm` and Qt Quick 3D + Mesa/EGL baseline RSS routinely exceeds 25 MB. Drop the unbacked `< 25 MB`/`wl_shm` promise and `Low`/`Full` split until Spike 1 measures real resting RSS on Hyprland. |
| **B2** | **Gate the Detailed Plan on Spike 1 (incremental phasing)** | Replace the flat 16-file build list with Phase 1 (Spike 1: 1 mascot, `LayerShellQt` click-through, grab/drop/sleep, RSS measurement on real Hyprland) before committing to the 20-CLI catalog, `--doctor`, `DrawerPill.qml`, `Logger`, and Tier A adapter framework. |
| **B3** | **Add a dedicated `Risks & Mitigations` section** | Required by `feature-spec-standard.md`. Consolidate compositor incompatibility, RSS overrun, CLI flag churn, orphan subprocesses, option injection, and multi-monitor risks into one section. |
| **B4** | **Fix POSIX subprocess cleanup, pipe deadlock & stdout line buffering (`CliRunner`)** | `QProcess::terminate()`/`kill()` misses `setsid` grandchildren (must signal `-pgid`); `PR_SET_PDEATHSIG` has a fork race and is thread-scoped (verify `getppid()` + spawn from long-lived thread); unread `stderr` deadlocks at 64 KB; `readyReadStandardOutput()` splits mid-line/UTF-8. |
| **B5** | **Fix argument/option injection & `MAX_ARG_STRLEN` (`{prompt}` / `{session_id}`)** | `QProcess::start(program, args)` blocks shell injection, not flag injection (`-h`, `--dangerously-skip-permissions`) or the 128 KB argv limit. Validate `{session_id}` with an allowlist regex (no leading `-`); pass prompts via stdin (then EOF) or after `--`. |
| **B6** | **Lock the v1 CLI list / Tier A shortlist & exact manifest schema** | Cannot implement `agents.json`, `IStreamAdapter`, `RawTailAdapter`, or fixture tests while 18 of 20 CLIs, the Tier A shortlist, and Tier B/C manifest fields remain TBD. |
| **B7** | **Fix `CMakeLists.txt` build blockers (`Qt6::Network`, `-S omarchy-mascot`, `clang-format`)** | `QLocalServer`/`QLocalSocket` require `Qt6::Network`; `cmake -B build` fails without `-S omarchy-mascot`; `clang-format --dry-run --Werror` needs file paths and a `.clang-format` file. |
| **B8** | **Fix empty-`QRegion` click-through trap in `OverlayController`** | On Qt 6 Wayland, `QWindow::setMask(QRegion())` can fall back to full-surface input capture. Hide the overlay or apply `Qt::WindowTransparentForInput` / explicit empty Wayland region when zero interactive rects exist. |
| **B9** | **Resolve `--json` / headless Wayland probe (`Doctor`) & Omarchy theme source (`Main.qml`)** | `main.cpp` omits `--json`; `Doctor` lacks `wayland-client` for headless `zwlr_layer_shell_v1` probing; `Main.qml` references "live Omarchy theme binding" with no loader class, file path, or fallback colors. |

### 🟡 Majors (Fix During Design Revision / Before Phase 2)

| ID | Action Item | Details |
| --- | --- | --- |
| **M1** | **Avoid spec inflation (Stage 8 guard)** | Do *not* build version-keyed capability probe caches, per-mascot multi-surface drag promotion, dual CPU-baked 2.5D + `QtQuick3D` renderers, `/proc` stall polling, or persistent `run.log` rotation before Spike 1 passes. Keep `Open in Terminal` always visible during active turns. |
| **M2** | **Layer-shell resize-on-grab race, layer assignment & multi-monitor rules** | Expanding `zwlr_layer_surface_v1` on grab triggers a compositor `configure` round-trip (dropped grabs on fast flicks). Pick `Top` vs `Overlay` explicitly, define fullscreen/lockscreen behavior, multi-monitor selection, and `KeyboardInteractivityOnDemand` dismissal (`Esc`, click-outside, workspace switch). |
| **M3** | **Fix non-POSIX `$SHELL -lc` PATH lookup** | Fails on `fish`/`nushell` and gets corrupted by MOTD/banners. Close stdin, handle shell-specific syntax, use sentinel delimiters, kill PGID on 2 s timeout, and specify fallback when `$SHELL` is unset. |
| **M4** | **Preserve prompt & tail on destructive `Open in Terminal` handoff** | Wait for old PGID exit (avoid session-lock race), specify `$TERMINAL` fallback + emulator flag contract, and keep submitted prompt/partial tail when no `session_id` was captured yet. |
| **M5** | **Use one shared `View3D` (not per-mascot `View3D`) & complete `SdfPillowGeometry`** | Per-mascot `View3D` allocates one offscreen 3D surface per mascot. Specify vertex normals, `setBounds()`, `update()`, SDF dome math, corner radius, and subdivision counts. |
| **M6** | **Enforce `IconTextureProvider` worker-thread safety** | `requestImage()` runs off the GUI thread: mandate `QQuickImageProvider::Image` (`QImage`/`QPainter`/`QSvgRenderer` only; no `QPixmap`/`QIcon::fromTheme()` without main-thread guard) + immutable snapshot/mutex. |
| **M7** | **Specify bounded stdout/stderr buffers & chunk-safe ANSI stripping** | Cap displayed tail (e.g., 512 KB–1 MB) and JSONL line length (e.g., 256 KB) to avoid OOM/UI freeze on runaway CLI output. |
| **M8** | **Call `LayerShellQt::Shell::useLayerShell()` before `QGuiApplication` & fix socket cleanup** | Specify `$XDG_RUNTIME_DIR/omarchy-mascot.sock`, stale socket removal on crash/`SIGKILL`, `--toggle` cold-start behavior, and `--mode` default. |
| **M9** | **Add static core lib (`omarchy_mascot_core`), mock CLI stub & missing unit tests** | Allow unit tests to link production classes without `main.cpp`; replace `fixtures/*.jsonl` glob with explicit filenames; add tests for `OverlayController`, `IconTextureProvider`, `SdfPillowGeometry`, `Doctor`, `Logger`, and stub-based `test_runner.cpp`. |
| **M10** | **Pin unresolved Open Questions & Omarchy baseline** | Define Omarchy (context/links), default terminal, bar, native stack, workspace stickiness, pinned cap, default `cwd` policy, and mid-turn `cwd`-edit behavior. |
| **M11** | **Check Omarchy reuse options before building standalone infrastructure** | Verify whether existing Omarchy shell/plugin helpers (Quickshell, Hyprland IPC, theme/terminal helpers) replace any custom IPC or launcher code. |

### 🟢 Nits (Polish When Editing Doc)

| ID | Action Item |
| --- | --- |
| **N1** | Fix terminology: `orphaned process` (not `zombie process` in CUJ 3); wall-clock `500 ms` settle duration (not `N frames`); `toggle`/`hide/show` (not `kill-switch`). |
| **N2** | Remove undefined/forward references (`Spike 1` before definition, unlinked `concepts_brief.md`, unintroduced `notifications`, `SDF` used before expansion). |
| **N3** | Drop persistent `run.log` in v1 (stderr under `--debug` only), or specify `XDG_STATE_HOME`, `0600` perms, `QMutex`, prompt-echo redaction, and rotation. |
| **N4** | Calibrate subjective/unquantified claims (`playful`, `excessive`, `hundreds of MB`, `single-digit MB`, `~0%` vs `0%` CPU, `doubles visual QA`), tighten Overview phrasing, and remove filler adverbs (`cleanly`, `strictly`, `straight`, `subtle`, `gentle`, `minimal`). |
| **N5** | Move `Retained Fallback Options` out of `Alternatives Considered` (restores Pros/Cons/Rejection symmetry); harmonize horizontal dividers; align `Alternative D` rejection attribution. |
| **N6** | Add `.desktop` `Terminal=true` or wrapper for `--doctor`, `QT_QPA_PLATFORM=offscreen` for headless `ctest`, exact RSS measurement commands (`VmRSS` / `smem` PSS), HiDPI `devicePixelRatio` icon scaling, and state whether `qmldir` is auto-generated by `qt_add_qml_module`. |
| **N7** | Clarify physics constants (`dt`, accumulator clamp, gravity/drag/restitution/hurt threshold, epsilon), drag-vs-click threshold, `Enter`/`Shift+Enter`/`Escape` keys, `cwd` canonicalization, and `QScreen::availableGeometry()` vs. compositor exclusive zone. |

---

## Traceability Matrix (Raw Stage Findings → Consolidated Items)

| Stage / Reviewer | Raw Finding Summary | Mapped Action Item(s) |
| --- | --- | --- |
| **S5 `zoom-out`** | #1 `< 25 MB` / `wl_shm` vs. Qt Quick 3D | **B1** |
| **S5 `zoom-out`** | #2 Premature 20-CLI catalog & tooling bloat | **B2, B6** |
| **S5 `zoom-out`** | #3 Dynamic full-screen `LayerShellQt` input regions | **B2, M2** |
| **S5 `zoom-out`** | #4 Over-built chat bar / "no harness" creep | **B2, M1** |
| **S5 `zoom-out`** | #5 Speculative `Low`/`Full` modes before measuring 1 | **B1, B2** |
| **S5 `zoom-out`** | #6 Custom SDF 3D pipeline overhead | **B1, M1, M5** |
| **S5 `zoom-out`** | #7 Build order inverts validation spikes | **B2** |
| **S5 `zoom-out`** | #8 Missing Omarchy reuse check | **M11** |
| **S5 `zoom-out`** | #9–#10 Altitude drops, log growth, inconsistencies | **B6, N2, N3, N7** |
| **S5 `inventive`** | #1 Loaded `QtQuick3D` vs. `< 25 MB` | **B1, M1** (dual-renderer rejected by S8) |
| **S5 `inventive`** | #2 Single union-masked window vs. multi-mascot | **M1, M2** (multi-surface deferred by S8) |
| **S5 `inventive`** | #3 Destructive `Open in Terminal` before `session_id` | **M4** |
| **S5 `inventive`** | #4 Unverified static manifest for Tier B/C | **B6, M1** (probe cache deferred by S8) |
| **S5 `inventive`** | #5–#6 Fixed 15 s stall timer; in-memory session map | **M1, N7** |
| **S6 `comprehension`** | #1 `wl_shm`/`concepts_brief.md` | **B1, N2** |
| **S6 `comprehension`** | #2–#4 `agents.json` schema, 20 CLIs, adapter registry | **B6** |
| **S6 `comprehension`** | #5–#6 Layer-shell resize; `--toggle` IPC / `--mode` | **M2, M8** |
| **S6 `comprehension`** | #7–#10 `setsid`/`$TERMINAL`; override merge; `--json`; multi-monitor | **B4, B9, M2, M4, M10** |
| **S6 `comprehension`** | #11–#13 Open Questions assumed; Omarchy undefined; hurt/`View3D` idle | **M5, M10** |
| **S6 `comprehension`** | #14–#19 SDF, Spike 1, `version_args`, `.clang-format`, links, focus wording | **B7, N1, N2, N6** |
| **S7 `design`** | #1–#2 Missing `Risks & Mitigations`; `< 25 MB` vs. Qt Quick 3D | **B1, B3** |
| **S7 `design`** | #3–#4 Layer-shell resize race/layer/multi-mon; `setMask`/dismissal | **B8, M2** |
| **S7 `design`** | #5–#6 Non-POSIX `$SHELL -lc`; arg injection / `MAX_ARG_STRLEN` | **B5, M3** |
| **S7 `design`** | #7–#8 `setsid`/`PR_SET_PDEATHSIG`/`-pgid`; unbounded buffers | **B4, M7** |
| **S7 `design`** | #9–#10 `$TERMINAL` flags; log privacy/rotation | **M4, N3** |
| **S7 `design`** | #11–#16 Sleep units, HiDPI, stall timer, `--reload`, Open Qs, schema checks | **M10, N1, N6, N7** |
| **S7 `structural`** | #1 Missing `Risks & Mitigations` | **B3** |
| **S7 `structural`** | #2–#5 Goal contradiction; dangling refs; diagram asymmetry; Tier B/C schema | **B1, B6, N2** |
| **S7 `structural`** | #6–#9 Fallback symmetry, Open Q3, dividers, Alt D | **N5** |
| **S7 `style`** | #1 Uncalibrated RSS/CPU targets | **B1, N4** |
| **S7 `style`** | #2–#9 Problem/Alt claims, zombie vs orphan, `setsid`, security caveat, vague terms, `notifications` | **B4, N1, N2, N4** |
| **S7 `style`** | #10–#12 Overview phrasing, filler words, passive voice | **N4** |
| **S8 `zoom-out`** | #1–#3 Spec-inflation trap; dual-renderer & multi-surface pushback | **B2, M1** |
| **S8 `zoom-out`** | #4 Keep real bugs (`-pgid`, injection, non-POSIX `$SHELL`) | **B4, B5, M3** |
| **S8 `zoom-out`** | #5–#7 Undefined baseline; drop `run.log`; always-visible `Open in Terminal` | **M1, M10, N3** |
| **S9 `impl-readiness`** | #1–#6 20 CLIs/Tier A, schema, `IStreamAdapter`, `--json`/Wayland, theme, phasing | **B2, B6, B9** |
| **S9 `impl-readiness`** | #7–#16 CMake, Physics, Overlay, SDF, Icon, Manifest, CliRunner, `main.cpp`, tests, QML | **B7, M4, M5, M6, M8, M9, N7** |
| **S9 `impl-readiness`** | #17–#20 Logger, `.desktop`, spikes, `qmldir` | **N3, N6** |
| **S9 `codebase`** | #1–#5 `Qt6::Network`, empty `QRegion`, CMake path, `--json`, POSIX race/pipe | **B4, B7, B8, B9** |
| **S9 `codebase`** | #6–#16 `RawTailAdapter`, theme watcher, image thread safety, `useLayerShell()`, `$SHELL`, session lock, `View3D`, socket cleanup, core lib, CMake mins | **B6, B9, M3, M4, M5, M6, M8, M9** |
| **S9 `codebase`** | #17–#22 `availableGeometry`, Logger, `.desktop --doctor`, `cwd`, offscreen tests, icon edge cases | **N3, N6, N7** |
| **S9 `style`** | #1 Unresolved Tier A shortlist / `RawTailAdapter` path | **B6** |
| **S9 `style`** | #2–#9 `Qt6::Network`, socket, mask coords, physics/SDF/manifest/runner/spikes | **B7, B8, M4, M5, M8, N6, N7** |
| **S9 `style`** | #10–#13 `.desktop`, `Doctor` exit codes, `run.log`, QML sizes, `toggle` term | **N1, N3, N6** |
