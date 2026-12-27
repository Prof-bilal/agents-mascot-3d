# Stage 7: Critic Review (`critic_report.md`)

**Target:** `/home/abullah/agents-mascot-3d/design/docs/omarchy-agent-mascot.md` (`FeatureRange`: lines 1–248)  
**Reviewers:** `egm-design` (`feature-spec-standard`), `egm-structural` (`feature-spec-standard`), `egm-style`  
**GoldfishContext:** `[]`

---

## Blockers (Deduplicated)

1. **[Blocker] Missing `Risks & Mitigations` section** (`egm-design`, `egm-structural`)
   * `feature-spec-standard.md` requires an explicit `Risks & Mitigations` section covering failure modes, security, scalability limits, and mitigations. Currently fragmented across Component 3 and NFRs.
2. **[Blocker] Unreconciled `< 25 MB RSS` / `wl_shm` target vs. Qt Quick 3D + EGL architecture** (`egm-design`, `egm-structural`, `egm-style`)
   * Goals (line 27) promise `< 25 MB RSS in Low mode (with cached wl_shm resting bitmaps and released GPU context where supported)`, while Alternative E attributes `wl_shm` to the rejected Rust option, Component 3 defers to Spike 1, and CPU idle wording alternates between `~0%` and `0%`. Make RSS targets explicitly provisional pending Spike 1 or specify exact tear-down mechanics.

---

## Majors (Key Findings by Reviewer)

### `egm-design`
* **Layer-shell resize-on-grab race & missing layer/multi-monitor spec**: Resizing a `zwlr_layer_surface_v1` requires a Wayland commit + `configure` round-trip (risking dropped grabs on fast upward flicks). Missing explicit layer (`Top` vs `Overlay` vs `Bottom`), fullscreen suppression, multi-monitor selection, and hot-plug migration.
* **`QWindow::setMask` vs. `wl_surface::set_input_region` & `KeyboardInteractivityOnDemand` dismissal**: Must verify `set_input_region` sync under LayerShellQt on Hyprland and define dismissal rules (`Esc`, click-outside, workspace switch).
* **Non-POSIX `$SHELL -lc` bug & profile contamination**: Fails on `fish`/`nushell`, hangs on interactive prompts, and corrupts `PATH` if login profile prints MOTD/warnings. Use closed stdin, sentinel delimiters, shell-specific branches, and 2-second timeout fallback.
* **Argument/option injection (`{prompt}` / `{session_id}`) & `MAX_ARG_STRLEN` (128 KB)**: Prompts starting with `-` can parse as CLI flags without `--` or stdin `prompt_mode`; unvalidated `{session_id}` extracted from JSONL risks option injection.
* **Subprocess cleanup gaps (`QProcess`, `setsid`, `PR_SET_PDEATHSIG`)**: `QProcess::terminate()`/`kill()` signals only the parent PID, not the `setsid` process group; `PR_SET_PDEATHSIG` is thread-scoped on Linux. Track PGID and signal `-pgid`, spawning from a long-lived thread.
* **Unbounded stdout/stderr buffer & JSONL line length**: Enforce bounded tail ring buffer (512 KB–1 MB), JSONL per-line cap (256 KB), and chunk-safe ANSI stripping.
* **Unspecified terminal-handoff flag contract & concurrency**: Linux terminals differ on cwd/exec flags (`foot`, `kitty`, `alacritty`, `ghostty`). Specify Omarchy launcher contract or lookup table, persistence policy for `(mascot, cwd) -> session_id`, and behavior on mid-turn `cwd` edit.
* **Log privacy & unbounded `run.log`**: Enforce `0700` dir / `0600` log permissions, redact/hash prompt echoes in `last parse error`/stderr unless `--log-prompts`, and add rotation (e.g., 5 MB × 2).

### `egm-structural`
* **Dangling cross-references**: `Spike 1` (referenced lines 148, 204, 245) and `concepts_brief.md` (line 148) are undefined/unlinked in `FeatureRange`.
* **Architecture diagram asymmetry**: `#### 6. Diagnostics & Local Logging` has no box or arrow in the ASCII diagram; diagnostics are split across `#### 4` and `#### 6`.
* **Incomplete manifest schema template**: Shows only Tier A (`claude-code`) with no required/optional field table for Tier B and Tier C.

### `egm-style`
* **Unsourced generalizations & unquantified claims**: Problem statement ("playful desktop presence", "excessive idle memory", "Existing 3D desktop mascot approaches rely on Electron/WebGL") and Alternatives ("hundreds of MB", "single-digit MB") need calibrated wording or citations.
* **Terminology error**: CUJ 3 says `zombie process` where Goals/Component 5 mean `orphaned process` (reaping vs. cleanup).
* **Imprecise `setsid`/`PR_SET_PDEATHSIG` claim** and **tautological security caveat** (`user-edited manifests execute only commands the user already configured locally`).
* **Vague timing/margin/fallback phrases**: `small drag-margin handle`, `where compositor behavior allows`, `N frames (e.g., 500 ms)` mixing units, `waits briefly`.
* **Overbroad icon claim & unintroduced `notifications` reference**: Line 26 mentions `notifications` without defining them anywhere in the spec.

---

## Nits (Deduplicated Summary)
* **Structural**: Move `Retained Fallback Options` out of `Alternatives Considered` (violates Pros/Cons/Rejection symmetry); harmonize horizontal rule dividers; clarify `Open Question 3` (`drawer/stack` vs. assumed `drawer pill`); align `Alternative D` rejection wording with actor-attribution format.
* **Design**: Clarify wall-clock `500 ms` settle duration (not `N frames`); scale icon texture by `devicePixelRatio` (capped e.g. 512 px); clarify 15s stall timer is advisory and resets on output bytes; add `--reload` IPC path; reject unknown `schema_version` / empty argv / missing placeholders in user overrides.
* **Style**: Tighten awkward Overview phrasing ("reacts as hurt", "opens... that opens"), remove filler adjectives/adverbs (`quick`, `lightweight`, `cleanly`, `strictly`, `straight`, `subtle`, `gentle`, `simple`, `small`, `immediately`, `minimal`), fix passive voice, and standardize `installed` vs. `installed?`.
