# Asteroids, the Bonus Courier and Optional Sentinel Bot — Design (Phase 6d-2)

> **Status:** proposed production design, accepted as design only (TD-018) — not implemented.
> **Source:** external text model (ChatGPT), "Document #2", delivered 2026-12-21; reviewed against commit `96c8fba` and `docs/CAMPAIGN_DESIGN.md`.
> **Contents:** §1–§10 = delivered document (verbatim; received in two parts — §1–§9.3 A, then §9.3 B–§10); §11 = local review notes and conflict resolutions.

---

This is Document #2 — Asteroids, the bonus courier and optional Sentinel bot.

### Phase 6d — Document 2: Asteroids, the Bonus Courier and Optional Sentinel Bot

| Document property | Value |
|---|---|
| Status | Proposed design specification — implementation pending |
| Discipline | Game design, encounter design, balance, art direction |
| Dependency | Document #1 — Phase 6d-1: Campaign, Chapters and Wave Architecture |
| Optional dependency | Phase 6b — Nova Salvage / Nova Bomb |
| Game modes | Campaign, Endless |
| Players | 1–2 local co-op |
| Presentation | Orthographic top-down, vertical playfield, stylized 2.5D |
| Languages | English, Persian |
| Data source | `assets/data/gameplay.json` with identical built-in defaults |

---

> **Local status (2026-12-21):** proposed production design delivered by the external text model (ChatGPT) and reviewed against the codebase and Document #1 (`docs/CAMPAIGN_DESIGN.md`); accepted **as design only** — nothing from this document is implemented yet (TD-018). Sections 1–10 are the delivered document, kept verbatim apart from heading levels (the first paste ended mid-sentence in §9.3 B; the remainder §9.3 B–§10 arrived in a follow-up paste and is included). Section 11 records the local review: verified numbers, the conflicts that must be resolved during implementation (D1–D10) and the suggested slice order.
>
> Related: `docs/CAMPAIGN_DESIGN.md` (Document #1), `docs/WEAPONS_POWERUPS_DESIGN.md` (§5 slices 6b/6c), `docs/ART_DIRECTION.md` (sprite rules and review log), `docs/TECHNICAL_DECISIONS.md` (TD-017, TD-018), `assets/data/gameplay.json`.

## 1. Asteroids and environmental hazards

### 1.1 Design objectives

Asteroids introduce a different form of pressure from conventional alien formations. Their challenge comes from predicting movement, managing space and deciding which obstacles deserve ammunition and heat expenditure.

Three complementary experiences are required:

| Encounter | Primary challenge | Player decision |
|---|---|---|
| `meteor_stream` | Directional traffic and safe corridors | Dodge or destroy |
| `asteroid_field` | Destructible clusters and fragmentation | Manage destruction order |
| Shatterveil hazard encounters | Sustained environmental navigation | Balance survival, firepower and pickup collection |

Asteroids should feel like physical objects moving through space, rather than alien enemies with their weapons removed.

They must remain readable even when several weapons, two player ships and multiple pickups occupy the playfield.

### 1.2 Entity architecture

**Recommendation: use one asteroid entity family with independent size and temperature properties.**

Do not introduce separate gameplay archetypes for cold, ember and solar-heated rocks. Temperature changes their balance parameters, appearance and effects, while their fundamental collision and movement rules remain consistent.

#### Entity identifiers

| Archetype ID | Category | Description |
|---|---|---|
| `asteroid_big` | Hazard | Large destructible rock that splits |
| `asteroid_small` | Hazard | Smaller independent rock or split child |
| `asteroid_fragment` | Hazard | Fast, lightweight terminal fragment |
| `courier` | Bonus enemy | Mobile cargo-bearing alien craft |
| `sentinel` | Optional enemy | Mechanical defensive sentry |

#### Temperature identifiers

| Temperature ID | Appearance | Gameplay character |
|---|---|---|
| `cold` | Blue-grey mineral rock | Predictable, introductory |
| `ember` | Dark volcanic rock with orange fissures | Faster and tougher |
| `solar` | Carbonized rock with incandescent gold fissures | Fastest, late-campaign pressure |

Temperature is assigned at spawn and does not change during an asteroid's lifetime.

Split children inherit the parent's temperature.

An asteroid is not an ordinary enemy for purposes of faction behaviour, elite selection, enemy firing, salvage generation or ordinary enemy statistics.

### 1.3 Measurement conventions

Movement and collision values below use a **720 × 1280 reference playfield**.

- Positions and speeds scale with the logical playfield.
- Radius values describe gameplay collision circles, not sprite bounds.
- Rotation is measured in degrees per second.
- Positive horizontal movement travels right.
- Positive vertical movement travels down.
- All time values are simulation seconds.
- Visual scaling must not depend on physical display resolution.

Asteroids use circular collision shapes even though their visual silhouettes are irregular. Their collision circles intentionally sit slightly inside their visible edges.

### 1.4 Asteroid statistics

The following are authored base values for Standard difficulty, one player.

#### Cold-rock base statistics

| Chapter band | Size | HP | Radius | Visual diameter | Score | Contact damage |
|---|---|---:|---:|---:|---:|---:|
| 1–2 | Big | 54 | 29 | 68 | 90 | 1 hit |
| 1–2 | Small | 14 | 14 | 34 | 25 | 1 hit |
| 1–2 | Fragment | 6 | 9 | 22 | 10 | 1 hit |
| 3–4 | Big | 76 | 30 | 70 | 120 | 1 hit |
| 3–4 | Small | 20 | 15 | 36 | 35 | 1 hit |
| 3–4 | Fragment | 9 | 9 | 22 | 15 | 1 hit |
| 5–6 | Big | 102 | 31 | 72 | 150 | 1 hit |
| 5–6 | Small | 27 | 15 | 36 | 45 | 1 hit |
| 5–6 | Fragment | 12 | 10 | 24 | 20 | 1 hit |
| 7–8 | Big | 138 | 32 | 74 | 190 | 1 hit |
| 7–8 | Small | 36 | 16 | 38 | 55 | 1 hit |
| 7–8 | Fragment | 16 | 10 | 24 | 25 | 1 hit |
| 9–10 | Big | 182 | 33 | 76 | 240 | 1 hit |
| 9–10 | Small | 48 | 16 | 38 | 70 | 1 hit |
| 9–10 | Fragment | 22 | 11 | 26 | 30 | 1 hit |

#### Temperature modifiers

| Temperature | HP | Movement speed | Score | Contact damage |
|---|---:|---:|---:|---:|
| Cold | 1.00× | 1.00× | 1.00× | 1 hit |
| Ember | 1.15× | 1.10× | 1.20× | 1 hit |
| Solar | 1.30× | 1.18× | 1.40× | 1 hit |

Ember and solar variants do **not** inflict additional contact damage, lingering burns or damage-over-time effects.

Their increased danger comes from movement, durability and encounter composition.

#### Difficulty and co-op scaling

| Difficulty | Hazard HP | Hazard speed | Spawn density |
|---|---:|---:|---:|
| `drift` | 0.80× | 0.82× | 0.85× |
| `standard` | 1.00× | 1.00× | 1.00× |
| `tempest` | 1.12× | 1.08× | 1.10× |
| `eclipse` | 1.22× | 1.15× | 1.18× |

| Player count | HP | Speed | Density |
|---|---:|---:|---:|
| 1 | 1.00× | 1.00× | 1.00× |
| 2 | 1.28× | 1.00× | 1.06× |

#### Final calculations

**Hazard HP** = band HP × temperature HP × difficulty hazard HP × co-op hazard HP × wave `hpMultiplier`.

**Hazard speed** = sampled profile speed × temperature speed × difficulty hazard speed.

**Spawn density** = profile base density × wave `hazardDensity` × difficulty density × co-op density.

**Hazard score** = band score × temperature score, rounded to the nearest five points.

Round final HP to the nearest integer, with a minimum of one.

The chapter ordinary-enemy HP multiplier is **not applied**. Chapter progression is already represented by the asteroid statistics table.

Endless may reuse the established cycle pressure system, with an additional asteroid HP increase of 6% per completed cycle, capped at 36%. Do not increase speed indefinitely.

#### Worked example

A Chapter 7 big ember asteroid on Tempest in two-player co-op, with wave `hpMultiplier` 1.00:

- Base HP: 138
- Ember: 1.15×
- Tempest: 1.12×
- Co-op: 1.28×

Final HP = **228**.

Its contact damage remains one hit.

### 1.5 Movement behaviour

#### Movement modes

| ID | Behaviour |
|---|---|
| `drift` | Constant velocity with a small lateral component |
| `stream` | Directional motion along a configured stream vector |
| `crossing` | Two or more intersecting stream directions |
| `cluster` | Related rocks share a general direction with individual velocity offsets |
| `converging` | Spawn from opposing upper-side regions toward the interior |
| `alternating` | Stream direction changes at authored intervals |
| `ricochet` | Limited reflection from lateral playfield boundaries |

Movement is deterministic after spawn, except for authored boundary reflections.

Asteroids never home toward the player.

#### Rotation

| Size | Angular speed |
|---|---:|
| Big | 12–38°/s |
| Small | 30–85°/s |
| Fragment | 55–130°/s |

Rotation direction is independently selected clockwise or counterclockwise.

Rotation affects presentation only. It does not rotate collision geometry.

#### Boundary behaviour

- Spawn completely outside the visible playfield.
- Normal top-entry hazards begin 40–100 reference pixels above the upper boundary.
- Side-entry hazards must include a short directional warning.
- Side-entry hazards may not spawn directly inside the lower 25% of the playfield.
- Ordinary drifting asteroids leave the playfield naturally.
- Ricochet hazards may reflect from lateral boundaries only.
- Maximum lateral reflections: two.
- Reflection retains 92% of horizontal velocity.
- Downward movement must remain positive after reflection.
- No reflection from the bottom boundary.
- No wrapping.
- No asteroid-to-asteroid physical collision response.

An off-screen asteroid is retired when its entire collision circle has exited the playable region plus a 48-unit retirement margin.

Maximum lifetime is 18 seconds, preventing accidental permanently active hazards.

Retirement grants no score, pickups or destruction credit.

### 1.6 Contact with players

Asteroids use the existing player damage and invulnerability pipeline.

On valid contact:

1. Apply one normal player hit.
2. Resolve shields, protection and invulnerability using existing rules.
3. Consume the contacting asteroid.
4. Do not award score or pickups.
5. Do not generate split children from contact destruction.

An invulnerable player does not repeatedly consume lives through overlapping fragments.

If both players contact the same asteroid during one simulation step, resolve the earliest collision first. A consumed asteroid cannot damage a second player.

This avoids unfair double penalties against the shared three-life pool.

### 1.7 Destruction and fragmentation

#### Destruction hierarchy

| Destroyed entity | Result |
|---|---|
| Big asteroid | Exactly three small asteroids |
| Small asteroid | Cosmetic debris only |
| Fragment | Cosmetic dust burst only |

`asteroid_fragment` is an independently authored environmental hazard. It is not a mandatory second generation of destruction.

This keeps the fragmentation system readable and prevents uncontrolled exponential growth.

#### Big asteroid split

The three children:

- Inherit temperature and chapter band.
- Spawn around the parent centre at approximately 120° separation.
- Receive distinct initial rotations.
- Inherit 55% of the parent velocity.
- Add an outward impulse of 65–105 reference units/s.
- Retain a minimum downward velocity of 45 units/s.
- Become shootable immediately.
- Receive 0.30 seconds of player-contact grace.
- Cannot split again.
- Are ineligible for random pickup drops.

The outward impulse must not place a child directly inside an active player's collision circle. Reorient unsafe impulses or extend the child's contact grace until separation, subject to the lifetime limit.

#### Destruction readability

A big asteroid should produce:

- One short mineral crack.
- A compact burst of non-interactive debris.
- Three visibly distinct solid children.
- A brief temperature-specific flash.
- No large opaque explosion covering neighbouring threats.

#### Weapon interaction

| Weapon | Interaction with asteroids |
|---|---|
| Pulse Repeater | Normal direct damage; non-piercing shots expire on impact |
| Nova Scatter | Each pellet can damage a separate asteroid or the same asteroid according to existing pellet rules |
| Prism Lance | Piercing continues through asteroids, consuming normal penetration allowance |
| Cinder Mortar | Direct hit and splash affect hazards within their existing damage radius |
| Arc Coil | Can chain between valid asteroids and enemies within the existing chain range |

Additional rules:

- No special resistance to any of the five weapons.
- A projectile cannot hit the same asteroid more than once unless its existing weapon trait explicitly permits repeated damage.
- An individual splash or chain resolution cannot recursively hit children created by that same resolution.
- Later projectiles and later damage ticks may hit those children normally.
- Asteroids do not block enemy projectiles.
- Contact between an asteroid and an ordinary enemy has no gameplay effect.

#### Nova Bomb interaction

Applies only when Phase 6b is enabled.

Nova Bomb retains its existing centre-flight, enemy-shot clearing and radial damage identity.

For environmental hazards:

- All active asteroids within the Nova Bomb damage radius are destroyed.
- Big asteroids destroyed by Nova Bomb do not split.
- Award normal hazard destruction score once.
- Do not generate random hazard pickups or salvage.
- An outstanding guaranteed Fracture Field reward remains available and must not be lost.
- Asteroids outside the damage radius remain active.

This makes a bomb a meaningful emergency navigation tool without turning it into an unlimited pickup generator.

#### Elite interaction

**Asteroids can never be elite.**

They do not:

- Consume an elite slot.
- Receive elite HP, movement or score modifiers.
- Receive illuminated elite armour seams.
- Emit `EliteSpawned`.
- Count as ordinary enemy kills for enemy-specific objectives.

### 1.8 Hazard profile catalogue

The chapter `hazardProfile` identifies its environmental family. A wave's optional `hazardId` selects a more specific profile from the same immutable catalogue.

Absent an override, use the chapter profile.

#### Profile notation

- Density is the average number of authored root spawns per second.
- Split children do not count toward the scheduled root density.
- Speed is the unmodified reference speed range.
- Mix is **Big / Small / Fragment**.
- Direction angles are measured from vertically downward; positive angles lean right.
- Temperature modifiers are applied after sampling the base speed.

#### Main catalogue

| Stable ID | Profile / hazard ID | Chapter | Density/s | Direction and behaviour | Speed | Size mix |
|---:|---|---|---:|---|---:|---|
| 1 | `cold_sparse` | 1 | 0.85 | Downward drift, ±12° | 95–145 | 20/65/15 |
| 2 | `cold_crossing` | 2 | 1.10 | Crossing streams, ±28° | 110–165 | 20/55/25 |
| 3 | `cold_dense` | 3 | 1.38 | Clusters of 2–4, ±18° | 115–175 | 30/55/15 |
| 4 | `ring_converging` | 4 | 1.50 | Ring fragments, inward ±32° | 125–190 | 20/45/35 |
| 5 | `shatterveil_mix` | 5 | 1.55 | Scripted temperature and direction | 110–200 | 30/45/25 |
| 6 | `mixed_temperature` | 6 | 1.56 | Overlapping clusters, ±22° | 125–185 | 35/45/20 |
| 7 | `ember_stream` | 7 | 1.62 | Sustained diagonal streams, ±24° | 135–200 | 25/50/25 |
| 8 | `ember_alternating` | 8 | 1.72 | Alternating ±30°, every 4.0 s | 140–215 | 25/45/30 |
| 9 | `ember_dense` | 9 | 1.88 | Dense staggered clusters | 145–220 | 35/45/20 |
| 10 | `solar_heated` | 10 | 1.96 | Solar fragments and narrow streams | 155–230 | 25/40/35 |

#### Temperature distribution

| Profile | Cold | Ember | Solar |
|---|---:|---:|---:|
| `cold_sparse` | 100% | 0% | 0% |
| `cold_crossing` | 100% | 0% | 0% |
| `cold_dense` | 100% | 0% | 0% |
| `ring_converging` | 100% | 0% | 0% |
| `shatterveil_mix` | Scripted | Scripted | 0% |
| `mixed_temperature` | 55% | 45% | 0% |
| `ember_stream` | 0% | 100% | 0% |
| `ember_alternating` | 0% | 100% | 0% |
| `ember_dense` | 0% | 100% | 0% |
| `solar_heated` | 0% | 0% | 100% |

#### Shatterveil-specific wave overrides

These entries allow the Chapter 5 scripts to select precise hazard behaviour without introducing additional wave archetypes.

| Stable ID | Hazard ID | Density/s | Behaviour | Speed | Mix | Temperature |
|---:|---|---:|---|---:|---|---|
| 11 | `shatterveil_cold` | 1.35 | Cold drift and crossing lanes | 105–165 | 25/55/20 | Cold |
| 12 | `shatterveil_clusters` | 1.55 | Clustered cold-rock traffic | 115–180 | 40/45/15 | Cold |
| 13 | `shatterveil_first_ember` | 1.30 | Introduced ember fragments | 110–170 | 15/45/40 | 65% cold, 35% ember |
| 14 | `shatterveil_ember` | 1.70 | Mixed heated streams | 125–195 | 30/40/30 | 30% cold, 70% ember |
| 15 | `shatterveil_finale` | 1.55 base | Scripted escalation | 125–205 | 30/40/30 | Scripted |

If Document #1's authored data uses a different spelling for a descriptive profile, preserve its existing ID and bind it to the corresponding definition rather than duplicating the profile.

### 1.9 Encounter-specific behaviour

#### A. Meteor Passage — `meteor_stream`

The purpose is survival through directional traffic.

- Default completion: `surviveDuration`.
- Continue spawning for the authored active interval.
- Killing every rock is not required.
- Display directional warnings before significant stream changes.
- Stop new spawns when the interval ends.
- Safely retire remaining hazards before the next combat encounter.
- Do not delay wave completion indefinitely because of surviving rocks.

#### B. Fracture Field — `asteroid_field`

The purpose is intentional destruction and split management.

- Default completion: `allResolvedOrTimeout`.
- Use a finite root spawn schedule.
- Prefer larger rocks than the corresponding Meteor Passage.
- Recommended size-mix adjustment: move 10 percentage points from Small to Big.
- Apply a 0.85× movement-speed modifier.
- Root asteroids and their descendants remain part of the active field until destroyed or retired.
- Resolve the wave when the schedule is exhausted and no hazards remain, or when the authored time limit expires.

Where Document #1 explicitly selects another supported completion rule, that authored rule remains authoritative.

#### C. The Shatterveil — hazard-only chapter

The Shatterveil must feel like a journey through a breaking mineral barrier rather than ten identical asteroid waves.

The environmental progression is mandatory:

| Numbered waves | Hazard selection | Design requirement |
|---|---|---|
| 41–42 | `shatterveil_cold` | Establish movement and cold-rock readability |
| 43–45 | `shatterveil_clusters` or cold overrides | Increase fragmentation and crossing pressure |
| 46 | `shatterveil_first_ember` | Introduce First Ember clearly |
| 47–48 | `shatterveil_ember` | Combine heated fragments with large destructible rocks |
| 49 | Shatterveil supply-compatible hazard override | Restore player resources without alien opposition |
| 50 | `shatterveil_finale` | 55-second escalating environmental finale |

The mappings above provide hazard parameters for the existing scripts; they do not replace the approved wave identities or objectives.

**Absolute exclusions for waves 41–50:**

- No ordinary alien enemies.
- No elite enemies.
- No Sentinels.
- No courier.
- No enemy-fired projectiles.
- No conventional enemy escort.
- No boss entity.

#### Break the Veil — 55-second hazard escalation

| Time | Density | Temperature | Pattern |
|---|---:|---|---|
| 0–12 s | 1.20/s | 60% cold, 40% ember | Wide downward corridors |
| 12–25 s | 1.50/s | 40% cold, 60% ember | Crossing streams |
| 25–38 s | 1.75/s | 25% cold, 75% ember | Fragmenting clusters |
| 38–50 s | 2.00/s | 10% cold, 90% ember | Alternating diagonal traffic |
| 50–55 s | 2.15/s | 100% ember | Final narrow-stream crescendo |

The finale uses `surviveDuration` and lasts exactly 55 simulation seconds.

At 55 seconds:

- Stop spawning.
- Disable remaining hazard contact damage.
- Break surviving rocks into cosmetic mineral debris.
- Award no artificial destruction score.
- Resolve the existing completion sequence once.

The finale is not extended by remaining asteroid HP.

### 1.10 Safe navigation constraints

Hazard difficulty must come from predictable pressure rather than mathematically unavoidable collisions.

| Constraint | Recommended limit |
|---|---:|
| Minimum directional warning | 0.65 s |
| Warning before major direction reversal | 0.90 s |
| Minimum predicted open corridor, solo | 96 units |
| Minimum predicted open corridor, co-op | 144 units |
| Hazard prediction horizon | 1.20 s |
| Minimum child contact grace | 0.30 s |
| Maximum active physical hazards | 48 |
| Maximum simultaneous big asteroids | 8 |
| Maximum simultaneous ricocheting hazards | 6 |

The spawn director evaluates anticipated collision circles, not full transparent sprite rectangles.

If a proposed spawn removes the last reachable safe corridor:

1. Move the spawn laterally.
2. Otherwise reduce its horizontal velocity.
3. Otherwise delay the spawn.
4. If still unsafe, discard it.

Do not compensate for discarded spawns with a sudden later burst.

---

## 2. Hazard drops and resource economy

### 2.1 Drop philosophy

Destroying hazards should sometimes replenish resources, but environmental waves must not become the most efficient source of unlimited weapon power.

The recommended system consists of three independent reward categories:

1. Budgeted random hazard drops.
2. Explicit encounter guarantees.
3. Existing owner-only relief from Document #1, §4.5.

Random drops and guaranteed rewards must remain distinguishable in data and diagnostics.

### 2.2 Random drop eligibility

| Hazard | Random pickup chance | Eligible for guaranteed field reward | Nova Salvage |
|---|---:|---|---|
| Authored big asteroid | 10% | Yes | No |
| Authored small asteroid | 5% | Yes | No |
| Authored fragment | 0% | Yes | No |
| Split child | 0% | No | No |
| Contact-consumed asteroid | 0% | No | No |
| Off-screen retirement | 0% | No | No |
| Nova Bomb destruction | 0% | No direct trigger | No |

Eligible random drops use the existing approved pickup distribution. This specification does not create additional pickup types.

#### Existing random budgets remain unchanged

- `allowRandomDrops` must be true.
- Maximum two random pickups per wave.
- Maximum one random Star Core per wave.
- Respect any lower authored `maxRandomDrops` or `maxRandomStarCores`.
- Hazard and ordinary enemy random drops share the same wave ledger.
- A failed drop roll does not consume budget.
- A split child cannot generate another random-drop opportunity.

### 2.3 Guaranteed Fracture Field Star Core

**Recommendation: the first directly destroyed authored asteroid in each `asteroid_field` grants one guaranteed Star Core.**

The guarantee:

- Applies once per numbered field.
- Is triggered by a player weapon destruction, including normal splash or chain damage.
- Does not require a big asteroid.
- Does not require a particular weapon.
- Is not triggered by a split child.
- Supersedes the random-drop roll for that particular destruction.
- Is available on all four difficulty tiers.
- Is a shared pickup, not an owner-only relief pickup.

#### Interaction with the existing budget

Reserve the field's normal Star Core allowance when the encounter begins.

The guaranteed Core:

- Occupies the wave's standard one-Core pickup allowance.
- Prevents an additional random Star Core in that wave.
- Does not consume either of the two random-drop opportunities.
- Does not alter explicit owner-only relief or scripted reward allocations.

Consequently, a normal Fracture Field may provide:

- One guaranteed Star Core.
- Up to two other random pickups.
- Any separately authorized relief.

If the field has no eligible player destruction, deliver the outstanding Core at the final safe reward window before normal wave resolution.

A Nova Bomb therefore cannot accidentally erase the guarantee.

The outstanding reward is cancelled only if the run ends before the field is successfully completed.

### 2.4 Shatterveil pickup supply

Chapter 5 removes ordinary enemy drops for an entire chapter. Its resource supply must therefore be explicitly authored rather than dependent on random rock destruction.

#### Recommended minimum Chapter 5 supply

| Wave | Explicit supply | Delivery |
|---|---|---|
| 41 | 1 shared Star Core | First eligible rock destruction |
| 42 | 1 shared Star Core | Safe stream interval |
| 43 | 1 Weapon Beacon | First destroyed big asteroid |
| 44 | 1 shared Star Core | Mid-wave corridor |
| 45 | 1 shared Star Core | Final safe interval |
| 46 | 1 Weapon Beacon | First Ember introduction reward |
| 47 | 1 shared Star Core | Mid-wave corridor |
| 48 | 1 guaranteed field Star Core | Fracture Field guarantee |
| 49 | 1 Weapon Beacon + 2 shared Star Cores | Authored supply sequence |
| 50 | 1 shared Star Core | Approximately 25 seconds |

**Minimum authored chapter supply:**

- Eight shared Star Cores.
- Three Weapon Beacons.
- Existing qualifying owner-only relief.
- Additional permitted non-Core random drops.

The Wave 48 field guarantee is counted once, not stacked with a second field reward.

These distributions are explicit encounter rewards, not increases to the ordinary random-drop caps.

#### Co-op adjustment

For two-player Shatterveil:

- Add one shared Star Core to each of waves 42, 45, 47 and 49.
- Space additional pickups at least 1.5 seconds apart.
- Alternate delivery lanes where possible.
- Do not duplicate Weapon Beacons automatically.

This produces twelve authored shared Star Cores across the chapter in co-op.

#### Difficulty and relief

The explicit Shatterveil supply remains available on Eclipse.

It does not reactivate ordinary relief on Eclipse.

When Document #1, §4.5 authorizes ordinary relief, retain its six owner-only cores per qualifying player at numbered wave start. Any encounter-specific relief allocation replaces ordinary relief rather than stacking with it.

A scheduled shared pickup is not itself owner-only relief.

#### Delivery safety

If the specified asteroid is not destroyed:

- Hold the reward.
- Deliver it during the next safe interval.
- Never spawn it beyond the lower retirement boundary.
- Never require a player to cross an unavoidable hazard wall.
- Preserve existing pickup behaviour after spawn.

No guarantee is automatically collected simply because a player missed it.

#### Balance target

A competent player who collects at least 70% of the authored supply should be able to enter Chapter 6 near the intended chapter power target without relying on unusually favourable random drops.

Validate this target against the actual Phase 6 weapon progression curve before content lock.

---

## 3. Bonus courier encounter

### 3.1 Fiction and identity

| Property | Specification |
|---|---|
| Archetype ID | `courier` |
| Fiction name | **Orivyn Relay** |
| Classification | Alien transit and cargo craft |
| Role | Time-limited bonus target |
| Signature colour | Luminous raspberry pink `#FF609D` |
| Cargo indicator | Bright cyan-white Beacon cradle |
| Primary reward | Guaranteed Weapon Beacon |
| Threat level | Low to moderate |
| Elite eligible | No |

The Orivyn Relay is a fast alien freight skiff that transfers captured weapon-navigation beacons between orbital stations.

Unlike ordinary combat craft, it is designed to escape rather than hold formation.

Its survival instinct gives the encounter a distinctive rhythm: the player must chase a valuable target while avoiding sporadic defensive fire.

### 3.2 Eligibility and encounter selection

The existing Wave 9 selection rule is authoritative.

| Condition at local Wave 9 entry | Selected encounter |
|---|---|
| Chapter is Shatterveil | Existing hazard-only supply encounter |
| Phase 6b disabled | Courier |
| Phase 6b enabled; no Nova Bomb launched during chapter | Courier |
| Phase 6b enabled; at least one Nova Bomb launched during chapter | Supply Run |

Additional requirements:

- Evaluate eligibility once at local Wave 9 entry.
- Use the shared chapter-level bomb-launch state in co-op.
- Earning a Nova Bomb does not invalidate eligibility.
- Holding a Nova Bomb does not invalidate eligibility.
- Only launching a Nova Bomb counts.
- A bomb launched after courier selection does not replace or remove the encounter.
- The chapter launch state resets according to the existing chapter lifecycle.
- Wave 9 is never omitted because the courier is ineligible.

### 3.3 Courier statistics

#### Authored Standard statistics

| Chapter | HP | Score | Path-speed multiplier | Shot interval | Escort |
|---|---:|---:|---:|---:|---|
| 1 | 160 | 750 | 0.90× | 3.2 s | None |
| 2 | 180 | 850 | 0.94× | 3.1 s | None |
| 3 | 210 | 1,000 | 0.98× | 3.0 s | 1 Drone |
| 4 | 245 | 1,200 | 1.00× | 2.8 s | 2 Drones |
| 5 | — | — | — | — | Prohibited |
| 6 | 310 | 1,500 | 1.04× | 2.7 s | 1 Weaver |
| 7 | 355 | 1,750 | 1.08× | 2.6 s | 2 Drones |
| 8 | 410 | 2,000 | 1.12× | 2.5 s | 1 Weaver + 1 Drone |
| 9 | 470 | 2,300 | 1.16× | 2.4 s | 2 Weavers |
| 10 | 540 | 2,700 | 1.20× | 2.3 s | 1 Lancer |

#### Shared parameters

| Parameter | Value |
|---|---:|
| Collision radius | 21 units |
| Visual width | 62 units |
| Visual height | 54 units |
| Base horizontal travel speed | 185 units/s |
| Active escape deadline | 18.0 s |
| Exit animation | Up to 1.5 s |
| Escape warning | Final 3.0 s |
| Initial firing delay | 2.0 s |
| Aimed projectile speed | 220 units/s |
| Contact damage | 1 hit |
| Maximum simultaneously active | 1 |

#### Courier HP scaling

| Difficulty | HP multiplier | Shot interval multiplier |
|---|---:|---:|
| Drift | 0.80× | 1.18× |
| Standard | 1.00× | 1.00× |
| Tempest | 1.12× | 0.94× |
| Eclipse | 1.22× | 0.88× |

Two-player courier HP multiplier: **1.45×**.

The authored chapter HP table already accounts for campaign progression. Do not apply the ordinary chapter enemy HP multiplier a second time.

Ordinary wave HP and fire-rate modifiers are applied only when explicitly authored for this encounter.

### 3.4 Entry and movement path

The courier stays inside the upper and middle playfield, leaving players room to manoeuvre beneath it.

Coordinates below are normalized to the logical playfield.

| State | Time | Movement |
|---|---|---|
| `entering` | 0–1.5 s | Enter from upper-left or upper-right, descend to approximately 22% height |
| `traverse` | 1.5–6.0 s | Cross toward opposite side with shallow vertical oscillation |
| `return` | 6.0–10.5 s | Reverse through a deeper curved path at 32–38% height |
| `evade` | 10.5–15.0 s | Two shorter lateral arcs with readable course changes |
| `escape_warning` | 15.0–18.0 s | Climb toward exit route, cargo lights flash |
| `escaping` | After 18.0 s | Leave through the upper boundary |

#### Path constraints

- Horizontal centre remains between 12% and 88% playfield width before escape.
- Vertical centre normally remains between 18% and 42% height.
- Maximum vertical excursion: 46% of playfield height.
- First entry side is seeded by the wave script.
- Later direction changes are authored, not random reactions to player targeting.
- No teleportation.
- No sudden charge into the player region.
- Movement acceleration must be smoothed through turns.

The courier can take damage once it becomes visibly targetable.

A brief entry pulse communicates target acquisition rather than a long invulnerability window.

### 3.5 Defensive fire

The courier fires a single aimed shot per attack.

1. Select an active player.
2. Capture the player's position.
3. Show a 0.30-second small muzzle charge.
4. Fire toward the captured position.
5. Continue travelling.

The projectile does not home after firing.

In co-op, alternate targets when both players are active and targetable. If one is unavailable, target the remaining valid player.

The courier does not fire during:

- Initial entry.
- Final departure.
- Destruction.
- Reward presentation.

Its shot should be visually modest; it is defensive pressure, not the main challenge.

### 3.6 Escort behaviour

Escorts are ordinary enemies using their existing character definitions.

They:

- Count toward normal enemy and shot budgets.
- Enter slightly behind the courier.
- Maintain approximate left/right protection offsets during the first traverse.
- Break into ordinary attack movement once the courier changes direction.
- Do not absorb damage on behalf of the courier.
- Do not create an invulnerability shield.
- Cannot be elite during this encounter.
- Grant normal destruction score.
- Generate no random drops by default for this encounter.

The courier remains the priority objective.

When the courier is destroyed or escapes:

- Remaining escorts stop initiating attacks.
- Existing escort projectiles are safely retired during the resolution transition.
- Surviving escorts withdraw.
- Withdrawal gives no destruction score.
- The player does not have to destroy escorts to complete the encounter.

Do not spawn escort replacements.

### 3.7 Escape and completion rules

The encounter uses `courierResolved`.

Both outcomes complete the encounter:

| Outcome | Score | Guaranteed reward |
|---|---:|---|
| Courier destroyed | Full authored courier score | Weapon Beacon + 1 shared Star Core |
| Courier escapes | No courier score | None |

The Star Core is an explicit encounter reward, not a random drop.

The courier is never eligible for ordinary random drops or Nova Salvage.

#### Deadline arbitration

At the 18-second deadline:

1. Resolve damage already accepted for the current simulation step.
2. If HP reaches zero, destruction wins.
3. Otherwise commit escape.
4. Disable additional targeting.
5. Complete the departure presentation.

The encounter must never produce both outcomes.

The authored wave time limit should accommodate the 18-second active period, departure presentation and reward collection interval.

#### Reward presentation

On destruction:

- The pink hull separates into two curved pieces.
- The intact cyan-white cargo cradle briefly remains visible.
- An actual Weapon Beacon emerges from the cradle.
- A Star Core appears 0.65 seconds later.
- Provide a safe collection interval of approximately 3.0 seconds.
- Preserve existing pickup collection and expiry behaviour.

The reward is shared in co-op. It is not duplicated per player.

Destroying the courier with an already-earned Nova Bomb after encounter selection grants the same reward.

### 3.8 Supply Run fallback

#### Encounter identity

| Property | Value |
|---|---|
| Archetype | `supply_run` |
| Fiction label | **Drift Cache** |
| Active duration | 14.0 s |
| Primary activity | Collect drifting supplies through predictable openings |
| Courier | None |
| Elite enemies | None |
| Random drops | Disabled |
| Completion | Existing Supply Run completion equivalent |

The Drift Cache is a loose stream of abandoned navigation supplies carried by local orbital currents.

It is a legitimate resource encounter, not a failed-wave punishment.

#### Standard supply schedule

| Time | Delivery |
|---|---|
| 1.5 s | Shared Star Core |
| 5.5 s | Shared Weapon Beacon |
| 9.5 s | Shared Star Core |
| 12.0 s | Final safe collection window |
| 14.0 s | End active supply interval |

For two players, deliver one additional shared Star Core at 7.5 seconds.

#### Environmental pressure

- Use approximately 45% of the chapter's ordinary hazard profile density.
- Prefer small asteroids and fragments.
- Do not schedule big splitting asteroids.
- No random hazard drops.
- No ordinary alien enemies are required.
- Provide frequent open collection lanes.
- Limit physical hazards to ten simultaneously.

The Supply Run grants useful resources but offers no courier destruction score or courier-specific success credit.

This preserves the reward distinction without making players regret using a Nova Bomb for survival.

Shatterveil uses its dedicated hazard-only supply schedule from §2.4 rather than this ordinary fallback schedule.

---

## 4. Optional Sentinel bot

### 4.1 Fiction and identity

| Property | Specification |
|---|---|
| Archetype ID | `sentinel` |
| Fiction name | **Keldrax Sentry** |
| Classification | Autonomous mechanical defence platform |
| Role | Area denial and protected firing position |
| Signature colour | Glacial turquoise `#38D6E8` |
| Secondary material | Dark blue-steel |
| First eligible chapter | 4 — `velith_crown` |
| Excluded chapter | 5 — `shatterveil` |
| Elite eligible | Yes |
| Default feature state | Disabled until implemented and approved |

The Keldrax Sentry is an industrial defence machine deployed to secure orbital transport lanes.

It has no cockpit and no organic alien face. Its identity comes from a central mechanical sensor, angular armour and an independently rotating defensive assembly.

Its purpose is to disrupt continuous straight-ahead firing and introduce deliberate attack timing.

### 4.2 Tactical role

| Existing enemy | Primary pressure |
|---|---|
| Drone | Basic frontal fire |
| Weaver | Lateral movement and aimed pressure |
| Lancer | Broad projectile coverage |
| Sentinel | Directional protection and timed aimed bursts |

The Sentinel should make the player reposition or time attacks without requiring a specific weapon.

It is a defensive enemy, not a miniature boss.

### 4.3 Base statistics

| Parameter | Standard base |
|---|---:|
| HP at chapter multiplier 1.00 | 125 |
| Score | 450 |
| Collision radius | 25 units |
| Visual width | 72 units |
| Visual height | 68 units |
| Entry speed | 115 units/s |
| Patrol speed | 48 units/s |
| Patrol half-width | 110 units |
| Contact damage | 1 hit |
| Defensive arc | 110° |
| Armour rotation speed | 42°/s |
| Protected damage multiplier | 0.30× |
| Burst count | 3 shots |
| Time between burst shots | 0.16 s |
| Burst cycle | 3.20 s |
| Aiming telegraph | 0.55 s |
| Projectile speed | 245 units/s |
| Post-burst exposed duration | 1.00 s |

As an ordinary enemy, the Sentinel uses the existing ordinary-enemy chapter, difficulty, co-op and wave scaling.

#### Standard chapter HP examples

| Chapter | Ordinary chapter HP multiplier | Normal HP |
|---|---:|---:|
| 4 | 1.35× | 169 |
| 6 | 1.59× | 199 |
| 7 | 1.73× | 216 |
| 8 | 1.88× | 235 |
| 9 | 2.04× | 255 |
| 10 | 2.22× | 278 |

Rounded to nearest integer.

Chapter 5 is intentionally absent.

### 4.4 Movement states

| State | Behaviour |
|---|---|
| `entering` | Descends from above into an authored defence position |
| `anchored` | Holds position while rotating its armour assembly |
| `patrolling` | Moves slowly between two horizontal anchors |
| `aiming` | Locks target and displays a bright sensor charge |
| `bursting` | Fires three aimed projectiles |
| `venting` | Retracts armour and exposes central machinery |
| `withdrawing` | Leaves when the encounter script requires retirement |

#### Stationary configuration

- Preferred introductory configuration in Chapter 4.
- Anchors at 20–35% of playfield height.
- Remains fixed horizontally after arrival.
- Teaches the rotating defensive arc clearly.

#### Patrol configuration

- Available from Chapter 6.
- Movement remains within a defined upper-playfield patrol lane.
- Uses smooth reversals rather than abrupt direction changes.
- Never tracks the player's horizontal position directly.
- Does not patrol below 48% playfield height.

The armour assembly rotates independently from the body.

The body remains oriented downward even during lateral patrol.

### 4.5 Rotating armour system

**Recommendation: directional mechanical armour rather than a fully opaque energy shield.**

The Sentinel carries a curved reinforced plate rotating around its central core.

When damage arrives through the protected 110° arc:

- Ordinary direct damage is reduced to 30%.
- Damage cannot be reduced below one point per valid hit.
- Projectiles are not reflected.
- No additional projectiles are generated.
- The armour cannot permanently block all incoming damage.

The protected direction is evaluated using the attack's incoming direction or damage origin.

The mechanical plate is visible at all times when active.

#### Armour cycle

1. Rotate normally during patrol or stationary defence.
2. Slow rotation during targeting.
3. Hold the current plate orientation during the burst.
4. Retract the plate after the final projectile.
5. Expose the central machinery for 1.00 second.
6. Resume rotation.

This produces a consistent vulnerability window that all five weapons can exploit.

#### Weapon counters

| Weapon | Protected contact | Tactical advantage |
|---|---|---|
| Pulse Repeater | 30% damage | Accurate sustained fire during exposure |
| Nova Scatter | 30% per protected pellet | Wide pellet angles can strike unprotected sectors |
| Prism Lance | 70% protected damage | Piercing partially bypasses mechanical armour |
| Cinder Mortar | Direct impact respects armour | Splash deals 80% through armour; full from exposed side |
| Arc Coil | Direct attack respects armour | Secondary chain hits deal 85% through armour |

A secondary chain hit cannot repeatedly bounce against one Sentinel.

Unprotected and venting hits always deal normal damage.

These interactions create preferred counters without making the Sentinel immune to conventional fire.

### 4.6 Aimed burst fire

The Sentinel prepares an aimed burst rather than a continuous stream.

#### Attack timeline

| Relative time | Action |
|---|---|
| 0.00 s | Select valid player and begin sensor charge |
| 0.55 s | Fire first shot |
| 0.71 s | Fire second shot |
| 0.87 s | Fire third shot |
| 0.87–1.87 s | Vent and expose central core |
| 1.87–3.20 s | Recover, reposition and rotate armour |
| 3.20 s | Begin next targeting cycle |

All three shots use the position captured during the telegraph.

The burst does not continuously track a moving player.

In co-op, alternate targets when practical.

If the player selected during aiming becomes unavailable, finish the current burst toward the captured aim point rather than suddenly retargeting.

#### Shot-budget behaviour

A burst requires three available shot slots when committed.

If the operating shot budget cannot accommodate the burst:

- Delay the attack.
- Preserve the telegraph's meaning.
- Never emit an invisible or untelegraphed replacement attack.
- Do not issue several delayed bursts simultaneously.

### 4.7 Elite interaction

The Sentinel is an ordinary enemy and may receive the existing elite modifier.

| Modifier | Value |
|---|---:|
| HP | 1.75× |
| Fire rate | 1.12× |
| Movement | 1.08× |
| Kill score | 2.00× |
| Sprite scale | 1.12× |

The existing simultaneous elite limits remain unchanged.

An elite Sentinel:

- Retains the turquoise faction signature.
- Retains the normal defensive arc.
- Retains the same protected damage multiplier.
- Retains the same venting duration.
- Does not gain an extra shield.
- Does not gain additional shots per burst.
- Adds only the approved two armour seams, stronger upper-left rim and short entry pulse.

The 1.12× elite fire-rate modifier affects cycle frequency, not the minimum warning or vulnerability duration. Reduce recovery time first.

### 4.8 Deployment policy

| Chapter | Maximum simultaneous Sentinels | Configuration |
|---|---:|---|
| 1–3 | 0 | Unavailable |
| 4 | 1 | Stationary introduction |
| 5 | 0 | Prohibited |
| 6 | 1 | Stationary or patrol |
| 7 | 2 | Mixed positions |
| 8 | 2 | Patrol and formation support |
| 9 | 2 | Higher-pressure combinations |
| 10 | 3 | Advanced defensive formations |

Restrictions:

- No Sentinel in pure hazard encounters.
- No Sentinel in Shatterveil.
- No Sentinel in ordinary courier or Supply Run encounters.
- Avoid multiple overlapping protected arcs during its introductory encounter.
- Do not introduce a Sentinel and an unrelated new threat mechanic simultaneously.
- Prefer `formation`, `artillery`, `assault`, `escort` and `elite` scripts.

#### Disabled-feature fallback

Existing scripts containing optional Sentinels must specify a supported fallback.

| Requested role | Preferred fallback |
|---|---|
| Stationary Sentinel | 1 Lancer |
| Patrol Sentinel | 1 Weaver |
| Elite Sentinel | Corresponding permitted elite fallback enemy |

Fallback enemies use their own normal statistics and score.

A disabled Sentinel feature must never invalidate a chapter or prevent wave completion.

---

## 5. Data model and system integration

### 5.1 Configuration organization

Following Document #1, §3, extend `assets/data/gameplay.json` with additive sections.

| key | type | default/example |
|---|---|---|
| `hazards` | object | Asteroid definitions and shared simulation rules |
| `hazardProfiles` | array | Immutable profile catalogue |
| `courier` | object | Orivyn Relay definition |
| `supplyRun` | object | Drift Cache fallback |
| `sentinel` | object | Keldrax Sentry definition |
| `hazardRewards` | object | Field guarantees and Shatterveil supply |
| `enemies[].id` | string | `sentinel`, when enabled |
| `features.sentinel` | bool | `false` |

All new sections require identical built-in defaults.

The game must remain fully playable without external data files.

Do not rename existing chapter or wave schema fields.

### 5.2 Hazard definitions

#### `hazards`

| key | type | default/example |
|---|---|---|
| `maxActive` | int | `48` |
| `maxBig` | int | `8` |
| `maxRicocheting` | int | `6` |
| `referenceWidth` | float | `720` |
| `referenceHeight` | float | `1280` |
| `retireMargin` | float | `48` |
| `maxLifetime` | float | `18.0` |
| `spawnWarning` | float | `0.65` |
| `directionChangeWarning` | float | `0.90` |
| `predictionHorizon` | float | `1.20` |
| `soloSafeCorridor` | float | `96` |
| `coopSafeCorridor` | float | `144` |
| `maxBounces` | int | `2` |
| `bounceRetention` | float | `0.92` |
| `coopHpMultiplier` | float | `1.28` |
| `coopDensityMultiplier` | float | `1.06` |
| `endlessHpPerCycle` | float | `0.06` |
| `endlessHpCap` | float | `0.36` |
| `sizes` | array | Three size definitions |
| `temperatures` | array | Cold, ember, solar |
| `bands` | array | Five chapter bands |
| `difficulty` | array | Four difficulty definitions |
| `split` | object | Big-asteroid fragmentation rules |

#### `hazards.sizes[]`

| key | type | default/example |
|---|---|---|
| `id` | string | `asteroid_big` |
| `numericId` | int | `1` |
| `assetId` | string | `enemy_asteroid_big` |
| `spinMin` | float | `12.0` |
| `spinMax` | float | `38.0` |
| `canSplit` | bool | `true` |
| `splitChildId` | string/null | `asteroid_small` |
| `randomDropChance` | float | `0.10` |
| `eliteEligible` | bool | `false` |
| `salvageEligible` | bool | `false` |
| `contactDamage` | int | `1` |

#### `hazards.bands[]`

| key | type | default/example |
|---|---|---|
| `chapterMin` | int | `5` |
| `chapterMax` | int | `6` |
| `bigHp` | int | `102` |
| `smallHp` | int | `27` |
| `fragmentHp` | int | `12` |
| `bigRadius` | float | `31` |
| `smallRadius` | float | `15` |
| `fragmentRadius` | float | `10` |
| `bigDiameter` | float | `72` |
| `smallDiameter` | float | `36` |
| `fragmentDiameter` | float | `24` |
| `bigScore` | int | `150` |
| `smallScore` | int | `45` |
| `fragmentScore` | int | `20` |

#### `hazards.temperatures[]`

| key | type | default/example |
|---|---|---|
| `id` | string | `ember` |
| `numericId` | int | `1` |
| `hpMultiplier` | float | `1.15` |
| `speedMultiplier` | float | `1.10` |
| `scoreMultiplier` | float | `1.20` |
| `paletteId` | string | `asteroid_ember` |
| `destructionSoundId` | string | `sfx_asteroid_ember_break` |
| `particleProfileId` | string | `mineral_ember` |

#### `hazards.difficulty[]`

| key | type | default/example |
|---|---|---|
| `id` | string | `tempest` |
| `hpMultiplier` | float | `1.12` |
| `speedMultiplier` | float | `1.08` |
| `densityMultiplier` | float | `1.10` |

#### `hazards.split`

| key | type | default/example |
|---|---|---|
| `childCount` | int | `3` |
| `childId` | string | `asteroid_small` |
| `velocityInheritance` | float | `0.55` |
| `impulseMin` | float | `65` |
| `impulseMax` | float | `105` |
| `minimumDownSpeed` | float | `45` |
| `contactGrace` | float | `0.30` |
| `inheritTemperature` | bool | `true` |
| `childrenDropPickups` | bool | `false` |
| `splitOnContact` | bool | `false` |
| `splitOnNovaBomb` | bool | `false` |

### 5.3 Hazard profile schema

#### `hazardProfiles[]`

| key | type | default/example |
|---|---|---|
| `id` | string | `cold_crossing` |
| `numericId` | int | `2` |
| `movement` | string | `crossing` |
| `baseDensity` | float | `1.10` |
| `speedMin` | float | `110` |
| `speedMax` | float | `165` |
| `streamAngles` | float array | `-28, 28` |
| `directionVariance` | float | `5` |
| `directionInterval` | float | `0` |
| `clusterMin` | int | `1` |
| `clusterMax` | int | `1` |
| `bigWeight` | int | `20` |
| `smallWeight` | int | `55` |
| `fragmentWeight` | int | `25` |
| `coldWeight` | int | `100` |
| `emberWeight` | int | `0` |
| `solarWeight` | int | `0` |
| `allowSideEntry` | bool | `true` |
| `bounceChance` | float | `0.0` |
| `scriptedStages` | array | Empty unless explicitly authored |

#### `hazardProfiles[].scriptedStages[]`

| key | type | default/example |
|---|---|---|
| `startTime` | float | `25.0` |
| `endTime` | float | `38.0` |
| `density` | float | `1.75` |
| `movement` | string | `cluster` |
| `coldWeight` | int | `25` |
| `emberWeight` | int | `75` |
| `solarWeight` | int | `0` |
| `speedMultiplier` | float | `1.00` |
| `warningDuration` | float | `0.90` |

Scripted stages replace profile values for their active interval rather than multiplying already replaced values.

### 5.4 Hazard reward schema

#### `hazardRewards`

| key | type | default/example |
|---|---|---|
| `fieldGuaranteedCore` | bool | `true` |
| `fieldGuaranteeCount` | int | `1` |
| `fieldReserveCoreAllowance` | bool | `true` |
| `fieldTimeoutFallback` | bool | `true` |
| `allowSplitChildDrops` | bool | `false` |
| `allowBombRandomDrops` | bool | `false` |
| `shatterveilSupply` | array | Explicit schedule from §2.4 |
| `shatterveilCoopExtraWaves` | int array | `42, 45, 47, 49` |

#### `hazardRewards.shatterveilSupply[]`

| key | type | default/example |
|---|---|---|
| `wave` | int | `46` |
| `rewardId` | string | Existing Weapon Beacon pickup ID |
| `count` | int | `1` |
| `trigger` | string | `safe_interval` |
| `triggerTime` | float/null | Authored delivery time |
| `fallbackOnResolve` | bool | `true` |
| `ownerOnly` | bool | `false` |
| `usesRandomBudget` | bool | `false` |
| `usesFieldGuarantee` | bool | `false` |
| `coopExtraCount` | int | `0` |

### 5.5 Courier schema

#### `courier`

| key | type | default/example |
|---|---|---|
| `id` | string | `courier` |
| `numericId` | int | `1` |
| `nameKey` | string | `ENEMY_COURIER` |
| `assetId` | string | `enemy_courier` |
| `enabled` | bool | `true` |
| `radius` | float | `21` |
| `visualWidth` | float | `62` |
| `visualHeight` | float | `54` |
| `travelSpeed` | float | `185` |
| `escapeDeadline` | float | `18.0` |
| `exitDuration` | float | `1.5` |
| `escapeWarning` | float | `3.0` |
| `initialFireDelay` | float | `2.0` |
| `shotSpeed` | float | `220` |
| `aimTelegraph` | float | `0.30` |
| `coopHpMultiplier` | float | `1.45` |
| `eliteEligible` | bool | `false` |
| `salvageEligible` | bool | `false` |
| `randomDrops` | bool | `false` |
| `pathId` | string | `relay_sweep` |
| `rewardId` | string | `courier_cargo` |
| `rewardWindow` | float | `3.0` |
| `chapters` | array | Nine eligible chapter entries |
| `difficulty` | array | Four courier difficulty entries |

#### `courier.chapters[]`

| key | type | default/example |
|---|---|---|
| `chapter` | int | `6` |
| `hp` | int | `310` |
| `score` | int | `1500` |
| `pathSpeedMultiplier` | float | `1.04` |
| `shotInterval` | float | `2.7` |
| `escortIds` | string array | `weaver` |

#### `courier.rewards[]`

| key | type | default/example |
|---|---|---|
| `pickupId` | string | Existing Weapon Beacon pickup ID |
| `count` | int | `1` |
| `delay` | float | `0.0` |
| `ownerOnly` | bool | `false` |
| `guaranteed` | bool | `true` |
| `usesRandomBudget` | bool | `false` |

The second reward entry is one Star Core with a delay of 0.65 seconds.

### 5.6 Supply Run schema

#### `supplyRun`

| key | type | default/example |
|---|---|---|
| `id` | string | `supply_run` |
| `nameKey` | string | `ENCOUNTER_DRIFT_CACHE` |
| `duration` | float | `14.0` |
| `hazardDensityMultiplier` | float | `0.45` |
| `maxHazards` | int | `10` |
| `allowBigAsteroids` | bool | `false` |
| `allowRandomDrops` | bool | `false` |
| `allowEnemies` | bool | `false` |
| `rewardId` | string | `drift_cache_supply` |
| `deliveries` | array | Timed supply entries from §3.8 |
| `coopExtraCoreTime` | float | `7.5` |

### 5.7 Sentinel schema

#### `sentinel`

| key | type | default/example |
|---|---|---|
| `id` | string | `sentinel` |
| `numericId` | int | Next immutable ordinary-enemy definition ID |
| `nameKey` | string | `ENEMY_SENTINEL` |
| `assetId` | string | `enemy_sentinel` |
| `minChapter` | int | `4` |
| `excludedChapters` | int array | `5` |
| `baseHp` | int | `125` |
| `baseScore` | int | `450` |
| `radius` | float | `25` |
| `visualWidth` | float | `72` |
| `visualHeight` | float | `68` |
| `entrySpeed` | float | `115` |
| `patrolSpeed` | float | `48` |
| `patrolHalfWidth` | float | `110` |
| `contactDamage` | int | `1` |
| `eliteEligible` | bool | `true` |
| `salvageEligible` | bool | `true` |
| `randomDropChance` | float | `0.10` |
| `armor` | object | Directional defence definition |
| `burst` | object | Aimed attack definition |
| `stationaryFallbackId` | string | `lancer` |
| `patrolFallbackId` | string | `weaver` |

#### `sentinel.armor`

| key | type | default/example |
|---|---|---|
| `arcDegrees` | float | `110` |
| `rotationSpeed` | float | `42` |
| `protectedDamageMultiplier` | float | `0.30` |
| `prismDamageMultiplier` | float | `0.70` |
| `mortarSplashMultiplier` | float | `0.80` |
| `arcChainMultiplier` | float | `0.85` |
| `ventDuration` | float | `1.00` |
| `minimumDamage` | int | `1` |
| `reflectProjectiles` | bool | `false` |

#### `sentinel.burst`

| key | type | default/example |
|---|---|---|
| `shotCount` | int | `3` |
| `shotSpacing` | float | `0.16` |
| `cycleDuration` | float | `3.20` |
| `telegraphDuration` | float | `0.55` |
| `projectileSpeed` | float | `245` |
| `snapshotAim` | bool | `true` |
| `alternateCoopTargets` | bool | `true` |

### 5.8 Runtime state

These values describe mutable simulation state, not authored configuration.

| key | type | default/example |
|---|---|---|
| `hazard.sizeId` | int | Stable size definition |
| `hazard.temperatureId` | int | Stable temperature definition |
| `hazard.profileId` | int | Stable hazard profile |
| `hazard.hp` | int | Resolved spawn HP |
| `hazard.velocity` | vector2 | Current velocity |
| `hazard.rotation` | float | Current angle |
| `hazard.spin` | float | Angular speed |
| `hazard.bouncesRemaining` | int | `0–2` |
| `hazard.isSplitChild` | bool | `false` |
| `hazard.contactGraceRemaining` | float | `0.0` |
| `hazard.age` | float | `0.0` |
| `wave.fieldCoreGranted` | bool | `false` |
| `wave.fieldCoreReserved` | bool | Based on field definition |
| `wave.pendingGuaranteedRewards` | list | Empty |
| `chapter.novaBombLaunched` | bool | `false` |
| `wave.courierEligibilityLocked` | bool | `false` |
| `courier.state` | enum | `entering` |
| `courier.elapsed` | float | `0.0` |
| `courier.resolved` | bool | `false` |
| `sentinel.armorAngle` | float | Initial authored angle |
| `sentinel.ventRemaining` | float | `0.0` |
| `sentinel.burstRemaining` | int | `0` |
| `sentinel.aimPoint` | vector2 | Captured target position |

### 5.9 Simulation pools and operating budgets

**Recommendation: maintain a dedicated fixed hazard pool with shared active-entity accounting.**

Hazards need different lifetime, splitting and contact rules from ordinary enemies. A dedicated pool avoids overloading existing alien formation behaviour.

| Resource | Fixed capacity | Campaign operating limit |
|---|---:|---:|
| Existing enemy pool | 128 | 64 |
| Existing enemy projectile pool | 128 | 104 |
| Proposed physical hazard pool | 96 | 48 |
| Combined enemies and physical hazards | Separate pools | 64 |
| Simultaneous big asteroids | Within hazard pool | 8 |
| Simultaneous couriers | Existing enemy pool | 1 |
| Simultaneous Sentinels | Existing enemy pool | Chapter-dependent |

Courier and Sentinel entities occupy ordinary enemy slots.

Their shots occupy ordinary enemy-shot slots.

Asteroids do not consume an enemy-shot slot.

#### Fragmentation reservation

A big asteroid potentially turns one active hazard into three, a net increase of two.

Reserve two future active-hazard slots for every live big asteroid.

Enforce:

- Active hazards plus two reserved slots per live big asteroid must not exceed 48.
- Active ordinary enemies plus active hazards plus reserved split slots must not exceed 64.

Only admit a new big asteroid if its reservation can be satisfied.

This guarantees exactly three children without exceeding operating limits.

When a big asteroid retires without splitting, immediately release its reservation.

Cosmetic debris is not a gameplay entity.

### 5.10 Definition validation

Reject invalid entries or substitute the corresponding complete built-in definition.

| Validation | Rule |
|---|---|
| Stable IDs | Unique within each immutable definition family |
| Temperature distribution | Total exactly 100 |
| Size distribution | Total exactly 100 |
| HP and radius | Positive |
| Spawn density | Non-negative |
| Movement speed | Positive minimum, maximum ≥ minimum |
| Chapter bands | Cover chapters 1–10 without overlap |
| Split graph | Big → three Small only |
| Contact damage | One normal hit |
| Elite eligibility | Always false for hazards and courier |
| Profile reference | Must resolve to a registered hazard profile |
| Shatterveil | Reject alien, courier and Sentinel spawns |
| First Ember | No heated hazards before wave 46 in Chapter 5 |
| Finale | Duration exactly 55 seconds |
| Courier chapter entries | Exclude Chapter 5 |
| Supply Run | Must not depend on courier availability |
| Sentinel chapter gating | Chapter ≥4, excluding 5 |
| Protected damage | Greater than zero and no more than normal damage |
| Armour arc | Greater than zero, less than 180° |
| Burst schedule | Must preserve mandatory telegraph and exposure |
| Pickup references | Must resolve to existing pickup definitions |
| Event references | Numeric immutable IDs only |

Invalid optional Sentinel content should use fallback enemies rather than blocking campaign loading.

---

## 6. Events, sound, HUD and localisation

### 6.1 Event integration

Preserve the existing event payload:

| Field | Meaning |
|---|---|
| `type` | Stable `GameEventType` value |
| `position` | World-space event position |
| `playerIndex` | Responsible player, or `-1` when environmental/shared |
| `value` | Event-specific integer |
| `archetype` | Stable numeric reference |

No existing event may be renumbered.

All proposed values below are append-only and must be placed after the existing pre-campaign events and all accepted Document #1 additions, including its named bonus events.

#### Numeric ID convention

Let **N** be the first unused numeric `GameEventType` value after the complete accepted event registry.

Use the following proposed consecutive offsets.

This avoids guessing numeric assignments already reserved by Document #1.

#### New events

| Suggested ID | New event | `value` | `archetype` | Purpose |
|---|---|---|---|---|
| N+0 | `AsteroidDestroyed` | Awarded hazard score | Asteroid variant numeric ID | Destruction sound, debris and score feedback |
| N+1 | `AsteroidSplit` | Child count, normally 3 | Parent variant numeric ID | Fragmentation presentation |
| N+2 | `HazardDirectionWarning` | Direction in signed degrees | Hazard profile numeric ID | Directional warning UI |
| N+3 | `CourierSpawned` | Escape deadline in milliseconds | Courier definition numeric ID | Target introduction |
| N+4 | `CourierEscapeWarning` | Remaining milliseconds | Courier definition numeric ID | Escape warning |
| N+5 | `CourierDestroyed` | Awarded courier score | Courier definition numeric ID | Destruction and cargo release |
| N+6 | `CourierEscaped` | `0` | Courier definition numeric ID | Departure feedback |
| N+7 | `SentinelArmorBlocked` | Prevented damage | Sentinel definition numeric ID | Armour impact presentation |
| N+8 | `SentinelBurstCharging` | Telegraph milliseconds | Sentinel definition numeric ID | Targeting cue |
| N+9 | `SentinelArmorExposed` | Exposure milliseconds | Sentinel definition numeric ID | Vulnerability feedback |
| N+10 | `HazardTemperatureIntroduced` | Local wave number | Temperature numeric ID | First Ember presentation |

#### Stable asteroid variant references

| Numeric ID | Size | Temperature |
|---:|---|---|
| 1 | Big | Cold |
| 2 | Small | Cold |
| 3 | Fragment | Cold |
| 4 | Big | Ember |
| 5 | Small | Ember |
| 6 | Fragment | Ember |
| 7 | Big | Solar |
| 8 | Small | Solar |
| 9 | Fragment | Solar |

This nine-entry immutable lookup table is for event references and presentation lookup. It does not create nine gameplay archetypes.

#### Event ownership rules

- Asteroid destruction uses `AsteroidDestroyed`, not ordinary `EnemyDestroyed`.
- Sentinel uses existing ordinary enemy spawn, hit, shot and destruction behaviour.
- Courier destruction uses `CourierDestroyed` as its specialized outcome, without a duplicate ordinary destruction reward.
- Courier projectile firing uses existing `EnemyShot`.
- Actual pickup collection uses existing `PickupCollected`.
- No new Supply Run completion event is required.
- No additional wave-clear event is introduced.
- Hazard and bonus wave-start events already defined in Document #1 retain their established meanings.

The gameplay simulation owns scoring, pickup creation and outcome state.

Events inform presentation and diagnostics; consuming an event must not award score or spawn a second gameplay reward.

#### Event rate protection

`SentinelArmorBlocked` should be presentation-throttled per Sentinel to approximately one audible response every 0.08 seconds.

Rapid hits still apply gameplay damage independently.

### 6.2 Sound design

All sounds should be original, compact and compatible with repeated arcade playback.

#### Hazard sounds

| Sound ID | Description |
|---|---|
| `sfx_asteroid_cold_hit` | Dry mineral tick with short low-frequency body |
| `sfx_asteroid_cold_break` | Brittle layered stone fracture |
| `sfx_asteroid_split` | Three closely spaced mineral pops |
| `sfx_asteroid_ember_hit` | Hard click with restrained heated hiss |
| `sfx_asteroid_ember_break` | Fracture followed by short ember scatter |
| `sfx_asteroid_solar_break` | Bright crystalline crack with short plasma tail |
| `sfx_hazard_direction_warning` | Two short directional navigation pulses |
| `sfx_first_ember` | Rising heated resonance, under one second |

#### Courier sounds

| Sound ID | Description |
|---|---|
| `sfx_courier_enter` | Light two-note transit signature |
| `sfx_courier_shot` | Thin defensive energy chirp |
| `sfx_courier_warning` | Three accelerating cargo-lock pulses |
| `sfx_courier_destroyed` | Mechanical separation and soft reward chord |
| `sfx_courier_escape` | Quick ascending engine contraction |
| `sfx_courier_cargo_release` | Bright Beacon cradle release |

#### Sentinel sounds

| Sound ID | Description |
|---|---|
| `sfx_sentinel_enter` | Low servo engagement |
| `sfx_sentinel_armor_hit` | Short metallic deflection |
| `sfx_sentinel_charge` | Rising motorized sensor tone |
| `sfx_sentinel_burst` | Compact mechanical energy discharge |
| `sfx_sentinel_vent` | Mechanical unlock and pressure release |
| `sfx_sentinel_destroyed` | Heavy metallic separation |

#### Mixing rules

- Maximum three simultaneous asteroid break sounds.
- Prefer the loudest or nearest destruction event when several occur together.
- Reduce repeated small-rock impacts during continuous high-rate fire.
- Direction-change warnings must remain audible above ordinary destruction.
- Courier escape cues must not resemble a player damage alert.
- Sentinel armour-hit feedback must be clearly different from full-damage impacts.

No new full music track is required for these entities. Shatterveil may use an original environmental intensity layer driven by its scripted stages.

### 6.3 HUD and gameplay presentation

#### Asteroids

- No individual HP bars.
- Use localized cracks and hit flashes.
- Big rocks become more visibly fractured below 50% HP.
- Increase fracture contrast below 25% HP.
- Do not recolour cold rocks orange when damaged.
- Directional warning strips appear at the incoming boundary.
- Warning arrows use geometry as well as colour.

#### Courier

Display one compact target marker:

- Two separated corner brackets.
- Small Beacon-shaped cargo icon.
- Thin horizontal health strip.
- Countdown during the last five seconds.
- Stronger pulse during the final three seconds.

The marker must not obscure the actual target or projectiles.

No full-width encounter health bar is necessary.

#### Sentinel

- Display armour directly on the sprite.
- Show blocked hits as short directional metal flashes.
- During venting, open the central mechanical aperture.
- Use a brief exposed-core pulse.
- Do not add persistent floating text to every Sentinel.
- The introductory encounter may use one short localized instructional banner.

#### Accessibility

Never communicate temperature, armour state or imminent escape through colour alone.

| Information | Secondary non-colour cue |
|---|---|
| Ember asteroid | Visible branching fissures and heated particle tail |
| Solar asteroid | Larger radiant cuts and triangular incandescent chips |
| Courier target | Cargo cradle and separated aiming brackets |
| Courier escape | Countdown and accelerating upward movement |
| Sentinel protection | Physical curved armour plate |
| Sentinel exposure | Open plate and visible mechanical aperture |
| Stream reversal | Animated directional chevrons |

### 6.4 Localisation catalogue

Add matching entries to both `en` and `fa` catalogues.

The following English and Persian text is proposed production copy. Existing keys and existing pickup toasts remain untouched.

#### Entity and encounter names

| Key | English | Persian |
|---|---|---|
| `ENEMY_ASTEROID_BIG` | Large Asteroid | سیارک بزرگ |
| `ENEMY_ASTEROID_SMALL` | Small Asteroid | سیارک کوچک |
| `ENEMY_ASTEROID_FRAGMENT` | Rock Fragment | خرده‌سنگ |
| `ENEMY_COURIER` | Orivyn Relay | پیک اوریوین |
| `ENEMY_SENTINEL` | Keldrax Sentry | نگهبان کلدراکس |
| `ENCOUNTER_DRIFT_CACHE` | Drift Cache | محمولهٔ سرگردان |

#### Hazard banners

| Key | English | Persian |
|---|---|---|
| `BANNER_HAZARD_INCOMING` | Asteroids Incoming! | سیارک‌ها در راهند! |
| `BANNER_HAZARD_CROSSING` | Crossing Streams | جریان‌های متقاطع |
| `BANNER_HAZARD_SHIFT` | Stream Direction Changing | جهت جریان در حال تغییر است |
| `BANNER_HAZARD_EMBER_ALERT` | Heated Fragments Ahead | خرده‌سنگ‌های گداخته در پیش‌اند |
| `BANNER_HAZARD_SOLAR_ALERT` | Solar Fragments Ahead | خرده‌سنگ‌های خورشیدی در پیش‌اند |
| `BANNER_HAZARD_SURVIVE` | Survive the Passage | از گذرگاه جان سالم به در ببر |

#### Courier and supply banners

| Key | English | Persian |
|---|---|---|
| `BANNER_COURIER_INCOMING` | Courier Incoming! | پیک در راه است! |
| `BANNER_COURIER_TARGET` | Destroy the Courier | پیک را منهدم کن |
| `BANNER_COURIER_WARNING` | Courier Escaping! | پیک در حال فرار است! |
| `BANNER_COURIER_ESCAPED` | Courier Escaped | پیک گریخت |
| `BANNER_COURIER_CAPTURED` | Cargo Recovered! | محموله بازیابی شد! |
| `BANNER_SUPPLY_INCOMING` | Supplies Incoming | تدارکات در راه است |
| `BANNER_SUPPLY_COLLECT` | Collect the Supplies | تدارکات را جمع‌آوری کن |

#### Sentinel banners

| Key | English | Persian |
|---|---|---|
| `BANNER_SENTINEL_DETECTED` | Sentry Detected | نگهبان شناسایی شد |
| `BANNER_SENTINEL_ARMOR` | Avoid the Armored Side | از سمت زره‌پوش دوری کن |
| `BANNER_SENTINEL_OPENING` | Strike When the Armor Opens | هنگام باز شدن زره حمله کن |

#### HUD and contextual toasts

| Key | English | Persian |
|---|---|---|
| `HUD_COURIER_ESCAPE` | Escape: {seconds}s | فرار: {seconds} ثانیه |
| `HUD_HAZARD_TIME` | Survive: {seconds}s | دوام بیاور: {seconds} ثانیه |
| `HUD_COURIER_CARGO` | Weapon Beacon | نشانگر سلاح |
| `HUD_SENTINEL_EXPOSED` | Armor Open | زره باز است |
| `TOAST_FIELD_CORE_RELEASED` | Star Core Released | هستهٔ ستاره آزاد شد |
| `TOAST_COURIER_BEACON_RELEASED` | Weapon Beacon Released | نشانگر سلاح آزاد شد |
| `TOAST_SUPPLY_RELEASED` | Supplies Released | تدارکات آزاد شد |

Implementation requirements:

- Identical keys in both catalogues.
- Identical placeholder sets.
- Existing wave identity keys remain authoritative for wave titles.
- Existing pickup toast keys remain authoritative for pickup collection.
- Do not reuse `BONUS_*` for score rewards or encounter outcomes.
- Shape Persian glyphs correctly.
- Preserve appropriate bidirectional handling of countdown numbers.
- Allow sufficient width for Persian layouts without shrinking text below the accessible HUD minimum.

### 6.5 Gameplay and presentation separation

| Responsibility | Owner |
|---|---|
| Hazard spawning and movement | Gameplay simulation |
| Collision and damage | Gameplay simulation |
| Fragmentation | Gameplay simulation |
| Encounter completion | Wave director |
| Courier eligibility | Campaign and wave state |
| Pickup budget accounting | Gameplay reward system |
| Armour-sector calculation | Gameplay simulation |
| Sprite drawing | `app::GameScene` |
| Directional warning rendering | `app::GameScene` |
| Sound playback | `app::GameScene` |
| Particles and screen-space effects | `app::GameScene` |
| Palette selection for presentation | `app::GameScene` |

Gameplay remains plain C++ without SDL3 or bgfx dependencies.

The simulation must not inspect sprite pixels, play sound directly, depend on animation frames or require rendered assets.

---

## 7. SVG art direction and production briefs

### 7.1 Shared visual language

The new assets must belong to the existing premium stylized 2.5D visual direction.

#### Pipeline requirements

| Property | Requirement |
|---|---|
| Primary entity canvas | 512 × 512 |
| Background | Transparent |
| Orientation | Enemy craft face DOWN |
| Projection | Orthographic top-down |
| Key light | Upper-left |
| Main material values | 2–3 primary value steps |
| Highlight style | Controlled bevel highlights |
| Outline | Dark coloured separation, not pure black |
| Edge quality | Clean vector contours |
| Attributes | Inline only |
| Text elements | Prohibited |
| External image embedding | Prohibited |
| CSS and scripts | Prohibited |
| SVG filters | Prohibited |
| Small projectile assets | 128 × 128 where applicable |
| Simple bolts | 64 × 64 |

Do not rely on blur filters or raster textures.

Create depth using overlapping shapes, controlled highlight geometry, rim accents and deliberate value differences.

#### Art direction priorities

1. Readable silhouette.
2. Recognizable gameplay role.
3. Clear material identity.
4. Strong small-size contrast.
5. Consistent upper-left illumination.
6. Restrained decorative details.

The new designs must not reproduce any existing game's protected sprites, characters, distinctive spacecraft designs or recognizable asset compositions.

---

### 7.2 `enemy_asteroid_big.svg`

#### Art brief: Cold mineral mass

| Property | Specification |
|---|---|
| Canvas | 512 × 512 |
| Primary gameplay size | 68–76 reference units |
| Minimum readability test | 32 px |
| Silhouette | Irregular asymmetric mineral mass |
| Orientation | Rotation-neutral |
| Main material | Compressed blue-grey stone |
| Detail level | Medium |
| Craters | 3 major, 2–3 minor |

#### Silhouette

Construct an irregular mineral body with:

- Approximately 11–15 significant contour changes.
- One broad upper-left shelf.
- A broken lower-right protrusion.
- Two clearly flattened mineral faces.
- Several shallow inward cuts.
- Unequal width and height.
- A slightly offset visual centre.

The largest mass should occupy approximately 86–90% of the canvas.

Avoid:

- Perfect circular outlines.
- Egg or teardrop profiles.
- Smooth polished surfaces.
- Symmetric wings or paired fins.
- Mechanical panel lines.
- Cockpit-like central highlights.
- Pickup-style enclosing rings.

The outline must remain recognizable as rock when reduced to a solid black silhouette.

#### Surface construction

Use three major mineral value planes:

1. Large middle-value stone body.
2. Upper-left illuminated mineral shelf.
3. Lower-right shadowed fracture face.

Add a narrow, discontinuous upper-left rim.

Craters should be shallow irregular depressions, not evenly spaced circular holes.

Each major crater receives:

- A dark interior.
- A partial lower-right reflected edge.
- One interrupted upper-left lip.

At most one crater may occupy the centre of the rock. Avoid pairs that resemble eyes.

#### Exact cold-rock palette

| Role | HEX |
|---|---|
| Outer separation | `#202B40` |
| Deep crater | `#2A374F` |
| Shadow mineral face | `#40516B` |
| Main stone | `#617690` |
| Lit mineral face | `#8499AF` |
| Upper-left rim | `#B9CCDB` |
| Rare mineral fleck | `#D6E2EA` |

#### Readability targets

At 48 px:

- At least three mineral planes remain visible.
- Two major craters remain readable.
- The silhouette does not look circular.

At 32 px:

- The irregular contour remains recognizable.
- One or two crater shapes remain.
- The rock does not resemble a ship, egg or collectible.

#### Damage overlay

A separate optional crack overlay may be used:

`fx_asteroid_cracks_big.svg`

- 512 × 512.
- Transparent.
- Three irregular branching mineral fractures.
- No complete ring surrounding the rock.
- No orange glow for cold stone.
- Show selectively at HP thresholds.

---

### 7.3 `enemy_asteroid_small.svg`

#### Art brief: Broken mineral chunk

| Property | Specification |
|---|---|
| Canvas | 512 × 512 |
| Primary gameplay size | 34–38 reference units |
| Minimum readability test | 24 px |
| Silhouette | Compact angular broken stone |
| Major contour changes | 7–10 |
| Craters | 1 major, 1 optional minor |
| Material | Same cold mineral family |

The small asteroid should look like a piece fractured from a larger object, not a uniformly scaled copy of the big asset.

#### Shape language

- One long fractured side.
- One compact chipped side.
- Three clear major mineral faces.
- A single deeply visible crater or hollow.
- One asymmetric upper-left highlight.
- Stronger relative outline thickness than the big asteroid.

Use the same cold-rock palette.

Remove decorative flecks that disappear at actual gameplay size.

The small rock must remain recognizable while rotating rapidly.

#### Fragment strategy

Recommended additional asset:

`enemy_asteroid_fragment.svg`

| Property | Specification |
|---|---|
| Canvas | 512 × 512 |
| Gameplay size | 22–26 reference units |
| Silhouette | Blunt triangular mineral chip |
| Major surfaces | 2–3 |
| Craters | None |
| Signature feature | Long bright fractured edge |

Do not use a pointed arrowhead silhouette. Fragments must not be confused with enemy bolts.

If production time is limited, the small asteroid may serve as the procedural fragment fallback until a dedicated fragment asset is approved.

---

### 7.4 Ember and solar-heated asteroid variants

#### Recommended asset strategy

**Use one geometry source per asteroid size with controlled palette substitution and authored fissure overlays.**

Do not redraw every heated asteroid as a different silhouette.

Recommended core assets:

| Asset | Purpose |
|---|---|
| `enemy_asteroid_big.svg` | Shared large mineral geometry |
| `enemy_asteroid_small.svg` | Shared small mineral geometry |
| `enemy_asteroid_fragment.svg` | Shared fragment geometry |
| `fx_asteroid_heat_big.svg` | Heated fissures for big rock |
| `fx_asteroid_heat_small.svg` | Heated fissures for small rock |
| `fx_asteroid_heat_fragment.svg` | Heated fracture edge |

Each geometry source remains a valid standalone SVG with explicit inline colours.

Palette substitution should occur during asset preparation or rendering through approved colour-role remapping, not through SVG scripting or embedded CSS.

Cache the resolved variants rather than recolouring every entity every frame.

#### Ember palette

| Role | HEX |
|---|---|
| Outer separation | `#301F2D` |
| Deep crater | `#422735` |
| Shadow mineral face | `#58343B` |
| Main stone | `#79504B` |
| Lit mineral face | `#9C6A58` |
| Upper-left rim | `#D09B79` |
| Fissure outer edge | `#A83D24` |
| Fissure body | `#F36B2D` |
| Fissure core | `#FFB34E` |
| Rare hot point | `#FFE39A` |

#### Ember appearance

- Dark volcanic material.
- Two to four branching orange fissures on a big rock.
- One distinct fissure on a small rock.
- One heated fracture edge on a fragment.
- Occasional small orange embers trailing opposite travel direction.
- Warm illumination remains inside mineral cracks.

Do not surround the entire asteroid with a bright orange halo. The existing Drone already owns a strong orange identity.

Ember hazards should read as charcoal stone with internal heat, not orange spacecraft.

#### Solar-heated palette

| Role | HEX |
|---|---|
| Outer separation | `#322A36` |
| Deep crater | `#463341` |
| Shadow mineral face | `#59434A` |
| Main stone | `#80604E` |
| Lit mineral face | `#AF855A` |
| Upper-left rim | `#E6BE75` |
| Fissure outer edge | `#CD6227` |
| Fissure body | `#FFAD32` |
| Fissure core | `#FFE36A` |
| Incandescent point | `#FFF4C2` |

#### Solar appearance

- Carbonized dark mineral shell.
- Wider incandescent fissures.
- Small triangular chips with gold-white interiors.
- A limited number of strongly illuminated fracture intersections.
- Very short, restrained plasma shedding.

Solar rocks must remain visually heavier than pickups and less luminous than important player rewards.

#### Temperature readability matrix

| Visual feature | Cold | Ember | Solar |
|---|---|---|---|
| Body | Blue-grey | Charcoal brown | Carbonized gold-brown |
| Internal cuts | Dark | Orange | Gold-white |
| Debris | Mineral dust | Orange sparks | Incandescent chips |
| Surface | Solid mineral | Cracked volcanic | Partially radiant |
| Motion trail | None | Short sparks | Short plasma flecks |

All three temperatures retain the same gameplay size silhouette for their respective size class.

---

### 7.5 `enemy_courier.svg`

#### Art brief: Orivyn Relay

| Property | Specification |
|---|---|
| Canvas | 512 × 512 |
| Orientation | Facing DOWN |
| Gameplay width | Approximately 62 units |
| Primary readability test | 48–64 px |
| Minimum readability test | 32 px |
| Signature colour | Raspberry pink |
| Cargo colour | Cyan-white |
| Silhouette | Open-sided crescent cargo skiff |

#### Visual identity

The courier should appear valuable, fast and lightly protected.

Its defining shape is a compact inverted horseshoe surrounding a suspended cargo object.

The silhouette must clearly differ from:

| Existing enemy | Distinction |
|---|---|
| Drone | Not a round enclosed body |
| Weaver | Not a narrow swept dart |
| Lancer | Not a broad solid armoured block |
| Sentinel | Not a rigid mechanical defence platform |

#### Composition

1. **Rear engine bridge:** compact curved upper body connecting both sides.
2. **Two asymmetric cargo arms:** extend downward around the exposed central cargo.
3. **Central suspended cradle:** contains one recognizable cyan-white Beacon-like module.
4. **Small downward-facing sensor:** located just above the lower opening.
5. **Rear propulsion vents:** narrow pink-white slits near the upper edge.

The inner opening and suspended cargo create a readable negative-space identity.

The craft should occupy approximately 82–86% of the canvas.

#### Exact palette

| Role | HEX |
|---|---|
| Outer separation | `#371F43` |
| Deep mechanical shadow | `#49254F` |
| Hull shadow | `#8D3467` |
| Primary hull | `#D94C87` |
| Signature hull light | `#FF609D` |
| Upper-left hull rim | `#FFAFCA` |
| Metal cradle | `#7187A0` |
| Cargo dark housing | `#234B62` |
| Cargo cyan | `#5BE5F2` |
| Cargo centre | `#C5F8FF` |
| Specular accent | `#FFF1F7` |

#### Communicating “shoot me for a Beacon”

Use three coordinated cues:

- A clearly visible cargo cradle containing the Beacon colour identity.
- Two separated target brackets in the encounter presentation.
- A slow cargo illumination pulse approximately every 1.2 seconds.

The actual pickup sprite should appear only after destruction.

Do not draw the courier as a floating pickup surrounded by decorative wings.

Its pink hull, propulsion vents and weapon muzzle must clearly indicate an enemy vehicle.

#### Escape presentation

During the final three seconds:

- Rear propulsion brightens.
- Cargo illumination pulses faster.
- Hull angle may visually lean into the exit path.
- Target brackets contract slightly.
- Countdown remains readable.

No horizontal sprite flipping should reverse the upper-left key light.

#### Destruction presentation

The simulation releases the actual reward; presentation separates the hull visually.

Recommended optional presentation assets:

| Asset | Purpose |
|---|---|
| `fx_courier_hull_left.svg` | Left curved hull debris |
| `fx_courier_hull_right.svg` | Right curved hull debris |
| `fx_courier_cradle.svg` | Brief cargo release presentation |

These are cosmetic and must not require new collision entities.

---

### 7.6 `enemy_sentinel.svg`

#### Art brief: Keldrax Sentry

| Property | Specification |
|---|---|
| Canvas | 512 × 512 |
| Orientation | Facing DOWN |
| Gameplay width | Approximately 72 units |
| Primary readability test | 64–96 px |
| Minimum readability test | 48 px |
| Signature colour | Glacial turquoise |
| Silhouette | Split mechanical hexagonal frame |
| Material | Heavy blue-steel machinery |

#### Silhouette language

The Sentinel should be immediately recognizable as constructed machinery.

Use:

- A broken hexagonal outer frame.
- Two squared lateral servo shoulders.
- A visible central sensor aperture.
- A shorter lower firing assembly.
- A rotating reinforced armour segment.
- Cut-out negative space between shoulders and central body.

Avoid:

- Humanoid faces.
- Anthropomorphic hands or feet.
- Decorative wings.
- Organic skin.
- Round Drone-like body proportions.
- Full-width Lancer-like armour blocks.
- A single circular floating eye as the entire silhouette.

The result should feel like an industrial orbital sentry platform.

#### Exact palette

| Role | HEX |
|---|---|
| Outer separation | `#14283D` |
| Mechanical recess | `#1D354B` |
| Deep blue-steel | `#29465D` |
| Main structural metal | `#42637A` |
| Lit metal | `#678BA1` |
| Upper-left bevel | `#AAC7D2` |
| Turquoise shadow | `#176779` |
| Primary faction panel | `#219CB2` |
| Signature turquoise | `#38D6E8` |
| Bright sensor core | `#A4F5FA` |
| Specular point | `#E6FCFF` |
| Vent interior | `#102C3B` |

The turquoise signature must occupy enough surface area to identify the enemy at a glance without turning its entire silhouette into a bright pickup.

#### Major visual components

##### A. Central chassis

- Compact six-sided mechanical housing.
- Thick lower-right shadow.
- Strong upper-left bevel.
- Central recessed aperture.
- Two visible radial mechanical locks.

##### B. Servo shoulders

- Block-shaped left and right assemblies.
- Narrow inner joints.
- One broad turquoise inset on each shoulder.
- Short mechanical separation lines.

##### C. Lower firing assembly

- Short centered downward-facing muzzle.
- Three small geometric emitter slots.
- Clear separation from the armour arc.

##### D. Mechanical sensor

- Recessed turquoise sensor with a narrow bright centre.
- Not an expressive eye.
- Changes brightness during targeting.
- Expands visually during venting.

#### Rotating armour asset

Recommended separate asset:

`enemy_sentinel_armor.svg`

| Property | Specification |
|---|---|
| Canvas | 512 × 512 |
| Pivot | Exact centre, 256 × 256 |
| Coverage | 110° arc |
| Main material | Reinforced dark blue-steel |
| Signature detail | Turquoise leading edge |
| Shape | Three connected beveled armour segments |

The plate should look physical and substantial.

It must not resemble an invisible circular shield represented only by a thin glowing line.

Use:

- An opaque reinforced band.
- Three large connected material segments.
- A lighter leading edge.
- Two mechanical locking sockets.
- A dark internal separation line.

Keep the armour centred consistently with its gameplay arc.

#### Venting presentation

The armour segment retracts visually toward the outer chassis.

During exposure:

- Turquoise plate illumination dims.
- Mechanical centre opens.
- Bright rectangular inner vents become visible.
- The central aperture becomes the dominant visual detail.

Recommended optional asset:

`fx_sentinel_exposed.svg`

It should show mechanical vent geometry, not an unrelated colour transformation.

#### Elite appearance

The elite Sentinel receives only:

- Two small illuminated armour seams.
- Stronger upper-left rim.
- A short entry pulse.
- Existing 1.12× sprite scale.

The normal Sentinel's silhouette, palette and state presentation remain intact.

---

### 7.7 Projectile art

#### Courier projectile

| Property | Specification |
|---|---|
| Asset | `bolt_courier.svg` |
| Canvas | 64 × 64 |
| Shape | Short tapered energy pellet |
| Outer colour | `#B13F72` |
| Main colour | `#FF7BAE` |
| Core | `#FFE0EE` |
| Direction | Downward reference orientation |

Do not reproduce the cargo's cyan-white visual signature in its projectile.

#### Sentinel projectile

| Property | Specification |
|---|---|
| Asset | `bolt_sentinel.svg` |
| Canvas | 64 × 64 |
| Shape | Compact angular mechanical bolt |
| Outer colour | `#246A7C` |
| Main colour | `#42DBE6` |
| Core | `#D3FCFF` |
| Direction | Downward reference orientation |

The bolt must be smaller and more elongated than a Star Core or Weapon Beacon.

Both projectile assets must remain readable over the cold and heated asteroid palettes.

### 7.8 Art production checklist

| Priority | Asset | Canvas | Required for initial implementation |
|---|---|---|---|
| P0 | `enemy_asteroid_big.svg` | 512² | Yes |
| P0 | `enemy_asteroid_small.svg` | 512² | Yes |
| P0 | `fx_asteroid_heat_big.svg` | 512² | Yes |
| P0 | `fx_asteroid_heat_small.svg` | 512² | Yes |
| P0 | `enemy_courier.svg` | 512² | Yes |
| P0 | `bolt_courier.svg` | 64² | Yes |
| P1 | `enemy_asteroid_fragment.svg` | 512² | Recommended |
| P1 | `fx_asteroid_heat_fragment.svg` | 512² | Recommended |
| P1 | `fx_asteroid_cracks_big.svg` | 512² | Recommended |
| P1 | `enemy_sentinel.svg` | 512² | When feature enabled |
| P1 | `enemy_sentinel_armor.svg` | 512² | When feature enabled |
| P1 | `bolt_sentinel.svg` | 64² | When feature enabled |
| P2 | `fx_sentinel_exposed.svg` | 512² | Optional refinement |
| P2 | Courier separation assets | 512² | Optional refinement |

All listed assets are proposed production requirements, not claims of existing completed artwork.

Until approved SVG assets are available, retain procedural presentation fallbacks in `app::GameScene`.

---

## 8. Acceptance tests

Following the naming and acceptance-test approach of Document #1, §8.

### 8.1 Hazard definitions and scaling

- `HazardDefinitionsTest.LoadsBuiltInDefinitionsWithoutGameplayData`
- `HazardDefinitionsTest.ExternalDefaultsMatchBuiltInDefaults`
- `HazardDefinitionsTest.AllTenChapterProfilesResolve`
- `HazardDefinitionsTest.AllShatterveilOverridesResolve`
- `HazardDefinitionsTest.SizeWeightsSumToOneHundred`
- `HazardDefinitionsTest.TemperatureWeightsSumToOneHundred`
- `HazardDefinitionsTest.ChapterBandsCoverAllTenChaptersExactlyOnce`
- `HazardDefinitionsTest.RejectsDuplicateNumericProfileIds`
- `HazardDefinitionsTest.RejectsInvalidTemperatureReference`
- `HazardScalingTest.AppliesTemperatureDifficultyAndCoopMultipliersOnce`
- `HazardScalingTest.DoesNotApplyOrdinaryChapterHpMultiplier`
- `HazardScalingTest.ChapterSevenTempestCoopBigEmberHas228Hp`
- `HazardScalingTest.EndlessHpIncreaseStopsAtConfiguredCap`
- `HazardScalingTest.AllTemperaturesInflictOneContactHit`
- `HazardScalingTest.HazardsAreNeverEliteEligible`

### 8.2 Movement and collision

- `AsteroidMovementTest.SpawnsOutsideVisiblePlayfield`
- `AsteroidMovementTest.DoesNotSpawnSideHazardsInPlayerRegion`
- `AsteroidMovementTest.RotationDoesNotAlterCollisionRadius`
- `AsteroidMovementTest.UsesDeterministicVelocityForIdenticalSeed`
- `AsteroidMovementTest.RicochetReflectsOnlyFromLateralBoundaries`
- `AsteroidMovementTest.RicochetStopsAfterTwoReflections`
- `AsteroidMovementTest.NeverReflectsFromBottomBoundary`
- `AsteroidMovementTest.RetiresFullyOffscreenHazardWithoutScore`
- `AsteroidMovementTest.MaximumLifetimePreventsPersistentHazards`
- `AsteroidCollisionTest.ContactUsesExistingPlayerDamagePipeline`
- `AsteroidCollisionTest.ContactRemovalDoesNotAwardScore`
- `AsteroidCollisionTest.ContactRemovalDoesNotSplitBigAsteroid`
- `AsteroidCollisionTest.OneAsteroidCannotDamageBothPlayersAfterConsumption`
- `AsteroidCollisionTest.InvulnerablePlayerDoesNotLoseAdditionalLives`
- `HazardNavigationTest.RejectsSpawnThatClosesLastReachableCorridor`
- `HazardNavigationTest.CoopUsesWiderMinimumCorridor`
- `HazardNavigationTest.DirectionChangeProvidesRequiredWarning`

### 8.3 Fragmentation and weapon traits

- `AsteroidSplitTest.BigAsteroidCreatesExactlyThreeSmallChildren`
- `AsteroidSplitTest.ChildrenInheritParentTemperature`
- `AsteroidSplitTest.ChildrenReceiveContactGrace`
- `AsteroidSplitTest.ChildrenAreImmediatelyShootable`
- `AsteroidSplitTest.SmallAsteroidDoesNotSplit`
- `AsteroidSplitTest.FragmentDoesNotSplit`
- `AsteroidSplitTest.ReservedSlotsGuaranteeThreeChildren`
- `AsteroidSplitTest.RetiringParentReleasesReservedSlots`
- `AsteroidSplitTest.ChildrenCannotGenerateRandomDrops`
- `AsteroidWeaponTest.PulseRepeaterExpiresOnNormalImpact`
- `AsteroidWeaponTest.NovaScatterPelletsApplyNormalDamage`
- `AsteroidWeaponTest.PrismLanceConsumesNormalPierceAllowance`
- `AsteroidWeaponTest.CinderMortarSplashDamagesNearbyHazards`
- `AsteroidWeaponTest.ArcCoilCanChainBetweenEnemiesAndHazards`
- `AsteroidWeaponTest.SingleSplashDoesNotRecursivelyDamageNewChildren`
- `AsteroidWeaponTest.SingleChainDoesNotRecursivelyDamageNewChildren`
- `AsteroidWeaponTest.NovaBombDestroysHazardsWithinDamageRadius`
- `AsteroidWeaponTest.NovaBombDestructionDoesNotSplitBigAsteroids`
- `AsteroidWeaponTest.NovaBombDoesNotGenerateRandomHazardDrops`
- `AsteroidWeaponTest.HazardsNeverGenerateNovaSalvage`

### 8.4 Hazard rewards and Shatterveil

- `HazardRewardTest.BigRootUsesTenPercentRandomDropChance`
- `HazardRewardTest.SmallRootUsesFivePercentRandomDropChance`
- `HazardRewardTest.FragmentsNeverGenerateRandomDrops`
- `HazardRewardTest.RandomDropsShareExistingWaveBudget`
- `HazardRewardTest.RandomDropsNeverExceedTwoPerWave`
- `HazardRewardTest.RandomStarCoresRespectExistingLimit`
- `HazardRewardTest.FirstEligibleFieldDestructionGuaranteesOneStarCore`
- `HazardRewardTest.GuaranteedFieldCorePreventsAdditionalRandomCore`
- `HazardRewardTest.GuaranteedFieldCoreDoesNotConsumeRandomDropSlot`
- `HazardRewardTest.FieldGuaranteeIsNotDuplicatedBySplitChildren`
- `HazardRewardTest.FieldTimeoutPreservesOutstandingGuaranteedCore`
- `HazardRewardTest.NovaBombCannotEraseFieldGuarantee`
- `HazardRewardTest.DisabledRandomDropsDoNotDisableExplicitGuarantees`
- `ShatterveilTest.WavesFortyOneThroughFortyFiveContainOnlyColdRocks`
- `ShatterveilTest.FirstHeatedHazardsAppearOnWaveFortySix`
- `ShatterveilTest.NeverSpawnsOrdinaryEnemies`
- `ShatterveilTest.NeverSpawnsSentinels`
- `ShatterveilTest.NeverSpawnsCourier`
- `ShatterveilTest.NeverSpawnsEnemyProjectiles`
- `ShatterveilTest.SoloSupplyContainsEightSharedCoresAndThreeBeacons`
- `ShatterveilTest.CoopSupplyContainsTwelveSharedCoresAndThreeBeacons`
- `ShatterveilTest.FieldCoreIsNotCountedTwice`
- `ShatterveilTest.ExplicitSupplyRemainsAvailableOnEclipse`
- `ShatterveilTest.ExplicitSupplyDoesNotReactivateOrdinaryEclipseRelief`
- `ShatterveilTest.FinaleRunsForExactlyFiftyFiveSeconds`
- `ShatterveilTest.FinaleRetirementDoesNotAwardArtificialScore`
- `ShatterveilTest.FinaleResolvesWithoutRemainingHazardRequirement`

### 8.5 Courier eligibility and Supply Run

- `CourierEligibilityTest.SelectsCourierWhenPhase6bIsDisabled`
- `CourierEligibilityTest.SelectsCourierWhenNoBombWasLaunched`
- `CourierEligibilityTest.EarningBombDoesNotInvalidateCourier`
- `CourierEligibilityTest.HoldingBombDoesNotInvalidateCourier`
- `CourierEligibilityTest.SelectsSupplyRunAfterBombLaunch`
- `CourierEligibilityTest.EitherCoopPlayerCanInvalidateEligibility`
- `CourierEligibilityTest.EvaluatesEligibilityOnceAtWaveNineEntry`
- `CourierEligibilityTest.BombAfterSelectionDoesNotRemoveSpawnedCourier`
- `CourierEligibilityTest.ShatterveilOverridesNormalCourierSelection`
- `CourierEligibilityTest.ChapterTransitionResetsLaunchHistory`
- `CourierEligibilityTest.WaveNineAlwaysHasValidEncounter`
- `CourierTest.UsesAuthoredChapterHpWithoutDoubleChapterScaling`
- `CourierTest.SpawnsAtMostOneCourier`
- `CourierTest.StaysInsideAuthoredTravelRegion`
- `CourierTest.AimedShotUsesCapturedPlayerPosition`
- `CourierTest.AlternatesValidCoopTargets`
- `CourierTest.DoesNotFireDuringEntryOrDeparture`
- `CourierTest.WarnsThreeSecondsBeforeEscape`
- `CourierTest.EscapesAfterEighteenSecondsOfActiveTime`
- `CourierTest.DestructionAtDeadlineWinsOverEscape`
- `CourierTest.DestructionAndEscapeAreMutuallyExclusive`
- `CourierTest.DestructionGuaranteesOneWeaponBeacon`
- `CourierTest.DestructionGuaranteesOneSharedStarCore`
- `CourierTest.EscapeAwardsNoCourierScoreOrCargo`
- `CourierTest.EscortsDoNotBlockCourierResolution`
- `CourierTest.WithdrawingEscortsGrantNoKillScore`
- `CourierTest.CourierCannotBecomeElite`
- `CourierTest.CourierDoesNotGenerateNovaSalvage`
- `SupplyRunTest.ActiveIntervalLastsFourteenSeconds`
- `SupplyRunTest.DeliversTwoSharedCoresAndOneBeaconInSolo`
- `SupplyRunTest.DeliversAdditionalSharedCoreInCoop`
- `SupplyRunTest.DoesNotSpawnBigAsteroids`
- `SupplyRunTest.DoesNotGenerateRandomDrops`
- `SupplyRunTest.DoesNotAwardCourierDestructionCredit`

### 8.6 Sentinel

- `SentinelTest.DisabledFeatureUsesValidFallbackEnemy`
- `SentinelTest.FirstEligibleChapterIsVelithCrown`
- `SentinelTest.ShatterveilAlwaysRejectsSentinel`
- `SentinelTest.DoesNotAppearInCourierEncounter`
- `SentinelTest.RespectsChapterSpecificActiveLimit`
- `SentinelTest.StationaryConfigurationHoldsAnchor`
- `SentinelTest.PatrolConfigurationRespectsAuthoredBounds`
- `SentinelTest.ArmorRotatesIndependentlyOfBody`
- `SentinelTest.ProtectedArcCoversOneHundredTenDegrees`
- `SentinelTest.ProtectedDirectDamageIsReducedToThirtyPercent`
- `SentinelTest.UnprotectedHitDealsFullDamage`
- `SentinelTest.ProtectedDamageNeverFallsBelowOne`
- `SentinelTest.PrismLancePartiallyBypassesArmor`
- `SentinelTest.CinderMortarSplashUsesProtectedSplashMultiplier`
- `SentinelTest.ArcCoilSecondaryHitUsesProtectedChainMultiplier`
- `SentinelTest.ArmorDoesNotReflectProjectiles`
- `SentinelTest.BurstFiresExactlyThreeShots`
- `SentinelTest.BurstUsesCapturedAimPoint`
- `SentinelTest.ArmorOpensAfterFinalBurstShot`
- `SentinelTest.VentingLastsOneSecond`
- `SentinelTest.ShotBudgetDefersEntireBurst`
- `SentinelTest.EliteUsesExistingEliteModifiers`
- `SentinelTest.EliteDoesNotGainAdditionalArmorCoverage`
- `SentinelTest.ElitePreservesMinimumTelegraphDuration`
- `SentinelTest.ElitePreservesVulnerabilityWindow`

### 8.7 Integration, budgets and presentation

- `HazardBudgetTest.NeverExceedsFortyEightPhysicalHazards`
- `HazardBudgetTest.CombinedActorsAndReservationsNeverExceedSixtyFour`
- `HazardBudgetTest.NeverExceedsEightBigAsteroids`
- `HazardBudgetTest.NeverExceedsSixRicochetingHazards`
- `EncounterBudgetTest.CourierAndSentinelsUseExistingEnemyPool`
- `EncounterBudgetTest.EnemyShotsNeverExceedOperatingLimit`
- `EncounterBudgetTest.CosmeticDebrisConsumesNoGameplaySlots`
- `EncounterEventTest.ExistingGameEventTypeValuesRemainUnchanged`
- `EncounterEventTest.NewEventsAreAppendedAfterAcceptedRegistry`
- `EncounterEventTest.ArchetypeReferencesAreStableNumericIds`
- `EncounterEventTest.AsteroidDestructionDoesNotDuplicateEnemyKill`
- `EncounterEventTest.CourierOutcomeDoesNotDuplicateScore`
- `EncounterEventTest.WaveCompletionUsesSingleExistingWaveCompletedEvent`
- `EncounterEventTest.FirstEmberIntroductionEmitsOnce`
- `EncounterEventTest.PresentationConsumptionDoesNotAlterGameplayRewards`
- `EncounterDeterminismTest.IdenticalSeedsProduceIdenticalHazardSchedules`
- `EncounterDeterminismTest.RenderingFrequencyDoesNotChangeCourierDeadline`
- `EncounterDeterminismTest.HazardCompletionIsIndependentOfParticleLifetime`
- `EncounterLocalizationTest.EnglishAndPersianCataloguesHaveMatchingKeys`
- `EncounterLocalizationTest.EnglishAndPersianPlaceholdersMatch`
- `EncounterLocalizationTest.ExistingPickupToastKeysRemainUnchanged`
- `EncounterIntegrationTest.GameplayRequiresNoRenderingOrAudioDependencies`

### 8.8 Visual acceptance checklist

| Test | Pass condition |
|---|---|
| Big asteroid at 32 px | Clearly irregular rock, not an egg, pickup or ship |
| Small asteroid at 24–32 px | Distinct chipped mineral silhouette |
| Fragment at 22 px | Clearly different from projectiles |
| Temperature comparison | Cold, ember and solar readable without relying only on hue |
| Dense field | Large rocks and split children remain distinguishable |
| Courier at 48 px | Pink cargo skiff recognizable immediately |
| Courier target marker | Cargo and target brackets remain unobstructed |
| Sentinel at 64 px | Mechanical shoulders and directional armour visible |
| Sentinel at 96 px | Armour coverage and venting state unmistakable |
| Elite Sentinel | Same original silhouette and faction identity |
| Persian HUD | Correct shaping, direction and countdown placement |
| Co-op stress scene | Both ships, hazards, rewards and enemy shots remain readable |
| Missing assets | Procedural fallback remains functional |
| SVG validation | Correct canvas, transparent background and no prohibited elements |

---

## 9. Risks and open questions

### 9.1 Design and balance risks

| Risk | Severity | Mitigation |
|---|---|---|
| Asteroid splitting produces unavoidable player collisions | High | Child grace, safe impulses and reserved-capacity checks |
| Heated asteroid HP creates excessive weapon heat pressure | High | Independent hazard scaling and no blanket ordinary chapter multiplier |
| Shatterveil leaves players underpowered | High | Guaranteed supply schedule and collection-rate validation |
| Fracture Fields become pickup farms | Medium | Root-only random drops and shared wave budget |
| Nova Bomb invalidates field objectives | Medium | Preserve guaranteed reward and explicitly suppress further splits |
| Courier is too fragile at maximum weapon power | Medium | Validate time-to-kill across all eleven power levels |
| Courier is impossible for low-power players | High | Dedicated HP table, predictable movement and full 18-second opportunity |
| Supply Run feels superior to courier | Medium | Distinguish guaranteed resources from courier score and bonus-target satisfaction |
| Sentinel rewards only Prism Lance users | High | Universal venting window and minimum protected damage |
| Sentinel causes visual confusion with pickups | Medium | Mechanical silhouette and directional plate geometry |
| Dense solar fragments obscure enemy bolts | High | Restrained emissive surfaces and strict particle limits |
| Environmental score farming distorts high scores | Medium | No score from retirement, contact, cosmetic debris or automatic finale clearing |

### 9.2 Technical risks

| Risk | Severity | Mitigation |
|---|---|---|
| Split children overflow active budgets | High | Reserve two future slots per big asteroid |
| Hazard implementation inherits incorrect enemy behaviour | High | Dedicated hazard entity family and collision rules |
| Duplicate event-based scoring | High | Simulation owns rewards; event consumption is presentation-only |
| Courier deadline changes with frame rate | High | Simulation-time state machine |
| Palette substitution introduces per-frame CPU cost | Medium | Cache prepared colour variants |
| Armour graphic does not match protection angle | High | Shared numeric pivot and angle definition |
| Excessive impact sound generation | Medium | Per-entity throttling and concurrent sound caps |
| Optional Sentinel breaks authored scripts | High | Mandatory fallback definitions |
| External data differs from built-in defaults | High | Automated default-equivalence tests |
| Persian text clips countdown HUD | Medium | Dedicated RTL layout tests and placeholder validation |

### 9.3 Open questions for playtesting

#### A. Asteroid durability

Are big asteroids satisfying to destroy at lower weapon power levels, or do players consistently avoid them because of heat cost?

Initial acceptance target:

- Introductory big rock: approximately 0.7–1.5 seconds of focused fire at expected power.
- Advanced big rock: approximately 1.2–2.5 seconds.
- Small rocks: removable in short controlled bursts.

These are tuning targets, not replacements for the authored HP table.

#### B. Fragmentation pressure

Is 0.30 seconds of child contact grace sufficient during fast co-op movement?

Increase to 0.40 seconds if repeated unavoidable split contacts occur. Do not reduce the three-child identity as the first balancing response.

#### C. Courier success rate

Recommended Standard-difficulty destruction targets:

| Player experience | Target success |
|---|---:|
| New player | 55–70% |
| Familiar player | 75–90% |
| Experienced player | 90%+ |

Tune courier HP or path exposure before increasing the 18-second deadline.

#### D. Shatterveil resource supply

Measure:

- Average weapon power at wave 41 entry.
- Average collected scripted Star Cores.
- Weapon Beacon collection rate.
- Average weapon power at Chapter 6 entry.
- Solo versus shared co-op pickup distribution.
- Eclipse progression without ordinary relief.

If normal successful play consistently enters Chapter 6 below target, improve delivery safety before increasing raw pickup counts.

#### E. Sentinel activation

The Sentinel should remain optional until:

- Core ordinary enemy formations are stable.
- Armour-sector damage is deterministic.
- All five weapons have validated counters.
- Enemy-shot operating budgets are reliable.
- Dedicated Sentinel presentation is available.
- Fallback scripts pass campaign-wide validation.

The campaign must remain complete and playable with the Sentinel disabled.

---

## 10. Implementation recommendation

### 10.1 Suggested implementation order

| Step | Deliverable | Dependency |
|---|---|---|
| 1 | Hazard definitions, stable IDs and built-in defaults | Existing gameplay data loading |
| 2 | Dedicated hazard pool and active-budget reservations | Entity simulation |
| 3 | Asteroid movement, collision and retirement | Hazard pool |
| 4 | Weapon interactions and deterministic fragmentation | Existing projectile system |
| 5 | Hazard profiles and navigation safety | Wave director |
| 6 | Hazard rewards and Shatterveil supply | Existing pickup and relief systems |
| 7 | Meteor Passage, Fracture Field and Shatterveil integration | Campaign scripts |
| 8 | Courier movement, defensive fire and resolution | Existing enemy simulation |
| 9 | Eligibility lock and Supply Run fallback | Campaign state; optional Phase 6b |
| 10 | Events, localisation and procedural presentation | `app::GameScene` |
| 11 | SVG production and palette variants | Approved art briefs |
| 12 | Optional Sentinel implementation | Stable ordinary enemy pipeline |
| 13 | Full campaign, Endless and co-op balance testing | All enabled features |

### 10.2 Definition of done

This document's scope is complete when:

- All ten chapter hazard profiles resolve correctly.
- Cold, ember and solar-heated asteroids share one consistent entity family.
- Big asteroid destruction reliably produces exactly three small children.
- Hazards remain independent of elite and ordinary enemy scaling.
- Existing drop budgets are preserved.
- The Shatterveil provides its approved guaranteed resource supply.
- Waves 41–50 contain no prohibited alien entities.
- Break the Veil resolves at exactly 55 seconds.
- The courier encounter follows the one-time Wave 9 eligibility decision.
- Courier destruction guarantees a Weapon Beacon and the specified additional Core.
- Supply Run remains available whenever courier eligibility fails.
- The campaign works with Phase 6b disabled.
- The campaign works with Sentinel disabled.
- Enabled Sentinels respect ordinary enemy scaling, elite rules and counterplay.
- All simulation and operating budgets are respected.
- Existing event IDs and completion semantics remain unchanged.
- English and Persian localisation catalogues match.
- Procedural presentation works without final SVG assets.
- Approved SVG assets conform to the established rendering pipeline.
- Acceptance tests and visual readability checks pass in solo and local co-op.

---

## 11. Local review notes (2026-12-21)

Reviewed against commit `96c8fba` (Phase 6a + 6e implemented, 109/109 tests passing) and against the accepted `docs/CAMPAIGN_DESIGN.md` (Document #1). Accepted **as the design for the hazard and encounter layer of Phase 6d-2**; the points below are the reconciliations to apply while implementing it. Section references are to the document above.

### 11.1 Claims verified against the current code and Document #1

| Claim | Code / Document #1 today | Verdict |
|---|---|---|
| Worked example: chapter 7 big ember on Tempest in 2P co-op = 228 HP (§1.4) | 138 × 1.15 × 1.12 × 1.28 = 227.512 → 228; base 138 and chapter 7 multiplier 1.73 match Document #1 §1.2 | ✔ |
| Sentinel HP examples (§4.3): 169 / 199 / 216 / 235 / 255 / 278 | 125 × chapter multiplier (1.35, 1.59, 1.73, 1.88, 2.04, 2.22), round half-up | ✔ |
| Elite numbers (§4.7) | Document #1 §2.7: 1.75× HP, 1.12× fire rate, 1.08× speed, 2.00× score, 1.12× scale; limits 1/2/3 unchanged | ✔ |
| Chapter gating: Sentinel from chapter 4, never chapter 5; courier never chapter 5 (§4.8, §3.3) | Document #1 §1.3: "optional Sentinel" listed from chapter 4; Shatterveil has "No standard enemies, Sentinels or courier" | ✔ |
| Courier eligibility (§3.2) | Document #1 §2.8: courier when no Nova Bomb was launched; Supply Run after one; always eligible without 6b; evaluated once at wave 9 entry | ✔ |
| Existing pools 128/128, operating budgets 64/104, wave fields `hpMultiplier` and `hazardDensity` (§1.4, §5.9) | Document #1 §3.5, §3.11; `tuning.enemyPoolCapacity = 128`, `enemyShotPoolCapacity = 128` | ✔ |
| Standard drop budget: 10 % drop chance, 2 random drops, 1 Star Core (§2.2) | `pickups.dropChance = 0.10`, `maxDropsPerWave = 2`, `coreChance = 0.5` with a one-core-per-wave rule; Document #1 §5.1 Standard tier | ✔ (see D4, D6 for co-op and difficulty) |
| Hazard profile `cold_sparse` (§1.8) | Document #1 §3.3 chapter schema example `hazardProfile: cold_sparse` | ✔ |
| Event integration: append-only numeric ids, no second wave-clear event, `WaveCompleted` stays the single clear event (§6.1) | Matches resolutions C3/C4 in `docs/CAMPAIGN_DESIGN.md` §10.2 and `GameEvent { type, position, playerIndex, value:int, archetype:int }` | ✔ |
| 29 new localisation keys (§6.4) | Checked against the 40 existing keys in `assets/localization/en/strings.json` and Document #1's proposed keys: 0 collisions; `{seconds}` matches existing `HUD_RESPAWN` | ✔ |
| Entity sprite canvas 512² (§7.1) | `tools/review_sprite.py` MANIFEST: `enemy_*.svg` 512, pickups/eggs 128, player bolts 64 | ✔ (see D7 for enemy projectiles) |
| Internal consistency: Sentinel timeline (§4.6 vs §5.7), courier path states (§3.4 vs §3.3), Supply Run deliveries (§3.8 vs §8.5) | 0.55 + 2 × 0.16 = 0.87 s, vent 0.87–1.87 s, cycle 3.20 s; courier 18 s deadline, warning from 15 s; 2 cores + 1 beacon solo, +1 core co-op at 7.5 s | ✔ |

### 11.2 Conflicts and gaps to resolve (D1–D10)

| # | Document (§) | Conflict | Resolution |
|---|---|---|---|
| D1 | Reference playfield 720 × 1280 (§1.3, §5.2) | The game's logical playfield is 32 × 18 world units (`playfieldHalfExtents` [16, 9], 16:9, 40 px per unit at 1280 × 720). The document measures in a 9:16 portrait reference, and no single conversion fits existing tuning: at 1 px = 32/720 = 0.0444 units (22.5 px/unit) radii and bolt speeds match (big rock r 1.29 vs Lancer 0.8; small r 0.62 vs Drone 0.55; courier r 0.93; sentinel r 1.11; courier bolt 9.8 ≈ Weaver 9.5; sentinel bolt 10.9 ≈ Lancer 9.0; courier travel 8.2 units/s crosses the field in ≈3.9 s) but vertical rock speeds become 4.2–10.2 units/s vs Drone 2.1 / Weaver 2.6; at 1280 px = 18 units (71.1 px/unit) vertical speeds match (1.3–3.2 units/s) but radii shrink (big rock r 0.41 < Drone 0.55) and courier/sentinel bolts drop to 3.1–3.5 units/s (⅓ of existing shots) | Decide once at 6d-2A and record here: convert lengths, radii, horizontal traversal and projectile speeds with 1 ref px = 32/720 units (keeps the document's self-consistent proportions — rock size vs 96-unit corridor → 4.3 units vs warning distance vs bolt speed), and convert vertical fall speeds as a fraction of playfield height (px/s ÷ 1280 × 18 → 1.34–3.23 units/s, matching Drone/Weaver fall speed) unless playtest shows rocks too slow. Keep `referenceWidth` / `referenceHeight` as metadata only. The normalised percentages (12–88 % width, 18–42 % height) are directly usable. |
| D2 | Difficulty hazard density 0.85 / 1.00 / 1.10 / 1.18 (§1.4) | Document #1 §5.1 already fixes difficulty **Hazard density** at 0.75 / 1.00 / 1.18 / 1.32 | Use Document #1's values; drop the §1.4 density column. The hazard HP column (0.80 / 1.00 / 1.12 / 1.22) and hazard speed column (0.82 / 1.00 / 1.08 / 1.15) fill gaps Document #1 left open — keep them (optionally reuse Document #1's enemy movement speed 0.90 / 1.00 / 1.08 / 1.14 for hazard speed to avoid a third speed scale). |
| D3 | Co-op hazard density 1.06× and hazard HP 1.28× (§1.4) | Document #1 §5.5 fixes co-op **Hazard density 1.12×** and has no hazard HP row | Use 1.12× for density; keep 1.28× hazard HP as the new co-op hazard durability rule (Document #1's co-op table covers ordinary enemies, bosses and formation population only). |
| D4 | "Max two random drops, max one Star Core" (§2.2, §2.3) | Document #1 §5.5: in two-player co-op the random pickup cap and Star Core cap are tier default **+1** (Standard: 3 drops, 2 cores) | State the caps as tier default (+1 in co-op); clarify that the guaranteed Fracture Field core occupies one core slot and leaves the co-op second slot free. |
| D5 | Shatterveil supply (§2.4) | The wave table lists **9** shared cores in solo (waves 41, 42, 44, 45, 47, 48, 49 ×2, 50) and **13** in co-op (+1 on 42, 45, 47, 49), but the text and the tests say **8** solo and **12** co-op. Waves 42 and 45 are also `asteroid_field` waves in Document #1 §2.4's matrix, so the §2.3 field guarantee applies to them too | Reconcile the table with the totals (drop one core, or change the totals and the two test names to 9/13). In §2.4 state explicitly that the wave 42 and 45 cores are their field guarantees (no extra stacking) and wave 48's is the third. |
| D6 | Big 10 % / small 5 % random chance (§2.2) | Document #1 §5.1: random pickup chance is a difficulty value (14 % / 10 % / 8 % / 6 %) | Define big = difficulty random pickup chance, small = half of it (7 / 5 / 4 / 3 %), fragment 0 %; or keep 10 % / 5 % as the Standard values scaled by the tier. |
| D7 | Enemy projectiles `bolt_courier.svg`, `bolt_sentinel.svg` at 64² (§7.7) | Existing enemy shots are 128 × 128 `projectile_egg_*.svg` in the manifest; player bolts are the 64² `player_bolt_*` family | Follow the enemy-shot family: 128² `projectile_courier.svg` / `projectile_sentinel.svg` (recommended), or accept a new 64² `bolt_*` family. Add MANIFEST entries with signature colours (courier `#FF609D`, sentinel `#38D6E8`, cold `#617690`, ember `#F36B2D`, solar `#FFAD32`) when the SVGs are requested. |
| D8 | `enemies[].id` string `sentinel` (§5.1) | `gameplay.json` `enemies` is an object keyed by archetype id (`"drone": {...}`), not an array; C++ `EnemyArchetype` has 3 values and `EnemyTunings` has 3 fields | The entry is `enemies.sentinel`; add a fourth `EnemyArchetype` value and `EnemyTunings::sentinel`; new `GameplayConfig` members `hazards`, `hazardProfiles`, `courier`, `supplyRun`, `sentinel`, `hazardRewards`, `features`. |
| D9 | Generic `BANNER_HAZARD` (Document #1 §7.7) vs six specific `BANNER_HAZARD_*` (§6.4) | Both are proposed, neither is implemented | Keep the specific keys; use the generic one only as the fallback banner when no specific condition applies (or drop it). |
| D10 | **Resolved 2026-12-21 17:23** — the first paste ended mid-sentence in §9.3 B ("…sufficient during fa") | The remainder (§9.3 B–E and §10 Implementation recommendation, incl. the 13-step order and the definition of done) arrived in a follow-up paste and is now included above; the document is complete | No action. §9.3 B–E are playtest tuning targets (grace may rise to 0.40 s; courier success 55–70 % / 75–90 % / 90 %+; Shatterveil supply telemetry; Sentinel activation gates) and §10 maps onto the slice order in §11.5. |

### 11.3 Localisation budget

29 new keys per language (§6.4), no collisions. Together with Document #1's 85 keys this is **114 new keys per language** on top of the current 40 → 154 keys in each catalogue once both documents are implemented (plus ≈83 remaining wave titles if every wave gets its own name).

### 11.4 Notes for implementation and playtest (not conflicts)

- **6b-dependent tests:** `AsteroidWeaponTest.NovaBomb*` (4 tests), `HazardsNeverGenerateNovaSalvage` and `CourierTest.CourierDoesNotGenerateNovaSalvage` depend on Nova Salvage / Nova Bomb (6b, not implemented). Keep them behind the 6b feature flag or skipped until 6b lands; the "no split, no drops, no salvage" rules are hooks the bomb must honour.
- **Hazard contact = existing hit pipeline:** "1 hit" means the existing `enemyCollisionDamage` (30) through `damagePlayer` with invulnerability handling; no new damage type.
- **Event count:** 11 new `GameEventType` values (N+0 … N+10) appended after the existing 15 + Document #1's 20 campaign + 10 named-bonus events → 56 enum values in total; assign explicit numbers in one registry and test them (`EncounterEventTest.ExistingGameEventTypeValuesRemainUnchanged`).
- **Art workload:** 16 SVG assets — P0: `enemy_asteroid_big/small`, `fx_asteroid_heat_big/small`, `enemy_courier`, courier projectile; P1: `enemy_asteroid_fragment`, `fx_asteroid_heat_fragment`, `fx_asteroid_cracks_big`, `enemy_sentinel`, `enemy_sentinel_armor`, sentinel projectile; P2: `fx_sentinel_exposed`, three courier separation pieces. `fx_*` overlays are sparse (low coverage, often off-centre) — `tools/review_sprite.py` thresholds (coverage, symmetry, centre offset) were tuned for full sprites and will need relaxed manifest entries or an `overlay` mode.
- **Persian copy:** the 29 Persian strings reuse the existing `{seconds} ثانیه` pattern (`HUD_RESPAWN`); no new placeholder style is introduced.
- **Delivered §10 (received after the first review pass):** the document's own 13-step implementation order (§10.1) maps onto the slice order in §11.5 — steps 1–5 → 6d-2A, steps 6–7 → 6d-2A/6d-2B (Shatterveil supply + campaign scripts), steps 8–9 → 6d-2B, step 10 → presentation in each slice, step 11 → 6d-2E, step 12 → 6d-2C, step 13 → balance. Its definition of done (§10.2) is the acceptance checklist for the slices; note that two of its bullets depend on open items: "Shatterveil provides its approved guaranteed resource supply" is subject to D5 (8/12 vs 9/13 cores), and the courier/Sentinel tuning targets in §9.3 B–E are playtest goals rather than fixed values.

### 11.5 Suggested slice order for 6d-2

| Slice | Content | Depends on |
|---|---|---|
| 6d-2A | Hazard entity family, dedicated hazard pool (96/48 with split reservation), profiles, scaling, movement/boundary/contact/split, events, sounds | 6d-1B wave director |
| 6d-2B | Courier (Orivyn Relay) + Supply Run (Drift Cache) + wave 9 eligibility + Shatterveil supply schedule + reward ledger | 6d-2A |
| 6d-2C | Sentinel (Keldrax Sentry), rotating armour, burst, fallback, `features.sentinel` flag | 6d-2A |
| 6d-2D | Boss framework and the three bosses (Document #3) | 6d-2A, 6d-1B |
| 6d-2E | SVG art pass for the 16 assets, P0 first (external SVG model, same review pipeline as 6e) | art briefs above |
