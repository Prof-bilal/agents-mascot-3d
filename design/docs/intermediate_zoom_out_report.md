# Stage 8: Intermediate Zoom Out Review (`intermediate_zoom_out_report.md`)

**Target:** `/home/abullah/agents-mascot-3d/design/docs/omarchy-agent-mascot.md`  
**Prior Reports Audited:** `zoom_out_report.md`, `comprehension_report.md`, `critic_report.md`  
**Reviewer:** `egm-zoom-out` (`zoom-out-standard`)

---

## 1. Are Stages 5–7 Pulling the Design Toward Unnecessary Complexity?

Yes. Several recommendations add speculative infrastructure before Spike 1 proves a single Qt Quick 3D mascot works cleanly on Hyprland:

* **Version-keyed capability probing cache & `--help` heuristics** (Stage 5 Part 2 #4): Premature caching for a 20-CLI catalog that should not precede 1–3 working CLIs.
* **Per-mascot `wlr-layer-shell` surfaces + transient full-screen drag surface promotion** (Stage 5 Part 2 #2): Architectural rewrite before measuring whether one surface breaks under fractional scaling.
* **CPU-baked 2.5D `Low` mode + deferred `QtQuick3D` init** (Stage 5 Part 2 #1): Reintroduces the dual-renderer design rejected in Alternative B and adds a first-drag hitch.
* **Persistent session map + active Hyprland terminal `cwd` detection chain** (Stage 5 Part 2 #6): Adds emulator-specific IPC scraping and stale-session recovery before the chat bar is validated.
* **Child CPU/stderr-pattern stall detection** (Stage 5 Part 2 #5): Replaces a simple timer with `/proc` polling and regex heuristics when an always-visible `Open in Terminal` button eliminates the problem.
* **Enterprise spec expansion for deferred v1 features** (Stages 6 & 7): Answering every gap by adding override merge rules, `--reload` IPC, 20-CLI tables, multi-monitor hotplug migration, `fish`/`nushell` sentinel parsers, ANSI ring buffers, and log rotation inflates an unvalidated prototype.

## 2. Single Smallest Cut / Sequence to Resolve Blockers Cleanly

1. **Drop the `< 25 MB` / `wl_shm` / released-GPU-context promise and the `Low`/`Full` mode split from v1 Goals.** Replace with one provisional line: measure real idle RSS, CPU, and compositor frame wakeups in Spike 1 before committing to numeric budgets or a second quality mode.
2. **Add a concise `Risks & Mitigations` section** covering real failure modes only: `QtQuick3D` RSS too high (pivot to 2.5D CPU badge), `LayerShellQt`/`setMask` resize-on-grab glitches on Hyprland (gate on Spike 1), subprocess orphans and flag injection (`-pgid` kill + `--`/stdin), and broken CLI flags (fall back to `Open in Terminal`).
3. **Gate the Detailed Plan on Spike 1.** Make Gate 1 a standalone spike (1 mascot, grab/drop/sleep, click-through, RSS measurement on real Hyprland). Defer the 20-CLI manifest, `--doctor`, `DrawerPill.qml`, `Logger`, and Tier A adapter framework until Gate 1 passes and the 4 Open Questions are answered.

## 3. Findings (Prioritized)

1. **[Blocker]** **Spec-inflation trap**: Resolving every Stage 6/7 finding by expanding the spec rather than shrinking v1 scope turns an unvalidated prototype into an over-built architecture.
2. **[Major]** **Dual-renderer regression** (`zoom_out_report.md` Part 2 #1): CPU-baked 2.5D + deferred `QtQuick3D` contradicts Alternative B and doubles rendering QA.
3. **[Major]** **Premature multi-surface rewrite** (`zoom_out_report.md` Part 2 #2): Trades an unmeasured single-surface mask risk for guaranteed multi-surface pointer-transfer, z-order, and collision complexity.
4. **[Major]** **Real correctness/security bugs that MUST stay even in a 1-CLI slice** (`critic_report.md`): `QProcess::terminate()`/`kill()` misses `setsid` children (must signal `-pgid`; `PR_SET_PDEATHSIG` is thread-scoped on Linux); `{prompt}`/`{session_id}` as raw argv risks flag injection and 128 KB arg limits (pass prompts via stdin or after `--`); `$SHELL -lc 'printf ...'` breaks on `fish`/`nushell` or noisy profiles.
5. **[Major]** **Undefined Omarchy baseline & missing 20-CLI list** (`comprehension_report.md` #3, #11, #12): Default terminal, live theme hook, bar, and Tier A shortlist must be pinned before keeping dependent components in the plan.
6. **[Nit]** **Drop persistent `run.log` in v1**: Log to stderr only under `--debug` instead of adding `0700`/`0600` permissions, hashing, and `5 MB × 2` rotation.
7. **[Nit]** **Always-visible `Open in Terminal` button**: Removes the need for `/proc` polling or stderr regex stall heuristics.
