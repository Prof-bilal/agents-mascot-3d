# Omarchy Mascot Arena — 20-Agent Zero-Token Battle & Real Silhouette Plan

* **Author:** Prof-bilal
* **Date:** 2026-12-27
* **Status:** Deep-Scanned Roster & Implementation Plan

---

## 1. Core Guarantees

1. **Zero Token Burn**: All fights, abilities, projectiles, damage calculations, teams, and 10-second knockouts run **100% locally** inside `omarchy-mascot`. Combat never invokes any agent CLI or LLM API. Tokens are only used if you explicitly open the Chat Bar and press `Send`.
2. **User Controls Who Fights**: Default mode is `Peaceful` (desktop companion + drag/drop + chat only). Opening the **Arena Panel** (or `--arena`) lets you pick fighters (**1v1**, **2v2**, **Team vs. Team**, or **Free-For-All**), assign team colors, trigger moves manually, or start/stop local auto-battles.
3. **Real Transparent Silhouettes (No Box/Card Backgrounds)**: Claude Code uses the **exact `Clawd` orange pixel-crab silhouette** (`#D97757`, side arms, four legs, two eye cutouts, **zero** black/white background). Every other agent uses its own transparent silhouette/sprite with crisp pixel rendering and 5 states: `idle`, `walk`, `attack`, `hurt`, `ko` (`X` eyes).

---

## 2. Combat Mechanics (100% Local Simulation)

* **Stats (Normalized from Real Public Roles & Benchmark Strengths)**:
  * `HP` (`85–125`): Endurance / long-horizon stability
  * `ATK` (`10–22` base scale): Coding & reasoning power tier (SWE-bench / Terminal-Bench tier)
  * `SPD` (`1.0–1.5x`): Latency / fast-tier speed multiplier
* **Health Bar**: Thin bar above each fighter while in Arena mode (or on hover).
* **Knockout (`KO`)**: At `0 HP`, the mascot drops flat with **`X` eyes**, bounces once, becomes untargetable for **10.0 seconds** with a visible countdown ring, then pops back up at full `HP`.
* **Teams / Alliances**:
  * `teamId`: `0` = Free-For-All, `1..4` = Team colors (colored ring under feet).
  * Friendly fire is **off** between teammates.
  * Support/heal moves target the lowest-HP ally on the same team.
* **Physics Knockback**: Every attack applies real `(vx, vy)` impulses into our existing `PhysicsEngine`, bouncing fighters off screen walls and the bottom edge with squash/stretch and hurt flash.

---

## 3. Deep-Scanned 20-Agent Roster (Real 2026 Models & Powers)

| # | ID | CLI / Maker | Role | HP | ATK | SPD | Real Models / Tool Abilities (Local Simulation Moves) |
| ---: | :--- | :--- | :--- | ---: | ---: | ---: | :--- |
| 1 | `claude` | Claude Code (Anthropic) | Heavy Bruiser | 115 | 21 | 1.15 | **Haiku 5.5** (fast dash jab), **Sonnet 5.6** (energy slash), **Opus 5.6** (heavy slam + knockback), **Fable 5.2** (ultimate golden beam) |
| 2 | `codex` | Codex CLI (OpenAI) | Orbital Striker | 115 | 21 | 1.12 | **Luna** (quick bolt), **GPT-6.1 Terra** (balanced strike), **GPT-6.2 Sol** (solar flare AoE), **GPT-6.3 Astra** (persistent orbital beam) |
| 3 | `agy` | Antigravity CLI (Google) | Orchestrator | 110 | 20 | 1.25 | **Gemini Helium** (swarm dash), **Gemini Hydrogen** (rapid multi-hit), **Gemini Neon** (balanced blast), **Gemini Carbon** (deep-horizon beam) |
| 4 | `grok` | Grok CLI (xAI) | Burst Striker | 105 | 20 | 1.28 | **Grok 4.20** (live-search bolt), **Grok 4.5** (reasoning burst), **Grok 4.7** (high-contrast shockwave) |
| 5 | `qwen` | Qwen Code (Alibaba) | Efficient Duelist | 100 | 18 | 1.32 | **Qwen3-Coder-30B-A3B** (swift cut), **Qwen3-Coder-Next (80B/3B MoE)** (combo flurry), **Qwen3-Coder-480B** (heavy cleave) |
| 6 | `devin` | Devin (Cognition) | Team Tactician | 110 | 19 | 1.15 | **SWE-2 Flash** (quick dart), **SWE-2.1** (precision strike), **Fusion Pairing** (team attack buff + shield pulse) |
| 7 | `kimi` | Kimi (Moonshot AI) | Swarm Mage | 105 | 19 | 1.10 | **Kimi K2** (muon strike), **Kimi K2.6** (agent swarm volley), **Kimi K3.1 Pro** (1M-context nova wave) |
| 8 | `amp` | Amp (Amp Frontier) | Multi-Model Ace | 110 | 20 | 1.18 | **Orb Shield** (brief block/heal), **Opus 5.6 Route** (heavy slash), **Astra Route** (orbital finisher) |
| 9 | `kiro-cli` | Kiro CLI (AWS) | Tank / Bastion | 120 | 19 | 1.05 | **Kiro Crew** (ally barrier), **Sol Tier** (flare burst), **Fable Tier** (heavy slam) |
| 10 | `copilot` | GitHub Copilot CLI | All-Rounder | 105 | 18 | 1.15 | **Plan Mode** (focus buff), **Autopilot** (3-hit dash), **Model Swap** (adaptive bolt) |
| 11 | `opencode` | OpenCode | BYOK Striker | 100 | 17 | 1.22 | **Plan Agent** (shield/dodge), **Build Agent** (twin slash), **LSP Strike** (targeted bolt) |
| 12 | `crush` | Crush (Charm) | Stylish Agile | 95 | 17 | 1.30 | **Lip Gloss** (flash stun), **MCP Link** (chain bolt), **ACP Slash** (angled dash) |
| 13 | `dsh` | DeepSeek Harness (`dsh`) | Plugin Strategist | 105 | 19 | 1.18 | **DeepSeek-V4 Low** (quick jab), **DeepSeek-V4 High** (piercing shot), **DeepSeek-V4 Max** (Cordis overload slam) |
| 14 | `muse` | Muse Code (Meta) | Dual-Agent Fighter | 105 | 19 | 1.20 | **Muse Spark** (rapid bolt), **Muse Wonder** (heavy arc), **/grill** (defense-shred wave) |
| 15 | `mcode` | MiniMax Code (`mcode`) | Coordinator | 100 | 18 | 1.18 | **Headless Exec** (fast shot), **Bunny Coordinator** (ally heal + dash), **Space Split** (twin clone strike) |
| 16 | `commandcode` | Command Code | Efficiency Ninja | 95 | 17 | 1.35 | **Cache Hit (99%)** (instant double jab), **Taste-1** (counter parry), **Tool Recovery** (micro-heal) |
| 17 | `freebuff` | Freebuff / Codebuff | Trio Support | 95 | 16 | 1.25 | **Planner** (mark target), **Editor** (quick slice), **Reviewer** (self-heal pulse) |
| 18 | `kilo` | Kilo Code CLI | Gateway Ranger | 100 | 17 | 1.22 | **500-Model Volley** (random burst), **Local Ollama** (zero-cost jab), **Leaderboard Pick** (crit shot) |
| 19 | `omp` | Oh My Pi (`omp`) | Heavy Engineer | 110 | 18 | 1.08 | **LSP Rename** (disrupt dash), **Debugger Attach** (slow/stun), **Sub-Agent Assist** (ally buff) |
| 20 | `pi` | Pi Coding Agent | Minimalist Monk | 90 | 16 | 1.38 | **Read** (dodge/evade), **Write** (quick strike), **Edit** (precision cut), **Bash** (knockback kick) |

---

## 4. Implementation Steps (Clean, Zero Token Risk)

1. **Step 1 — Real Transparent `Clawd` + Clean Agent Silhouettes**:
   * Replace `omarchy-agent-claude.svg` lookup with a crisp built-in transparent pixel-art **`Clawd` SVG** (`data/sprites/claude.svg`, matching your exact screenshot with zero black/white background).
   * Add crisp transparent pixel/vector sprites for `codex`, `agy`, `grok`, `qwen`, and `opencode` (with transparent-background SDF lighting for the rest).
   * Add `smooth: false` nearest-neighbor rendering for pixel sprites so `Clawd` stays razor sharp.
2. **Step 2 — `ArenaEngine` (Local Zero-Token Combat)**:
   * Add `hp`, `maxHp`, `koTimerSec` (`10.0`), `teamId`, `facing`, `attackCooldownMs`, projectile/beam list, and floating damage numbers.
   * Zero API/CLI calls anywhere in `ArenaEngine`.
   * Reuses `PhysicsEngine` for all gravity, wall bounce, and knockback impulses.
3. **Step 3 — Declarative Abilities in `data/agents.json`**:
   * Add `stats` (`hp`, `atk`, `spd`) and `abilities` (`name`, `kind`, `damage`, `knockback`, `cooldown_ms`, `color`) for all 20 agents from the table above.
4. **Step 4 — Arena Picker UI (User Controls Who Fights)**:
   * Minimal floating selector to pick **Peaceful** vs **Arena**, assign **Team 1 / Team 2 / FFA**, select which fighters enter the ring, and manually trigger abilities (or let local AI auto-spar).
   * Add `test_arena.cpp` verifying HP drop, 10 s KO immunity + revive, friendly-fire suppression, and zero subprocess calls.
