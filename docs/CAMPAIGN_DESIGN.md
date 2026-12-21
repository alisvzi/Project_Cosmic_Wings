# Campaign, Chapters and Wave Architecture — Design (Phase 6d-1)

> **Status:** proposed production design, accepted as design only (TD-017) — not implemented.
> **Source:** external text model (ChatGPT), "Document #1", delivered 2026-12-21; reviewed against commit `de9c6ee`.
> **Contents:** §1–§9 = delivered document (verbatim); §10 = local review notes and conflict resolutions.

---

Document #1 defines the campaign, chapter progression, wave architecture and scoring systems for Project Cosmic Wings — Phase 6d-1.

### Phase 6d-1 — Campaign, Chapters and Wave Architecture

| Property | Specification |
|---|---|
| Document type | Game design + art direction + implementation specification |
| Status | Proposed production design |
| Campaign length | 10 chapters |
| Waves per chapter | 10 |
| Total campaign waves | 100 |
| Boss encounters | 9 |
| Hazard-only chapters | 1 |
| Difficulty tiers | 4 |
| Game modes | Campaign, Endless |
| Supported players | 1–2 local co-op |
| Languages | English, Persian |
| Target campaign duration | 75–100 minutes on Standard difficulty |
| Dependencies | Phase 6a, Phase 6e |
| Optional integrations | Phase 6b, Phase 6c |
| Content dependencies | New enemy archetypes, Phase 6d-2 |

---

> **Local status (2026-12-21):** proposed production design delivered by the external text model (ChatGPT) and reviewed against the codebase; accepted **as design only** — nothing from this document is implemented yet (TD-017). Sections 1–9 are the delivered document, kept verbatim apart from heading levels. Section 10 records the local review: what already matches the code, the name/contract conflicts that must be resolved during implementation, and the open questions.
>
> Related: `MASTER_PROMPT.md`, `docs/ROADMAP.md` (Phase 6d), `docs/TECHNICAL_DECISIONS.md` (TD-016, TD-017), `docs/WEAPONS_POWERUPS_DESIGN.md` (§5 slices 6b/6c), `docs/ART_DIRECTION.md` (campaign-map asset briefs), `assets/data/gameplay.json` (`campaign` section to be added).

## 1. Campaign map

### 1.1 Narrative premise

The **Heliowake Array**, an ancient network of stellar-energy collectors, has been captured by an alien armada known as the **Veyra Brood**.

The Brood is redirecting energy from the surrounding planetary systems toward **Aurevex**, a luminous central star. Once its extraction lattice is complete, the surrounding worlds will lose their energy supply.

The Raptor pilots must penetrate the outer defensive formations, cross a shattered asteroid corridor, dismantle the extraction network and reach Aurevex before the final discharge.

The campaign travels **from darkness toward light**. Each chapter becomes progressively warmer, brighter and more energetic, while maintaining sufficient contrast for gameplay.

Narrative delivery should remain short and arcade-focused. No mandatory cutscenes or dialogue trees.

### 1.2 Campaign topology

| Chapter | Location | Global waves | Encounter identity | Boss slot | Difficulty |
|---:|---|---:|---|---|---:|
| 1 | Vesper Reach | 1–10 | Patrol formations | Warden I | 1.00× |
| 2 | Nymora | 11–20 | Weaving ambushes | Warden II | 1.10× |
| 3 | Kharos Drift | 21–30 | Heavy artillery | Warden III | 1.22× |
| 4 | Velith Crown | 31–40 | Encirclement | Hive I | 1.35× |
| 5 | The Shatterveil | 41–50 | Hazard-only navigation | None | 1.46× |
| 6 | Ossyra | 51–60 | Armoured patrols | Hive II | 1.59× |
| 7 | Theryn Forge | 61–70 | Aggressive assault | Warden IV | 1.73× |
| 8 | Elaris Scar | 71–80 | Mixed elite formations | Hive III | 1.88× |
| 9 | Caelith Gate | 81–90 | Defensive blockade | Hive IV | 2.04× |
| 10 | Aurevex | 91–100 | Stellar extraction lattice | Final encounter | 2.22× |

The difficulty multiplier is the chapter's baseline ordinary-enemy HP multiplier. Fire rate, hazards and boss durability use separate scaling rules defined in Section 5.

Boss revisions represent encounter configurations, not additional boss archetypes.

### 1.3 Chapter identities and art direction

#### Chapter 1 — Vesper Reach

**Fiction:** A forgotten outer-rim relay falls silent as the first Brood patrols arrive.

| Property | Direction |
|---|---|
| Environment | Deep twilight space |
| Background | `#050C20` |
| Nebula | `#162D59` |
| Secondary haze | `#284E7A` |
| Distant stars | `#9BCFFF` |
| Enemy pool | Drone, Weaver, Lancer |
| Hazard | Sparse cold-rock streams |
| Boss | Warden I |
| Multiplier | 1.00× |

**Visual signature:** Wide negative space, scattered blue stars and soft horizontal nebula clouds.

**Gameplay purpose:** Introduce enemy silhouettes, firing behaviour, pickups, weapon switching and heat management.

---

#### Chapter 2 — Nymora

**Fiction:** The armada hides its scouts beneath the luminous atmosphere of an ocean world.

| Property | Direction |
|---|---|
| Environment | Emerald atmospheric orbit |
| Background | `#04171D` |
| Nebula | `#0B3941` |
| Secondary haze | `#176256` |
| Distant stars | `#8CE8CF` |
| Enemy pool | Drone, Weaver-heavy formations, Lancer |
| Hazard | Crossing cold meteor streams |
| Boss | Warden II |
| Multiplier | 1.10× |

**Visual signature:** Translucent turquoise clouds and restrained aurora bands.

**Gameplay purpose:** Teach lateral movement and aimed-shot avoidance.

---

#### Chapter 3 — Kharos Drift

**Fiction:** An abandoned mining colony has become a staging ground for heavy Brood artillery.

| Property | Direction |
|---|---|
| Environment | Dusty mineral orbit |
| Background | `#180F17` |
| Nebula | `#452536` |
| Secondary haze | `#70402E` |
| Distant stars | `#FFD39B` |
| Enemy pool | Drone, Weaver, Lancer-heavy formations |
| Hazard | Dense cold-rock clusters |
| Boss | Warden III |
| Multiplier | 1.22× |

**Visual signature:** Copper dust, fragmented distant silhouettes and muted amber light.

**Gameplay purpose:** Encourage target prioritisation, splash damage and piercing weapons.

---

#### Chapter 4 — Velith Crown

**Fiction:** A fractured planetary ring conceals the armada's first extraction carrier.

| Property | Direction |
|---|---|
| Environment | Violet ring system |
| Background | `#0E0A24` |
| Nebula | `#30205A` |
| Secondary haze | `#593B84` |
| Distant stars | `#D0B5FF` |
| Enemy pool | All standard enemies, optional Sentinel |
| Hazard | Ring fragments and converging streams |
| Boss | Hive I |
| Multiplier | 1.35× |

**Visual signature:** Broad curved ring shadows and lavender stellar haze.

**Gameplay purpose:** Introduce enclosing formations and simultaneous threats from multiple directions.

---

#### Chapter 5 — The Shatterveil

**Fiction:** The Raptors enter the debris of a moon destroyed during the first extraction experiment.

| Property | Direction |
|---|---|
| Environment | Shattered lunar corridor |
| Background | `#090F19` |
| Nebula | `#203043` |
| Secondary haze | `#43566B` |
| Distant stars | `#BDCEE4` |
| Enemy pool | Asteroids and environmental hazards only |
| Hazard | Cold rocks transitioning to ember fragments |
| Boss | None |
| Multiplier | 1.46× |

**Visual signature:** Layered rocky silhouettes, steel-blue dust and restrained orange fissures.

**Gameplay purpose:** Provide a pacing break, test navigation and reward precision destruction.

No standard enemies, Sentinels or courier appear in this chapter.

---

#### Chapter 6 — Ossyra

**Fiction:** Automated defence platforms surround a dormant extraction refinery.

| Property | Direction |
|---|---|
| Environment | Mechanical twilight |
| Background | `#07131D` |
| Nebula | `#173445` |
| Secondary haze | `#285966` |
| Distant stars | `#8CE4F4` |
| Enemy pool | All standard enemies, optional Sentinel |
| Hazard | Mixed-temperature asteroid clusters |
| Boss | Hive II |
| Multiplier | 1.59× |

**Visual signature:** Layered industrial silhouettes, cold illumination and distant energy conduits.

**Gameplay purpose:** Introduce defensive formations and sustained-fire target selection.

---

#### Chapter 7 — Theryn Forge

**Fiction:** A volcanic world supplies molten armour to the Brood's assault fleet.

| Property | Direction |
|---|---|
| Environment | Volcanic orbital region |
| Background | `#1A0B12` |
| Nebula | `#48202B` |
| Secondary haze | `#773326` |
| Distant stars | `#FFB578` |
| Enemy pool | Aggressive Drones, Weavers, elite Lancers, optional Sentinel |
| Hazard | Ember asteroid streams |
| Boss | Warden IV |
| Multiplier | 1.73× |

**Visual signature:** Ruby-black space, ember particles and distant molten seams.

**Gameplay purpose:** Increase pressure through shorter formation intervals and faster enemy attacks.

---

#### Chapter 8 — Elaris Scar

**Fiction:** A torn energy conduit floods the region with unstable stellar radiation.

| Property | Direction |
|---|---|
| Environment | Ionised stellar fracture |
| Background | `#120C25` |
| Nebula | `#392056` |
| Secondary haze | `#702F71` |
| Distant stars | `#FFB7E6` |
| Enemy pool | All standard enemies, elite variants, optional Sentinel |
| Hazard | Alternating ember streams |
| Boss | Hive III |
| Multiplier | 1.88× |

**Visual signature:** Magenta fracture clouds with faint electrical filaments.

**Gameplay purpose:** Combine moving formations, defensive enemies and concentrated artillery.

---

#### Chapter 9 — Caelith Gate

**Fiction:** The final blockade protects the stellar gates leading to Aurevex.

| Property | Direction |
|---|---|
| Environment | Golden defensive perimeter |
| Background | `#171018` |
| Nebula | `#44272B` |
| Secondary haze | `#73502B` |
| Distant stars | `#FFE0A1` |
| Enemy pool | All standard enemies, elites, optional Sentinel |
| Hazard | High-density ember fields |
| Boss | Hive IV |
| Multiplier | 2.04× |

**Visual signature:** Gold-lit dust, distant fortress silhouettes and segmented energy arcs.

**Gameplay purpose:** Test mastery of target selection, movement and weapon synergy.

---

#### Chapter 10 — Aurevex

**Fiction:** At the heart of the system, the Raptors must sever the extraction lattice before the star collapses.

| Property | Direction |
|---|---|
| Environment | Stellar corona |
| Background | `#230D14` |
| Nebula | `#692321` |
| Secondary haze | `#A84D21` |
| Distant stars | `#FFE9B5` |
| Enemy pool | Complete campaign roster |
| Hazard | Solar-heated fragments |
| Boss | Final encounter |
| Multiplier | 2.22× |

**Visual signature:** A partially visible stellar limb, curved plasma bands and restrained golden corona light.

**Gameplay purpose:** Deliver the campaign's most demanding combination of established mechanics without introducing an entirely new control requirement.

### 1.4 Shared environment rendering rules

The existing procedural background renderer should support chapter-specific parameters rather than requiring ten full-screen background illustrations.

| Layer | Scroll speed relative to gameplay | Purpose |
|---|---:|---|
| Distant starfield | 0.04× | Depth |
| Far nebula | 0.08× | Chapter colour identity |
| Planetary silhouette | 0.12× | Location recognition |
| Near starfield | 0.24× | Motion |
| Environmental dust | 0.38× | Speed and atmosphere |

**Readability constraints:**

- Keep the central gameplay area darker than the outer scenery.
- Avoid bright environmental particles resembling enemy shots.
- Decorative rocks must be visibly desaturated and behind the playfield.
- No background object may receive gameplay collision.
- Preserve contrast for both cyan P1 and amber P2.
- Limit large high-luminance scenery to the outer 20% of the viewport.
- Transition palettes during warp rather than abruptly switching backgrounds.
- Support a reduced-motion option that disables rapid dust and warp streaks.

---

## 2. Wave template and archetype catalogue

### 2.1 Standard chapter structure

Every normal chapter contains ten numbered waves.

| Local wave | Identity | Primary purpose | Target duration |
|---:|---|---|---:|
| 1 | Arrival | Establish chapter identity | 25–35 s |
| 2 | Crosscurrent | Movement and aimed shots | 30–40 s |
| 3 | Iron Formation | Heavy enemy introduction | 35–45 s |
| 4 | Meteor Passage | Directional hazard navigation | 25–35 s |
| 5 | Convergence | Special formation mechanic | 35–50 s |
| 6 | Broken Orbit | Dynamic formations | 40–50 s |
| 7 | Vanguard | Elite encounter | 40–55 s |
| 8 | Fracture Field | Destructible asteroid field | 30–45 s |
| 9 | Intercept | Courier and bonus opportunity | 20–35 s |
| 10 | Stronghold | Chapter boss | 60–120 s |

The final encounter may extend to approximately 150–240 seconds.

These are balancing targets, not mandatory timers. Destroying enemies efficiently should shorten combat waves.

### 2.2 Wave archetypes

| ID | Archetype | Behaviour | Completion condition |
|---|---|---|---|
| `formation` | Formation | Scheduled standard enemy groups | All scheduled groups resolved |
| `crossfire` | Crossfire | Alternating attacks from opposite sides | All attackers resolved |
| `artillery` | Artillery | Heavy enemies protected by escorts | All attackers resolved |
| `meteor_stream` | Meteor Passage | Diagonal streams of environmental hazards | Stream ended and hazards resolved |
| `encirclement` | Encirclement | Circular or perimeter entry patterns | All attackers resolved |
| `assault` | Assault | Rapid sequential attack groups | All groups resolved |
| `escort` | Escort | Protected priority targets | All attackers resolved |
| `elite` | Vanguard | Enhanced enemies with supporting formations | All attackers resolved |
| `asteroid_field` | Fracture Field | Persistent moving and destructible hazards | Field resolved or survival timer expires |
| `courier` | Intercept | Time-limited bonus target opportunity | Courier destroyed or escaped; escorts resolved |
| `supply_run` | Supply Run | Non-courier fallback bonus encounter | Supply objectives resolved |
| `survival` | Survival | Timed hazard or combat pressure | Timer expires |
| `boss` | Stronghold | Configured chapter encounter | Boss defeated and encounter resolved |
| `hazard_finale` | Corridor Escape | Climactic hazard-only navigation | Survival timer expires |
| `secret` | Hidden Signal | Optional risk-and-reward encounter | Objectives resolved or timer expires |

An enemy is **resolved** when destroyed or when its scripted exit completes. Escaped enemies do not award kill score and invalidate applicable perfect-clear bonuses.

### 2.3 Formation pattern library

Formation definitions should be reusable independently of enemy archetypes.

| Formation ID | Pattern | Recommended group size | First chapter |
|---|---|---:|---:|
| `arrowhead` | Conventional V formation | 5–9 | 1 |
| `rank` | Horizontal line | 4–10 | 1 |
| `crescent` | Shallow curved formation | 3–7 | 1 |
| `twin_lane` | Two staggered columns | 6–12 | 2 |
| `braid` | Interweaving sinusoidal paths | 6–10 | 2 |
| `split_fan` | Central entry splitting outward | 6–12 | 2 |
| `bastion` | Heavy centre with light escorts | 5–9 | 3 |
| `falling_steps` | Staggered descending ranks | 8–14 | 3 |
| `orbit_ring` | Rotating circular formation | 8–14 | 4 |
| `four_gates` | Sequential perimeter entries | 8–16 | 4 |
| `pincer` | Inward-converging side groups | 6–12 | 4 |
| `shield_screen` | Defensive front with rear shooters | 5–10 | 6 |
| `rush_chain` | Repeated fast assault groups | 9–18 | 7 |
| `spiral_release` | Rotating formation releasing attackers | 10–16 | 8 |
| `double_bastion` | Two independent protected groups | 10–18 | 9 |
| `corona_wheel` | Expanding rotating stellar formation | 12–20 | 10 |

#### Formation fairness rules

- Enemy entry may originate from the top or side boundaries.
- Lower-boundary entry requires a visible warning and cannot occur directly beneath a player.
- Newly spawned attackers cannot fire immediately.
- Encircling formations must retain an escape corridor.
- Do not spawn active collision volumes inside a player's current position.
- Formation movement remains deterministic when using the same session seed.
- Players retain full movement and firing control throughout combat.

### 2.4 Complete campaign wave matrix

#### Legend

| Code | Meaning |
|---|---|
| F | Formation |
| X | Crossfire |
| A | Artillery |
| M | Meteor Passage |
| O | Encirclement |
| R | Assault |
| D | Escort |
| E | Elite |
| H | Fracture Field |
| C | Courier or Supply Run |
| S | Survival |
| B | Boss |
| Z | Hazard finale |

| Chapter | W1 | W2 | W3 | W4 | W5 | W6 | W7 | W8 | W9 | W10 |
|---|---|---|---|---|---|---|---|---|---|---|
| Vesper Reach | F | F | A | M | X | F | E | H | C | B |
| Nymora | F | X | F | M | X | R | E | H | C | B |
| Kharos Drift | F | X | A | M | D | A | E | H | C | B |
| Velith Crown | F | X | A | M | O | D | E | H | C | B |
| The Shatterveil | M | H | M | S | H | M | S | H | M | Z |
| Ossyra | F | D | A | M | O | D | E | H | C | B |
| Theryn Forge | R | X | A | M | R | O | E | H | C | B |
| Elaris Scar | F | O | D | M | R | X | E | H | C | B |
| Caelith Gate | D | X | A | M | O | D | E | H | C | B |
| Aurevex | F | R | A | M | O | X | E | H | C | B |

Every normal chapter includes:

- One directional hazard wave.
- One asteroid-field wave.
- One elite encounter.
- One bonus opportunity.
- One boss encounter.

### 2.5 Chapter 1 — explicit wave scripts

Chapter 1 is the initial production target and should establish the complete campaign director before authoring the remaining content.

| Wave | Localised display name | Script |
|---:|---|---|
| 1 | First Contact | Existing 5-Drone V, 4-Weaver line and 3-Lancer arc |
| 2 | Crossing Lights | Two staggered Drone ranks followed by two Weaver groups |
| 3 | Heavy Reception | Two protected Lancer formations with Drone escorts |
| 4 | Meteor Passage | Three sparse diagonal cold-rock streams |
| 5 | Split Signal | Alternating left/right groups of Weavers and Drones |
| 6 | Broken Ranks | Two mixed formations followed by a Lancer crescent |
| 7 | First Vanguard | One elite Lancer escorted by eight Drones and four Weavers |
| 8 | Fracture Field | Introductory destructible asteroid field |
| 9 | Intercept | Courier opportunity or Supply Run fallback |
| 10 | Outer Lock | First Warden encounter |

The existing looping wave becomes **Chapter 1, Wave 1**, preserving the familiar opening rather than remaining the entire campaign.

### 2.6 The Shatterveil — hazard-only chapter

| Wave | Name | Objective |
|---:|---|---|
| 41 | Broken Threshold | Navigate sparse fragments |
| 42 | Stonewake | Destroy or evade slow moving rocks |
| 43 | Slantfall | Cross alternating diagonal streams |
| 44 | Quiet Passage | Survive narrow, clearly telegraphed lanes |
| 45 | Fault Garden | Navigate dense destructible clusters |
| 46 | First Ember | Introduce heated fragments |
| 47 | Dust Current | Survive changing movement directions |
| 48 | Twin Fracture | Navigate two opposing hazard groups |
| 49 | Burning Passage | Survive mixed-temperature streams |
| 50 | Break the Veil | Complete a 55-second escalating hazard finale |

The chapter must still provide sufficient pickup opportunities to prevent an underpowered player from entering Chapter 6.

Wave 50 grants the standard chapter-clear reward despite having no boss.

### 2.7 Elite modifier

Elite status is a reusable modifier, not a separate base enemy class.

| Property | Elite multiplier |
|---|---:|
| Maximum HP | 1.75× |
| Fire rate | 1.12× |
| Movement speed | 1.08× |
| Kill score | 2.00× |
| Sprite scale | 1.12× |

Elite enemies retain their original faction colours and silhouette.

Presentation adds two small illuminated armour seams, a stronger upper-left rim and a short entry pulse. Avoid crowns, labels or large persistent health bars.

Maximum simultaneous elites:

- Chapters 1–3: one.
- Chapters 4–7: two.
- Chapters 8–10: three.

The hazard-only chapter remains exempt.

### 2.8 Courier eligibility and fallback

A normal Chapter Wave 9 always exists.

- If no Nova Bomb has been launched during the chapter, it uses the courier encounter.
- If a Nova Bomb has been launched, it becomes a Supply Run.
- If Phase 6b is not enabled, courier eligibility is always granted.
- Eligibility is evaluated once at Wave 9 entry.
- A later bomb launch does not remove an already spawned courier.

Supply Run is a shorter conventional encounter with standard pickup rules, preserving the numbered campaign progression.

### 2.9 Optional secret encounters

#### Hidden Signal

A secret encounter may appear after Wave 8 of Chapters 2, 4, 6, 8 and 9.

**Unlock requirements:**

- Complete Wave 7 without a player death.
- Destroy at least 80% of eligible Wave 8 hazards.
- Finish Wave 8 before its survival timeout.
- No more than one secret encounter per chapter.

**Encounter rules:**

| Property | Value |
|---|---|
| Duration limit | 22 seconds |
| Objective | Destroy three priority targets |
| Success score | 4,000 |
| Success reward | One guaranteed Star Core |
| Failure penalty | None beyond normal combat consequences |
| Mandatory | No |
| Global wave increment | No |

An optional prompt appears for four seconds. Either living player may accept through the existing confirm action. No response skips the encounter.

Secret encounters:

- Do not consume numbered wave slots.
- Do not influence the numbered-wave difficulty formula.
- Use separate drop budgets.
- Do not trigger wave-start relief.
- Preserve health, heat, lives and chapter statistics.

**Recommendation:** Implement the extension points in Phase 6d-1; enable secret encounters after the main 100-wave campaign is stable.

---

## 3. Campaign data model

### 3.1 Data location

Extend `assets/data/gameplay.json` with a new top-level `campaign` section.

Maintain identical built-in defaults so that the complete supported campaign remains playable without external data files.

The campaign system should be data-driven rather than implemented as a chain of chapter-specific conditions.

### 3.2 Campaign root schema

| JSON key | Type | Default | Purpose |
|---|---|---|---|
| `campaign.version` | Integer | 1 | Schema version |
| `campaign.enabled` | Boolean | true | Enable campaign director |
| `campaign.defaultMode` | String | `campaign` | Initial mode |
| `campaign.defaultDifficulty` | String | `standard` | Initial difficulty |
| `campaign.startChapterId` | String | `vesper_reach` | Campaign entry point |
| `campaign.wavesPerChapter` | Integer | 10 | Numbered wave count |
| `campaign.waveIntermission` | Number | 2.5 | Seconds between waves |
| `campaign.chapterIntermission` | Number | 7.0 | Chapter transition duration |
| `campaign.waveBannerDuration` | Number | 1.6 | Wave introduction |
| `campaign.chapterBannerDuration` | Number | 2.8 | Chapter introduction |
| `campaign.waveClearScore` | Integer | 250 | Base wave-clear score |
| `campaign.chapterClearScore` | Integer | 5,000 | Base chapter-clear score |
| `campaign.secretWavesEnabled` | Boolean | false | Optional encounters |
| `campaign.endlessEnabled` | Boolean | true | Endless availability |
| `campaign.maxConcurrentEnemies` | Integer | 64 | Concurrent enemy budget |
| `campaign.maxConcurrentEnemyShots` | Integer | 104 | Active enemy-shot budget |
| `campaign.spawnWarningSeconds` | Number | 0.85 | Dangerous entry warning |
| `campaign.firstShotDelay` | Number | 1.0 | Minimum new-enemy firing delay |
| `campaign.chapters` | Array | 10 entries | Ordered campaign |
| `campaign.formations` | Collection | 16 entries | Reusable formation definitions |
| `campaign.waveScripts` | Collection | Authored scripts | Encounter scripts |
| `campaign.difficulties` | Collection | 4 entries | Difficulty profiles |
| `campaign.bonuses` | Collection | 10 entries | Named scoring rules |

### 3.3 Chapter schema

Each element of `campaign.chapters` contains:

| Key | Type | Chapter 1 default |
|---|---|---|
| `id` | String | `vesper_reach` |
| `index` | Integer | 1 |
| `nameKey` | String | `CHAPTER_VESPER_REACH` |
| `introKey` | String | `CHAPTER_VESPER_REACH_INTRO` |
| `clearKey` | String | `CHAPTER_VESPER_REACH_CLEAR` |
| `backdropId` | String | `vesper_reach` |
| `difficultyMultiplier` | Number | 1.00 |
| `hazardOnly` | Boolean | false |
| `enemyPool` | String array | Drone, Weaver, Lancer |
| `hazardProfile` | String | `cold_sparse` |
| `bossId` | String or null | `warden` |
| `bossRevision` | Integer | 1 |
| `secretScriptId` | String or null | null |
| `waves` | Array | 10 wave definitions |
| `clearRewards` | Object | Standard chapter rewards |

The ordered chapter array is authoritative. Global wave numbers are derived from that order.

### 3.4 Backdrop schema

| Key | Type | Default |
|---|---|---|
| `backgroundColor` | Hex colour | `#050C20` |
| `nebulaPrimary` | Hex colour | `#162D59` |
| `nebulaSecondary` | Hex colour | `#284E7A` |
| `starColor` | Hex colour | `#9BCFFF` |
| `starDensity` | Number | 1.0 |
| `nebulaDensity` | Number | 0.75 |
| `dustDensity` | Number | 0.25 |
| `planetVisible` | Boolean | false |
| `planetScale` | Number | 0.45 |
| `planetOffsetX` | Number | 0.80 |
| `planetOffsetY` | Number | 0.18 |
| `stellarLimbVisible` | Boolean | false |
| `paletteTransitionSeconds` | Number | 2.2 |

Positions are normalised viewport coordinates. The gameplay simulation must not depend on these fields.

### 3.5 Wave schema

| Key | Type | Example/default |
|---|---|---|
| `index` | Integer | 1 |
| `id` | String | `vesper_01` |
| `nameKey` | String | `WAVE_FIRST_CONTACT` |
| `archetype` | String | `formation` |
| `scriptId` | String | `opening_patrol` |
| `fallbackScriptId` | String or null | null |
| `completionRule` | String | `allResolved` |
| `timeLimit` | Number or null | null |
| `hpMultiplier` | Number | 1.0 |
| `fireRateMultiplier` | Number | 1.0 |
| `hazardDensity` | Number | 1.0 |
| `allowRelief` | Boolean | true |
| `allowRandomDrops` | Boolean | true |
| `maxRandomDrops` | Integer | 2 |
| `maxRandomStarCores` | Integer | 1 |
| `hazardId` | String or null | null |
| `bossId` | String or null | null |
| `rewardId` | String | `standard_wave_clear` |
| `bonusProfileId` | String | `standard` |
| `parTime` | Number | 35.0 |

Supported completion rules:

- `allResolved`
- `surviveDuration`
- `allResolvedOrTimeout`
- `priorityTargetsResolved`
- `bossDefeated`
- `courierResolved`

### 3.6 Wave script schema

A wave script is an ordered collection of spawn groups and encounter instructions.

| Key | Type | Default |
|---|---|---|
| `id` | String | Required |
| `groups` | Array | Required |
| `maxConcurrentEnemies` | Integer | 32 |
| `minimumGroupDelay` | Number | 0.6 |
| `completionDelay` | Number | 0.4 |
| `allowEscapes` | Boolean | true |
| `seedOffset` | Integer | 0 |

Each spawn group contains:

| Key | Type | Example/default |
|---|---|---|
| `id` | String | `opening_v` |
| `trigger` | String | `waveStart` |
| `delay` | Number | 0.0 |
| `formationId` | String | `arrowhead` |
| `enemyId` | String | `drone` |
| `count` | Integer | 5 |
| `eliteCount` | Integer | 0 |
| `entryEdge` | String | `top` |
| `spawnInterval` | Number | 0.12 |
| `movementProfile` | String | `standard` |
| `fireProfile` | String | `default` |
| `hpMultiplier` | Number | 1.0 |
| `repeatCount` | Integer | 1 |
| `repeatInterval` | Number | 0.0 |
| `waitForPreviousGroup` | Boolean | false |
| `hazardId` | String or null | null |
| `rewardId` | String or null | null |

Supported triggers:

- Wave start.
- Absolute elapsed time.
- Previous group completed.
- Remaining enemy count below threshold.
- Priority target destroyed.
- Encounter-specific event.

### 3.7 Formation schema

| Key | Purpose |
|---|---|
| `id` | Stable formation identifier |
| `pattern` | Geometry generator |
| `spacingX` | Horizontal unit separation |
| `spacingY` | Vertical unit separation |
| `originX` | Normalised entry centre |
| `originY` | Normalised entry height |
| `entrySpeed` | Initial approach speed |
| `settleSeconds` | Formation assembly duration |
| `holdSeconds` | Time before release |
| `rotationSpeed` | Optional angular motion |
| `releasePattern` | Behaviour after formation breaks |
| `mirrorAllowed` | Permit mirrored presentation |
| `minimumSafeGap` | Required traversable opening |

Enemy archetypes determine intrinsic HP, score, firing behaviour and collision properties. Formations determine arrangement and coordinated movement.

### 3.8 Stable chapter IDs

| Index | Chapter ID | Boss reference |
|---:|---|---|
| 1 | `vesper_reach` | `warden`, revision 1 |
| 2 | `nymora` | `warden`, revision 2 |
| 3 | `kharos_drift` | `warden`, revision 3 |
| 4 | `velith_crown` | `hive`, revision 1 |
| 5 | `shatterveil` | null |
| 6 | `ossyra` | `hive`, revision 2 |
| 7 | `theryn_forge` | `warden`, revision 4 |
| 8 | `elaris_scar` | `hive`, revision 3 |
| 9 | `caelith_gate` | `hive`, revision 4 |
| 10 | `aurevex` | `final`, revision 1 |

### 3.9 Runtime campaign state

The gameplay session owns the authoritative campaign state.

| Runtime field | Purpose |
|---|---|
| `mode` | Campaign or Endless |
| `difficultyId` | Selected difficulty tier |
| `chapterIndex` | Current chapter |
| `localWaveIndex` | Wave within chapter |
| `globalWaveIndex` | Numbered campaign wave |
| `endlessCycle` | Completed Endless rotations |
| `waveState` | Current director state |
| `waveElapsed` | Active gameplay time |
| `chapterElapsed` | Chapter gameplay time |
| `nextGroupIndex` | Next scheduled spawn group |
| `pendingSpawns` | Deferred spawn count |
| `chapterDeaths` | Chapter death statistic |
| `chapterNovaBombsUsed` | Shared chapter bomb usage |
| `chapterPickupsCollected` | Chapter collection statistic |
| `secretEncounterConsumed` | Secret eligibility guard |
| `waveStatistics` | Current scoring statistics |
| `sessionSeed` | Deterministic random seed |
| `awardedBonusFlags` | Duplicate-award prevention |

### 3.10 Wave director loading and validation

Loading sequence:

1. Load the campaign root and difficulty profiles.
2. Resolve formations, wave scripts and reward references.
3. Validate all chapter IDs and numbered wave indices.
4. Resolve enemy, hazard and boss references.
5. Validate scripts against configured entity budgets.
6. Validate localisation keys in both catalogs.
7. Build immutable campaign definitions.
8. Initialise standalone runtime session state.

Reject or fall back from invalid configuration when:

- Chapter IDs are duplicated.
- A required reference is missing.
- A normal chapter lacks a valid final encounter.
- A hazard-only chapter contains a boss.
- A wave has no attainable completion condition.
- A dependency creates a circular spawn trigger.
- Numeric values are negative, non-finite or outside accepted limits.
- A mandatory simultaneous spawn exceeds its configured pool budget.

Use validated built-in defaults when external configuration fails. In development builds, include chapter, wave and invalid field names in diagnostics.

### 3.11 Fixed-pool management

Existing capacity:

| Resource | Physical capacity | Normal operating budget | Reserve |
|---|---:|---:|---:|
| Enemy entities | 128 | 64 | 64 |
| Enemy projectiles | 128 | 104 | 24 |

The reserved capacity supports transitional effects that require gameplay entities, priority attacks and other exceptional encounter allocations.

Rules:

- Pool exhaustion must never overwrite an active entity.
- Defer normal spawns when their budget is full.
- Reserve capacity before spawning mandatory multi-entity groups.
- Never count a deferred spawn as resolved.
- Reject encounter definitions whose mandatory simultaneous allocations cannot fit.
- Low-priority enemy firing attempts may be suppressed deterministically when the active projectile budget is exhausted.
- Suppressed shots must not reappear as a delayed burst.

### 3.12 Migration from the existing loop

Recommended implementation sequence:

| Milestone | Deliverable |
|---|---|
| 6d-1A | Campaign definitions, loading and validation |
| 6d-1B | Wave director and existing-script migration |
| 6d-1C | Formation library and first three conventional waves |
| 6d-1D | Chapter flow, HUD, backgrounds and scoring |
| 6d-1E | Difficulty profiles and co-op scaling |
| 6d-1F | Complete campaign data and content integration |

Until all encounter dependencies exist, development builds may use explicitly marked conventional-wave substitutes to test progression.

Production builds must not advertise the complete campaign while mandatory encounter definitions are missing.

---

## 4. Campaign flow and progression

### 4.1 Director state machine

| State | Behaviour | Exit |
|---|---|---|
| `CampaignIntro` | Initialise session and selected difficulty | Intro complete |
| `ChapterIntro` | Display chapter title and environment | Banner complete |
| `WaveIntro` | Display wave number and identity | Intro complete |
| `WaveActive` | Execute scripts and combat | Completion condition |
| `WaveResolving` | Resolve remaining rewards and statistics | Resolution complete |
| `WaveIntermission` | Short recovery period | Next wave |
| `SecretOffer` | Optional challenge prompt | Accept or timeout |
| `ChapterClear` | Award chapter rewards | Summary complete |
| `WarpTransition` | Transition environment | Arrival |
| `CampaignComplete` | Display victory and results | Player confirmation |
| `GameOver` | Finalise failed session | Player confirmation |

Pause freezes all director timers and gameplay timers.

### 4.2 Wave-clear sequence

1. Confirm that all relevant objectives and scheduled groups are resolved.
2. Stop additional enemy spawns and firing.
3. Remove remaining hostile projectiles without awarding destruction score.
4. Evaluate wave statistics and named bonuses.
5. Award the existing 250-point wave-clear reward.
6. Allow a 2.5-second collection and recovery interval.
7. Begin the next wave or chapter transition.

Players retain movement during the recovery interval.

Uncollected ordinary pickups expire at the end of the interval. They are not automatically awarded.

The final wave of each chapter uses the longer chapter-clear sequence instead of adding a second standard intermission.

### 4.3 Chapter-clear warp

Total transition duration: **7.0 seconds**, including the destination introduction.

| Time | Presentation |
|---|---|
| 0.0–1.5 s | Chapter-clear banner and safe recovery |
| 1.5–3.0 s | Chapter score and earned bonuses |
| 3.0–5.2 s | Accelerating star streaks and backdrop transition |
| 5.2–7.0 s | Destination name and arrival |
| 7.0 s | Next chapter's first wave introduction |

#### English banners

- `CHAPTER 1 — VESPER REACH`
- `CHAPTER CLEAR`
- `WARP DRIVE ENGAGED`
- `ENTERING NYMORA`

#### Persian banners

- `فصل ۱ — مرز شامگاه`
- `فصل با موفقیت تمام شد`
- `پیشران جهش فعال شد`
- `ورود به نیمورا`

All banner text must be catalog-driven, not assembled from hard-coded English fragments.

### 4.4 Chapter rewards

| Reward | Rule |
|---|---|
| Chapter-clear score | 5,000 + 500 × (chapter index − 1) |
| Heat recovery | Reset heat and cancel overheat for all active players |
| Overdrive | Restore availability |
| Weapon type | Preserve |
| Weapon level | Preserve |
| Shared lives | Preserve |
| Full Power bonus flags | Preserve |
| Nova Salvage counter | Preserve when implemented |
| Stored Nova Bomb | Preserve when implemented |
| Active Wingman | Preserve remaining duration; pause during warp |
| Temporary hostile effects | Remove |
| Chapter-specific statistics | Reset upon entering next chapter |

Chapter transitions must not grant free weapon levels or refill shared lives automatically.

Dead players with a valid pending respawn complete it before the next chapter begins. Warp does not bypass the shared-life rules.

### 4.5 Relief progression

The existing six-core, owner-only relief system remains, but its target must be adjusted for a finite 100-wave campaign.

The old global-wave formula reaches maximum power too early.

#### Recommended target progression

| Chapter | Standard relief target |
|---:|---:|
| 1 | 0 → 2 |
| 2 | 2 → 3 |
| 3 | 3 → 4 |
| 4 | 4 → 5 |
| 5 | 5 |
| 6 | 5 → 6 |
| 7 | 6 → 7 |
| 8 | 7 → 8 |
| 9 | 8 → 9 |
| 10 | 9 → 10 |

Where a range is shown, use the lower target for Waves 1–5 and the upper target for Waves 6–10.

Rules:

- Check each player independently at numbered wave start.
- A player below the target receives six owner-only relief cores under the existing collection rules.
- Relief cores do not consume ordinary random-drop budgets.
- Relief availability depends on difficulty.
- Encounter-specific relief guarantees override ordinary relief instead of stacking with it.
- Collecting relief still counts as collecting a pickup for scoring purposes.

### 4.6 Game Over

When the existing shared-life rules determine that no player can continue:

- Stop all spawning and combat.
- Cancel pending reward grants that have not already been earned.
- Preserve legitimately earned score.
- Finalise campaign statistics.
- Reset session-only salvage, bombs, temporary companions and bonus flags when starting a new session.
- Do not award an unfinished chapter's clear bonus.

If the final required enemy and the last player die on the same simulation tick, resolve damage and objective completion first. A defeated final campaign encounter grants victory even if no player survives that tick. Earlier encounters require a surviving player or valid respawn to continue.

### 4.7 Campaign completion

Defeating the final encounter ends the campaign.

Recommended sequence:

1. Stellar extraction lattice collapses.
2. The environment returns to a stable warm corona.
3. Award final wave and chapter rewards.
4. Award a campaign-completion bonus of **50,000 points**.
5. Display the victory banner.
6. Display session results.
7. Unlock the next difficulty tier where applicable.
8. Offer Campaign Replay, Endless Mode or Main Menu.

The main campaign does not automatically restart.

#### Results screen

- Final shared score.
- P1 and P2 contribution.
- Chapters completed.
- Enemies destroyed.
- Hazards destroyed.
- Accuracy.
- Pickups collected.
- Named bonuses earned.
- Lives remaining.
- Campaign time.
- Difficulty.
- Highest weapon level per player.

### 4.8 Endless mode

Endless is a separate ruleset designed for score chasing.

| Property | Rule |
|---|---|
| Unlock | Complete the campaign once |
| Starting location | Vesper Reach |
| Rotation length | 100 numbered waves |
| Chapter order | Same as campaign |
| Lives between cycles | Preserve |
| Campaign-completion reward | Not awarded |
| Cycle-completion reward | 25,000 points |
| Named bonus flags | Reset according to normal scope |
| Full Power bonus | Remains once per session |
| Difficulty increase | Applied after each completed rotation |

Endless cycle scaling, where the first cycle is cycle zero:

- Ordinary enemy HP: +12% per cycle, capped at +72%.
- Enemy fire rate: +4% per cycle, capped at +24%.
- Hazard density: +5% per cycle, capped at +30%.
- Boss HP: +10% per cycle, capped at +60%.
- Score multiplier: +10% per cycle, capped at +100%.

After reaching the caps, encounter variations and deterministic formation permutations provide further replayability rather than unlimited speed or HP growth.

---

## 5. Difficulty tiers and co-op balancing

### 5.1 Difficulty profiles

| Property | Drift | Standard | Tempest | Eclipse |
|---|---:|---:|---:|---:|
| Difficulty ID | `drift` | `standard` | `tempest` | `eclipse` |
| Enemy HP | 0.78× | 1.00× | 1.20× | 1.42× |
| Enemy fire rate | 0.80× | 1.00× | 1.14× | 1.28× |
| Enemy movement speed | 0.90× | 1.00× | 1.08× | 1.14× |
| Enemy projectile speed | 0.90× | 1.00× | 1.06× | 1.12× |
| Hazard density | 0.75× | 1.00× | 1.18× | 1.32× |
| Boss HP | 0.80× | 1.00× | 1.18× | 1.36× |
| Random pickup chance | 14% | 10% | 8% | 6% |
| Random drops per wave | 3 | 2 | 2 | 2 |
| Random Star Core cap | 2 | 1 | 1 | 1 |
| Standard relief | Enabled | Enabled | Conditional | Disabled |
| Starting shared lives | 3 | 3 | 3 | 3 |
| Score multiplier | 0.80× | 1.00× | 1.35× | 1.75× |

#### Unlock rules

| Tier | Unlock condition |
|---|---|
| Drift | Available immediately |
| Standard | Available immediately |
| Tempest | Complete Standard |
| Eclipse | Complete Tempest |

Drift is an accessible complete experience, not an abbreviated campaign.

Tempest relief requires a player to be at least three power levels below the standard relief target.

Eclipse disables ordinary wave-start relief. Explicitly guaranteed encounter rewards remain governed by their own reward definitions.

### 5.2 Replacing existing linear HP scaling

The current formula is unsuitable for a 100-wave campaign:

**Existing multiplier:** 1 + 0.15 × (global wave − 1).

At Wave 100, this would reach 15.85× enemy HP before other modifiers.

Replace it with chapter-based progression.

#### Ordinary enemy HP

**Final HP = Base HP × Chapter multiplier × Local wave multiplier × Difficulty HP × Co-op HP × Elite modifier × Endless modifier.**

Local wave multiplier:

**1 + 0.012 × (local wave − 1).**

Round to the nearest whole HP, with a minimum of one.

Do not additionally apply the old global-wave formula.

#### Standard single-player examples

| Location | Drone | Weaver | Lancer |
|---|---:|---:|---:|
| Chapter 1, Wave 1 | 20 | 30 | 90 |
| Chapter 2, Wave 1 | 22 | 33 | 99 |
| Chapter 4, Wave 1 | 27 | 41 | 122 |
| Chapter 6, Wave 1 | 32 | 48 | 143 |
| Chapter 8, Wave 1 | 38 | 56 | 169 |
| Chapter 10, Wave 1 | 44 | 67 | 200 |
| Chapter 10, Wave 7 | 48 | 71 | 214 |

These examples exclude elite and encounter-specific modifiers.

### 5.3 Fire-rate scaling

Chapter fire-rate multiplier:

**1 + 0.035 × (chapter index − 1).**

Chapter 10 therefore has a baseline fire-rate multiplier of 1.315×.

Apply:

- Chapter fire-rate multiplier.
- Difficulty fire-rate multiplier.
- Wave-specific fire-rate multiplier.
- Co-op fire-rate multiplier.
- Elite modifier, where applicable.
- Endless modifier, where applicable.

Convert the resulting rate into a firing interval by dividing the base interval by the multiplier.

#### Hard fairness caps

| Property | Maximum |
|---|---:|
| Ordinary enemy fire-rate multiplier | 1.95× |
| Ordinary enemy projectile-speed multiplier | 1.30× |
| Ordinary enemy movement-speed multiplier | 1.45× |
| Hazard density multiplier | 1.80× |
| Baseline concurrent enemies | 64 |
| Baseline concurrent hostile shots | 104 |

Boss attack timings are authored separately and must not inherit ordinary enemy scaling automatically.

### 5.4 Boss scaling

Boss configurations already contain encounter-specific durability and progression.

Apply only:

- Authored encounter HP.
- Difficulty boss HP multiplier.
- Co-op boss HP multiplier.
- Endless boss HP multiplier.

Do not apply the chapter ordinary-enemy HP multiplier a second time.

### 5.5 Two-player local co-op

Co-op should increase encounter complexity without turning every enemy into a damage sponge.

| Property | Single-player | Two-player |
|---|---:|---:|
| Ordinary enemy HP | 1.00× | 1.18× |
| Formation population | 1.00× | 1.25× |
| Enemy fire rate | 1.00× | 1.06× |
| Enemy projectile speed | 1.00× | 1.00× |
| Hazard density | 1.00× | 1.12× |
| Boss HP | 1.00× | 1.55× |
| Random pickup chance | Tier default | Tier default |
| Random pickup cap | Tier default | Tier default + 1 |
| Random Star Core cap | Tier default | Tier default + 1 |
| Shared starting lives | 3 | 3 |
| Relief evaluation | Per player | Per player |

Population scaling is applied when building eligible formation groups, not to fixed objectives, courier counts or individually authored bosses.

#### Co-op fairness

- Use the session's selected player count for encounter scaling.
- Do not change enemy HP dynamically when a player dies.
- Newly spawned attackers should distribute pressure between living players where their native targeting rules permit.
- Preserve the Weaver's existing nearest-player targeting.
- Do not generate simultaneous aimed attacks directly on a respawning player.
- Safe movement corridors must accommodate two Raptor collision volumes where practical.
- Team-wide bonuses are awarded once, not once per player.

### 5.6 Score attribution

All earned score enters the existing shared score.

| Score source | Contribution credit |
|---|---|
| Enemy destruction | Player responsible for the final damage |
| Pickup collection | Collector |
| Personal named bonus | Qualifying player |
| Team named bonus | Split among participating players |
| Wave-clear reward | Split among participating players |
| Chapter-clear reward | Split among participating players |
| Campaign-completion reward | Split among participating players |

For an uneven integer split, assign the remaining point to the participating player with the lower current contribution. Resolve exact ties in player index order.

Apply the selected difficulty and Endless score multipliers once per award, before attribution. Round once to the nearest integer.

---

## 6. Named bonus scoring system

The bonus system should reward different play styles rather than only enemy destruction.

Existing pickup bonuses, weapon rewards and the once-per-session Full Power bonus remain unchanged in identity.

### 6.1 Bonus catalogue

| Bonus | Trigger | Base score | Event name | Limit |
|---|---|---:|---|---|
| Flash Cascade | Destroy 6 enemies within 1.5 s | 1,500 | `BonusFlashCascade` | Once per player per wave |
| Silent Cargo | Complete a combat wave without collecting a pickup | 2,000 | `BonusSilentCargo` | Once per team per wave |
| Perfect Orbit | Destroy every eligible enemy without an escape | 1,250 | `BonusPerfectOrbit` | Once per team per wave |
| Lightbreak | Complete a wave within 70% of its par time | 1,750 | `BonusLightbreak` | Once per team per wave |
| Precision Burn | Achieve at least 75% volley accuracy | 1,500 | `BonusPrecisionBurn` | Once per player per wave |
| Untouched Sky | Finish a chapter without a player death | 12,000 | `BonusUntouchedSky` | Once per team per chapter |
| Sealed Nova | Complete a chapter without launching a Nova Bomb | 6,000 | `BonusSealedNova` | Once per team per chapter |
| Twin Horizon | Both players each destroy at least 5 enemies without either dying | 2,500 | `BonusTwinHorizon` | Once per team per wave |
| Cold Reactor | Complete a combat wave without overheating | 1,000 | `BonusColdReactor` | Once per player per wave |
| Faultbreaker | Destroy all eligible hazards in a field before timeout | 3,000 | `BonusFaultbreaker` | Once per team per hazard wave |

All scores are base values before difficulty and Endless multipliers.

### 6.2 Exact qualification rules

#### Flash Cascade

- Use a rolling 1.5-second window.
- Count distinct enemy destruction events.
- Multiple kills from one splash or chain attack qualify.
- Exclude hazards, environmental debris and summoned objects without score.
- Nova Bomb kills do not qualify.
- Award immediately upon the sixth eligible kill.

#### Silent Cargo

- Requires at least eight eligible enemies.
- Requires at least one collectible to have spawned.
- Any collected gameplay pickup invalidates the bonus.
- Includes relief pickups and future collection systems.
- Ignored or expired pickups do not invalidate it.

#### Perfect Orbit

- Requires at least eight eligible enemies.
- No eligible enemy may escape.
- Scripted non-hostile exits do not count.
- Timed survival waves are ineligible.

#### Lightbreak

- Wave must have an authored par time.
- Requires an objective-based completion condition.
- Exclude forced-duration survival waves.
- Measure active simulation time only.
- Escaped objective enemies invalidate the bonus.

#### Precision Burn

- Requires at least 20 fired volleys.
- A volley is successful if any of its projectiles damages an eligible target.
- Multiple hits from one piercing, splash or chain volley count once.
- Shots fired after wave resolution are excluded.
- Companion-generated volleys are tracked separately and excluded.

This avoids penalising Nova Scatter for firing multiple pellets.

#### Untouched Sky

- No participating player may die during the chapter.
- Respawn invulnerability does not restore eligibility.
- Optional encounters count against the chapter's death record.

#### Sealed Nova

- Requires the Nova Bomb system to be enabled.
- Requires the team to have possessed at least one usable bomb during the chapter.
- Any bomb launch invalidates the bonus.
- If the feature is disabled, suppress the bonus entirely.

#### Twin Horizon

- Two-player sessions only.
- Each player must personally destroy five eligible enemies.
- Neither player may die during the wave.
- Shared environmental kills do not qualify.

#### Cold Reactor

- Requires 20 or more player-generated volleys.
- No `PlayerOverheated` event during the wave.
- Cooling through pickups is permitted.
- Overdrive use is permitted.

#### Faultbreaker

- Applies to eligible destructible asteroid-field encounters.
- Every required parent and spawned fragment must be resolved through destruction.
- No eligible hazard may escape.
- Timer-based cleanup does not count as destruction.

### 6.3 Bonus presentation rules

Multiple bonuses may stack.

When several bonuses are awarded simultaneously:

- Present no more than two large notifications onscreen.
- Queue remaining notifications.
- Display each for approximately 1.1 seconds.
- Combine excessive simultaneous rewards into a chapter summary.
- Do not interrupt player control.
- Do not play more than one bonus sound within 180 milliseconds.

Bonus score accounting must remain independent of presentation queue capacity.

### 6.4 Bonus configuration fields

| Key | Default or purpose |
|---|---|
| `id` | Stable unique identifier |
| `nameKey` | Localisation reference |
| `eventType` | Associated gameplay event |
| `enabled` | true |
| `score` | Base reward |
| `scope` | Player or team |
| `frequency` | Wave or chapter |
| `requiredKills` | Optional threshold |
| `windowSeconds` | Optional rolling interval |
| `minimumVolleys` | Optional firing threshold |
| `accuracyThreshold` | Optional accuracy requirement |
| `parTimeFactor` | Optional speed requirement |
| `requiredFeature` | Optional integration dependency |
| `eligibleArchetypes` | Allowed wave types |
| `excludeSecretWaves` | true by default |

---

## 7. Events, sounds, HUD and localisation

### 7.1 Gameplay events

Keep event generation inside the gameplay simulation. Presentation remains the responsibility of `app::GameScene`.

Use stable symbolic event names. Preserve existing event numeric assignments and append new values without renumbering established events.

#### Campaign events

| GameEventType | Value payload | Archetype/reference |
|---|---|---|
| `CampaignStarted` | Selected difficulty index | Campaign mode |
| `ChapterStarted` | Chapter number | Chapter ID |
| `ChapterIntroShown` | Chapter number | Chapter ID |
| `WaveStarted` | Global wave number | Wave archetype |
| `FormationStarted` | Scheduled group size | Formation ID |
| `EliteSpawned` | Elite maximum HP | Enemy archetype |
| `HazardWaveStarted` | Local wave number | Hazard profile |
| `BonusWaveStarted` | Local wave number | Bonus archetype |
| `WaveObjectiveCompleted` | Global wave number | Wave ID |
| `WaveCleared` | Awarded clear score | Wave ID |
| `WaveIntermissionStarted` | Duration in milliseconds | Wave ID |
| `SecretEncounterOffered` | Chapter number | Secret ID |
| `SecretEncounterStarted` | Chapter number | Secret ID |
| `SecretEncounterCompleted` | Reward score | Secret ID |
| `ChapterCleared` | Chapter reward score | Chapter ID |
| `WarpStarted` | Destination chapter number | Destination ID |
| `WarpCompleted` | Destination chapter number | Destination ID |
| `CampaignCompleted` | Completion reward score | Difficulty ID |
| `EndlessCycleCompleted` | Completed cycle number | Endless mode |
| `DifficultyUnlocked` | Difficulty index | Difficulty ID |

#### Named bonus events

Each bonus event from Section 6 carries:

| Field | Meaning |
|---|---|
| Event type | Specific named bonus |
| Value | Actual score awarded |
| Archetype | Stable bonus ID |
| Player index | Recipient or team sentinel |
| Global wave | Numbered wave context |
| Chapter index | Chapter context |

An optional generic `BonusAwarded` event may be emitted for analytics, but must never award score a second time.

### 7.2 Synthesized sound design

The campaign should continue the existing procedural audio approach.

| Sound ID | Duration | Sonic direction |
|---|---:|---|
| `ChapterArrival` | 1.35 s | Three rising glassy tones over a soft low-frequency pulse |
| `WaveStart` | 0.32 s | Compact ascending electronic interval |
| `WaveClear` | 0.65 s | Bright resolving two-note chord |
| `ChapterClear` | 1.65 s | Broad five-note harmonic resolution |
| `WarpCharge` | 1.10 s | Rising filtered oscillator and deepening resonance |
| `WarpTransit` | 1.70 s | Sweeping noise with a controlled stereo expansion |
| `WarpArrival` | 0.65 s | Soft impact followed by a crystalline tail |
| `HazardWarning` | 0.52 s | Two descending hollow pulses |
| `EliteArrival` | 0.48 s | Metallic low-mid strike with a short rising overtone |
| `BonusAward` | 0.42 s | Bright paired chime |
| `BonusMajor` | 0.92 s | Rich ascending arpeggio |
| `SecretSignal` | 0.85 s | Three irregular high-frequency communication tones |
| `CampaignVictory` | 3.80 s | Original layered harmonic fanfare |
| `DifficultyUnlocked` | 0.80 s | Expanding resonant chord |

#### Audio priorities

1. Immediate player danger and destruction.
2. Enemy attack warnings.
3. Overheat and gameplay-critical pickup cues.
4. Chapter and encounter transitions.
5. Bonus notifications.
6. Ambient scenery.

Avoid masking important enemy-shot warnings with reward sounds.

All musical motifs must be original.

### 7.3 HUD layout

The existing player-facing weapon and heat presentation should remain intact.

#### Shared top-centre region

| Element | Presentation |
|---|---|
| Chapter identity | Small location name and chapter number |
| Wave progress | Local wave number out of 10 |
| Campaign progress | Ten-segment chapter strip |
| Special objective | Context-sensitive short instruction |
| Survival timer | Only when required |

#### Player HUD regions

| Row | Contents |
|---:|---|
| 1 | Player identity and contribution |
| 2 | Existing player-state indicators |
| 3 | Weapon name, power and overheat |
| Reserved extension | Future companion timer |

#### Shared session region

- Shared score.
- Shared remaining lives.
- Future shared Nova Salvage counter.
- Difficulty indicator where space permits.

#### Layout rules

- Avoid duplicating the chapter counter for each player.
- Keep primary chapter text away from enemy spawn lanes.
- Avoid persistent centre-screen notifications during combat.
- Show global wave number in pause and results screens.
- Keep the local wave number more prominent during gameplay.
- Collapse secondary labels on narrow screens rather than reducing critical text below readable size.

### 7.4 Banner art direction

#### General visual language

Premium hard-surface holographic panels with:

- Chamfered ends.
- Dark translucent backing.
- Thin illuminated upper edge.
- Restrained corner brackets.
- Short horizontal reveal animation.
- No large opaque panels during live combat.

#### Interface palette

| Role | Colour |
|---|---|
| Panel background | `#081423` |
| Panel secondary | `#10263B` |
| Primary text | `#EDF7FF` |
| Secondary text | `#9DB7D2` |
| Campaign accent | `#96E1FF` |
| Bonus accent | `#FFD24A` |
| Elite accent | `#D5A1FF` |
| Hazard warning | `#FF9860` |
| Victory accent | `#FFE8A3` |
| Critical warning | `#FF625C` |

#### Animation timing

| Banner | Enter | Hold | Exit |
|---|---:|---:|---:|
| Chapter intro | 0.35 s | 2.10 s | 0.35 s |
| Wave intro | 0.20 s | 1.20 s | 0.20 s |
| Hazard warning | 0.15 s | 1.10 s | 0.15 s |
| Named bonus | 0.15 s | 0.80 s | 0.15 s |

No baked-in lettering in SVG assets. All text is rendered by the localisation-aware interface.

### 7.5 Campaign map art brief

#### Screen concept

A vertical stellar route leading from an outer-rim relay at the bottom toward Aurevex at the top.

Ten individually recognisable destination nodes are connected by a broken luminous navigation path.

The route should gently curve instead of forming a perfectly straight ladder.

#### Recommended environment assets

| Asset | Canvas | Art direction |
|---|---|---|
| `map_vesper_reach.svg` | 256×256 | Blue twilight relay world |
| `map_nymora.svg` | 256×256 | Emerald atmosphere and luminous cloud bands |
| `map_kharos_drift.svg` | 256×256 | Copper mineral world |
| `map_velith_crown.svg` | 256×256 | Violet planet with fractured rings |
| `map_shatterveil.svg` | 256×256 | Broken crescent of lunar debris |
| `map_ossyra.svg` | 256×256 | Cold industrial world with mechanical seams |
| `map_theryn_forge.svg` | 256×256 | Charcoal shell and volcanic fissures |
| `map_elaris_scar.svg` | 256×256 | Magenta ion fracture |
| `map_caelith_gate.svg` | 256×256 | Gold-lit fortified orbit |
| `map_aurevex.svg` | 256×256 | Golden stellar disc with a layered corona |

Use each chapter's existing palette as the basis for its map asset.

> **Art status (2026-12-21):** all ten `map_*.svg` nodes are delivered and accepted — stored in
> `assets/art/svg/` (256² canvases, destination world only, no brackets/markers), MANIFEST entries
> added in `tools/review_sprite.py`, review rows and composite checks in
> `docs/ART_DIRECTION.md` §2/§5 (`combo_map_nodes.png`, `combo_map_nodes_64_up.png`). Not wired
> into the UI yet — the campaign map screen does not exist in code.

#### Map node states

| State | Treatment |
|---|---|
| Locked | Reduced saturation, dim rim |
| Available | Cyan navigation bracket |
| Current | Brighter rim and slow pulse |
| Completed | Small gold completion marker |
| Final destination | Distinct animated stellar corona |

The navigation path, completion markers and active selection effects should be drawn by the interface rather than permanently included in destination artwork.

#### SVG requirements

- Self-contained SVG 1.1.
- Transparent background.
- Inline attributes.
- No external references.
- No filters, embedded images or text.
- Consistent upper-left key light.
- Readable at 48–80 px.
- Decorative glows created with transparent gradients.
- No insignia or lettering.

### 7.6 Localisation catalogue — chapter names

| Key | English | Persian |
|---|---|---|
| `CHAPTER_VESPER_REACH` | Vesper Reach | مرز شامگاه |
| `CHAPTER_NYMORA` | Nymora | نیمورا |
| `CHAPTER_KHAROS_DRIFT` | Kharos Drift | پهنهٔ خاروس |
| `CHAPTER_VELITH_CROWN` | Velith Crown | تاج ولیث |
| `CHAPTER_SHATTERVEIL` | The Shatterveil | پردهٔ شکسته |
| `CHAPTER_OSSYRA` | Ossyra | اوسیرا |
| `CHAPTER_THERYN_FORGE` | Theryn Forge | کورهٔ تِرین |
| `CHAPTER_ELARIS_SCAR` | Elaris Scar | شکاف الاریس |
| `CHAPTER_CAELITH_GATE` | Caelith Gate | دروازهٔ کایلیث |
| `CHAPTER_AUREVEX` | Aurevex | اورِوِکس |

Each chapter additionally requires matching `_INTRO` and `_CLEAR` localisation entries containing its short narrative hook and completion message.

### 7.7 Localisation catalogue — campaign and HUD

| Key | English | Persian |
|---|---|---|
| `MENU_CAMPAIGN` | Campaign | کارزار |
| `MENU_ENDLESS` | Endless | بی‌پایان |
| `MENU_DIFFICULTY` | Difficulty | درجهٔ سختی |
| `HUD_CHAPTER` | Chapter {chapter} | فصل {chapter} |
| `HUD_WAVE` | Wave {wave}/{max} | موج {wave} از {max} |
| `HUD_GLOBAL_WAVE` | Total wave: {wave} | موج کلی: {wave} |
| `HUD_CYCLE` | Cycle {cycle} | دور {cycle} |
| `HUD_TIME_LEFT` | Time: {seconds} | زمان: {seconds} |
| `HUD_OBJECTIVE` | Objective | هدف |
| `HUD_ENEMIES_LEFT` | Remaining: {count} | باقی‌مانده: {count} |
| `BANNER_WAVE_CLEAR` | Wave Clear! | موج پاک‌سازی شد! |
| `BANNER_CHAPTER_CLEAR` | Chapter Clear! | فصل به پایان رسید! |
| `BANNER_WARP` | Warp Drive Engaged | پیشران جهش فعال شد |
| `BANNER_ENTERING` | Entering {chapter} | ورود به {chapter} |
| `BANNER_HAZARD` | Hazard Ahead! | خطر در پیش است! |
| `BANNER_ELITE` | Vanguard Incoming! | پیشتازان در راه‌اند! |
| `BANNER_SECRET` | Hidden Signal Detected | سیگنال پنهان شناسایی شد |
| `BANNER_VICTORY` | The Star Is Safe! | ستاره نجات یافت! |
| `BANNER_CAMPAIGN_COMPLETE` | Campaign Complete! | کارزار به پایان رسید! |
| `BANNER_UNLOCKED` | Difficulty Unlocked | درجهٔ سختی جدید باز شد |
| `ACTION_ACCEPT_SIGNAL` | Follow Signal | دنبال کردن سیگنال |
| `ACTION_SKIP_SIGNAL` | Continue Route | ادامهٔ مسیر |

### 7.8 Localisation catalogue — wave identities

| Key | English | Persian |
|---|---|---|
| `WAVE_FIRST_CONTACT` | First Contact | نخستین برخورد |
| `WAVE_CROSSING_LIGHTS` | Crossing Lights | نورهای متقاطع |
| `WAVE_HEAVY_RECEPTION` | Heavy Reception | استقبال سنگین |
| `WAVE_METEOR_PASSAGE` | Meteor Passage | گذرگاه شهاب‌ها |
| `WAVE_SPLIT_SIGNAL` | Split Signal | سیگنال دوشاخه |
| `WAVE_BROKEN_RANKS` | Broken Ranks | صفوف شکسته |
| `WAVE_FIRST_VANGUARD` | First Vanguard | نخستین پیشتاز |
| `WAVE_FRACTURE_FIELD` | Fracture Field | میدان سنگ‌پاره‌ها |
| `WAVE_INTERCEPT` | Intercept | رهگیری |
| `WAVE_OUTER_LOCK` | Outer Lock | دژ بیرونی |
| `WAVE_SUPPLY_RUN` | Supply Run | عملیات تدارکاتی |
| `WAVE_ENCIRCLEMENT` | Encirclement | محاصره |
| `WAVE_ASSAULT` | Assault | یورش |
| `WAVE_ESCORT` | Escort | اسکورت |
| `WAVE_SURVIVAL` | Survival | بقا |
| `WAVE_HAZARD_FINALE` | Break the Veil | عبور از پرده |
| `WAVE_HIDDEN_SIGNAL` | Hidden Signal | سیگنال پنهان |

All remaining authored wave titles require the same catalogue convention.

### 7.9 Localisation catalogue — difficulty and bonuses

| Key | English | Persian |
|---|---|---|
| `DIFFICULTY_DRIFT` | Drift | آرام |
| `DIFFICULTY_STANDARD` | Standard | معمولی |
| `DIFFICULTY_TEMPEST` | Tempest | طوفان |
| `DIFFICULTY_ECLIPSE` | Eclipse | کسوف |
| `BONUS_FLASH_CASCADE` | Flash Cascade! | نابودی زنجیره‌ای! |
| `BONUS_SILENT_CARGO` | Silent Cargo! | بدون غنیمت! |
| `BONUS_PERFECT_ORBIT` | Perfect Orbit! | پاک‌سازی کامل! |
| `BONUS_LIGHTBREAK` | Lightbreak! | سریع‌تر از نور! |
| `BONUS_PRECISION_BURN` | Precision Burn! | شلیک دقیق! |
| `BONUS_UNTOUCHED_SKY` | Untouched Sky! | بدون تلفات! |
| `BONUS_SEALED_NOVA` | Sealed Nova! | نوا دست‌نخورده! |
| `BONUS_TWIN_HORIZON` | Twin Horizon! | هماهنگی دو نفره! |
| `BONUS_COLD_REACTOR` | Cold Reactor! | راکتور خنک! |
| `BONUS_FAULTBREAKER` | Faultbreaker! | خردکنندهٔ سنگ‌ها! |
| `BONUS_WAVE_CLEAR` | Wave Clear | پایان موج |
| `BONUS_CHAPTER_CLEAR` | Chapter Clear | پایان فصل |
| `BONUS_CAMPAIGN_CLEAR` | Campaign Complete | پایان کارزار |
| `BONUS_CYCLE_CLEAR` | Cycle Complete | پایان دور |

#### Persian interface requirements

- Support proper right-to-left text shaping.
- Preserve numeric placeholder ordering.
- Isolate embedded English weapon identifiers where necessary.
- Use Persian digits according to the selected language setting.
- Avoid embedding punctuation or separators outside translated formatting strings.
- Reserve approximately 30% additional horizontal space for translated labels.
- Mirror interface alignment where appropriate, not the gameplay coordinate system.

---

## 8. Acceptance tests

The following names are suitable for direct conversion into GoogleTest suites and test cases.

### 8.1 Campaign loading and validation

| Test name | Expected result |
|---|---|
| `CampaignLoadsTenChapters` | Exactly ten chapters load |
| `CampaignContainsOneHundredNumberedWaves` | Exactly 100 numbered waves |
| `EveryChapterContainsTenWaves` | No missing local wave slots |
| `CampaignContainsNineBossSlots` | Exactly nine boss encounters |
| `ShatterveilContainsNoBoss` | Hazard-only chapter has no boss |
| `ShatterveilContainsNoStandardEnemies` | Only allowed hazard scripts exist |
| `CampaignChapterIdsAreUnique` | No duplicate IDs |
| `CampaignWaveIdsAreUnique` | No duplicate wave IDs |
| `CampaignRejectsUnknownFormationId` | Invalid configuration rejected |
| `CampaignRejectsMissingRequiredBoss` | Missing mandatory reference rejected |
| `CampaignRejectsCircularSpawnDependencies` | Invalid scripts cannot deadlock |
| `CampaignRejectsImpossibleSpawnBudget` | Impossible mandatory groups rejected |
| `CampaignUsesBuiltInDefaultsWithoutDataFile` | Fileless operation succeeds |
| `CampaignBuiltInDefaultsMatchGameplayJson` | External and built-in data agree |

### 8.2 Wave director

| Test name | Expected result |
|---|---|
| `CampaignStartsAtVesperReachWaveOne` | Correct initial state |
| `OpeningWavePreservesLegacyEnemyGroups` | Five Drones, four Weavers, three Lancers |
| `WaveDoesNotClearWithPendingSpawnGroups` | No premature completion |
| `WaveDoesNotClearWithDeferredSpawns` | Deferred groups remain pending |
| `WaveClearsWhenAllObjectivesResolve` | Correct completion |
| `WaveClearAwardsExactlyOnce` | No duplicate score |
| `WaveIntermissionLastsTwoPointFiveSeconds` | Existing timing preserved |
| `WaveTenAdvancesToNextChapter` | Correct chapter progression |
| `GlobalWaveIndexRemainsContinuous` | No resets across chapters |
| `SecretWaveDoesNotIncrementGlobalWave` | Optional content excluded |
| `SurvivalWaveEndsAtConfiguredDuration` | Timer-based completion works |
| `EscapedEnemiesDoNotAwardKillScore` | No score for missed targets |
| `PauseFreezesWaveElapsedTime` | Gameplay time remains unchanged |
| `IdenticalSeedsProduceIdenticalSpawnSchedules` | Deterministic replay behaviour |

### 8.3 Chapter transitions

| Test name | Expected result |
|---|---|
| `ChapterClearAwardsConfiguredScore` | Correct scaled chapter reward |
| `ChapterClearResetsHeatForBothPlayers` | Both heat states cleared |
| `ChapterClearCancelsOverheatLockout` | Firing is restored |
| `ChapterClearRestoresOverdriveAvailability` | Cooldown is cleared |
| `ChapterTransitionPreservesWeaponType` | Weapon remains equipped |
| `ChapterTransitionPreservesPowerLevel` | No level reset |
| `ChapterTransitionPreservesSharedLives` | No free lives |
| `ChapterTransitionPreservesFullPowerFlags` | No repeated session bonus |
| `ChapterTransitionPreservesNovaSalvage` | Future integration maintained |
| `WarpPausesWingmanDuration` | Future companion duration preserved |
| `WarpTransitionLastsSevenSeconds` | Correct transition timing |
| `FinalChapterCompletesCampaignWithoutLooping` | Campaign terminates correctly |
| `CampaignVictoryAwardsCompletionBonusOnce` | One victory award |
| `FinalBossSimultaneousPlayerDeathGrantsVictory` | Defined tie resolution |

### 8.4 Difficulty and co-op

| Test name | Expected result |
|---|---|
| `StandardDifficultyPreservesBaseEnemyStatsAtWaveOne` | Existing baseline preserved |
| `CampaignDoesNotApplyLegacyGlobalWaveScaling` | No runaway HP growth |
| `ChapterTenStandardDroneHasExpectedHealth` | 44 HP at local Wave 1 |
| `ChapterTenStandardLancerHasExpectedHealth` | 200 HP at local Wave 1 |
| `DifficultyMultiplierAppliesExactlyOnce` | No duplicate scaling |
| `BossHealthIgnoresOrdinaryChapterMultiplier` | Authored durability preserved |
| `CoopOrdinaryEnemyHealthUsesOnePointEighteenMultiplier` | Correct co-op HP |
| `CoopFormationPopulationUsesConfiguredMultiplier` | Correct group expansion |
| `CoopDoesNotDoubleEnemyHealth` | No naive doubling |
| `CoopEnemyHealthDoesNotChangeAfterPlayerDeath` | Stable existing entities |
| `EnemyFireRateRespectsMaximumMultiplier` | Fairness cap enforced |
| `HazardDensityRespectsMaximumMultiplier` | Density cap enforced |
| `DriftUsesIncreasedPickupChance` | 14% configured probability |
| `EclipseDisablesOrdinaryRelief` | No ordinary relief |
| `TempestReliefRequiresThreeLevelDeficit` | Threshold applied |
| `ReliefEvaluatesEachPlayerIndependently` | Correct owner targeting |
| `EncounterReliefDoesNotStackWithOrdinaryRelief` | No duplicated guaranteed drops |

### 8.5 Named bonuses

| Test name | Expected result |
|---|---|
| `FlashCascadeRequiresSixKillsWithinWindow` | Correct rolling-window trigger |
| `FlashCascadeAwardsOncePerPlayerPerWave` | Duplicate prevention |
| `FlashCascadeExcludesNovaBombKills` | Correct source filtering |
| `SilentCargoRequiresPickupOpportunity` | No free bonus without a drop |
| `SilentCargoFailsAfterReliefCollection` | Relief counts as pickup |
| `PerfectOrbitFailsWhenEnemyEscapes` | Escapes invalidate bonus |
| `LightbreakUsesActiveSimulationTime` | Pause excluded |
| `LightbreakRejectsForcedDurationSurvival` | Ineligible archetype excluded |
| `PrecisionBurnCountsMultiPelletVolleyOnce` | Weapon-independent accuracy |
| `PrecisionBurnRequiresTwentyVolleys` | Minimum activity enforced |
| `UntouchedSkyFailsAfterEitherPlayerDies` | Shared chapter condition |
| `SealedNovaRequiresUsableBombDuringChapter` | Meaningful eligibility |
| `SealedNovaDisabledWhenNovaSystemUnavailable` | Optional dependency respected |
| `TwinHorizonRequiresBothPlayersToQualify` | Contributions enforced |
| `ColdReactorFailsAfterAnyOverheatEvent` | Correct player-level tracking |
| `FaultbreakerRequiresAllSpawnedFragmentsDestroyed` | Complete field objective |
| `NamedBonusScoreAppliesDifficultyMultiplierOnce` | Correct score scaling |
| `TeamBonusDoesNotDoubleSharedScore` | One team award |
| `BonusNotificationOverflowDoesNotLoseScore` | Presentation-independent scoring |

### 8.6 Optional content and Endless

| Test name | Expected result |
|---|---|
| `CourierEligibleWhenNoNovaBombWasUsed` | Correct chapter condition |
| `CourierFallsBackToSupplyRunAfterBombUse` | Correct replacement encounter |
| `CourierEligibilityDefaultsTrueWithoutNovaSystem` | Independent development supported |
| `CourierEligibilityDoesNotChangeAfterWaveEntry` | Stable encounter |
| `SecretEncounterRequiresAllUnlockConditions` | Correct qualification |
| `SecretEncounterCanBeSkippedWithoutPenalty` | Optional route behaves correctly |
| `SecretEncounterDoesNotTriggerRelief` | No additional relief |
| `EndlessUnlocksAfterCampaignCompletion` | Correct progression |
| `EndlessRestartsAtVesperReachAfterCycle` | Rotation works |
| `EndlessPreservesLivesBetweenCycles` | No free recovery |
| `EndlessDifficultyScalingRespectsCaps` | Bounded progression |
| `EndlessDoesNotRepeatFullPowerSessionBonus` | Existing session rule preserved |

### 8.7 Resource and presentation integration

| Test name | Expected result |
|---|---|
| `CampaignNeverExceedsEnemyPoolCapacity` | No more than 128 entities |
| `CampaignNeverExceedsEnemyShotPoolCapacity` | No more than 128 shots |
| `DeferredEnemySpawnDoesNotOverwriteActiveEnemy` | Entity integrity preserved |
| `SuppressedEnemyShotsDoNotAccumulateIntoBurst` | No delayed firing spike |
| `GameplayCampaignRunsWithoutRenderingDependencies` | Simulation remains independent |
| `CampaignEventsContainCorrectChapterAndWaveContext` | Presentation receives correct data |
| `CampaignEnglishCatalogContainsEveryRequiredKey` | Complete English localisation |
| `CampaignPersianCatalogContainsEveryRequiredKey` | Complete Persian localisation |
| `CampaignLocalizationPlaceholdersMatchAcrossLanguages` | Compatible formatting |
| `CampaignContributionTotalsMatchSharedScore` | No lost or duplicated contribution |

---

## 9. Risks and open questions

### 9.1 Production risks

| Risk | Severity | Mitigation |
|---|---|---|
| Repetitive 100-wave campaign | High | Reusable formation library, chapter-specific mechanics and pacing changes |
| Excessive campaign duration | High | Measure actual clear times and shorten repetitive formation groups |
| Weapon imbalance across chapters | High | Benchmark all five weapons at representative power levels |
| Late-game HP inflation | High | Replace global linear scaling with bounded chapter progression |
| Co-op becoming excessively easy | Medium | Increase population and encounter complexity before HP |
| Early co-op pickup starvation | Medium | Increase random-drop caps and retain owner-only relief |
| Projectile pool saturation | High | Enforce budgets and deterministic suppression |
| Hazard-only chapter becoming monotonous | Medium | Alternate navigation, destruction and survival objectives |
| Excessive reward notifications | Medium | Queue and combine presentation without discarding score |
| Missing feature dependencies | High | Validate references and isolate optional integrations |
| Persian text overflow | Medium | Test real translations at minimum supported resolution |
| Background obscuring enemy shots | High | Enforce central contrast and restrained decorative brightness |
| Duplicate built-in and JSON data diverging | High | Automated parity tests |
| Endless mode reaching unfair speeds | High | Hard scaling caps and formation variations |

### 9.2 Balancing telemetry

Collect the following metrics locally during development:

- Average wave completion time.
- Average chapter completion time.
- Deaths by chapter and wave.
- Player weapon selection frequency.
- Average weapon level at chapter entry.
- Overheats per minute.
- Pickup spawn and collection rates.
- Relief-core collection percentage.
- Enemy escape rate.
- Active projectile pool high-water mark.
- Boss encounter duration.
- Named bonus frequency.
- Single-player versus co-op completion time.

#### Initial playtest targets

| Metric | Standard target |
|---|---:|
| Chapter 1 completion rate for new players | 80–90% |
| Chapter 3 completion rate for new players | 55–70% |
| Experienced-player campaign completion rate | 45–65% |
| Average campaign completion time | 75–100 min |
| Average co-op campaign time relative to solo | 85–105% |
| Normal enemy-shot pool peak | Below 90% of physical capacity |
| Chapter 10 average weapon level | 7–10 |
| Ordinary wave clear duration | 25–55 s |

These values are initial design targets, not measured results. Final tuning requires weapon DPS measurements and representative playtests.

### 9.3 Recommended production priority

| Priority | Work |
|---|---|
| P0 | Data-driven wave director |
| P0 | Existing wave migration |
| P0 | Chapter progression and scoring |
| P0 | Replacement HP scaling |
| P0 | Pool-safe spawning |
| P0 | Standard and co-op balancing |
| P1 | Complete 100-wave authored campaign |
| P1 | Chapter backgrounds and warp transitions |
| P1 | Difficulty tiers |
| P1 | Named scoring bonuses |
| P1 | English/Persian campaign interface |
| P2 | Campaign navigation map |
| P2 | Endless mode |
| P2 | Secret encounters |
| P2 | Additional formation permutations |

### 9.4 Phase 6d-1 definition of done

Phase 6d-1 is architecturally complete when:

- Campaign progression is entirely data-driven.
- The original looping script has become Chapter 1, Wave 1.
- The director supports all required encounter categories.
- Numbered wave progression supports ten chapters and 100 waves.
- All conventional formations function independently of rendering.
- Chapter transitions preserve the correct session state.
- Difficulty and co-op multipliers are independently configurable.
- Named scoring bonuses cannot award duplicates.
- Both languages contain the required interface keys.
- Gameplay runs without external data using validated defaults.
- Automated campaign simulation cannot exceed fixed entity pools.
- Gameplay can expose presentation events without depending on graphics or audio libraries.

The complete campaign becomes release-ready only after all mandatory encounter content is implemented, all 100 waves are authored and validated, and the resulting campaign has passed full solo and co-op playthrough testing.

**Open questions:** Should campaign progress support chapter checkpoints between sessions, should Tempest and Eclipse require sequential unlocks, and should optional secret encounters ship with the initial campaign release or remain a post-launch feature?

---

## 10. Local review notes (2026-12-21)

Reviewed against the code at commit `de9c6ee` (Phase 6a + 6e implemented, 109/109 tests passing). The document is accepted **as the design for Phase 6d-1**; the points below are the reconciliations to apply while implementing it. Section references are to the document above.

### 10.1 Claims verified against the current code

| Document claim | Code today | Verdict |
|---|---|---|
| Base enemy HP (examples in §5.2) | `assets/data/gameplay.json` `enemies`: drone 20, weaver 30, lancer 90 | ✔ The §5.2 table reproduces exactly with round-half-up: e.g. chapter 10 wave 7 = 20 × 2.22 × 1.072 = 47.6 → 48, 30 → 71.4 → 71, 90 → 214.2 → 214. |
| "Existing 5-Drone V, 4-Weaver line, 3-Lancer arc" becomes chapter 1 wave 1 (§2.5) | `defaultWaveConfig()` / `wave.formations`: 5 Drones V @0.8 s, 4 Weavers line @4.5 s, 3 Lancers arc @8.5 s | ✔ identical |
| Existing 250-point wave-clear reward, 2.5 s intermission (§4.2) | `WaveConfig::clearBonus = 250`, `clearDelay = 2.5` | ✔ |
| Standard tier: 10% random pickup chance, 2 random drops per wave, 1 Star Core cap, 3 shared lives (§5.1) | `pickups.dropChance = 0.10`, `maxDropsPerWave = 2`, `coreChance = 0.5` with a fixed one-core-per-wave rule, `rules.sharedLives = 3` | ✔ (the tier table needs per-tier overrides of the pickup tuning) |
| Enemy pool 128, enemy-shot pool 128; budgets 64 / 104 (§3.11) | `tuning.enemyPoolCapacity = 128`, `enemyShotPoolCapacity = 128` | ✔ capacities exist; the 64 / 104 operating budgets are new config |
| "The old global-wave formula reaches maximum power too early" (§4.5) | `spawnCharityForWave()` target = `min(weapons.maxLevel, charityBaseLevel + charityPerWave × (wave − 1))` = `min(10, wave − 1)` — max power from wave 11 | ✔ premise confirmed; the chapter/local-wave table replaces it |
| Overdrive availability exists (§4.4) | `GameplayTuning::specialDuration` / `specialCooldown`, `HUD_OVERDRIVE` | ✔ |
| Full Power bonus once per player per session (§4.4, §4.8) | `maxPowerAwarded_` in `GameSession` | ✔ |
| Campaign depends on 6a and 6e only; 6b/6c optional (§2.8, §4.4, §6.2) | 6a + 6e implemented; 6b/6c designed only | ✔ the "if Phase 6b is not enabled" fallbacks keep 6d-1 independent of them |

### 10.2 Conflicts with existing names and contracts (resolve during 6d-1A / 6d-1D)

| # | Document (§) | Current code | Resolution |
|---|---|---|---|
| C1 | `HUD_WAVE` = "Wave {wave}/{max}" / "موج {wave} از {max}" (§7.7) | `HUD_WAVE` already exists = "Wave {number}" / "موج {number}", formatted with `{number}` in `GameScene::drawHud` (`src/app/GameScene.cpp:967`) | Keep `HUD_WAVE` as it is (existing consumers and tests). Add `HUD_WAVE_PROGRESS` = "Wave {number}/{max}" / "موج {number} از {max}" for the top-centre wave counter; both placeholders must exist in `en` and `fa`. |
| C2 | `BANNER_WAVE_CLEAR` = "Wave Clear!" (§7.7) | `WAVE_CLEAR` = "Wave Clear!" / "موج تمام شد!" already exists and is drawn by the wave-clear banner (`GameScene.cpp:1067`) | Reuse `WAVE_CLEAR`; drop `BANNER_WAVE_CLEAR` (or make it an alias in the catalog loader). The other nine `BANNER_*` keys are new. |
| C3 | New event `WaveCleared` (§7.1) | `WaveCompleted` already exists and is emitted with `value` = clear bonus (`GameSession.cpp:770`), consumed at `GameScene.cpp:327` | Keep `WaveCompleted` as the single wave-clear event; do not add `WaveCleared`. New campaign events are appended after `ProjectileBurst` without renumbering anything. |
| C4 | Event payloads "Archetype/reference" carry string IDs — `Chapter ID`, `Wave ID`, `Formation ID`, `Hazard profile`, `Secret ID`, `Difficulty ID`, wave archetype (§7.1) | `GameEvent { type, position, playerIndex, value, archetype }` with `int archetype` (`src/gameplay/GameSession.h:53-59`) | Keep `GameEvent` a small POD: add stable numeric ID enums (chapter index, wave index, formation id, archetype id, difficulty id, secret id) and pass those in `archetype`; string IDs stay in the immutable campaign definitions the presentation layer can index by that number. Do not put `std::string` in `GameEvent`. |
| C5 | `WaveStarted` value = global wave number, archetype = wave archetype (§7.1) | `WaveStarted` value = wave number, archetype = 0 (`GameSession.cpp:51`, `:221`) | Compatible: `value` becomes the global wave (1–100 in campaign, unbounded in Endless); `archetype` carries the numeric wave-archetype id; the existing consumer reads only `value`. |
| C6 | Relief target per chapter (§4.5) | target = `min(10, wave − 1)` from `pickups.charityBaseLevel` / `charityPerWave` (`GameSession.cpp:648-654`) | Add `campaign.reliefTargets` (chapter → target for waves 1–5 / 6–10) and use it in campaign mode; keep `charityBaseLevel` / `charityPerWave` as the Endless and campaign-disabled fallback. |
| C7 | HP scaling: chapter × local wave × difficulty × co-op × elite × endless, and "do not additionally apply the old global-wave formula" (§5.2) | `WaveConfig::healthScalePerWave = 0.15` applied per cleared wave | Implement the multiplicative formula; `healthScalePerWave` is only used when `campaign.enabled == false`. Round half-up, minimum 1 HP. |
| C8 | `BONUS_*` keys for the ten named bonuses and the four score-breakdown labels (§7.9) | `BONUS_*` already means "pickup toast" (`BONUS_FIREPOWER`, `BONUS_WEAPON_SWITCH`, `BONUS_FULL_POWER`, `BONUS_RELIEF`) | No key collision, but the prefix is overloaded. Prefer `SCORE_FLASH_CASCADE … SCORE_FAULTBREAKER`, `SCORE_WAVE_CLEAR`, `SCORE_CHAPTER_CLEAR`, `SCORE_CAMPAIGN_CLEAR`, `SCORE_CYCLE_CLEAR` for the named-bonus family and leave `BONUS_*` to pickup toasts. |
| C9 | "Use Persian digits according to the selected language setting" (§7.9) | Existing `fa` catalog uses Latin digits everywhere (`موج {number}`, `{seconds} ثانیه`, `1,250`) | Pick one policy before authoring ~170 keys: either keep Latin digits (matches existing catalogs, zero risk for RTL shaping) or add a digit-shaping step in `loc.format` for `fa`. Do not mix. |
| C10 | Boss ids `warden` (rev 1–4), `hive` (rev 1–4), `final` (rev 1) and encounter archetypes `meteor_stream`, `asteroid_field`, `courier`, `supply_run` | None exist: `EnemyArchetype { Drone, Weaver, Lancer }` only; 6d-2 delivers hazards, courier and bosses | 6d-1 ships the boss *slots* and the archetype ids; references resolve through a registry. Until 6d-2 lands, production builds reject missing mandatory bosses (§3.12) and development builds use the document's marked conventional-wave substitutes. `CampaignRejectsMissingRequiredBoss` is written against the validator, not against real bosses. |
| C11 | Pause freezes every director timer (§4.1) | Pause is a `GameScene` state that stops calling `GameSession::update` | Keep all director timers inside `GameSession` and advance them only from `update(dt)`; no wall-clock time in the director. `PauseFreezesWaveElapsedTime` then holds by construction. |
| C12 | `campaign.waveIntermission` 2.5 s and `campaign.waveClearScore` 250 (§3.2) duplicate the existing `wave.clearDelay` 2.5 s and `wave.clearBonus` 250 | `WaveConfig::clearDelay` / `clearBonus` | One source of truth: the campaign values win while `campaign.enabled == true`; `wave.clearDelay` / `clearBonus` stay as the fallback when the campaign is disabled. Built-in defaults must keep the two equal (parity test). |

### 10.3 Localisation budget

The catalogues list **87 new keys** in §7.6–§7.9 (30 chapter name/intro/clear + 22 campaign/HUD + 17 wave identities + 18 difficulty/bonus/score); C1 and C2 remove two of them (`HUD_WAVE` reused, `BANNER_WAVE_CLEAR` dropped) → **85 new keys per language**. §7.8 lists 17 wave identities, 10 of them for chapter 1 and 7 generic; giving every one of the 100 waves its own title would need about 83 more `WAVE_*` keys (≈ 170 new keys per language in total). `en` and `fa` must keep identical key sets and identical placeholders — the existing catalog tests enforce both. Current catalog: 40 keys per language.

### 10.4 Open questions from the document (§9.4)

| Question | Recommendation |
|---|---|
| Chapter checkpoints between sessions? | No for the first release: a campaign run is a single arcade session (there is no profile persistence yet; Phase 7 adds it). If wanted later, a checkpoint is a `(difficulty, chapterIndex)` pair saved at `ChapterClear`; the runtime state in §3.9 is already the right shape. |
| Should Tempest and Eclipse require sequential unlocks? | Yes, as written in §5.1: Standard → Tempest → Eclipse, with Drift and Standard available from the start. Keep the unlock flag in the Phase 7 profile store, not in `gameplay`. |
| Do secret encounters ship with the initial campaign? | Follow the document's own recommendation: build the extension points (`secretWavesEnabled`, `SecretOffer` state, event types) in 6d-1 and enable the Hidden Signal content after the 100 waves are stable. Default `false`. |

### 10.5 Suggested slice order (maps §3.12 to the roadmap)

| Slice | Content | Depends on |
|---|---|---|
| 6d-1A | Campaign definitions + loader/validator + built-in defaults + parity test with `gameplay.json` | nothing |
| 6d-1B | Wave director + migration of the existing loop to chapter 1 wave 1 | 6d-1A |
| 6d-1C | Formation library + first three conventional waves | 6d-1B |
| 6d-1D | Chapter flow, HUD, banners, backgrounds, named bonuses | 6d-1B |
| 6d-1E | Difficulty profiles, co-op scaling, relief table | 6d-1D |
| 6d-1F | Full 100-wave data + localisation | 6d-1C..E, plus 6d-2 encounter content |
| 6d-2 | Hazards/asteroids, courier, Sentinel, bosses (Warden / Hive / Final), 10 campaign-map SVGs | art prompts for the external SVG model |

Nothing in 6d-1 requires 6b (Nova Bomb) or 6c (Wingman); their hooks are optional per §2.8 and §4.4.
