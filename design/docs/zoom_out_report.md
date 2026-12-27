# Stage 5: Initial Zoom Out Review (`zoom_out_report.md`)

**Target:** `/home/abullah/agents-mascot-3d/design/docs/omarchy-agent-mascot.md` (lines 1–340)  
**Reviewers:** `egm-zoom-out` (`zoom-out-standard`), `egm-inventive-catalyst` (`Mode: REVIEW`)  
**GoldfishContext:** `[]`

---

## Part 1: Zoom Out Review (`egm-zoom-out`)

### 1. [Blocker] Unreconciled Architecture vs. Memory Target Contradiction (`wl_shm` & `< 25 MB RSS`)
* **Affected Scope:** Goals (line 26), Technical Plan §3 (lines 122–123), Non-Functional Requirements (line 191), Alternatives E & F (lines 212–219).
* **Simplicity Rationale:** Sets a hard goal of `< 25 MB RSS in Low mode (with cached wl_shm resting bitmaps and released GPU context where supported)` and `< 60 MB RSS in Full mode`, yet commits to a single C++ binary linking `Qt6::Core`, `Qt6::Gui`, `Qt6::Quick`, `Qt6::Quick3D`, `Qt6::Svg`, and `LayerShellQt::Interface`. Qt Quick 3D + QML + Mesa/EGL driver memory routinely exceeds 25 MB (and often 60 MB) at baseline before loading textures. Nothing in `OverlayController`, `MascotBalloon.qml`, or `SdfPillowGeometry` designs tearing down the Qt Quick 3D scene graph, releasing EGL, and swapping to `wl_shm`. Either drop the `< 25 MB` / `wl_shm` contract now, or validate real Qt Quick 3D resting RSS before designing the rest of the application.

### 2. [Major] Premature 20-CLI Catalog & Tooling Bloat Before Validating 1 Mascot
* **Affected Scope:** Overview (line 12), Goals (lines 27, 32), Technical Plan §4 (lines 126–144), Retained Fallback Options (lines 222–223), Detailed Plan items #2, #9, #10, #14 (`DrawerPill.qml`).
* **Simplicity Rationale:** Retained Fallback Options admit daily usage hasn't confirmed whether floating physics mascots help or distract, yet the spec prescribes a 20-entry `agents.json` catalog, `schema_version: 1`, user override merging, async `--version` probing, `DrawerPill.qml`, and `--doctor` with `--json` output. A minimal v1 slice is 1–3 configured CLIs with zero drawer pill and zero override-merge schema.

### 3. [Major] Hidden Complexity in Dynamic Full-Screen `LayerShellQt` Input Regions
* **Affected Scope:** Technical Plan §1 (lines 100–108), Detailed Plan item #5 (`OverlayController`).
* **Simplicity Rationale:** Treats a single full-screen `wlr-layer-shell` surface with dynamic `QWindow::setMask(QRegion)` (expanding/collapsing between rest and drag) as a straightforward wrapper. On Hyprland with fractional scaling and Qt Quick 3D, remasking/resizing a layer-shell surface mid-interaction commonly causes dropped pointer grabs, input-region sync lag, or full-screen damage repaints that break `~0% CPU / zero wakeups`. Open Questions 2 and 3 directly shape surface lifecycle yet remain unresolved.

### 4. [Major] Over-Built Chat Bar & Tiered Streaming Machinery ("No Custom Harness" Creep)
* **Affected Scope:** Overview (line 14), Goals (line 30), Technical Plan §5 (lines 146–164), Detailed Plan items #11–#13.
* **Simplicity Rationale:** Claims to avoid building a custom harness, yet specifies a QML chat popover, editable `cwd` chip, pluggable `IStreamAdapter`, golden JSONL fixture tests, Tier A → Tier B degradation, ANSI-stripping `RawTailAdapter`, `(mascot_id, cwd) -> session_id` map, `setsid`/`PR_SET_PDEATHSIG` isolation, stdin EOF, 15-second stall timer, `SIGTERM`/`SIGKILL` escalation, login-shell `PATH` scraping, and structured JSONL logger. For v1 quick prompts, either spawn the terminal directly in the right `cwd` (Tier C) or run one non-interactive command showing raw stdout plus `Open in Terminal`.

### 5. [Major] Speculative `QualityMode` (`Low` / `Full`) Before Measuring One Renderer
* **Affected Scope:** Goals (line 29), Non-Goals (line 39), Technical Plan §2–§3, Detailed Plan items #6, #8, #14.
* **Simplicity Rationale:** Still builds two rendering paths inside one renderer (`Low` vs. `Full` mesh subdivision, unlit vs. rim+specular+shadow+particles, 30 FPS cap vs. refresh rate, cached resting snapshot, `--mode=<low|full>`) before measuring whether a single path fails on target hardware.

### 6. [Major] Custom SDF 3D Heightmap Pipeline Is Unjustified Overhead
* **Affected Scope:** Goals (line 28), Technical Plan §3, Detailed Plan items #7–#8.
* **Simplicity Rationale:** Custom C++ `QQuick3DGeometry` SDF dome generation pulls in `Qt6::Quick3D` just to display a puffy rounded square around a 2D icon. A plain rounded badge with a shaded highlight/normal map (or a static pre-built mesh asset) achieves nearly the same result with far less code.

### 7. [Major] Build Order Inverts Validation Spikes (16 Files Before Kill-Gate Proof)
* **Affected Scope:** Detailed Implementation Plan (lines 230–308), Verification Plan (lines 331–335).
* **Simplicity Rationale:** Places existential spikes after specifying a 16-file CMake/C++ layout. Spike 1 should be the sole Phase 1 deliverable before building manifests, adapters, or logging.

### 8. [Major] Missing Reuse Justification Against Existing Omarchy Components
* **Affected Scope:** Technical Plan (lines 76, 145, 160–168), Detailed Plan items #4, #9, #12, #13.
* **Simplicity Rationale:** Does not check or cite whether existing Omarchy shell/plugin helpers (Quickshell widgets, Hyprland keybind IPC, or Omarchy terminal/theme utilities) already cover part of the desktop integration.

### 9. [Nit] Altitude Drops While Key Product Decisions Remain Open
* **Affected Scope:** Open Questions, Technical Plan §4–§5, Detailed Plan.
* **Simplicity Rationale:** Locks down exact C++ method signatures, Qt API calls, a JSON snippet, a shell one-liner, and a 16-file layout while four product questions remain open.

### 10. [Nit] Unbounded Log Growth & Minor Internal Inconsistencies
* **Goals vs. §3:** Line 26 commits to `cached wl_shm resting bitmaps and released GPU context`, while line 122 treats it as a conditional fallback.
* **Open Question 1 vs. Detailed Plan:** Line 44 asks which 2–4 CLIs get Tier A adapters, while line 274 already hardcodes `ClaudeCodeAdapter.cpp`.
* **Log file:** Appends JSONL indefinitely to `~/.local/state/omarchy-mascot/run.log` with no cap or rotation.
* **Session map:** In-memory only with no mention of invalidating stale/expired sessions, and `cwd` (half the key) is undecided.

---

## Part 2: Inventive Catalyst Review (`egm-inventive-catalyst`)

1. **[Major] Loaded `QtQuick3D` + EGL vs. `< 25 MB` Low Mode** (`Goals`, `Core Component 3`, `Alternatives E & F`)
   * **False Compromise:** Keeping `libQt6Quick3D` and Mesa/NVIDIA EGL mapped in one always-on process while targeting `< 25 MB RSS`. Dropping the GPU context at rest rarely returns mapped driver `.so` pages and heap arenas.
   * **Proposed Resolution:** **Extraction / Taking Out + Preliminary Action** — in `Low` mode, bake SDF pillow lighting into a cached 2D/2.5D bitmap via CPU rasterization so `QtQuick3D`/EGL are never initialized; in `Full` mode, defer `QtQuick3D` initialization until first drag/wake.
   * **Secondary Liabilities:** CPU-baked 2.5D loses real-time dynamic specular parallax on arbitrary tilt; deferred 3D init adds a one-time hitch on first grab.

2. **[Major] Single Union-Masked `LayerShellQt::Window` vs. Multi-Mascot Desktop** (`Core Component 1`, `Main.qml`)
   * **False Compromise:** Sharing one layer-shell window across spaced-out mascots forces either wide transparent surfaces or brittle multi-rect input masks under fractional scaling.
   * **Proposed Resolution:** **Segmentation + Dynamics** — give each resting mascot (and drawer/chat bar) its own snug, exact-sized `wlr-layer-shell` surface with zero transparent gaps; promote only the actively dragged/falling mascot to a transient full-screen drag surface.
   * **Secondary Liabilities:** Higher per-surface overhead in Qt Wayland, harder inter-mascot collision/z-ordering, handoff sync between resting and drag surfaces.

3. **[Major] Destructive `Open in Terminal` Handoff Before `session_id` Exists** (`CUJ 3`, `Core Component 5`, `CliRunner`)
   * **False Compromise:** Clicking `Open in Terminal` kills the active subprocess and assumes a `session_id` was captured; stalling on a first-turn trust/auth/permission prompt silently discards the submitted prompt and partial output.
   * **Proposed Resolution:** **Intermediary + Blessing in Disguise** — retain submitted prompt and streamed stdout/stderr tail across escalation; pass initial prompt (or copy to clipboard with inline notice) when no `session_id` exists, keeping pre-kill output visible in the chat bar.
   * **Secondary Liabilities:** Argv quoting/length differences across CLIs; automatic clipboard writes can clobber user content unless gated or surfaced clearly.

4. **[Major] Unverified Static Manifest for 16–18 Tier B/C CLIs** (`Core Component 4`, `Alternative C`)
   * **False Compromise:** Avoiding 20 hardcoded JSON parsers still leaves 20 static flag recipes (`launch_cmd`, `resume_cmd`, `stream_cmd`) unverified until runtime failure or manual `--doctor`.
   * **Proposed Resolution:** **Self-Service + Beforehand Cushioning** — separate identity fields from invocation recipes, cache version-keyed probe results (invalidated on binary version/mtime change), and invert unknown-flag failures into a one-click fallback to `launch_cmd` in the terminal.
   * **Secondary Liabilities:** Heuristic `--help`/version probing can false-negative; stale cache if binary changes without version bump.

5. **[Nit] Fixed 15-Second Zero-Byte Stall Timer** (`Core Component 5`, `CliRunner`)
   * **False Compromise:** One timer treats blocked stdin, slow reasoning/network TTFB, and dead processes identically.
   * **Proposed Resolution:** **Dynamics** — expose a non-intrusive early `Open in Terminal` button and distinguish active work from silent blocks via child CPU/process state or stderr prompt patterns during active turns only.
   * **Secondary Liabilities:** Minor polling overhead during active turns; can misclassify network-bound reasoning as idle.

6. **[Nit] In-Memory Session Map & Static Default `cwd`** (`Open Question 4`, `Core Component 5`)
   * **False Compromise:** Losing `(mascot_id, cwd) -> session_id` on app restart or `--toggle` kills continuity while CLIs persist sessions on disk.
   * **Proposed Resolution:** **Preliminary Action + Dynamics** — persist `(mascot_id, cwd) -> session_id` and last-used `cwd` under `~/.local/state/omarchy-mascot/`, using a precedence chain (active Hyprland terminal `cwd` → last-used `cwd` for that mascot → pinned fallback).
   * **Secondary Liabilities:** Stale session IDs require fallback to a new session on resume error; active terminal `cwd` detection is emulator-specific.
