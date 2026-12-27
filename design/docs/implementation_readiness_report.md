# Stage 9: Implementation Readiness Test (`implementation_readiness_report.md`)

**Target:** `/home/abullah/agents-mascot-3d/design/docs/omarchy-agent-mascot.md` (`DetailedRange`: lines 249–340)  
**Reviewers:** `egm-implementation-readiness` (`implementation-readiness-standard`), `egm-codebase-details` (`implementation-readiness-standard`), `egm-style`  
**GoldfishContext:** `[]`  
**Verdict:** **FAIL** (Blockers must be resolved before implementation can proceed without inventing architecture/contracts)

---

## Blockers (Deduplicated)

1. **Missing `Qt6::Network` link dependency** (`egm-codebase-details`, `egm-style`): `main.cpp` uses `QLocalServer`/`QLocalSocket`, which live in `Qt6::Network`, omitted from `CMakeLists.txt`. Build fails immediately.
2. **Unresolved 20-CLI catalog, Tier A shortlist, and missing `RawTailAdapter` files** (`egm-implementation-readiness`, `egm-codebase-details`, `egm-style`): `agents.json` defers the Tier A shortlist and omits exact CLI entries; `IStreamAdapter` item omits `RawTailAdapter.h/.cpp` and `ClaudeCodeAdapter.h`.
3. **Incomplete `agents.json` schema & `IStreamAdapter` API contract** (`egm-implementation-readiness`, `egm-codebase-details`): No exact JSON schema for Tier A/B/C (`stream_cmd`, `print_cmd`, `{prompt}`, `{session_id}`, `{cwd}` placeholders); no C++ method signatures/event types or Tier B fallback hysteresis/ANSI-strip rules.
4. **Empty `QRegion` click-through trap in `QWindow::setMask()`** (`egm-codebase-details`): On Qt 6 Wayland, `QWindow::setMask(QRegion())` can fall back to full-surface input acceptance instead of click-through. Must hide window, use `Qt::WindowTransparentForInput`, or set explicit empty Wayland input region.
5. **POSIX `PR_SET_PDEATHSIG` race, missing `-pgid` kill, pipe deadlock & partial stdout chunking** (`egm-codebase-details`): Must check `getppid() == parentPid` in async-signal-safe `setChildProcessModifier()`, call `::kill(-pid, SIGTERM)` → grace timeout → `SIGKILL`, read `stderr` to prevent 64 KB pipe deadlock, and line-buffer `stdout` before `parseLine()`.
6. **Missing `--json` CLI flag & headless Wayland probing dependency for `--doctor`** (`egm-implementation-readiness`, `egm-codebase-details`): `main.cpp` omits `--json`; `CMakeLists.txt` lacks `wayland-client` (or equivalent) to check `zwlr_layer_shell_v1` without a GUI window.
7. **Missing live Omarchy theme loader/watcher & file path** (`egm-implementation-readiness`, `egm-codebase-details`): `Main.qml` expects live Omarchy theme binding, but no source path, format, watcher class, or fallback colors are listed in the project layout.
8. **Build command path mismatch & missing phasing/checkpoints** (`egm-implementation-readiness`, `egm-codebase-details`): `cmake -B build ...` omits `-S omarchy-mascot`; `clang-format --dry-run --Werror` omits file list and `.clang-format`; plan is a flat 16-item list with no incremental build/test phases.

---

## Majors (Key Findings by Reviewer)

* **`CMakeLists.txt` minimums, static core lib, warning flags & install dirs** (`egm-implementation-readiness`, `egm-codebase-details`, `egm-style`): Add minimum Qt6/CMake/`LayerShellQt` versions, `qt_standard_project_setup()`, `GNUInstallDirs` paths, `-Wall -Wextra -Wpedantic`, and a static `omarchy_mascot_core` library so tests do not link `main.cpp`.
* **`main.cpp` single-instance socket & `--mode` defaults** (`egm-implementation-readiness`, `egm-codebase-details`, `egm-style`): Specify `$XDG_RUNTIME_DIR/omarchy-mascot.sock`, stale socket cleanup on `SIGKILL`, `--toggle` behavior with no running instance, `--mode` default, and `LayerShellQt::Shell::useLayerShell()` *before* `QGuiApplication`.
* **`OverlayController` Wayland config & coordinate space** (`egm-implementation-readiness`, `egm-style`): Specify layer level (`Top`/`Overlay`), anchors, namespace, multi-monitor selection, logical vs. device pixel space for `setInputRects(QVector<QRect>)`, and empty-region behavior.
* **`PhysicsEngine` constants & QML API** (`egm-implementation-readiness`, `egm-codebase-details`, `egm-style`): Specify fixed `dt`, accumulator clamp, gravity/drag/restitution/hurt thresholds, `epsilon`, resize clamping, and why `QualityMode` lives on `PhysicsEngine`.
* **`SdfPillowGeometry` & `View3D` instancing** (`egm-implementation-readiness`, `egm-codebase-details`, `egm-style`): Specify vertex normals, `setBounds()`, `update()` on subdivision change, SDF dome formula/corner radius/height/subdivision counts, and **single shared `View3D` vs. per-mascot `View3D`** (per-mascot creates one offscreen 3D surface per mascot!).
* **`IconTextureProvider` thread safety & URI contract** (`egm-implementation-readiness`, `egm-codebase-details`): `requestImage()` runs on a worker thread—mandate `QQuickImageProvider::Image` (`QImage`/`QPainter`/`QSvgRenderer` only, never `QPixmap`/`QIcon::fromTheme()` without main-thread guard), mutex/immutable snapshot, URI scheme, padding, and monogram styling.
* **`ManifestLoader` override merge & non-POSIX `$SHELL`** (`egm-implementation-readiness`, `egm-codebase-details`, `egm-style`): Define override granularity, `XDG_CONFIG_HOME` fallback, explicit shim dirs, async `--version` timeout, and `fish`/`nushell`/unset-`$SHELL` handling.
* **`CliRunner` terminal handoff & session lock race** (`egm-implementation-readiness`, `egm-codebase-details`, `egm-style`): Wait for old process group exit before spawning `$TERMINAL`, specify `$TERMINAL` fallback and emulator flag syntax, inject resolved login-shell `PATH` into child env, and define stall timer config source.
* **Test suite gaps** (`egm-implementation-readiness`, `egm-codebase-details`): Replace `fixtures/*.jsonl` glob with concrete fixture filenames; add a mock/stub CLI helper for `test_runner.cpp`; add unit tests for `OverlayController`, `IconTextureProvider`, `SdfPillowGeometry`, `Doctor`, and `Logger`.
* **Uncalibrated spike pass criteria & QML UX gaps** (`egm-implementation-readiness`, `egm-style`): Set measurable CPU/RSS decision rules for Spike 1 and visual pass criteria for Spike 2; specify single vs. multi chat bar, `Enter`/`Shift+Enter`/`Escape`, click-vs-drag threshold, pinned cap count, and bounded output buffer.

---

## Nits (Summary)
* `Logger`: Respect `XDG_STATE_HOME`, `0600` perms, `QMutex`, exact JSONL keys/ISO-8601 timestamp, rotation/size cap.
* `.desktop` entry: Specify exact `Exec=`/`Icon=`/`Categories=` and wrap `--doctor` with `Terminal=true` or terminal launcher.
* `CliRunner`: Canonicalize `cwd` before session-map lookup; specify `closeWriteChannel()` timing on `started()`.
* `OverlayController`: Clarify reliance on `QScreen::availableGeometry()` (not direct compositor exclusive-zone query).
* `qml/`: State whether `qmldir` is generated by `qt_add_qml_module`.
* `Verification Plan`: Use `QT_QPA_PLATFORM=offscreen` for headless `ctest`; specify `/proc/<pid>/status` `VmRSS` / `smem` PSS commands; replace `kill-switch` with `toggle`/`hide/show` consistently.
