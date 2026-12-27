# Deep Research: Unique Agent Powers, Personal Lore & 3-Act Story Director

* **Author:** Prof-bilal
* **Date:** 2026-12-27
* **Status:** Research & Feasibility Blueprint (No Code Changes)

---

## 1. How Much We Can Do (Honest Feasibility Breakdown)

Everything below can run **100% locally inside `omarchy-mascot` with zero API tokens burned**, keeping RAM light (~35–50 MB) and using our existing Qt Quick `Canvas` + `PhysicsEngine` + `ArenaEngine`.

| Capability | Zero-Token Local? | Complexity | What It Actually Feels Like |
| :--- | :---: | :---: | :--- |
| **Unique summon / sub-agent mechanics** (mini-clones flying out & attacking) | YES | Medium | Claude spawns 2 mini `Haiku` crabs; Kimi spawns a 4-dot `Swarm`; MCode spawns a healing `Bunny`. |
| **Distinct weapon physics** (parry, slow/freeze, tether, buff aura, roulette, clone) | YES | Medium | Every agent genuinely plays differently instead of sharing 5 generic attack types. |
| **Per-agent backstory, voice & rival graph** (stored in `agents.json`) | YES | Low | Every agent speaks with its own tone, references its real tools, and remembers its rivals. |
| **Single Story Box → 3-Act Story Director** (no `Civil War` presets, dialogue *before* fighting) | YES | Medium | User types one premise → **Act 1** (accuse/talk, calm screen) → **Act 2** (teams form, fight erupts) → **Act 3** (KO climax & epilogue). |
| **Optional "AI Script Mode"** (only when user explicitly clicks a separate button) | Opt-in Tokens | Low | Calls one installed CLI once to write a custom 8-line screenplay JSON, then plays it locally with zero extra calls. |

**Honest limit:** A 100% zero-token local Story Director uses **structured narrative slots** (actor role + premise keyword extraction + personal voice lines + rivalry triggers). It creates snappy, funny, coherent 3-act scenes instantly with zero cost, though it cannot improvise open-ended novel prose unless the user opts into a one-shot CLI script call.

---

## 2. Unique Signature Mechanics for All 20 Agents

Instead of giving everyone generic `dash / projectile / slam / beam`, map each CLI's **real engineering mechanism** to a distinct combat mechanic:

### Tier 1 — Summoners & Orchestrators
1. **`claude` (Claude Code)** — *Sub-Agent Spawner & Spatial Heavy*
   * **Unique Mechanic:** **Spawn Sub-Agents** — releases 2 tiny mini-Clawd `Haiku 5.5` helpers that orbit and chip nearby enemies for 4 s; `Opus 5.6` slams a spatial shock-square; `Fable 5.2` fires an adaptive high-damage beam that locks onto the strongest living enemy.
2. **`codex` (OpenAI Codex)** — *Persistent Sandbox Architect*
   * **Unique Mechanic:** **Sandbox Cage + Persistent Beam** — `GPT-6.3 Astra` drops a glowing teal **sandbox turret/drone** that fires 3 timed `Luna` bolts automatically; `GPT-6.2 Sol` pushes enemies back with an expanding solar wave; `Persistent Mode` lets Codex survive 1 lethal hit at `1 HP` once per round.
3. **`agy` (Antigravity CLI)** — *Elemental Orchestrator*
   * **Unique Mechanic:** **Mode Switch (Plan → Execute)** — alternates between a `Carbon/Neon` high-impact beam and rapid `Helium/Hydrogen` parallel clone dashes hitting two targets at once.
4. **`kimi` (Moonshot AI)** — *Agent Swarm*
   * **Unique Mechanic:** **Swarm Volley** — `Kimi K2.6` releases 5 tiny crescent projectiles fanning out across the whole screen (hits multiple fighters at once); `Kimi K3.1 Pro` creates a massive `1M`-context gravity pull drawing enemies inward before blasting them.
5. **`mcode` (MiniMax Code)** — *Parallel Space Coordinator*
   * **Unique Mechanic:** **Space Split & Bunny Drone** — spawns a temporary translucent twin clone on the opposite side of the target, plus a floating green **Bunny Coordinator** that heals the lowest-HP ally twice.

### Tier 2 — Specialists, Tacticians & Counter-Fighters
6. **`grok` (xAI)** — *Real-Time Burst Assassin*
   * **Unique Mechanic:** **Live Ping Dash** — teleports behind the highest-HP enemy with an electric trail and lands a crit strike; `Grok 4.7` leaves an aftershock crackle that interrupts shields.
7. **`qwen` (Qwen Code)** — *Efficient MoE Duelist*
   * **Unique Mechanic:** **3B/480B Toggle** — fast `30B-A3B` triple-combo chips build up a charge bar; at 3 hits, automatically unleashes a giant `Qwen3-Coder-480B` cleave.
8. **`devin` (Cognition)** — *Team Fusion Lead*
   * **Unique Mechanic:** **Fusion Tether** — draws a glowing green link beam to the strongest teammate, boosting BOTH fighters' attack damage by `+25%` and sharing shield protection for 5 s.
9. **`amp` (Amp Frontier)** — *Multi-Model Router*
   * **Unique Mechanic:** **Orb Defense + Route Shift** — pops an `Orb` shield that reflects projectiles back at the sender, and swaps between `Opus` heavy hits and `Astra` beams based on target distance.
10. **`kiro-cli` (AWS Kiro)** — *Bastion / Crew Protector*
    * **Unique Mechanic:** **Crew Barrier** — projects a wide vertical energy wall shielding nearby allies behind it from projectiles.
11. **`dsh` (DeepSeek Harness)** — *Cordis Plugin Swapper*
    * **Unique Mechanic:** **Hot-Swap Buff** — cycles active plugin slot (`Low` speed boost → `High` piercing bolt → `Max` overload slam that breaks enemy shields).
12. **`muse` (Meta Muse Code)** — *Dual Reviewer Fighter*
    * **Unique Mechanic:** **`/grill` Armor Shred** — shoots a critique wave that applies `-30% defense` mark (`GRILLED!`) so all teammates deal extra damage, while a mini reviewer orb chips the attacker back.

### Tier 3 — Agile, Minimalist & Utility Wildcards
13. **`copilot` (GitHub Copilot CLI)** — *Autopilot Chainer*
    * **Unique Mechanic:** **Autopilot Chain** — locks onto the nearest enemy and fires 3 steady rhythmic dashes across the screen while `Plan Mode` grants a brief dodge aura.
14. **`opencode` (OpenCode)** — *BYOK Dual-Agent*
    * **Unique Mechanic:** **Plan / Build Flip** — `Plan` stance regenerates HP slowly; flipping to `Build` converts stored charge into a burst `LSP` sniper bolt.
15. **`crush` (Charm Crush)** — *Flash Disruptor*
    * **Unique Mechanic:** **Lip Gloss Flash** — radial pink flash that briefly **blinds/slows** nearby enemies (`STUN 1.2s`) before dashing away.
16. **`commandcode` (Command Code)** — *Cache Parry Ninja*
    * **Unique Mechanic:** **99% Cache Parry** — if hit right after attacking, automatically negates the hit (`CACHE HIT!`) and fires an instant counter-jab.
17. **`freebuff` (Freebuff)** — *Trio Support*
    * **Unique Mechanic:** **Planner / Editor / Reviewer Cycle** — marks target (`+15%` dmg taken), slices quickly, then heals self/ally on every 3rd turn.
18. **`kilo` (Kilo Code)** — *500-Model Roulette*
    * **Unique Mechanic:** **Roulette Shot** — rolls one random elemental effect each cast (Fire slam, Ice slow, Lightning bolt, or Free-Local heal).
19. **`omp` (Oh My Pi)** — *Debugger Controller*
    * **Unique Mechanic:** **Breakpoint Freeze** — fires a cyan `Debugger` tether that **pauses/freezes** one enemy in mid-air for `1.5 s` (`PAUSED!`).
20. **`pi` (Pi Coding Agent)** — *Minimalist Monk*
    * **Unique Mechanic:** **4-Tool Flow (`Read → Write → Edit → Bash`)** — fast `Read` dodge, crisp `Write` dart, `Edit` precision crit, ending with a huge `Bash` knockback kick.

---

## 3. Personal Backstories, Voice & Rivalries (Sample Cards)

Store a `"lore"` object right inside `data/agents.json` for every agent:
* **`origin`** (1 short line)
* **`personality`** (`calm`, `bold`, `chaotic`, `minimal`, `protective`)
* **`rivals`** (e.g., `claude` ↔ `codex`, `pi` ↔ `omp`, `qwen` ↔ `grok`)
* **`allies`** (e.g., `claude` + `devin`, `codex` + `copilot`, `agy` + `qwen`)
* **`voice_lines`**: `{ intro, accuse, defend, summon, ko, win }`

Examples:
* **Claude Code (`Clawd`)**: *"Born in the terminal, calm until you break the diff."* Rival: `codex`. Voice: methodical, dry humor. (`"I spawned two Haiku scouts to check your story, {target}."`)
* **Codex**: *"Built in a strict sandbox; every move is persistent."* Rival: `claude`. Voice: precise, confident. (`"My Astra drone already logged your mistake, {target}."`)
* **Antigravity (`agy`)**: *"Switches between planner and executor in a single breath."* Voice: strategic, calm. (`"Carbon mapped the outcome—Helium is executing now."`)
* **Pi**: *"Needs only four tools and zero bloat."* Rival: `omp`. Voice: terse, blunt. (`"Too many plugins, {target}. One Bash kick is enough."`)
* **Oh My Pi (`omp`)**: *"Brings the whole IDE and debugger into the street."* Rival: `pi`. Voice: technical. (`"Breakpoint set on {target}. Hold still."`)
* **Kimi**: *"Never fights alone—always brings a swarm."* Voice: sweeping, playful.

---

## 4. Single-Box 3-Act Story Director (No `Civil War` Presets)

Remove `Civil War`, `Betrayal`, and `Open/Closed` buttons completely. Replace with **one clean Story Input** (e.g. *"who deleted the production database"* or *"who gets the last GPU"*):

```text
User types Story Premise
        │
        ▼
ACT 1: INTRO & DIALOGUE (NO fighting yet — 6–10 seconds)
  • Characters glide into a clean circle/line facing each other.
  • 1 speaker at a time pops a speech bubble tied to the user's premise + own lore.
  • Example beats:
      1. Narrator banner: "Chapter 1: <user premise>"
      2. Accuser speaks (uses own personality): "Who really caused <premise>? Look at <rival>!"
      3. Rival responds: "Why you do this, <accuser>?! I wasn't even in that branch!"
      4. Third agent picks a side based on `allies`/`rivals` graph.
        │
        ▼
ACT 2: ALLIANCES & ESCALATION (Fight Begins!)
  • Auto-forms real teams from the story's sides (left vs. right).
  • Fighters unleash their **unique mechanics** (sub-agent spawns, debugger freezes,
    fusion tethers, cache parries, breakpoint stuns, lightning/repulsor finishers).
  • Pacing stays readable: max 2 beams, max 2 speech bubbles, aerial full-screen roam.
        │
        ▼
ACT 3: CLIMAX & EPILOGUE
  • When a team or main rival hits KO (10 s down), fight pauses cleanly.
  • Winner drops a closing line resolving the user's premise + defeated agent replies.
  • User can click **Replay**, **New Story**, or switch back to **Peaceful**.
```

### Optional Opt-In AI Script Mode (Off by Default)
* Keep zero-token local 3-act director as the **default**.
* Later, add one optional checkbox/button: **"Write Script with CLI"** that runs **1 single prompt** through an installed CLI to emit a structured JSON script (cast, sides, 6–8 dialogue lines, climax twist) — then **disconnects** and plays the whole fight locally with zero further tokens.

---

## 5. Recommended Build Order (When Ready)

1. **Step 1 — Unique Powers Core (`ArenaEngine`)**: Add lightweight `SubAgent` entities (for `claude` Haiku scouts, `codex` Astra drone, `mcode` Bunny, `kimi` Swarm), status effects (`STUN/FREEZE`, `GRILLED -def`, `CACHE PARRY`, `PERSISTENT 1-HP`, `FUSION TETHER`), and map all 20 agents' unique signature mechanics in `data/agents.json`.
2. **Step 2 — Agent Lore Cards (`data/agents.json`)**: Add `"lore"` (`origin`, `rivals`, `allies`, `voice_lines`) for all 20 agents.
3. **Step 3 — 3-Act Story Director**: Remove `Civil War`/`Betrayal`/`Open/Closed` presets; add **one Story Input box** driving `Act 1 (Dialogue & Sides)` → `Act 2 (Tactical Full-Screen Clash)` → `Act 3 (Winner Epilogue)`.
4. **Step 4 — Optional One-Shot CLI Script Writer**: Separate opt-in button (never automatic) if you ever want an LLM to write the dialogue script once before playing locally.

---

## 6. Deep Agent-to-Agent Argument & Dialogue Engine

To make conversations feel like a real multi-character argument rather than random isolated one-liners:

### A. Multi-Turn Argument Chains (Zero Tokens, Local)
Instead of firing one bubble on hit, link bubbles into **4–6 turn exchanges** with a readable pause (`1.8–2.4 s` per turn, max 2 bubbles on screen):
1. **Claim / Accusation** (uses user's premise + speaker's `personality`):
   * *Claude*: `"I checked the logs for \"<topic>\"—all arrows point to Codex."`
2. **Defense / Counter** (target references its own tools & rival):
   * *Codex*: `"My sandbox was locked! Check your own Haiku scouts before blaming me."`
3. **Third-Party Interruption** (pulled from `allies`/`rivals` graph):
   * *Pi*: `"Both of you are running 12 plugins to argue about one diff."`
   * *Devin*: `"Stay behind me, Claude—I'm linking Fusion before Codex drops Astra."`
4. **Escalation → Clash or Truce**:
   * Rivals break into **Act 2** with matching dramatic moves; allies sometimes cool down into a temporary truce.

### B. Match Memory (Grounded Arguments)
Track lightweight per-match facts locally so arguments react to what actually happened on your desktop:
* `whoHitWhom` (counts + last move used, e.g., `"You hit me with Opus 5.6 two seconds ago!"`)
* `whoSavedWhom` (triggers grateful callouts when `mcode` / `devin` / `freebuff` heals an ally)
* `whoKoedWhom` (rematch lines when a KO'd fighter revives after `10 s`: `"I'm back, Codex—round two!"`)
* `teamBetrayals` (when user reassigns a mascot's team mid-match)

### C. Optional "Deep AI Script" Button (Opt-In Only, 1 Call Max)
* **Default stays 0 tokens** (local branching dialogue graph above).
* When you want genuinely custom, unpredictable arguments on any niche topic, click **`Generate Script`** once: runs **one** installed CLI prompt returning a compact JSON array of `[{ "speaker", "target", "line", "mood", "action" }]` (10–16 turns), then closes the CLI and plays the whole argument + battle locally with zero extra tokens.
* Also mirror the conversation into a compact scrollable **Story Log** tab inside the panel so you can read the full back-and-forth without missing a bubble.

