# Boss Framework and Three Bosses — Design (Phase 6d-2)

> **Status:** proposed production design, accepted as design only (TD-019) — not implemented.
> **Source:** external text model (ChatGPT), "Document #3", delivered 2026-12-21 in two parts; reviewed against commit `c5d69f6` (design acceptance commit `85e24a8`), `docs/CAMPAIGN_DESIGN.md` (Document #1) and `docs/HAZARDS_ENCOUNTERS_DESIGN.md` (Document #2).
> **Delivery note:** the first paste (§1–§14.2, up to "…must not read as: A coin. A Star Core pickup. A") lost its Markdown markers and its structure was reconstructed mechanically (headings, pipe tables and bullet lists restored; emphasis markers not recoverable). The second paste (§14.2 Avoid list – §17, ending "End of Document #3") arrived as formatted Markdown; its heading levels were demoted one step to match the first part. The document is complete.
> **Contents:** §1–§17 = delivered document (complete); §18 = local review notes, conflicts (E1–E11) and slice order (6d-2D).

---

**Delivered document:** "Phase 6d-2 — Document 3: Boss Framework and Three Bosses" (title line as delivered). The property table below opens the delivered text.

| Document property | Value |
|---|---|
| Status | Proposed design specification — implementation pending |
| Discipline | Game design, combat design, balance, art direction |
| Dependency | Document #1 — Campaign, Chapters and Wave Architecture |
| Integration dependency | Document #2 — Hazard and Enemy Extensions |
| Optional dependency | Phase 6b — Nova Salvage / Nova Bomb |
| Game modes | Campaign, Endless |
| Players | 1–2 local co-op |
| Presentation | Orthographic top-down, stylized 2.5D |
| Languages | English, Persian |
| Data source | assets/data/gameplay.json with identical built-in defaults |

#### Scope

This document specifies an original boss encounter system for Project Cosmic Wings, including three original boss identities, nine authored encounter configurations, combat mechanics, reward guarantees, technical integration and production-ready SVG art briefs.

The designs use familiar arcade shooter mechanics while establishing an independent visual identity, attack vocabulary and encounter progression.

## 1. Boss framework

### 1.1 Design objectives

Boss encounters are the major punctuation points of the campaign.

Each encounter should provide:

- A recognizable enemy identity.
- A clear entrance and moment of confrontation.
- Readable attack telegraphs.
- Multiple opportunities for offensive and defensive play.
- Visible mechanical deterioration.
- Meaningful changes between phases.
- Guaranteed progression rewards.
- A satisfying destruction sequence.
- A distinct musical and visual identity.

The guiding principle is:

A boss should become more interesting as it loses health, not simply more difficult to destroy.

The player should feel that they are dismantling a powerful enemy machine piece by piece.

### 1.2 Boss roster

Exactly three gameplay boss archetypes are required.

| Boss ID | Fiction name | Classification | Primary combat identity |
|---|---|---|---|
| warden | Varkhul, the Iron Warden | Heavy assault gunship | Armour, artillery and positional pressure |
| hive | The Myrath Broodforge | Autonomous carrier fortress | Summoning, crossfire and area control |
| final | Aurexion, the Stellar Heart | Stellar energy construct | Orbital mechanics, plasma and layered destruction |

The nine campaign encounters are configurations of these three archetypes, not nine separate boss types.

#### Encounter registry

| Chapter | Numbered wave | Boss ID | Revision | Base HP | Phases |
|---|---|---|---|---|---|
| 1 | 10 | warden | 1 | 6,400 | 2 |
| 2 | 20 | warden | 2 | 10,800 | 3 |
| 3 | 30 | warden | 3 | 17,200 | 3 |
| 4 | 40 | hive | 1 | 28,000 | 3 |
| 6 | 60 | hive | 2 | 38,000 | 4 |
| 7 | 70 | warden | 4 | 46,000 | 4 |
| 8 | 80 | hive | 3 | 58,000 | 4 |
| 9 | 90 | hive | 4 | 78,000 | 4 |
| 10 | 100 | final | 1 | 138,000 | 7 |

Chapter 5 retains its existing hazard-only finale and null boss reference.

No boss configuration may be assigned to Chapter 5.

### 1.3 Encounter identity

A boss encounter is uniquely identified by:

Boss ID + revision

| Boss reference | Encounter identity |
|---|---|
| warden, revision 1 | First Iron Warden encounter |
| warden, revision 4 | Advanced Iron Warden encounter |
| hive, revision 2 | Second Myrath Broodforge encounter |
| final, revision 1 | Stellar Heart encounter |

The archetype defines:

- Core fiction and appearance.
- Fundamental movement model.
- Supported attack families.
- Collision architecture.
- Audio identity.
- Destruction language.

The revision defines:

- Base HP.
- Active shell layers.
- Available attacks.
- Attack timing.
- Movement parameters.
- Summon composition.
- Phase thresholds.
- Score.
- Rewards.
- Visual equipment configuration.

Revisions may unlock additional machinery and behaviour without replacing the recognizable boss identity.

### 1.4 Encounter lifecycle

#### Boss states

| State ID | Description | Targetable | Attacks |
|---|---|---|---|
| pending | Waiting for encounter initialization | No | No |
| entering | Cinematic arrival | No | No |
| presenting | Name banner and health initialization | No | No |
| active | Normal phase combat | Yes | Yes |
| shell_breaking | Destruction of current armour layer | No | No |
| transitioning | New machinery activates | No | No |
| defeated | Lethal damage committed | No | No |
| destroying | Authored destruction sequence | No | No |
| rewarding | Final pickup collection window | No | No |
| retired | Encounter removed | No | No |

#### Recommended timing

| Sequence | Warden | Hive | Stellar Heart |
|---|---|---|---|
| Entrance | 2.0 s | 2.6 s | 4.0 s |
| Presentation | 1.0 s | 1.2 s | 2.0 s |
| Shell break | 0.55 s | 0.70 s | 0.85 s |
| Phase transition | 0.65 s | 0.80 s | 1.00 s |
| Destruction | 2.8 s | 3.6 s | 7.0 s |
| Final reward window | 4.0 s | 4.0 s | 5.0 s |

Entrance and presentation may visually overlap.

The boss becomes targetable only after its entrance has established a valid combat position.

Boss combat clocks begin when the first active phase starts.

#### Encounter flow

- Resolve the existing wave-start sequence.
- Deliver encounter-specific owner-only relief.
- Reserve boss and projectile capacity.
- Present the incoming-threat warning.
- Spawn the configured boss.
- Complete entrance and presentation.
- Activate the first combat phase.
- Resolve attacks, movement and damage.
- Break armour and activate subsequent phases.
- Commit defeat on lethal core damage.
- Neutralize remaining hostile encounter elements.
- Play the destruction sequence.
- Deliver final guaranteed rewards.
- Resolve bossDefeated through the existing wave director.
- Continue the established campaign lifecycle.

The boss may not independently advance chapter progression.

### 1.5 HP scaling

Boss health uses the fixed scaling rule established in Document #1.

#### Formula

Final boss HP = authored encounter HP × difficulty boss HP multiplier × co-op boss HP multiplier × Endless multiplier.

Round once after applying all applicable multipliers.

#### Difficulty multipliers

| Difficulty | Boss HP |
|---|---|
| drift | 0.80× |
| standard | 1.00× |
| tempest | 1.18× |
| eclipse | 1.36× |

#### Player-count multipliers

| Players | Boss HP |
|---|---|
| 1 | 1.00× |
| 2 | 1.55× |

#### Endless scaling

| Completed cycles | HP multiplier |
|---|---|
| 0 | 1.00× |
| 1 | 1.10× |
| 2 | 1.20× |
| 3 | 1.30× |
| 4 | 1.40× |
| 5 | 1.50× |
| 6+ | 1.60× |

The Endless multiplier increases by 10% per completed cycle, capped at 60%.

#### Explicit exclusions

Boss HP must not inherit:

- Ordinary chapter enemy HP multipliers.
- Ordinary enemy difficulty health scaling.
- Elite modifiers.
- Hazard HP modifiers.
- A second application of wave hpMultiplier.
- Ordinary enemy co-op scaling.

Boss attacks also do not inherit ordinary enemy fireRateMultiplier.

#### Worked example

Chapter 8, Myrath Broodforge revision 3, two players, Tempest, Endless cycle 2.

| Factor | Value |
|---|---|
| Authored HP | 58,000 |
| Tempest multiplier | 1.18 |
| Two-player multiplier | 1.55 |
| Endless multiplier | 1.20 |

Final HP:

58,000 × 1.18 × 1.55 × 1.20 = 127,298.4

Rounded final HP: 127,298.

The Chapter 8 ordinary-enemy multiplier of 1.88 is not applied.

### 1.6 HP reference table

#### Campaign — one player

| Encounter | Drift | Standard | Tempest | Eclipse |
|---|---|---|---|---|
| Warden R1 | 5,120 | 6,400 | 7,552 | 8,704 |
| Warden R2 | 8,640 | 10,800 | 12,744 | 14,688 |
| Warden R3 | 13,760 | 17,200 | 20,296 | 23,392 |
| Hive R1 | 22,400 | 28,000 | 33,040 | 38,080 |
| Hive R2 | 30,400 | 38,000 | 44,840 | 51,680 |
| Warden R4 | 36,800 | 46,000 | 54,280 | 62,560 |
| Hive R3 | 46,400 | 58,000 | 68,440 | 78,880 |
| Hive R4 | 62,400 | 78,000 | 92,040 | 106,080 |
| Final R1 | 110,400 | 138,000 | 162,840 | 187,680 |

#### Campaign — two players

| Encounter | Drift | Standard | Tempest | Eclipse |
|---|---|---|---|---|
| Warden R1 | 7,936 | 9,920 | 11,706 | 13,491 |
| Warden R2 | 13,392 | 16,740 | 19,753 | 22,766 |
| Warden R3 | 21,328 | 26,660 | 31,459 | 36,258 |
| Hive R1 | 34,720 | 43,400 | 51,212 | 59,024 |
| Hive R2 | 47,120 | 58,900 | 69,502 | 80,104 |
| Warden R4 | 57,040 | 71,300 | 84,134 | 96,968 |
| Hive R3 | 71,920 | 89,900 | 106,082 | 122,264 |
| Hive R4 | 96,720 | 120,900 | 142,662 | 164,424 |
| Final R1 | 171,120 | 213,900 | 252,402 | 290,904 |

These are authored starting values for playtesting, not measured final balance.

## 2. Damage, shell layers and weak points

### 2.1 Layered health architecture

Each boss has one authoritative total HP value divided into a sequence of destructible layers.

A phase corresponds to one active combat layer.

The last layer is always the exposed central core.

| Layer type | Meaning |
|---|---|
| outer_armor | Exterior plating or protective shell |
| weapon_assembly | Reinforced attack machinery |
| carrier_shell | Launch-bay armour |
| energy_lattice | Internal powered protection |
| stellar_ring | Rotating stellar containment structure |
| core | Final vulnerable mechanism |

A shell layer is part of the authored total HP, not additional hidden HP.

For example, a 6,400 HP encounter with a 55% first layer contains:

- Outer armour: 3,520 HP.
- Exposed core: 2,880 HP.
- Total: 6,400 HP.

Destroying a shell must never increase total effective HP through an undocumented second health pool.

### 2.2 Layer allocation

Each revision stores phase weights totalling 100%.

At spawn:

- Calculate final encounter HP.
- Allocate HP to all phases using their weights.
- Round intermediate allocations deterministically.
- Assign any remaining rounding difference to the final phase.

The total of all layer HP must exactly equal final encounter HP.

#### Phase transition condition

A phase changes when its current layer is depleted.

At transition:

- Set the current layer HP to zero.
- Commit the shell break once.
- Remove or disable the corresponding armour geometry.
- Stop the current attack schedule.
- Neutralize immediate transition hazards.
- Release any authored phase reward.
- Activate the next layer after the transition interval.

No health regeneration occurs during ordinary phase changes.

### 2.3 Damage overflow

Boss phases should not discard the player's strongest attacks unnecessarily.

Recommended behaviour:

- Carry excess damage into the next layer.
- Limit immediate carry-over to 20% of the next layer's maximum HP.
- Store that carried damage until the next phase becomes active.
- Never skip an entire authored combat phase.
- Resolve at most one shell break per damage-resolution step.

Do not permit further damage during transition invulnerability.

Example:

| Property | Value |
|---|---|
| Remaining shell HP | 120 |
| Incoming damage | 500 |
| Excess damage | 380 |
| Next layer HP | 1,500 |
| Maximum carry-over | 300 |
| Next phase starting HP | 1,200 |

This preserves both powerful weapon feedback and encounter structure.

The overflow cap is an authored combat rule and must be included in balance testing.

### 2.4 Weak points

Weak points are damage-routing regions on the active layer.

They do not create mandatory independent objectives unless explicitly specified by an encounter.

#### Damage multipliers

| Hit region | Damage multiplier |
|---|---|
| Normal active armour | 1.00× |
| Reinforced armour | 0.65× |
| Exposed weak point | 1.35× |
| Major exposed mechanism | 1.50× |
| Final central core | 1.25× |
| Inactive or destroyed plate | No collision |

The core multiplier rewards accurate fire during the final combat phase.

Every active phase must provide at least one straightforward, full-damage target region reachable by normal upward-firing weapons.

#### Weak-point readability

A weak point is communicated through:

- A recessed opening.
- Exposed internal machinery.
- A bright geometric energy channel.
- A distinct hit flash.
- A clearly different impact sound.
- Do not require colour recognition alone.

#### Optional local breakables

Certain weapon assemblies may have local durability.

These values are damage-routing thresholds within their current layer, not extra boss HP.

Destroying a local weapon assembly:

- Removes its visible geometry.
- Disables its associated attack.
- Provides a temporary tactical advantage.
- Does not independently trigger a phase change unless the layer itself reaches zero.

### 2.5 Collision architecture

Recommendation: use compound authored collision geometry.

Large bosses should not use one oversized circular collision shape.

Each boss comprises multiple independently enabled hit regions.

| Region type | Supported shape | Purpose |
|---|---|---|
| Main hull | Circle or capsule | Reliable primary target |
| Armour plate | Circle or convex polygon | Exterior protection |
| Weapon pod | Circle | Local breakable component |
| Weak point | Circle | Increased damage |
| Energy ring | Segmented capsules | Rotating protection |
| Central core | Circle | Final damage target |
| Beam | Capsule or oriented rectangle | Telegraphable sustained attack |

The collision model must align with gameplay-visible geometry.

Transparent gaps between large mechanical components should not behave as solid hull unless deliberately represented by an energy barrier.

#### Player contact

- Boss contact inflicts one normal player hit.
- Existing shields and invulnerability rules apply.
- Boss bodies are not consumed on collision.
- Boss contact never instantly removes multiple shared lives.
- Continuous overlap respects existing damage cooldowns.
- Boss movement must not trap a player against a boundary without an escape opportunity.

### 2.6 Weapon interaction

All five existing weapons must remain viable.

| Weapon | Boss interaction | Tactical identity |
|---|---|---|
| Pulse Repeater | Reliable direct damage | Consistent weak-point targeting |
| Nova Scatter | Multiple pellets can strike broad hull geometry | Strong close-range damage |
| Prism Lance | Penetrates permitted regions | Accurate internal component pressure |
| Cinder Mortar | Direct and splash damage affect active geometry | Effective against grouped machinery |
| Arc Coil | Chains across valid components and summoned enemies | Excellent add management |

#### Boss-specific damage caps

To prevent compound geometry from unintentionally multiplying damage:

| Damage source | Limit |
|---|---|
| Single non-piercing projectile | One boss region |
| Piercing projectile | Maximum two distinct boss regions |
| Second penetrating region | 45% secondary damage |
| Single splash explosion | One full boss damage calculation |
| Additional splash region | Up to 25% supplementary damage |
| Single chain sequence | Maximum two boss regions |
| Secondary boss chain hit | 50% damage |
| Multiple separate pellets | Existing pellet rules |
| Sustained weapon tick | Existing tick interval and boss hit ledger |

A projectile must not damage every overlapping collision region at full value.

#### Nova Bomb

When Phase 6b is enabled:

- Use existing Nova Bomb enemy-shot clearing.
- Apply existing heavy radial damage to the active boss layer.
- Respect boss transition invulnerability.
- Respect the phase overflow limit.
- Do not automatically eliminate an entire boss.
- Damage summoned ordinary enemies according to their normal rules.
- Remove destructible boss projectiles within normal bomb-clearing rules.
- Do not cancel an already active sustained beam; its original telegraph and duration remain authoritative.

Launching a bomb during a boss encounter does not change the already resolved Wave 9 selection.

### 2.7 Phase-change safety

A shell break is an important readability and reward moment.

During shell breaking:

- Stop new boss projectile generation.
- Cancel attacks still in telegraph state.
- End active beams safely.
- Clear boss-owned ordinary projectiles.
- Suspend damaging boss-body contact.
- Prevent further boss damage.
- Allow existing player movement.
- Allow normal weapon cooling.
- Release the phase reward, if configured.

Remaining summoned enemies should briefly cease attacks during the transition, then resume or withdraw according to the new phase definition.

The player should not be killed by an unavoidable projectile hidden behind a shell destruction effect.

## 3. Attack and movement framework

### 3.1 Attack vocabulary

Boss attacks use reusable primitives with encounter-specific parameters.

| Attack ID | Description |
|---|---|
| spread_fan | Configurable downward projectile spread |
| twin_fan | Simultaneous spread from two weapon mounts |
| aimed_volley | Burst aimed at a captured player position |
| alternating_volley | Alternating left/right cannon fire |
| radial_ring | Omnidirectional projectile ring |
| rotating_ring | Successive rings with angular offset |
| crossfire | Projectiles fired diagonally across the field |
| sweep_beam | Telegraph followed by a moving energy beam |
| parallel_beams | Two fixed or slowly moving energy columns |
| dash_strike | Telegraphable body movement through a designated lane |
| summon_group | Launch a limited group of ordinary enemies |
| mine_release | Deploy delayed, destructible energy mines |
| orbital_lances | Fire from independently orbiting emitters |
| stellar_pulse | Expanding segmented stellar projectile wave |
| plasma_cascade | Sequential downward plasma strikes |
| solar_convergence | Converging projectile lines with an open escape route |

Each attack must have a defined start, telegraph, active interval and cooldown.

No boss attack may rely on a hidden random trigger without scheduling limits.

### 3.2 Projectile conventions

Movement and projectile speeds use the same 720 × 1280 logical reference playfield as Document #2.

#### Projectile families

| ID | Radius | Typical speed | Damage | Visual identity |
|---|---|---|---|---|
| boss_bolt | 6 | 210–290 | 1 hit | Solid directional bolt |
| boss_heavy | 9 | 155–220 | 1 hit | Large metal-energy round |
| boss_orb | 7 | 145–230 | 1 hit | Bright spherical energy |
| boss_spike | 5 | 250–330 | 1 hit | Thin elongated plasma |
| boss_mine | 14 | 35–65 | 1 hit | Segmented warning device |
| stellar_orb | 8 | 145–225 | 1 hit | Hot stellar sphere |
| stellar_shard | 6 | 210–300 | 1 hit | Fast incandescent shard |

The increased challenge of later encounters comes from patterns and timing, not from projectiles inflicting multiple simultaneous lives of damage.

#### Aim behaviour

Aimed attacks:

- Choose a valid active player.
- Capture their position.
- Display the telegraph.
- Fire toward the captured point.
- Do not home after firing unless explicitly authored as a separate supported mechanic.
- No homing projectile is required for initial release.

Co-op target selection alternates between eligible players whenever practical.

### 3.3 Attack scheduling

Each phase defines an ordered attack schedule.

Individual attacks have independent cooldowns, initial delays and concurrency groups.

#### Concurrency groups

| Group | Examples | Maximum concurrent |
|---|---|---|
| primary | Spread, aimed volley, radial ring | 1 |
| secondary | Side cannon, alternating fire | 1 |
| major | Beam, dash, stellar pulse | 1 |
| support | Summons, mines | 1 |

Major attacks reserve a safety interval and may suppress conflicting ordinary attacks.

#### General scheduling rules

- No two major attacks may overlap.
- No new beam begins during a dash.
- No dash begins while a beam is active.
- Avoid introducing a new radial ring during a mandatory narrow beam dodge.
- Delay unavailable patterns rather than compressing several into the same frame.
- Use deterministic schedule selection from the encounter seed.
- Do not create repeated identical major attacks unless a revision explicitly requires it.

#### Attack cooldown interpretation

- All cooldowns in encounter tables are start-to-start intervals.

An individual cooldown is a minimum interval, not a guarantee of exact firing regardless of other active attacks.

### 3.4 Difficulty-specific attack timing

Boss attack timings are independent from ordinary alien attack timing.

| Difficulty | Cooldown multiplier | Projectile speed | Telegraph multiplier |
|---|---|---|---|
| Drift | 1.20× | 0.85× | 1.20× |
| Standard | 1.00× | 1.00× | 1.00× |
| Tempest | 0.94× | 1.08× | 0.95× |
| Eclipse | 0.88× | 1.15× | 0.90× |

Apply these values only to attacks that permit difficulty scaling.

Respect minimum telegraph durations after scaling.

Co-op does not automatically increase projectile speed or pattern density. Its primary scaling mechanism is HP.

#### Minimum telegraphs

| Attack | Minimum warning |
|---|---|
| Ordinary cannon discharge | 0.20 s |
| Aimed volley | 0.35 s |
| Radial ring | 0.40 s |
| Mine detonation | 0.75 s |
| Sweeping beam | 0.95 s |
| Parallel beams | 1.00 s |
| Dash | 1.00 s |
| Stellar convergence | 1.20 s |

### 3.5 Movement patterns

| Movement ID | Description |
|---|---|
| anchor | Holds a defined central position |
| horizontal_patrol | Smooth lateral movement between two points |
| shallow_arc | Lateral movement with small vertical variation |
| figure_loop | Controlled upper-playfield looping movement |
| reposition | Moves toward a predetermined attack anchor |
| lane_dash | Telegraphable rapid movement along a safe authored lane |
| central_hover | Small smooth vertical oscillation around centre |
| orbital_rotation | Independent rotating components around a stationary body |
| stellar_drift | Slow movement of the stellar core within a constrained region |

#### Position constraints

| Boss | Normal vertical centre | Maximum ordinary descent |
|---|---|---|
| Warden | 20–32% height | 42% |
| Hive | 18–30% height | 38% |
| Stellar Heart | 22–30% height | 36% |

Authored dash attacks may temporarily exceed these limits.

A dash must never become an untelegraphed body collision.

### 3.6 Beam mechanics

Beams are dedicated sustained attack volumes rather than hundreds of individual enemy projectiles.

A beam comprises four stages:

| Stage | Behaviour |
|---|---|
| charging | Weapon mount glows |
| warning | Thin path indicator shows the intended trajectory |
| active | Thick damaging beam |
| fading | Damage disabled; visual energy dissipates |

#### Recommended beam parameters

| Parameter | Standard value |
|---|---|
| Warning width | 5 units |
| Active beam width | 28–36 units |
| Telegraph | 1.10–1.40 s |
| Active interval | 1.20–2.00 s |
| Fade | 0.25 s |
| Simultaneous active beam volumes | Maximum 2 |

Beams use the existing player hit-protection pipeline.

A sustained beam cannot repeatedly consume multiple lives during one uninterrupted contact interval without normal protection expiry.

### 3.7 Enrage

Enrage is a soft escalation system intended to prevent excessively passive encounters.

It is not an instant death timer.

| Encounter | Enrage begins |
|---|---|
| Warden R1 | 90 s |
| Warden R2 | 100 s |
| Warden R3 | 110 s |
| Hive R1 | 105 s |
| Hive R2 | 110 s |
| Warden R4 | 115 s |
| Hive R3 | 115 s |
| Hive R4 | 120 s |
| Stellar Heart | 225 s |

Use active combat time, excluding entrance, transitions and destruction.

#### Enrage effects

| Parameter | Modifier |
|---|---|
| Ordinary boss attack cooldown | 0.90× |
| Boss movement speed | 1.08× |
| Projectile speed | 1.05× |
| Incoming damage received by boss | 1.10× |

Enrage:

- Activates once.
- Does not stack repeatedly.
- Does not regenerate armour.
- Does not create additional phases.
- Does not remove minimum telegraphs.
- Does not increase contact damage.
- Does not override projectile budgets.

The slight increase in damage received encourages an aggressive finish.

## 4. Boss rewards and scoring

### 4.1 Reward philosophy

Boss encounters must provide reliable opportunities to maintain player firepower.

Players should not enter a major confrontation weakened simply because preceding random drops were unfavourable.

Rewards are divided into:

- Encounter-specific relief at boss-wave entry.
- Shell-break rewards during combat.
- Guaranteed final destruction rewards.
- Existing campaign and chapter rewards.
- These categories must not accidentally duplicate one another.

### 4.2 Encounter-specific owner-only relief

Every boss encounter grants exactly six owner-only Star Cores per participating player at numbered boss-wave entry.

This is an explicit encounter guarantee replacing ordinary relief under Document #1, §4.5.

| Mode | Guaranteed owner-only relief |
|---|---|
| Solo | 6 Star Cores |
| Two-player co-op | 12 Star Cores total |
| Drift | Enabled |
| Standard | Enabled |
| Tempest | Enabled |
| Eclipse | Enabled as explicit encounter reward |

The guarantee applies independently of the normal chapter power-target check.

Eclipse disables ordinary relief, not this explicitly authored encounter guarantee.

#### Delivery

- Deliver before active boss combat.
- Assign six cores to each participating player.
- Position deliveries within the owner's safe collection lane.
- Use existing owner-only pickup rules.
- Recommended interval: 0.35 seconds.
- Deliver both players' sequences concurrently in co-op.
- Do not allow one player to collect the other player's allocated cores.
- Preserve existing maximum-power behaviour.
- The relief sequence may overlap the boss entrance.

If a participating player is temporarily unavailable during the delivery interval, hold their remaining allocation until their next valid spawn opportunity in that encounter.

#### Non-stacking rule

| Reward category | Boss wave |
|---|---|
| Ordinary six-core relief | Suppressed |
| Encounter-specific six-core relief | Enabled |
| Additional automatic target-based relief | Suppressed |
| Explicit phase rewards | Enabled |
| Final guaranteed reward | Enabled |

### 4.3 Shell-break rewards

Every non-final armour-layer destruction releases one shared Star Core.

| Encounter | Shell breaks | Shared phase Star Cores |
|---|---|---|
| Warden R1 | 1 | 1 |
| Warden R2 | 2 | 2 |
| Warden R3 | 2 | 2 |
| Hive R1 | 2 | 2 |
| Hive R2 | 3 | 3 |
| Warden R4 | 3 | 3 |
| Hive R3 | 3 | 3 |
| Hive R4 | 3 | 3 |
| Stellar Heart | 6 | 6 |

These rewards:

- Are explicitly authored.
- Do not consume random drop budgets.
- Do not count against ordinary random Star Core limits.
- Remain shared in co-op.
- Are delivered during the safe transition window.
- Cannot be generated twice by the same shell break.

The pickup should emerge from exposed machinery and drift toward a reachable collection region.

### 4.4 Final destruction rewards

Every successfully defeated boss releases:

- One guaranteed shared Weapon Beacon.
- Two guaranteed shared Star Cores.

| Reward | Count | Delivery |
|---|---|---|
| Weapon Beacon | 1 | Centre of safe reward lane |
| Star Core | 1 | Left of Beacon |
| Star Core | 1 | Right of Beacon |

Recommended delivery spacing: 0.45 seconds.

Final rewards are independent of:

- Random pickup chance.
- Random drop budget.
- Existing ordinary relief.
- Shell-break rewards.
- Existing chapter-clear reward definitions.

During the final encounter, preserve pickup collection and existing maximum-power handling before the campaign ending sequence.

### 4.5 Random drops and Nova Salvage

| Entity | Random pickups | Nova Salvage |
|---|---|---|
| Boss body | No | No |
| Boss shell plate | No | No |
| Local weapon assembly | No | No |
| Destructible energy mine | No | No |
| Summoned ordinary enemy | Disabled by default | Limited |
| Cosmetic destruction debris | No | No |

When Phase 6b is enabled, summoned ordinary enemies may generate their existing salvage value, subject to a shared encounter limit of 25 salvage units generated by boss summons.

This prevents indefinite summon farming.

The existing shared 25-unit Nova Bomb counter remains unchanged.

### 4.6 Boss score

#### Authored defeat score

| Encounter | Total defeat score |
|---|---|
| Warden R1 | 5,000 |
| Warden R2 | 8,000 |
| Warden R3 | 12,000 |
| Hive R1 | 18,000 |
| Hive R2 | 24,000 |
| Warden R4 | 30,000 |
| Hive R3 | 38,000 |
| Hive R4 | 52,000 |
| Stellar Heart | 100,000 |

#### Score distribution

- Allocate 30% of authored boss score across non-final shell breaks.
- Allocate the remaining 70% to final defeat.
- Distribute the shell-break allocation evenly.
- Assign rounding differences to the final defeat award.
- Example: Warden R2.

| Event | Score |
|---|---|
| First shell break | 1,200 |
| Second shell break | 1,200 |
| Final defeat | 5,600 |
| Total | 8,000 |

Summoned ordinary enemies retain their normal destruction score.

Limit summon score credit to the first 24 summoned enemies per encounter. Later replacements may still provide tactical targets but cannot create unlimited score farming.

Boss score is a direct combat score, not a newly named campaign bonus.

Do not replace or duplicate the existing named bonus system defined in Document #1.

## 5. Boss 01 — Varkhul, the Iron Warden

### 5.1 Fiction and combat identity

| Property | Specification |
|---|---|
| Boss ID | warden |
| Fiction name | Varkhul, the Iron Warden |
| Classification | Heavy orbital assault gunship |
| Primary material | Reinforced gunmetal armour |
| Signature colour | Molten copper-orange |
| Secondary colour | Cold blue reactor energy |
| Combat identity | Heavy frontal weapons and mechanical dismantling |
| Movement identity | Controlled lateral patrol and telegraphed repositioning |

Varkhul is an immense armoured enforcement craft responsible for protecting occupied orbital corridors.

Its command machinery survives earlier encounters through replaceable external hull systems and reconstructed combat configurations.

Each revision should visibly communicate that the same military design has returned with stronger equipment.

The Warden is the campaign's teaching boss family.

Its first appearance introduces:

- Boss health segmentation.
- Armour destruction.
- Aimed defensive fire.
- Transition rewards.
- Exposed-core damage.

Later revisions introduce:

- Independent weapon pods.
- Sweeping energy artillery.
- Armoured attack configurations.
- Telegraphable dash movement.
- Combined attack sequences.

### 5.2 Revision summary

| Revision | Chapter | Base HP | Phases | Visual width | Target encounter duration |
|---|---|---|---|---|---|
| R1 | 1 | 6,400 | 2 | 230 units | 60–75 s |
| R2 | 2 | 10,800 | 3 | 250 units | 70–85 s |
| R3 | 3 | 17,200 | 3 | 275 units | 80–100 s |
| R4 | 7 | 46,000 | 4 | 310 units | 95–120 s |

The duration targets assume Standard difficulty, expected chapter weapon progression and competent solo play.

### 5.3 Warden attack catalogue

| Attack reference | Configuration | Telegraph |
|---|---|---|
| W1 — Copper Fan | 5 bolts, 60° spread, speed 220 | 0.30 s |
| W2 — Lock Volley | 3 aimed shots, 0.18 s spacing, speed 250 | 0.45 s |
| W3 — Twin Battery | Two 4-shot fans, 42° each, speed 215 | 0.40 s |
| W4 — Hammer Rounds | 3 heavy rounds, 36° spread, speed 180 | 0.50 s |
| W5 — Cross Rails | 2 alternating diagonal volleys, 4 shots each | 0.45 s |
| W6 — Furnace Sweep | 32-unit beam, 1.60 s active sweep | 1.20 s |
| W7 — Breach Dash | Telegraph lane, rapid downward-diagonal displacement | 1.20 s |
| W8 — Overdrive Fan | 9 bolts, 94° spread, speed 270 | 0.40 s |
| W9 — Reactor Burst | 14-shot radial ring, speed 175 | 0.55 s |
| W10 — Twin Furnace | Two sequential sweeping beams | 1.35 s |

All attacks use the shared projectile and major-attack constraints.

### 5.4 Warden revision 1

#### Chapter 1 — First confrontation

| Phase | Layer | HP range | Layer HP | Movement |
|---|---|---|---|---|
| 1 | Front armour | 100–45% | 3,520 | Horizontal patrol |
| 2 | Exposed reactor | 45–0% | 2,880 | Shallow arc |

#### Phase 1 — Armoured Approach

The Warden enters with its front plate closed.

| Attack | Cooldown | Initial delay |
|---|---|---|
| W1 — Copper Fan | 3.2 s | 1.2 s |
| W2 — Lock Volley | 5.8 s | 3.8 s |

Movement:

- Patrol between 27% and 73% playfield width.
- Centre height: 24%.
- Horizontal speed: 65 units/s.
- Smooth direction reversals.

Weak point:

- Central lower armour seam.
- Damage multiplier: 1.35×.
- Visible from encounter start.

#### Shell break

At 45% remaining total HP:

- Central armour divides.
- Two smaller side plates detach cosmetically.
- Release one shared Star Core.
- Reveal the blue central reactor.
- Activate Phase 2 after the standard transition.

#### Phase 2 — Reactor Exposure

| Attack | Cooldown | Initial delay |
|---|---|---|
| W1 — Copper Fan | 2.8 s | 0.9 s |
| W2 — Lock Volley | 4.8 s | 2.6 s |
| W4 — Hammer Rounds | 7.5 s | 5.0 s |

Movement speed increases to 78 units/s.

The exposed central core receives the standard 1.25× core multiplier.

No beam or dash attack appears in this introductory encounter.

### 5.5 Warden revision 2

#### Chapter 2 — Twin battery configuration

| Phase | Layer | HP range | Layer HP |
|---|---|---|---|
| 1 | Reinforced front plate | 100–65% | 3,780 |
| 2 | Twin cannon assembly | 65–30% | 3,780 |
| 3 | Exposed reactor | 30–0% | 3,240 |

#### Phase 1 — Reinforced Hull

| Attack | Cooldown |
|---|---|
| W1 — Copper Fan | 2.9 s |
| W2 — Lock Volley | 5.0 s |
| W4 — Hammer Rounds | 7.2 s |

Movement: horizontal patrol at 76 units/s.

#### Phase 2 — Twin Cannons

The outer plate falls away, exposing two independent cannon assemblies.

| Attack | Cooldown |
|---|---|
| W3 — Twin Battery | 3.4 s |
| W5 — Cross Rails | 5.6 s |
| W2 — Lock Volley | 6.2 s |

Each cannon has local routing durability equal to 22% of the phase layer HP.

Destroying a cannon:

- Removes its associated firing origin.
- Reduces the corresponding twin attack.
- Leaves other functional weapons active.
- Does not add to total encounter HP.
- Both cannons display a 1.35× weak-point region.

#### Phase 3 — Unstable Reactor

| Attack | Cooldown |
|---|---|
| W1 — Copper Fan | 2.5 s |
| W4 — Hammer Rounds | 5.8 s |
| W9 — Reactor Burst | 8.0 s |

The radial ring introduces omnidirectional fire with deliberately wide projectile gaps.

Movement: shallow arc at 92 units/s.

### 5.6 Warden revision 3

#### Chapter 3 — Furnace artillery configuration

| Phase | Layer | HP range | Layer HP |
|---|---|---|---|
| 1 | Furnace shielding | 100–60% | 6,880 |
| 2 | Artillery assembly | 60–25% | 6,020 |
| 3 | Overheated reactor | 25–0% | 4,300 |

#### Phase 1 — Heavy Suppression

| Attack | Cooldown |
|---|---|
| W3 — Twin Battery | 3.2 s |
| W4 — Hammer Rounds | 5.2 s |
| W5 — Cross Rails | 6.0 s |

Movement: shallow arc at 88 units/s.

#### Phase 2 — Furnace Sweep

The Warden deploys a large central energy cannon.

| Attack | Cooldown |
|---|---|
| W6 — Furnace Sweep | 10.0 s |
| W2 — Lock Volley | 4.8 s |
| W3 — Twin Battery | 4.2 s |

Beam behaviour:

- Move toward a stable firing anchor.
- Charge the central furnace.
- Display the predicted beam direction.
- Sweep through approximately 55°.
- Stop firing secondary weapons during the active sweep.

The energy cannon's exposed cooling assembly is a 1.50× weak point after each beam.

Exposure duration: 1.80 seconds.

#### Phase 3 — Thermal Failure

| Attack | Cooldown |
|---|---|
| W8 — Overdrive Fan | 3.0 s |
| W9 — Reactor Burst | 6.8 s |
| W2 — Lock Volley | 4.6 s |

Movement speed increases to 110 units/s.

Beam machinery is visibly destroyed and cannot fire again.

The player sees the mechanical consequences of the preceding shell break.

### 5.7 Warden revision 4

#### Chapter 7 — Siege configuration

This is the definitive Warden encounter.

| Phase | Layer | HP range | Layer HP |
|---|---|---|---|
| 1 | Siege mantle | 100–75% | 11,500 |
| 2 | Double artillery frame | 75–50% | 11,500 |
| 3 | Assault propulsion system | 50–25% | 11,500 |
| 4 | Siege reactor | 25–0% | 11,500 |

#### Phase 1 — Siege Mantle

| Attack | Cooldown |
|---|---|
| W3 — Twin Battery | 2.8 s |
| W5 — Cross Rails | 5.2 s |
| W4 — Hammer Rounds | 6.5 s |

Two reinforced shoulder plates reduce incoming damage to 65%.

The central front seam remains fully accessible.

#### Phase 2 — Double Furnace

| Attack | Cooldown |
|---|---|
| W10 — Twin Furnace | 12.0 s |
| W3 — Twin Battery | 3.6 s |
| W2 — Lock Volley | 5.2 s |

The two beams activate sequentially with a 0.60-second disengagement interval.

They never sweep simultaneously through the last available safe lane.

Each artillery mount has a visible exposed cooling region.

#### Phase 3 — Breach Protocol

| Attack | Cooldown |
|---|---|
| W7 — Breach Dash | 10.5 s |
| W8 — Overdrive Fan | 3.2 s |
| W2 — Lock Volley | 5.4 s |

Dash behaviour:

- Reposition near an upper lateral anchor.
- Display the intended diagonal lane.
- Hold warning for 1.20 seconds.
- Dash across the upper-middle playfield.
- Reach no lower than 66% playfield height.
- Recover for 1.30 seconds.
- Return to patrol.

The dash may not aim directly at the current player position after its warning has been committed.

During recovery, rear propulsion nodes receive 1.50× damage.

#### Phase 4 — Iron Collapse

| Attack | Cooldown |
|---|---|
| W8 — Overdrive Fan | 2.6 s |
| W9 — Reactor Burst | 5.8 s |
| W5 — Cross Rails | 4.8 s |

Movement: aggressive shallow arc at 128 units/s.

The damaged gunship sheds isolated armour fragments as cosmetic debris.

No further dash or sustained beam attacks occur.

#### Defeat identity

The Warden's reactor contracts sharply before bursting outward through the already destroyed central armour.

The final silhouette separates into the left and right engine structures, emphasizing that the player has dismantled the machine.

## 6. Boss 02 — The Myrath Broodforge

### 6.1 Fiction and combat identity

| Property | Specification |
|---|---|
| Boss ID | hive |
| Fiction name | The Myrath Broodforge |
| Classification | Autonomous mobile carrier fortress |
| Primary material | Violet-black biomechanical alloy |
| Signature colour | Violet-purple |
| Secondary colour | Bioluminescent green |
| Combat identity | Summoning, projectile networks and territorial control |
| Movement identity | Slow lateral displacement and rotating launch machinery |

The Myrath Broodforge is an enormous autonomous manufacturing carrier capable of deploying smaller combat craft directly into occupied orbital lanes.

Its structure resembles a mechanically grown fortress rather than a conventional piloted vessel.

Where the Warden challenges precision against a heavily armed individual target, the Broodforge forces players to divide attention between the carrier and its surrounding battlefield.

### 6.2 Revision summary

| Revision | Chapter | Base HP | Phases | Visual width | Maximum active adds | Target duration |
|---|---|---|---|---|---|---|
| R1 | 4 | 28,000 | 3 | 285 | 6 | 80–100 s |
| R2 | 6 | 38,000 | 4 | 305 | 8 | 85–110 s |
| R3 | 8 | 58,000 | 4 | 330 | 10 | 90–115 s |
| R4 | 9 | 78,000 | 4 | 355 | 12 | 100–120 s |

### 6.3 Broodforge attack catalogue

| Attack reference | Configuration | Telegraph |
|---|---|---|
| H1 — Seed Volley | 4 aimed green orbs, 0.17 s spacing | 0.45 s |
| H2 — Violet Petals | 12-shot radial ring, speed 160 | 0.50 s |
| H3 — Bay Crossfire | Two opposing 5-shot diagonal spreads | 0.45 s |
| H4 — Spindle Rotation | Two successive 14-shot rings, 12° offset | 0.60 s |
| H5 — Launch Sequence | Summon an authored group of ordinary enemies | 0.90 s |
| H6 — Incubator Mines | Release 3 destructible delayed mines | 0.85 s |
| H7 — Lattice Sweep | 30-unit diagonal energy beam, 1.70 s active | 1.20 s |
| H8 — Split Bloom | Two 7-shot fans from lateral structures | 0.45 s |
| H9 — Constriction | Two parallel energy columns with a moving open lane | 1.30 s |
| H10 — Core Discharge | 18-shot radial ring, speed 190 | 0.60 s |

### 6.4 Summon mechanics

Summoned craft use the existing approved ordinary enemy definitions.

Supported launch types:

- Drone.
- Weaver.
- Lancer.

Optional Sentinel support is not required for these boss configurations.

#### Launch sequence

- A launch bay opens.
- Green internal machinery becomes visible.
- A short release warning appears.
- The new enemy separates from the carrier.
- It travels to an authored activation location.
- It becomes independently targetable.
- It begins ordinary combat after entering its valid combat zone.
- Recommended delay between launched craft: 0.28 seconds.

A newly launched craft must not immediately fire from inside carrier geometry.

#### Summon restrictions

- No summoned elites.
- No random pickup farming.
- No immediate projectile wall from newly deployed groups.
- No replacement launch if the active add limit has been reached.
- No summons during a boss transition.
- No summons after boss defeat.
- No unbounded queue of deferred launch groups.

If the active add cap prevents a complete group, spawn only the available permitted count.

#### Add retirement

On phase transition, retain only the number of adds explicitly supported by the new phase.

Withdraw excess units without destruction credit.

On boss defeat, all remaining summoned units immediately stop attacks and withdraw or dissolve cosmetically.

### 6.5 Mine mechanics

Incubator mines are dedicated destructible attack entities, not ordinary enemies.

| Parameter | Value |
|---|---|
| HP | 35 |
| Radius | 14 |
| Drift speed | 45 units/s |
| Arming delay | 1.20 s |
| Detonation delay after arming | 3.5 s |
| Final warning | 0.85 s |
| Detonation projectiles | 6 |
| Projectile speed | 175 units/s |
| Maximum active mines | 6 |
| Score | 25 |
| Random pickup | None |

Destroying an untriggered mine prevents its detonation.

The mine itself inflicts one normal contact hit after arming.

Collections of mines must respect the projectile budget for their eventual detonation.

### 6.6 Hive revision 1

#### Chapter 4 — Initial carrier encounter

| Phase | Layer | HP range | Layer HP |
|---|---|---|---|
| 1 | Outer carrier shell | 100–60% | 11,200 |
| 2 | Launch assembly | 60–25% | 9,800 |
| 3 | Manufacturing core | 25–0% | 7,000 |

#### Phase 1 — Deployment

| Attack | Cooldown |
|---|---|
| H1 — Seed Volley | 4.2 s |
| H3 — Bay Crossfire | 6.0 s |
| H5 — Launch Sequence | 11.0 s |

Summon group: 3 Drones.

Maximum active adds: 6.

Movement: slow horizontal patrol at 42 units/s.

#### Phase 2 — Open Launch Bays

| Attack | Cooldown |
|---|---|
| H2 — Violet Petals | 6.6 s |
| H1 — Seed Volley | 4.0 s |
| H5 — Launch Sequence | 12.0 s |

Summon group: 2 Drones + 1 Weaver.

Weak points:

- Left and right launch openings.
- Active during launch and for 2.00 seconds afterward.
- Damage multiplier: 1.50×.

The first launch bay destroyed redirects future launch groups through the other bay.

Destroying both launch mechanisms disables additional summoning for that phase.

#### Phase 3 — Brood Core

| Attack | Cooldown |
|---|---|
| H2 — Violet Petals | 5.2 s |
| H3 — Bay Crossfire | 5.5 s |
| H1 — Seed Volley | 3.8 s |

No new summons.

The central green manufacturing core becomes fully exposed.

Any remaining ordinary enemies continue normal attacks within the phase add limit of four.

### 6.7 Hive revision 2

#### Chapter 6 — Expanded incubator configuration

| Phase | Layer | HP range | Layer HP |
|---|---|---|---|
| 1 | External shell | 100–70% | 11,400 |
| 2 | Hatchery ring | 70–45% | 9,500 |
| 3 | Incubator machinery | 45–20% | 9,500 |
| 4 | Manufacturing core | 20–0% | 7,600 |

#### Phase 1 — Carrier Advance

| Attack | Cooldown |
|---|---|
| H3 — Bay Crossfire | 5.0 s |
| H1 — Seed Volley | 3.8 s |
| H5 — Launch Sequence | 10.5 s |

Summon group: 3 Drones + 1 Weaver.

Maximum active adds: 8.

#### Phase 2 — Rotating Hatchery

| Attack | Cooldown |
|---|---|
| H4 — Spindle Rotation | 8.0 s |
| H1 — Seed Volley | 4.2 s |
| H5 — Launch Sequence | 12.0 s |

Summon group: 2 Drones + 2 Weavers.

Two opposing launch-bay cooling nodes rotate slowly around the central mechanism.

Each exposed node receives 1.35× damage.

#### Phase 3 — Incubator Release

| Attack | Cooldown |
|---|---|
| H6 — Incubator Mines | 9.0 s |
| H3 — Bay Crossfire | 5.2 s |
| H8 — Split Bloom | 6.0 s |

No new ordinary enemy summons.

Maximum active mines: 3.

The central mine-release hatch becomes a major weak point for 1.80 seconds after deployment.

#### Phase 4 — Core Distress

| Attack | Cooldown |
|---|---|
| H4 — Spindle Rotation | 7.2 s |
| H1 — Seed Volley | 3.5 s |
| H8 — Split Bloom | 5.0 s |

Core movement: small lateral oscillation at 65 units/s.

The exterior carrier ring has been mechanically dismantled.

### 6.8 Hive revision 3

#### Chapter 8 — Fortress configuration

| Phase | Layer | HP range | Layer HP |
|---|---|---|---|
| 1 | Fortress shell | 100–75% | 14,500 |
| 2 | Launch lattice | 75–50% | 14,500 |
| 3 | Energy spindle | 50–25% | 14,500 |
| 4 | Fortress core | 25–0% | 14,500 |

#### Phase 1 — Fortress Deployment

| Attack | Cooldown |
|---|---|
| H3 — Bay Crossfire | 4.6 s |
| H2 — Violet Petals | 6.0 s |
| H5 — Launch Sequence | 10.0 s |

Summon group: 3 Drones + 2 Weavers.

Maximum active adds: 10.

#### Phase 2 — Heavy Launch Lattice

| Attack | Cooldown |
|---|---|
| H8 — Split Bloom | 4.8 s |
| H1 — Seed Volley | 3.8 s |
| H5 — Launch Sequence | 13.0 s |

Summon group: 2 Weavers + 1 Lancer.

The Lancer launches last.

It must complete its entry movement before becoming eligible to fire.

The heavy launch cradle is a 1.50× damage region during release.

#### Phase 3 — Lattice Sweep

| Attack | Cooldown |
|---|---|
| H7 — Lattice Sweep | 10.5 s |
| H6 — Incubator Mines | 11.0 s |
| H2 — Violet Petals | 6.2 s |

Limits:

- Maximum 4 active mines.
- Maximum 4 remaining adds.
- No new launch groups.
- No mine may detonate during a mandatory narrow beam dodge.

The beam's emission assembly opens for 2.00 seconds after each sweep.

#### Phase 4 — Fractured Fortress

| Attack | Cooldown |
|---|---|
| H10 — Core Discharge | 6.8 s |
| H8 — Split Bloom | 4.5 s |
| H1 — Seed Volley | 3.4 s |

Movement becomes a wider shallow arc.

Core illumination becomes unstable, with intermittent geometric energy fractures.

No summoning or beams remain.

### 6.9 Hive revision 4

#### Chapter 9 — Sovereign carrier configuration

| Phase | Layer | HP range | Layer HP |
|---|---|---|---|
| 1 | Sovereign mantle | 100–70% | 23,400 |
| 2 | Command hatcheries | 70–45% | 19,500 |
| 3 | Reinforced energy lattice | 45–20% | 19,500 |
| 4 | Command core | 20–0% | 15,600 |

#### Phase 1 — Mass Deployment

| Attack | Cooldown |
|---|---|
| H3 — Bay Crossfire | 4.2 s |
| H4 — Spindle Rotation | 8.0 s |
| H5 — Launch Sequence | 10.5 s |

Summon group: 4 Drones + 2 Weavers.

Maximum active adds: 12.

#### Phase 2 — Command Hatcheries

| Attack | Cooldown |
|---|---|
| H8 — Split Bloom | 4.5 s |
| H1 — Seed Volley | 3.5 s |
| H6 — Incubator Mines | 11.0 s |
| H5 — Launch Sequence | 14.0 s |

Summon group: 2 Weavers + 2 Lancers.

Allow no more than two summoned Lancers simultaneously.

Maximum active mines: 4.

Both major hatcheries become independently destructible routing regions, each accounting for 20% of the active layer's HP.

#### Phase 3 — Constriction Protocol

| Attack | Cooldown |
|---|---|
| H9 — Constriction | 12.0 s |
| H7 — Lattice Sweep | 13.5 s |
| H2 — Violet Petals | 6.0 s |

The two major beam attacks are mutually exclusive.

Constriction creates a clearly visible open corridor between two slow-moving energy columns.

| Property | Value |
|---|---|
| Initial warning | 1.30 s |
| Active duration | 2.00 s |
| Minimum open corridor, solo | 125 units |
| Minimum open corridor, co-op | 180 units |
| Maximum corridor movement | 85 units/s |

No new summons appear during this phase.

Remaining ordinary enemies are limited to four.

#### Phase 4 — Command Core Rupture

| Attack | Cooldown |
|---|---|
| H10 — Core Discharge | 5.8 s |
| H4 — Spindle Rotation | 7.8 s |
| H1 — Seed Volley | 3.2 s |
| H8 — Split Bloom | 4.6 s |

Radial attacks must share the same primary scheduling group.

They cannot produce overlapping dense rings without an escapable gap.

The core remains exposed continuously.

#### Defeat identity

The Broodforge dies through a sequence of mechanical collapses:

- Remaining hatcheries lose power.
- External carrier sections disengage.
- The central production chamber contracts.
- Green energy flows inward.
- The remaining violet chassis ruptures into separate pieces.

The destruction should communicate the collapse of a vast machine rather than a simple enlarged explosion.

## 7. Boss 03 — Aurexion, the Stellar Heart

### 7.1 Fiction and combat identity

| Property | Specification |
|---|---|
| Boss ID | final |
| Revision | 1 |
| Fiction name | Aurexion, the Stellar Heart |
| Chapter | 10 — aurevex |
| Numbered wave | 100 |
| Classification | Artificial stellar containment construct |
| Base HP | 138,000 |
| Phases | 7 |
| Shell layers | 6 |
| Final core layers | 1 |
| Target duration | 150–240 seconds |
| Defeat score | 100,000 |

Aurexion is a colossal machine built around a captured concentration of stellar plasma.

Its outer machinery consists of enormous containment structures. Beneath those structures is an increasingly unstable radiant core whose output powers the surrounding defence network.

The final encounter is a progressive dismantling of that containment system.

The player is not shooting an ordinary spacecraft or a natural star. They are destroying an artificial stellar engine assembled above Aurevex.

### 7.2 Encounter direction

The final fight should combine the lessons established throughout the campaign:

- Precise targeting.
- Movement prediction.
- Radial projectile navigation.
- Controlled destruction of supporting enemies.
- Beam avoidance.
- Management of weapon heat.
- Recognition of dangerous environmental movement.
- Aggressive attacks during exposure windows.

It should also introduce a unique identity through independently orbiting machinery and visible stellar energy.

#### Emotional progression

| Phase group | Intended feeling |
|---|---|
| 1–2 | Immensity and discovery |
| 3–4 | Dismantling an enormous defence system |
| 5–6 | Loss of containment and rising danger |
| 7 | Final confrontation with the exposed stellar heart |

### 7.3 Phase and HP allocation

| Phase | Layer name | HP range | Weight | Base layer HP |
|---|---|---|---|---|
| 1 | Outer Corona | 100–84% | 16% | 22,080 |
| 2 | Orbital Bastion | 84–69% | 15% | 20,700 |
| 3 | Solar Lattice | 69–54% | 15% | 20,700 |
| 4 | Stellar Foundry | 54–40% | 14% | 19,320 |
| 5 | Containment Rings | 40–26% | 14% | 19,320 |
| 6 | Plasma Mantle | 26–12% | 14% | 19,320 |
| 7 | Stellar Heart | 12–0% | 12% | 16,560 |
| Total |  |  | 100% | 138,000 |

Each non-final shell destruction releases one guaranteed shared Star Core.

### 7.4 Stellar attack catalogue

| Reference | Attack | Configuration |
|---|---|---|
| A1 | Dawn Ring | 16 stellar orbs at speed 155 |
| A2 | Solar Lance | 5 aimed stellar shards, 0.15 s spacing |
| A3 | Orbital Crossfire | 4 moving emitters fire paired diagonal bolts |
| A4 | Corona Spiral | 3 rings of 12 orbs, 10° successive offset |
| A5 | Plasma Cascade | 5 staggered vertical impact lanes |
| A6 | Stellar Sweep | One 36-unit sweeping beam |
| A7 | Twin Horizon | Two parallel beams with a moving safe zone |
| A8 | Foundry Launch | Deploy a limited group of ordinary enemies |
| A9 | Solar Convergence | Two angled projectile lines with an open central gap |
| A10 | Broken Orbit | Independent orbital segments release outward spreads |
| A11 | Flare Pulse | Expanding segmented radial wave |
| A12 | Heartbeat | Two delayed radial rings with different angular gaps |
| A13 | Final Radiance | Three-stage alternating projectile and plasma sequence |

### 7.5 Stellar geometry

The main encounter comprises:

| Component | Function |
|---|---|
| Outer containment crown | Initial shell and silhouette |
| Four orbital locking arms | Rotating attack emitters |
| Solar lattice | Intermediate protective geometry |
| Two foundry bays | Summon deployment |
| Concentric stabilizer rings | Later-stage energy protection |
| Plasma mantle | Unstable penultimate layer |
| Central stellar heart | Final target |

The boss occupies approximately 48–56% of playfield width in its fully assembled state.

Recommended maximum initial visual diameter: 400 reference units.

The central core remains near the upper-middle playfield.

Its apparent size decreases as shell layers are destroyed.

The exposed final heart should have a diameter of approximately 145–165 units, keeping the final target large enough for all existing weapons.

### 7.6 Phase 1 — Outer Corona

| Property | Value |
|---|---|
| Layer HP | 22,080 |
| Movement | Central hover |
| Visual diameter | 400 units |
| Summons | None |
| Main challenge | Establish radial navigation |

#### Attacks

| Attack | Cooldown | Initial delay |
|---|---|---|
| A1 — Dawn Ring | 5.8 s | 1.8 s |
| A2 — Solar Lance | 4.0 s | 3.8 s |
| A3 — Orbital Crossfire | 7.0 s | 6.0 s |

The outer crown rotates slowly at approximately 10°/s.

Four reinforced sections visibly surround the central region.

#### Weak points

Two exposed locking mechanisms appear near the lower-left and lower-right segments.

Normal damage elsewhere.

Locking mechanisms: 1.35× damage.

Each visible continuously.

Small charge pulse before the corresponding emitter fires.

#### Shell break

The outer crown separates into four large non-damaging fragments.

The surrounding star backdrop brightens slightly as containment weakens.

Release the first shared Star Core.

### 7.7 Phase 2 — Orbital Bastion

| Property | Value |
|---|---|
| Layer HP | 20,700 |
| Movement | Orbital rotation |
| Orbital emitters | 4 |
| Main challenge | Moving projectile origins |

#### Attacks

| Attack | Cooldown | Telegraph |
|---|---|---|
| A3 — Orbital Crossfire | 5.5 s | 0.55 s |
| A4 — Corona Spiral | 9.0 s | 0.75 s |
| A2 — Solar Lance | 4.2 s | 0.45 s |

The orbital emitters rotate at 18°/s.

The rotation direction reverses only during a clear repositioning interval.

#### Weak points

Each emitter has a circular local durability region.

Individual routing threshold: 18% of phase HP.

Weak-point damage: 1.35×.

Disabled emitters no longer generate their associated crossfire origin.

The central ring remains a valid normal-damage target.

The player may focus on the orbital machinery or continue attacking the main structure.

#### Shell break

The orbital arms collapse inward and detach.

Remaining active orbital projectiles are safely cleared.

Release the second shared Star Core.

### 7.8 Phase 3 — Solar Lattice

| Property | Value |
|---|---|
| Layer HP | 20,700 |
| Movement | Slow lateral stellar drift |
| Maximum horizontal travel | ±95 units |
| Main challenge | Beam prediction and vertical lanes |

#### Attacks

| Attack | Cooldown | Telegraph |
|---|---|---|
| A6 — Stellar Sweep | 11.0 s | 1.35 s |
| A5 — Plasma Cascade | 9.5 s | 1.10 s |
| A1 — Dawn Ring | 6.5 s | 0.60 s |

#### Plasma Cascade

Five vertical strike positions are selected from authored lanes.

Each successive impact begins 0.35 seconds after the preceding one.

Requirements:

- Display intended impact locations before activation.
- Leave at least two connected escape lanes.
- Do not activate all five simultaneously.
- Delay beam attacks until the cascade is complete.

#### Weak point

- The central beam emitter opens after each Stellar Sweep.

- Exposure duration: 2.50 seconds.
- Damage multiplier: 1.50×.
- Bright white-gold internal machinery.
- Strong mechanical release sound.

#### Shell break

- The lattice breaks into alternating dark and radiant sections.

The artificial stellar engine becomes visibly less stable.

Release the third shared Star Core.

### 7.9 Phase 4 — Stellar Foundry

| Property | Value |
|---|---|
| Layer HP | 19,320 |
| Movement | Central hover |
| Maximum active adds | 10 |
| Main challenge | Managing support enemies and the central target |

#### Attacks

| Attack | Cooldown |
|---|---|
| A8 — Foundry Launch | 12.0 s |
| A2 — Solar Lance | 4.5 s |
| A4 — Corona Spiral | 9.0 s |
| A9 — Solar Convergence | 13.0 s |

#### Summon groups

Launch groups alternate between two authored configurations.

| Group | Composition |
|---|---|
| Alpha | 3 Drones + 2 Weavers |
| Beta | 2 Weavers + 1 Lancer |

No more than two active summoned Lancers.

The foundry launch bays are located on opposite sides of the remaining containment frame.

#### Weak points

- Left and right foundry apertures.
- 1.50× damage during deployment.
- 2.20 seconds of additional exposure.
- Local destruction disables the corresponding launch bay.
- Destroyed bays cannot produce replacement groups.

#### Mechanical identity

Unlike the Broodforge, Aurexion does not continuously manufacture craft.

Its launches are limited defensive deployments from a finite set of containment bays.

Maximum launch groups for the phase: four.

#### Shell break

The foundry bays lose power and collapse.

All surviving summoned enemies begin withdrawal.

Release the fourth shared Star Core.

### 7.10 Phase 5 — Containment Rings

| Property | Value |
|---|---|
| Layer HP | 19,320 |
| Movement | Counter-rotating rings |
| Main challenge | Navigating changing safe zones |

Two independent stabilizer rings rotate in opposite directions.

| Component | Angular speed |
|---|---|
| Outer stabilizer | 22°/s clockwise |
| Inner stabilizer | 30°/s counterclockwise |

#### Attacks

| Attack | Cooldown | Telegraph |
|---|---|---|
| A7 — Twin Horizon | 12.0 s | 1.40 s |
| A10 — Broken Orbit | 7.5 s | 0.65 s |
| A9 — Solar Convergence | 9.5 s | 1.20 s |

#### Twin Horizon

Two energy beams form an intentionally moving safe corridor.

| Parameter | Value |
|---|---|
| Beam width | 32 units |
| Active interval | 2.20 s |
| Solo safe corridor | Minimum 135 units |
| Co-op safe corridor | Minimum 190 units |
| Maximum corridor speed | 90 units/s |

A Broken Orbit attack may not begin during the active beam interval.

#### Weak points

Four stabilizer joints become exposed sequentially as the rings rotate.

Each joint receives 1.35× damage.

The inner central machinery remains damageable at normal strength.

#### Shell break

The containment rings lose synchronization.

They detach at distinct angles, exposing a radiant plasma envelope.

Release the fifth shared Star Core.

### 7.11 Phase 6 — Plasma Mantle

| Property | Value |
|---|---|
| Layer HP | 19,320 |
| Movement | More aggressive stellar drift |
| Visual diameter | Approximately 220 units |
| Main challenge | Alternating projectile pressure and burst avoidance |

The remaining surface is no longer primarily mechanical. It consists of a dark partially destroyed frame surrounding a turbulent stellar plasma layer.

#### Attacks

| Attack | Cooldown | Telegraph |
|---|---|---|
| A11 — Flare Pulse | 7.0 s | 0.90 s |
| A5 — Plasma Cascade | 9.0 s | 1.10 s |
| A6 — Stellar Sweep | 12.5 s | 1.35 s |
| A2 — Solar Lance | 4.0 s | 0.45 s |

#### Flare Pulse

An expanding segmented wave originates from the mantle.

20 projectile segments.

Speed: 180 units/s.

Two deliberate angular openings.

Openings are visible before release.

Opening directions change between pulses.

No homing adjustment after launch.

The wave is visually separate from background stellar rings.

#### Weak point

After each Flare Pulse, the lower central region contracts, revealing the inner containment mechanism.

Exposure duration: 2.00 seconds.

Damage multiplier: 1.50×.

No new beam attack during the first 0.80 seconds of exposure.

#### Shell break

- The plasma mantle ruptures.

The remaining mechanical frame folds outward and disappears from collision.

The central Stellar Heart becomes fully visible.

Release the sixth shared Star Core.

### 7.12 Phase 7 — Stellar Heart

| Property | Value |
|---|---|
| Layer HP | 16,560 |
| Movement | Controlled central stellar drift |
| Visual diameter | 145–165 units |
| Summons | None |
| Beam attacks | None |
| Main challenge | Final precision, survival and sustained damage |

The final core is a brilliant contained sphere of stellar energy suspended inside a damaged geometric frame.

It is the smallest version of the encounter but remains a large, readable target.

#### Attacks

| Attack | Cooldown | Telegraph |
|---|---|---|
| A12 — Heartbeat | 6.2 s | 0.70 s |
| A2 — Solar Lance | 3.8 s | 0.45 s |
| A13 — Final Radiance | 12.0 s | 1.20 s |

#### Heartbeat

The stellar heart emits two radial waves:

| Wave | Projectiles | Speed | Delay |
|---|---|---|---|
| First | 16 | 175 | Immediate |
| Second | 16 | 195 | 0.85 s |

Each ring has a readable angular opening.

The second opening is offset from the first but remains reachable with normal player movement.

#### Final Radiance

A three-stage attack sequence:

- A broad seven-shot stellar fan.
- A short pause followed by an aimed three-shot volley.
- A segmented 16-projectile radial release.
- The stages are separated by 0.85 seconds.

No other major attack may begin until the sequence completes.

#### Exposed core

The final core receives 1.25× damage continuously.

Below 5% total encounter HP:

- Increase visual pulse frequency.
- Intensify the musical layer.
- Add intermittent non-damaging plasma filaments.
- Preserve all normal telegraph durations.
- Do not introduce a surprise instant-kill attack.

The final moment should reward the player's ability to finish the encounter.

### 7.13 Final destruction sequence

Aurexion's destruction is the campaign's largest visual payoff.

The sequence lasts approximately seven seconds before the final reward presentation.

| Time | Visual and audio action |
|---|---|
| 0.00 s | Commit defeat; neutralize all encounter damage |
| 0.00–0.60 s | Projectile field extinguishes; core freezes momentarily |
| 0.60–1.60 s | Remaining frame fractures into disconnected arcs |
| 1.60–2.60 s | Energy contracts toward the centre |
| 2.60–3.20 s | Brief controlled white-gold flash |
| 3.20–4.60 s | Expanding translucent stellar shockwave |
| 4.60–5.80 s | Residual plasma separates into fine luminous particles |
| 5.80–7.00 s | Aurevex backdrop stabilizes; victory music resolves |

The shockwave is cosmetic.

Player movement remains available during the sequence.

No artificial failure condition may occur after defeat is committed.

#### Presentation safety

- No full-screen white flash longer than 0.15 seconds at full intensity.
- Provide reduced-flash settings.
- Limit screen shake intensity.
- Preserve player sprite visibility.
- Do not obscure remaining pickup collection.
- Avoid repeated maximum-brightness flashes.

The campaign then uses the existing completion and reward lifecycle defined by Document #1.

## 8. Technical integration and operating budgets

### 8.1 Boss entity allocation

Recommendation: maintain a dedicated single-slot boss controller with dedicated component storage.

A boss should not be represented as a collection of unrelated ordinary enemies.

| Resource | Fixed capacity | Operating recommendation |
|---|---|---|
| Existing enemy pool | 128 | 64 ordinary enemy slots |
| Existing enemy-shot pool | 128 | 104 active enemy shots |
| Dedicated boss controller | 1 | 1 |
| Boss collision regions | 32 | 24 active |
| Boss weapon mounts | 16 | 12 active |
| Boss beam volumes | 4 | 2 active |
| Boss mines | 12 | 6 active |
| Boss orbital components | 12 | 8 active |

The dedicated boss controller is not an ordinary alien entity.

For combined actor accounting, count the boss root as one active gameplay actor.

Boss plates, weapon mounts and weak points are internal components rather than independently spawned enemies.

This avoids consuming dozens of ordinary enemy slots for one visual target.

#### Shared actor accounting

Maintain Document #2's combined operating budget:

- Ordinary enemies.
- Physical hazards.
- Reserved split capacity.
- One active boss root.
- Independent destructible boss mines.

Their combined active gameplay actor count must remain within the established 64-actor operating target.

Boss-specific projectile primitives must also respect the limits below.

### 8.2 Projectile budgets

Every ordinary boss bullet and summoned-enemy bullet uses the existing shared enemy-shot pool.

#### Recommended encounter limits

| Encounter family | Boss projectile target | Summoned-enemy reserve | Shared absolute operating limit |
|---|---|---|---|
| Warden R1–R2 | 36 | 0 | 104 |
| Warden R3–R4 | 56 | 0 | 104 |
| Hive R1–R2 | 48 | 24 | 104 |
| Hive R3–R4 | 64 | 32 | 104 |
| Stellar Heart | 72 | 24 | 104 |

These are scheduling targets, not additional pools.

Unused reservation may be released when there are no active summons and no forthcoming mandatory launch group.

The shared count must never exceed 104 during campaign operation.

#### Pattern admission rules

Before committing a pattern:

- Calculate its required projectile count.
- Reserve capacity for immediate mandatory stages.
- Account for existing active shots.
- Account for scheduled mine detonations.
- Check the shared operating limit.

Begin the telegraph only when the full required pattern can be supported.

If insufficient capacity exists:

- Delay the complete pattern.
- Prefer postponing secondary attacks.
- Never silently omit bullets from a ring if doing so invalidates its intended safe geometry.
- Do not create a compressed burst once capacity becomes available.

### 8.3 Guaranteed safe-space rules

The pattern scheduler should validate authored attack combinations against navigation requirements.

| Constraint | Solo | Co-op |
|---|---|---|
| Minimum ordinary reachable corridor | 96 units | 144 units |
| Minimum major beam corridor | 125 units | 180 units |
| Minimum final parallel-beam corridor | 135 units | 190 units |
| Prediction horizon | 1.20 s | 1.20 s |
| Maximum simultaneous major attacks | 1 | 1 |
| Maximum active beam volumes | 2 | 2 |

Use collision-boundary measurements rather than decorative sprite extents.

The exact safe-space numbers must be verified against actual player movement speed and ship collision radius.

A valid pattern should remain dodgeable without requiring a Nova Bomb or a particular weapon.

### 8.4 Wave director integration

At boss-wave initialization, the director resolves the existing chapter and wave references.

#### Resolution requirements

- Wave archetype must be boss.
- Chapter hazardOnly must be false.
- bossId must resolve to a valid boss definition.
- bossRevision must resolve to a valid encounter configuration.
- Wave bossId, when specified, must match the chapter reference.
- Completion rule must be bossDefeated.
- Only one boss controller may be active.

#### Runtime update order

Recommended deterministic simulation order:

- Advance simulation time.
- Process input and player weapon emissions.
- Advance boss state and movement.
- Update existing projectiles and active attack volumes.
- Evaluate player projectile and bomb impacts.
- Resolve shell breaks or lethal boss damage.
- Resolve remaining valid hostile damage against players.
- Resolve player deaths and shared-life changes.
- Evaluate encounter outcome.
- Schedule permitted future attacks.
- Update pickup and reward delivery.
- Queue presentation events.
- This order must remain stable regardless of render frequency.

### 8.5 Defeat and simultaneous player death

#### Victory commitment

Boss defeat becomes authoritative when lethal damage depletes the final core.

At that moment:

- Set boss HP to zero.
- Commit defeat exactly once.
- Stop attacks.
- Cancel pending beam damage.
- Neutralize boss-owned and summon-owned projectiles.
- Disable damaging boss contact.
- Prevent further summon activity.
- Award the final defeat score.
- Begin the destruction sequence.

#### Simultaneous death arbitration

- Recommendation: boss victory wins a same-simulation-step tie.

| Situation | Outcome |
|---|---|
| Boss defeated before lethal player collision | Victory |
| Lethal boss damage and final player death in same simulation step | Victory |
| One co-op player dies while the other defeats boss | Victory |
| Both co-op players receive lethal damage in same step as defeat | Victory |
| Shared lives already exhausted and run failure committed in previous step | Defeat |
| Player dies during active combat before landing lethal damage | Normal failure rules |

If a same-step victory occurs with no surviving ships or reserve lives:

- Preserve the earned boss defeat.
- Suppress a competing same-step GameOver.
- Permit the earned encounter and chapter completion sequence.
- Restore one valid player ship for continuation only when necessary.
- Do not grant additional reserve lives through this exception.
- On the final encounter, allow campaign victory without requiring a restored combat ship.

This is a narrow tie-resolution exception, not a general revive mechanic.

### 8.6 Completion semantics

bossDefeated is satisfied through the existing wave-objective pipeline after:

- Lethal boss damage has been committed.
- The destruction sequence has finished.
- Guaranteed rewards have been delivered.
- The reward window has expired or safely completed.
- The boss has been retired.

No requirement exists to destroy every remaining summoned enemy.

The existing WaveCompleted remains the sole wave-clear event.

No additional WaveCleared, BossWaveCompleted or duplicate campaign-progression event is required.

### 8.7 Pause, slow motion and deterministic behaviour

All boss gameplay timings use simulation time.

Pausing must freeze:

- Attack cooldowns.
- Boss position.
- Projectile movement.
- Beam activation.
- Phase transition timers.
- Enrage timer.
- Reward delivery timers.

Purely cosmetic presentation may use separate timing only where it cannot affect gameplay outcomes.

Any dramatic destruction slowdown must not alter damage acceptance, victory commitment or reward count.

## 9. Data model

### 9.1 Root configuration

Extend assets/data/gameplay.json with a new bosses section.

| key | type | default/example |
|---|---|---|
| bosses | object | Boss framework configuration |
| bosses.version | int | 1 |
| bosses.enabled | bool | true |
| bosses.maxActive | int | 1 |
| bosses.scaling | object | Fixed boss scaling |
| bosses.limits | object | Operating limits |
| bosses.combat | object | Shared damage and transition rules |
| bosses.attackDefinitions | array | Reusable attack definitions |
| bosses.rewardProfiles | array | Explicit encounter rewards |
| bosses.definitions | array | Warden, Hive and Final |
| bosses.difficultyTimings | array | Independent attack timing modifiers |

All external defaults must have identical built-in counterparts.

### 9.2 Scaling configuration

#### bosses.scaling

| key | type | default/example |
|---|---|---|
| driftHpMultiplier | float | 0.80 |
| standardHpMultiplier | float | 1.00 |
| tempestHpMultiplier | float | 1.18 |
| eclipseHpMultiplier | float | 1.36 |
| coopHpMultiplier | float | 1.55 |
| endlessHpPerCycle | float | 0.10 |
| endlessHpMaximumBonus | float | 0.60 |
| inheritChapterHpMultiplier | bool | false |
| inheritEnemyFireRateMultiplier | bool | false |
| inheritEliteModifiers | bool | false |
| roundAfterScaling | bool | true |

### 9.3 Operating limits

#### bosses.limits

| key | type | default/example |
|---|---|---|
| maxControllers | int | 1 |
| maxCollisionRegions | int | 32 |
| maxActiveCollisionRegions | int | 24 |
| maxWeaponMounts | int | 16 |
| maxActiveWeaponMounts | int | 12 |
| maxBeamVolumes | int | 4 |
| maxActiveBeams | int | 2 |
| maxActiveMines | int | 6 |
| maxActiveOrbitals | int | 8 |
| sharedEnemyShotBudget | int | 104 |
| combinedActorBudget | int | 64 |
| maxSimultaneousMajorAttacks | int | 1 |
| maxSummonScoreKills | int | 24 |
| maxSummonSalvageUnits | int | 25 |

### 9.4 Shared combat rules

#### bosses.combat

| key | type | default/example |
|---|---|---|
| contactDamage | int | 1 |
| normalDamageMultiplier | float | 1.00 |
| reinforcedDamageMultiplier | float | 0.65 |
| weakPointDamageMultiplier | float | 1.35 |
| majorWeakPointMultiplier | float | 1.50 |
| exposedCoreMultiplier | float | 1.25 |
| phaseOverflowLimit | float | 0.20 |
| maxPierceRegions | int | 2 |
| secondaryPierceMultiplier | float | 0.45 |
| secondarySplashMultiplier | float | 0.25 |
| maxChainRegions | int | 2 |
| secondaryChainMultiplier | float | 0.50 |
| clearShotsOnShellBreak | bool | true |
| clearShotsOnDefeat | bool | true |
| victoryWinsSameStepTie | bool | true |
| phaseScoreFraction | float | 0.30 |
| finalScoreFraction | float | 0.70 |

### 9.5 Boss definitions

#### bosses.definitions[]

| key | type | default/example |
|---|---|---|
| id | string | warden |
| numericId | int | 1 |
| nameKey | string | BOSS_WARDEN_NAME |
| titleKey | string | BOSS_WARDEN_TITLE |
| classification | string | heavy_gunship |
| assetId | string | boss_warden |
| paletteId | string | warden_copper |
| musicId | string | music_boss_warden |
| entranceSoundId | string | sfx_warden_enter |
| destructionSoundId | string | sfx_warden_destroyed |
| entranceDuration | float | 2.0 |
| presentationDuration | float | 1.0 |
| shellBreakDuration | float | 0.55 |
| transitionDuration | float | 0.65 |
| destructionDuration | float | 2.8 |
| rewardWindow | float | 4.0 |
| revisions | array | Authored encounter configurations |

#### Stable boss references

| Numeric ID | Boss ID |
|---|---|
| 1 | warden |
| 2 | hive |
| 3 | final |

These numeric values are immutable definition references.

They must not be inferred from mutable runtime array order.

### 9.6 Boss revision definitions

#### bosses.definitions[].revisions[]

| key | type | default/example |
|---|---|---|
| revision | int | 3 |
| encounterNumericId | int | 3 |
| chapterIndex | int | 3 |
| baseHp | int | 17200 |
| baseScore | int | 12000 |
| visualWidth | float | 275 |
| visualHeight | float | 225 |
| entryX | float | 0.50 |
| entryY | float | -0.20 |
| combatX | float | 0.50 |
| combatY | float | 0.24 |
| assetVariantId | string | warden_r3 |
| rewardProfileId | string | boss_standard |
| parTime | float | 90.0 |
| enrageAfter | float | 110.0 |
| maxActiveAdds | int | 0 |
| projectileTarget | int | 56 |
| reservedAddShots | int | 0 |
| phases | array | Three ordered phase entries |
| collisionRegions | array | Authored compound hit regions |
| visualComponents | array | Enabled geometry and material layers |

#### Immutable encounter references

| Encounter numeric ID | Boss ID | Revision |
|---|---|---|
| 1 | warden | 1 |
| 2 | warden | 2 |
| 3 | warden | 3 |
| 4 | hive | 1 |
| 5 | hive | 2 |
| 6 | warden | 4 |
| 7 | hive | 3 |
| 8 | hive | 4 |
| 9 | final | 1 |

Numeric IDs identify encounter configurations without creating extra boss archetypes.

### 9.7 Phase definitions

#### bosses.definitions[].revisions[].phases[]

| key | type | default/example |
|---|---|---|
| index | int | 2 |
| id | string | furnace_sweep |
| nameKey | string | BOSS_PHASE_FURNACE_SWEEP |
| layerType | string | weapon_assembly |
| hpWeight | int | 35 |
| remainingHpThreshold | float | 0.25 |
| movementId | string | shallow_arc |
| movementSpeed | float | 88 |
| minX | float | 0.25 |
| maxX | float | 0.75 |
| anchorY | float | 0.25 |
| verticalAmplitude | float | 0.04 |
| activeRegionIds | string array | Furnace armour and cooling regions |
| activeComponentIds | string array | Main cannon, side mounts |
| attacks | array | Ordered phase attack entries |
| weakPoints | array | Active weak-point definitions |
| summons | array | Empty for Warden |
| shellRewardId | string/null | boss_shell_core |
| allowBossContact | bool | true |
| clearShotsOnExit | bool | true |
| isFinalPhase | bool | false |

Store both weights and thresholds only if validation verifies their consistency.

The weights are authoritative for HP allocation.

### 9.8 Attack definitions

#### bosses.attackDefinitions[]

| key | type | default/example |
|---|---|---|
| id | string | warden_furnace_sweep |
| numericId | int | Immutable attack reference |
| type | string | sweep_beam |
| group | string | major |
| mountId | string | central_furnace |
| projectileId | string/null | null for beam |
| projectileCount | int | 0 |
| projectileSpeed | float | 0 |
| projectileRadius | float | 0 |
| spreadDegrees | float | 55 |
| angleOffset | float | 0 |
| burstCount | int | 1 |
| burstSpacing | float | 0.0 |
| telegraphDuration | float | 1.20 |
| minimumTelegraph | float | 0.95 |
| activeDuration | float | 1.60 |
| recoveryDuration | float | 0.70 |
| beamWidth | float | 32 |
| captureAim | bool | false |
| scaleCooldownWithDifficulty | bool | true |
| scaleSpeedWithDifficulty | bool | true |
| reserveFullPattern | bool | true |
| soundId | string | sfx_warden_beam |
| warningSoundId | string | sfx_boss_beam_charge |

#### Phase attack references

| key | type | default/example |
|---|---|---|
| attackId | string | warden_furnace_sweep |
| initialDelay | float | 4.0 |
| cooldown | float | 10.0 |
| priority | int | 80 |
| requiresRegionId | string/null | furnace_cannon |
| maximumUses | int/null | null |
| allowDuringSummons | bool | false |
| enabled | bool | true |

### 9.9 Collision and weak-point definitions

#### collisionRegions[]

| key | type | default/example |
|---|---|---|
| id | string | left_cannon |
| numericId | int | Immutable local component ID |
| shape | string | circle |
| localX | float | -0.25 |
| localY | float | 0.12 |
| radius | float | 0.12 |
| componentId | string | warden_left_battery |
| damageClass | string | weak_point |
| damageMultiplier | float | 1.35 |
| breakable | bool | true |
| phaseHpFraction | float | 0.22 |
| disableAttackIds | string array | Associated cannon attacks |
| blocksProjectiles | bool | true |
| contactDamageEnabled | bool | true |

Local geometry is normalized to the configured boss visual width and height.

#### weakPoints[]

| key | type | default/example |
|---|---|---|
| regionId | string | cooling_assembly |
| activation | string | after_attack |
| triggerAttackId | string | warden_furnace_sweep |
| duration | float | 1.80 |
| damageMultiplier | float | 1.50 |
| visualStateId | string | furnace_open |
| soundId | string | sfx_boss_weakpoint_open |

### 9.10 Summon group definitions

#### summons[]

| key | type | default/example |
|---|---|---|
| id | string | hive_r3_heavy_group |
| launchBayIds | string array | Left and right hatcheries |
| enemyIds | string array | weaver, weaver, lancer |
| spawnInterval | float | 0.28 |
| activationDelay | float | 0.75 |
| maxActiveAdds | int | 10 |
| maxActiveLancers | int | 2 |
| maxGroups | int/null | null |
| allowElite | bool | false |
| allowRandomDrops | bool | false |
| allowSalvage | bool | true |
| withdrawOnBossDefeat | bool | true |

### 9.11 Reward profiles

#### bosses.rewardProfiles[]

| key | type | default/example |
|---|---|---|
| id | string | boss_standard |
| overrideOrdinaryRelief | bool | true |
| ownerCoresPerPlayer | int | 6 |
| ownerCoreInterval | float | 0.35 |
| requireBelowPowerTarget | bool | false |
| allowExplicitReliefOnEclipse | bool | true |
| shellBreakStarCores | int | 1 |
| finalWeaponBeacons | int | 1 |
| finalStarCores | int | 2 |
| finalPickupSpacing | float | 0.45 |
| usesRandomDropBudget | bool | false |
| finalRewardWindow | float | 4.0 |

The final encounter may reference a separate profile with a 5.0-second final reward window while retaining the same reward quantities.

### 9.12 Runtime state

| key | type | default/example |
|---|---|---|
| boss.active | bool | false |
| boss.definitionId | int | Immutable boss ID |
| boss.encounterId | int | Immutable encounter ID |
| boss.revision | int | 1 |
| boss.state | enum | pending |
| boss.position | vector2 | Current world position |
| boss.maxHp | int | Resolved encounter HP |
| boss.remainingHp | int | Current total HP |
| boss.phaseIndex | int | 1 |
| boss.phaseMaxHp | int | Resolved layer HP |
| boss.phaseHp | int | Current layer HP |
| boss.pendingOverflow | int | 0 |
| boss.combatElapsed | float | 0.0 |
| boss.stateElapsed | float | 0.0 |
| boss.enraged | bool | false |
| boss.defeatCommitted | bool | false |
| boss.phaseRewardsGranted | bitset | Empty |
| boss.finalRewardGranted | bool | false |
| boss.activeAddCount | int | 0 |
| boss.summonScoreKills | int | 0 |
| boss.summonSalvageUnits | int | 0 |
| boss.attackTimers | fixed array | Resolved attack state |
| boss.regionStates | fixed array | Local component durability |
| boss.beamStates | fixed array | Active telegraph and beam state |
| boss.lastTargetPlayer | int | -1 |
| boss.randomSeed | unsigned integer | Encounter seed |

### 9.13 Validation rules

| Validation | Rule |
|---|---|
| Boss definitions | Exactly three supported boss IDs |
| Revision count | Warden 4, Hive 4, Final 1 |
| Encounter registry | Nine unique references |
| Chapter references | Every non-null chapter reference resolves |
| Hazard-only chapters | Reject boss spawn |
| Phase counts | 2–7 according to encounter definition |
| Phase weights | Total exactly 100 |
| Phase thresholds | Descending, ending at zero |
| HP | Positive integers |
| Final layer | Exactly one final core |
| Shell rewards | One per non-final phase |
| Geometry | Every active phase has a valid target |
| Attack references | Resolve to known immutable definitions |
| Local breakables | Must not create hidden extra HP |
| Projectile budget | Must fit shared operating capacity |
| Beam count | Maximum two simultaneously |
| Telegraph durations | Respect minimum values |
| Summon IDs | Approved ordinary enemy definitions only |
| Relief override | Required on every boss encounter |
| Owner relief | Exactly six per participating player |
| Guaranteed Beacon | Exactly one final shared Beacon |
| Random drops | Disabled for boss body and components |
| Completion | bossDefeated |
| Retreat | Boss cannot escape and award victory |
| Numeric references | Stable and unique |

If an external configuration fails validation, load its matching complete built-in encounter definition.

Never silently replace the final encounter with a weaker unrelated boss configuration.

## 10. Events, audio, HUD and localisation

### 10.1 New GameEventType values

Preserve the existing GameEvent payload structure and all previously assigned event enum values.

Let B be the first unused numeric event value after the complete accepted registry, including Document #2.

#### Append-only event proposals

| Suggested ID | Event | value | archetype |
|---|---|---|---|
| B+0 | BossSpawned | Resolved maximum HP | Encounter numeric ID |
| B+1 | BossEntranceCompleted | Initial phase number | Encounter numeric ID |
| B+2 | BossPhaseChanged | New phase number | Encounter numeric ID |
| B+3 | BossShellBroken | Destroyed phase number | Encounter numeric ID |
| B+4 | BossComponentBroken | Local component numeric ID | Encounter numeric ID |
| B+5 | BossWeakPointExposed | Exposure milliseconds | Weak-point definition numeric ID |
| B+6 | BossAttackTelegraphed | Telegraph milliseconds | Attack definition numeric ID |
| B+7 | BossBeamActivated | Active milliseconds | Attack definition numeric ID |
| B+8 | BossSummonStarted | Authorized summon count | Encounter numeric ID |
| B+9 | BossEnraged | Current phase number | Encounter numeric ID |
| B+10 | BossDefeated | Final defeat score allocation | Encounter numeric ID |
| B+11 | BossDestructionFinished | Destruction duration in milliseconds | Encounter numeric ID |
| B+12 | BossRewardReleased | Pickup count | Reward definition numeric ID |

#### Event interpretation

| Field | Rule |
|---|---|
| position | Relevant boss, component, muzzle or reward position |
| playerIndex | Responsible player where meaningful; otherwise -1 |
| value | Event-specific integer |
| archetype | Stable numeric lookup reference only |

For attack and weak-point references, use immutable globally unique definition indices or stable packed numeric references validated at load time.

Do not place string references into GameEvent.

#### Existing events retained

- Existing player weapon events.
- Existing player damage events.
- Existing ordinary enemy events for summons.
- Existing pickup collection events.
- Existing campaign and wave lifecycle events.
- Existing named bonus events.

A boss should not emit a duplicate ordinary EnemyDestroyed reward when specialized BossDefeated handling is committed.

BossDefeated is the combat outcome notification.

WaveCompleted remains the single existing wave-clear notification.

### 10.2 Event ownership

Gameplay owns:

- Boss HP.
- Phase progression.
- Component durability.
- Summon spawning.
- Damage processing.
- Score calculation.
- Reward creation.
- Defeat commitment.
- Encounter completion.

app::GameScene owns:

- Boss drawing.
- Damage flashes.
- Health bar rendering.
- Telegraph presentation.
- Sound playback.
- Music transitions.
- Screen shake.
- Particles.
- Cosmetic plate fragments.
- Stellar visual effects.

No gameplay-critical action may depend on an audio callback, animation completion signal from the renderer or particle lifetime.

### 10.3 Shared sound effects

| Sound ID | Description |
|---|---|
| sfx_boss_warning | Low-frequency threat announcement |
| sfx_boss_health_fill | Controlled mechanical energy rise |
| sfx_boss_armor_hit | Heavy low metallic impact |
| sfx_boss_weakpoint_hit | Sharper resonant internal impact |
| sfx_boss_weakpoint_open | Mechanical aperture release |
| sfx_boss_shell_crack | Layered structural fracture |
| sfx_boss_shell_break | Heavy plate separation |
| sfx_boss_phase_change | Short tension transition |
| sfx_boss_beam_charge | Rising directional energy charge |
| sfx_boss_beam_active | Sustained energy discharge |
| sfx_boss_enrage | Low distorted acceleration cue |
| sfx_boss_reward | Bright short recovery chord |
| sfx_boss_defeat | Distinct victory punctuation |

### 10.4 Warden audio identity

| Sound ID | Description |
|---|---|
| sfx_warden_enter | Heavy twin-engine approach |
| sfx_warden_cannon | Compact metallic artillery |
| sfx_warden_heavy_round | Deep pressurized cannon discharge |
| sfx_warden_battery | Alternating mechanical recoil |
| sfx_warden_beam | Industrial furnace-energy sweep |
| sfx_warden_dash | Thruster acceleration and displacement |
| sfx_warden_reactor | Unstable engine resonance |
| sfx_warden_destroyed | Engine implosion and hull separation |

The Warden should sound heavy, pressurized and mechanical.

### 10.5 Hive audio identity

| Sound ID | Description |
|---|---|
| sfx_hive_enter | Large layered carrier resonance |
| sfx_hive_hatch_open | Interlocking moving structures |
| sfx_hive_launch | Pneumatic energy release |
| sfx_hive_orb | Short resonant energy pulse |
| sfx_hive_spindle | Rotational harmonic discharge |
| sfx_hive_mine_release | Segmented mechanical drop |
| sfx_hive_mine_warning | Accelerating detonation cue |
| sfx_hive_lattice | High-frequency energy lattice |
| sfx_hive_destroyed | Multiple collapsing structural chambers |

The Broodforge should sound large and layered, with a distinct manufactured biomechanical texture.

### 10.6 Stellar Heart audio identity

| Sound ID | Description |
|---|---|
| sfx_final_enter | Distant low stellar resonance |
| sfx_final_ring | Broad expanding harmonic impact |
| sfx_final_orbital | Metallic celestial rotation |
| sfx_final_cascade | Sequential plasma impacts |
| sfx_final_lance | Narrow brilliant energy release |
| sfx_final_containment_break | Deep resonating containment rupture |
| sfx_final_flare | Expansive rising plasma discharge |
| sfx_final_heartbeat | Alternating low stellar pulses |
| sfx_final_collapse | Contracting low-frequency energy |
| sfx_final_rupture | Large multi-stage stellar release |
| sfx_final_afterglow | Quiet fading harmonic tail |

Avoid excessively harsh high frequencies during the extended final confrontation.

### 10.7 Music direction

All music should be original.

| Music ID | Suggested tempo | Direction |
|---|---|---|
| music_boss_warden | 132 BPM | Industrial percussion, low brass-like synths, mechanical rhythm |
| music_boss_hive | 140 BPM | Layered synthetic ostinatos, unstable harmony and carrier-scale tension |
| music_boss_final_intro | 88 BPM | Vast sustained stellar atmosphere |
| music_boss_final | 148 BPM | Expansive hybrid electronic orchestral battle |
| music_boss_final_core | 158 BPM | Stripped-down urgent rhythm and exposed melodic theme |
| music_boss_victory | 112 BPM | Short original victory resolution |
| music_campaign_victory | 108 BPM | Full campaign theme resolution |

#### Adaptive music layers

| Trigger | Musical response |
|---|---|
| Boss entrance | Crossfade from chapter score |
| First active phase | Introduce main battle rhythm |
| Shell break | Short transition accent |
| Midpoint | Add percussion or harmonic layer |
| Enrage | Add high-intensity rhythmic layer |
| Final core exposure | Change instrumentation or arrangement |
| Defeat committed | End hostile rhythmic loop |
| Destruction complete | Resolve victory music |

Music cues are presentation-only and must not control attack timing.

### 10.8 Boss HUD

#### Layout

Use a compact segmented boss health bar beneath the existing upper HUD.

Recommended reference layout:

| Element | Specification |
|---|---|
| Width | 78–84% of logical playfield |
| Height | 22–28 units |
| Vertical location | Below existing HUD safe area |
| Name label | Above bar or attached upper-left |
| Phase indicator | Upper-right of boss bar |
| Segment separators | 3–4 units |
| Maximum segments | 7 |
| Damage trail | 0.30–0.45 s |
| Entrance fill animation | 0.70–1.00 s |

#### Segment behaviour

Each phase is represented by a proportional segment of the total health bar.

For example:

- Warden R1: 55% / 45%.
- Hive R4: 30% / 25% / 25% / 20%.
- Final R1: 16% / 15% / 15% / 14% / 14% / 14% / 12%.

The largest visual segment must correspond to the actual largest HP allocation.

When a shell breaks:

- Its segment empties completely.
- The divider flashes briefly.
- The segment becomes inactive.
- The next segment receives an activation highlight.

The full bar must never refill unexpectedly at a phase transition.

#### HUD palette

| Role | HEX |
|---|---|
| Background plate | #101A2C |
| Border | #50647F |
| Empty segment | #26344A |
| Main health | #E85B68 |
| Delayed damage trail | #F7B65A |
| Active segment accent | #FFD49A |
| Phase divider | #D5E2EF |
| Name label | #F2F6FF |
| Enrage accent | #FF8059 |
| Exposed core accent | #73E6F4 |

The standard health-bar colours remain consistent across all three boss families.

Do not recolour the complete bar for each boss, as this would weaken learned readability.

#### Accessibility

- Show phase number in addition to colour.
- Use visible segment boundaries.
- Include an optional percentage display.
- Preserve contrast against stellar backgrounds.
- Do not use rapidly blinking low-health indicators.
- Provide reduced-flash and reduced-screen-shake presentation options.
- Ensure the boss bar never obscures incoming projectile origins.

### 10.9 Localisation catalogue

Add identical keys to the English and Persian catalogues.

#### Boss names and classifications

| Key | English | Persian |
|---|---|---|
| BOSS_WARDEN_NAME | Varkhul | وارخول |
| BOSS_WARDEN_TITLE | The Iron Warden | نگهبان آهنین |
| BOSS_HIVE_NAME | Myrath Broodforge | زایشگاه میراث |
| BOSS_HIVE_TITLE | The Carrier Fortress | دژ ناوبر |
| BOSS_FINAL_NAME | Aurexion | اورکسیون |
| BOSS_FINAL_TITLE | The Stellar Heart | قلب ستاره‌ای |

#### Boss encounter banners

| Key | English | Persian |
|---|---|---|
| BANNER_BOSS_INCOMING | Massive Threat Detected | تهدید عظیمی شناسایی شد |
| BANNER_BOSS_ENGAGE | Engage the Target! | با هدف درگیر شو! |
| BANNER_BOSS_ARMOR_BROKEN | Armor Shattered! | زره درهم شکست! |
| BANNER_BOSS_CORE_EXPOSED | Core Exposed! | هسته نمایان شد! |
| BANNER_BOSS_WEAPONS_DISABLED | Weapon System Disabled | سامانهٔ تسلیحاتی از کار افتاد |
| BANNER_BOSS_REINFORCEMENTS | Reinforcements Incoming! | نیروهای کمکی در راه‌اند! |
| BANNER_BOSS_OVERDRIVE | Enemy Overdrive! | توان دشمن افزایش یافت! |
| BANNER_BOSS_DEFEATED | Threat Eliminated | تهدید از بین رفت |
| BANNER_BOSS_REWARDS | Supplies Released | تدارکات آزاد شد |
| BANNER_FINAL_APPROACH | Approaching the Stellar Heart | نزدیک شدن به قلب ستاره‌ای |
| BANNER_FINAL_CONTAINMENT | Containment Failing | مهار انرژی در حال فروپاشی است |
| BANNER_FINAL_CORE | Destroy the Stellar Heart! | قلب ستاره‌ای را نابود کن! |
| BANNER_FINAL_STABILIZED | Aurevex Stabilized | اوروکس پایدار شد |

#### HUD keys

| Key | English | Persian |
|---|---|---|
| HUD_BOSS_HEALTH | Boss Health | سلامتی فرمانده |
| HUD_BOSS_PHASE | Phase {phase}/{total} | فاز {phase} از {total} |
| HUD_BOSS_ARMOR | Armor | زره |
| HUD_BOSS_CORE | Core | هسته |
| HUD_BOSS_ENRAGED | Overdrive | توان مضاعف |
| HUD_BOSS_HEALTH_PERCENT | {percent}% | {percent}٪ |
| HUD_BOSS_WEAK_POINT | Weak Point | نقطهٔ ضعف |
| HUD_BOSS_INCOMING_BEAM | Beam Incoming | پرتو در راه است |

#### Phase labels

| Key | English | Persian |
|---|---|---|
| BOSS_PHASE_ARMORED_APPROACH | Armored Approach | پیشروی زره‌پوش |
| BOSS_PHASE_TWIN_CANNONS | Twin Cannons | توپ‌های دوقلو |
| BOSS_PHASE_FURNACE_SWEEP | Furnace Sweep | جاروب آتشین |
| BOSS_PHASE_BREACH_PROTOCOL | Breach Protocol | پروتکل نفوذ |
| BOSS_PHASE_REACTOR | Exposed Reactor | راکتور نمایان |
| BOSS_PHASE_DEPLOYMENT | Deployment | اعزام نیرو |
| BOSS_PHASE_HATCHERY | Rotating Hatchery | زایشگاه چرخان |
| BOSS_PHASE_INCUBATOR | Incubator Release | رهاسازی محفظه‌ها |
| BOSS_PHASE_LATTICE | Energy Lattice | شبکهٔ انرژی |
| BOSS_PHASE_COMMAND_CORE | Command Core | هستهٔ فرماندهی |
| BOSS_PHASE_OUTER_CORONA | Outer Corona | تاج بیرونی |
| BOSS_PHASE_ORBITAL_BASTION | Orbital Bastion | دژ مداری |
| BOSS_PHASE_SOLAR_LATTICE | Solar Lattice | شبکهٔ خورشیدی |
| BOSS_PHASE_STELLAR_FOUNDRY | Stellar Foundry | کارخانهٔ ستاره‌ای |
| BOSS_PHASE_CONTAINMENT_RINGS | Containment Rings | حلقه‌های مهار |
| BOSS_PHASE_PLASMA_MANTLE | Plasma Mantle | پوشش پلاسما |
| BOSS_PHASE_STELLAR_HEART | Stellar Heart | قلب ستاره‌ای |

#### Localisation requirements

- All keys use uppercase snake case.
- Placeholder names must match in both languages.
- Existing HUD and wave identity keys remain unchanged.
- No collision with existing BONUS_* pickup toast names.
- No replacement of existing named SCORE_* bonus keys.
- Persian glyph shaping and bidirectional text must be supported.
- Boss names should have consistent transliteration throughout the campaign.
- Long Persian titles may occupy two lines during entrance presentation.
- Numeric phase indicators must remain correctly ordered in RTL layouts.

## 11. SVG art direction — shared boss pipeline

### 11.1 Overall artistic direction

The bosses must appear substantially more sophisticated than ordinary enemies while clearly belonging to the same game.

Their visual language is:

- Premium stylized science fiction.
- Orthographic top-down projection.
- Strong mechanical or stellar silhouettes.
- Controlled 2.5D material depth.
- Large readable components.
- Deliberately illuminated weak points.
- Distinct personalities without facial caricature.

A boss must never appear to be an ordinary enemy enlarged several times.

#### Existing faction relationship

| Existing enemy | Established visual identity |
|---|---|
| Drone | Round, orange #FF9A3C |
| Weaver | Swept and narrow, green #7CF29A |
| Lancer | Broad and blocky, purple #B06CFF |
| Sentinel | Mechanical and angular, turquoise #38D6E8 |

The bosses extend these established families through more complex construction.

| Boss | Visual relationship |
|---|---|
| Warden | Orange military machinery with heavy gunmetal armour |
| Hive | Purple carrier structure with illuminated green manufacturing systems |
| Stellar Heart | New stellar gold signature and dark containment machinery |

### 11.2 SVG technical requirements

| Property | Requirement |
|---|---|
| Individual asset canvas | 512 × 512 |
| Background | Transparent |
| Projection | Orthographic top-down |
| Orientation | Facing DOWN |
| Light direction | Upper-left |
| Primary material steps | 2–3 major values per material |
| Outline | Dark coloured separation |
| Geometry | Clean vector contours |
| Attributes | Inline only |
| CSS or style blocks | Prohibited |
| Scripts | Prohibited |
| Text elements | Prohibited |
| Embedded image elements | Prohibited |
| SVG filters | Prohibited |
| External resources | Prohibited |
| Animation | Runtime transforms and presentation states |

Avoid using blur-dependent glow effects.

Represent emission through nested shapes, controlled highlights and renderer-managed particles.

### 11.3 Modular boss composition

Recommendation: produce modular SVG components aligned on a shared 512 × 512 canvas.

This allows armour removal, weapon recoil, ring rotation and damage-state changes without requiring a completely different sprite for every phase.

Every component should use the same coordinate system and pivot conventions.

#### Shared asset hierarchy

| Component | Purpose |
|---|---|
| Base chassis | Persistent structural identity |
| Outer shell | Initial armour |
| Secondary armour | Later revision equipment |
| Weapon modules | Independent firing origins |
| Weak-point layer | Visible vulnerable machinery |
| Core | Final exposed target |
| Damage overlay | Cracks and burnt metal |
| Emissive overlay | Energy-state feedback |

The complete composite should still read as one coherent painted object.

Avoid a disconnected assembly of floating icons.

### 11.4 Damage-state presentation

| State | Visual treatment |
|---|---|
| Healthy | Clean materials and stable energy |
| Layer below 50% | Limited fracture lines and intermittent sparks |
| Layer below 25% | More exposed damage, reduced panel lighting |
| Local component destroyed | Removed machinery and dark recessed socket |
| Shell broken | Visible permanent silhouette change |
| Core exposed | Bright central energy source |
| Enraged | Faster internal illumination and stronger engine effects |
| Defeated | Progressive physical separation and energy collapse |

All debris and smoke are cosmetic.

Damage effects must not conceal active collision regions.

### 11.5 Readability testing

Every boss and major revision must be reviewed at:

- 512 px source size.
- 256 px gameplay composition.
- 128 px reduced preview.
- 96 px small display test.
- 64 px silhouette test.

Actual in-game bosses are substantially larger than 64–96 px. The smaller sizes are deliberate quality tests for silhouette and material separation.

The player should identify the boss family even when:

- The sprite is converted to greyscale.
- Emissive effects are disabled.
- Surface details are removed.
- The sprite is shown as a solid silhouette.

## 12. SVG art brief — Varkhul, the Iron Warden

### 12.1 Primary asset

#### Asset: boss_warden.svg

| Property | Specification |
|---|---|
| Canvas | 512 × 512 |
| Orientation | DOWN |
| Main silhouette | Armoured inverted fortress wedge |
| Main colour | Burnished copper-orange |
| Secondary material | Dark gunmetal |
| Core colour | Electric ice blue |
| Surface identity | Heavy industrial military machinery |
| Visual balance | Broad shoulders with a projecting central prow |

### 12.2 Silhouette

The Iron Warden should look like a flying siege engine.

Its silhouette comprises:

- Two heavy angular upper engine housings.
- A connected central armoured spine.
- Broad stepped shoulder plates.
- Two downward-facing cannon pylons.
- A substantial pointed-but-blunt central prow.
- Negative-space cuts separating the central hull from weapon housings.
- The shape is approximately 1.25 times wider than tall.

The silhouette should suggest mechanical weight and forward pressure.

#### Avoid

- Rounded disc silhouettes.
- Smooth bird-like wings.
- Exposed organic eyes.
- Decorative fins without mechanical purpose.
- Thin fragile body proportions.
- A conventional rectangular tank viewed from above.
- An enlarged copy of the existing Lancer.
- The hull should have a strong downward-facing centreline.

### 12.3 Canvas composition

| Region | Suggested source-space placement |
|---|---|
| Central spine | X 185–327, Y 72–425 |
| Left engine | X 48–174, Y 58–205 |
| Right engine | X 338–464, Y 58–205 |
| Left shoulder | X 30–182, Y 160–315 |
| Right shoulder | X 330–482, Y 160–315 |
| Central reactor | Around X 256, Y 270 |
| Main prow | X 160–352, Y 285–455 |
| Cannon muzzles | Lower lateral positions |

These coordinates establish a common layout reference for modular assets, not mandatory final collision geometry.

### 12.4 Exact palette

#### Armour and structural materials

| Role | HEX |
|---|---|
| Outer separation | #171E2D |
| Deep mechanical recess | #202B3B |
| Structural shadow | #2D3B50 |
| Main gunmetal | #465970 |
| Lit gunmetal | #698098 |
| Upper-left steel bevel | #A4B6C6 |
| Dark burnt metal | #382D32 |

#### Copper-orange faction armour

| Role | HEX |
|---|---|
| Copper shadow | #743422 |
| Dark copper | #AB4D27 |
| Main copper-orange | #E67532 |
| Faction orange highlight | #FF9A3C |
| Lit armour edge | #FFB866 |
| Rare warm specular | #FFDA9E |

#### Reactor and energy

| Role | HEX |
|---|---|
| Reactor housing | #183A54 |
| Energy shadow | #21648D |
| Reactor body | #39A8DD |
| Reactor light | #69DAFA |
| Reactor centre | #D7F8FF |
| Critical heat | #FF6841 |

Orange defines the military faction.

Blue energy identifies internal machinery and vulnerable mechanisms.

The central reactor should not visually resemble a collectible.

### 12.5 Revision-specific appearance

#### Revision 1 — Patrol armour

- Compact main hull.
- Two medium shoulder blocks.
- Two simple frontal weapon barrels.
- Single-layer copper prow plate.
- Narrow blue reactor seam.
- No additional dorsal machinery.
- Visual impression: powerful but straightforward.

#### Revision 2 — Twin battery

- Replace compact cannon barrels with distinct twin assemblies.
- Extend both shoulders laterally.
- Add two additional recessed mechanical sockets.
- Increase copper plating around the central front.
- Add visible independent cannon joints.

Visual impression: a more heavily armed version of the same chassis.

#### Revision 3 — Furnace configuration

- Add a large central circular-industrial furnace aperture.
- Add reinforced cannon closures.
- Introduce segmented cooling panels.
- Add dark heat-resistant armour around the central spine.
- Increase the visible reactor-channel area.
- Visual impression: a mobile energy artillery platform.

#### Revision 4 — Siege configuration

- Add two additional heavy outer armour shoulders.
- Add paired furnace housings.
- Extend the rear propulsion assemblies.
- Add thick mechanical bracing around the central spine.
- Introduce heavy reinforced leading edges.
- Add two visible rear propulsion nodes.
- Preserve the original central prow silhouette.

Visual impression: the maximum military configuration of the Iron Warden.

Do not introduce a new signature colour for each revision.

Escalation should come from mass, equipment and silhouette complexity.

### 12.6 Weak-point art

The reactor comprises:

- A dark recessed mechanical cavity.
- A broad illuminated blue ring.
- Three interrupted metal clamps.
- A bright central energy aperture.
- Two asymmetric white-blue specular accents.
- During early phases, only a narrow portion is visible.

During the final core phase, the entire mechanism opens.

The armour seam should visibly direct attention toward the hidden energy source.

### 12.7 Damage and destruction

#### Armour damage

- Angular fracture lines following structural seams.
- Burnt darkened lower-right edges.
- Missing copper panels.
- Small intermittent blue electrical arcs.
- Short smoke emissions from disabled weapon sockets.

#### Destruction sequence

- Both engines lose stable illumination.
- Core pulses twice.
- Frontal armour releases.
- Warden separates around its centreline.
- Central reactor produces a compact expanding energy burst.
- Remaining heavy sections drift away as cosmetic debris.

The Iron Warden's destruction must feel heavier and more metallic than ordinary enemy explosions.

### 12.8 Modular asset list

| Asset | Purpose |
|---|---|
| boss_warden.svg | Persistent chassis |
| boss_warden_armor_front.svg | Initial central protection |
| boss_warden_armor_siege.svg | Revision 4 heavy exterior |
| boss_warden_battery_left.svg | Left cannon assembly |
| boss_warden_battery_right.svg | Right cannon assembly |
| boss_warden_furnace.svg | Central artillery assembly |
| boss_warden_furnace_twin.svg | Revision 4 artillery extension |
| boss_warden_thrusters.svg | Assault propulsion machinery |
| boss_warden_core.svg | Exposed reactor |
| boss_warden_damage.svg | Fracture and burnt-metal overlay |

All assets use the same 512 × 512 registration canvas.

### 12.9 Small-size acceptance

At 96 px:

- Central spine remains visible.
- Shoulder armour and cannon positions remain clear.
- Copper and blue materials remain distinct.

At 64 px:

- Recognizable broad siege wedge.
- Visible central prow.
- Distinct two-shoulder silhouette.
- Clearly different from the ordinary Lancer.

## 13. SVG art brief — The Myrath Broodforge

### 13.1 Primary asset

#### Asset: boss_hive.svg

| Property | Specification |
|---|---|
| Canvas | 512 × 512 |
| Orientation | DOWN |
| Main silhouette | Segmented crescent carrier fortress |
| Main colour | Deep violet-purple |
| Secondary colour | Bioluminescent green |
| Material | Layered biomechanical alloy |
| Surface identity | Interlocking mechanical manufacturing chambers |

### 13.2 Silhouette

The Broodforge must be immediately distinguishable from the Warden.

Where the Warden is angular and forward-heavy, the Broodforge is:

- Curved.
- Segmented.
- Broadly crescent-shaped.
- Internally hollow in selected regions.
- Built around a recessed production chamber.

#### Major silhouette elements

- A large rear curved carrier spine.
- Two forward-descending outer production arms.
- Multiple heavy overlapping violet shell plates.
- Three or four visible hatchery chambers.
- A central negative-space opening.
- A circular or rounded polygonal manufacturing core.
- Two lower mechanical mandible-like support structures.
- The support structures must remain visibly mechanical.

Avoid creating a face, animal mouth or recognizable insect character.

The intended impression is a vast autonomous orbital factory.

### 13.3 Canvas composition

| Region | Suggested placement |
|---|---|
| Rear carrier spine | X 102–410, Y 40–170 |
| Left outer arm | X 28–168, Y 125–385 |
| Right outer arm | X 344–484, Y 125–385 |
| Central production chamber | X 150–362, Y 155–370 |
| Left launch bay | X 70–170, Y 255–390 |
| Right launch bay | X 342–442, Y 255–390 |
| Lower support structures | X 120–392, Y 330–450 |

Use substantial negative-space cuts between the outer arms and production chamber.

The central assembly must remain visible even when all outer armour is intact.

### 13.4 Exact palette

#### Structural material

| Role | HEX |
|---|---|
| Outer separation | #1B1931 |
| Deep recess | #271F42 |
| Mechanical shadow | #382955 |
| Structural metal | #51406C |
| Lit metal | #76618D |
| Upper-left bevel | #AB9BC2 |

#### Violet shell

| Role | HEX |
|---|---|
| Shell shadow | #492958 |
| Dark violet | #643780 |
| Main shell | #8850BC |
| Faction purple | #B06CFF |
| Upper shell highlight | #CC99FF |
| Rare purple specular | #E7CDFF |

#### Manufacturing energy

| Role | HEX |
|---|---|
| Green energy housing | #153F42 |
| Energy shadow | #246459 |
| Main energy | #43B87E |
| Faction green | #7CF29A |
| High-energy centre | #B6FFD0 |
| Specular energy point | #E2FFEC |

Purple forms the external physical mass.

Green appears primarily inside manufacturing apertures, launch bays and exposed machinery.

A healthy fully armoured Broodforge should remain predominantly violet rather than green.

### 13.5 Surface construction

Each outer shell plate should use:

- A heavy dark underside.
- A large mid-value violet face.
- A short upper-left bevel.
- An interrupted structural seam.
- One or two functional recessed illumination marks.

Use fewer, larger plates rather than hundreds of decorative details.

Large crescent surfaces should be interrupted by clearly visible mechanical hinges.

The carrier must feel built from interlocking parts capable of independently opening and separating.

### 13.6 Revision-specific appearance

#### Revision 1 — Initial carrier

- Two main launch bays.
- Broad curved rear spine.
- Two forward support arms.
- Single dominant green production chamber.
- Three large exterior armour segments.
- The basic carrier silhouette is established immediately.

#### Revision 2 — Expanded incubator

- Add a rotating internal hatchery ring.
- Extend the lower launch structures.
- Add additional green chamber apertures.
- Add two visible mine-release sockets.
- Reinforce the central chamber.

The ship should appear capable of producing greater numbers of deployed systems.

#### Revision 3 — Fortress carrier

- Add thicker overlapping exterior shell plates.
- Extend lateral carrier arms.
- Add reinforced heavy launch cradles.
- Add a central diagonal energy emitter.
- Add visible support struts around the inner production core.
- The overall shape becomes wider and more enclosed.

#### Revision 4 — Sovereign carrier

- Add a second segmented armour mantle.
- Add two major reinforced hatchery assemblies.
- Add paired lattice beam emitters.
- Increase the rear spine's visual mass.
- Add upper lateral stabilizer chambers.
- Introduce visibly larger energy channels leading into the central core.

The final revision should feel like an orbital fortress without losing the crescent silhouette.

### 13.7 Launch bay animation

Recommended visual states:

| State | Appearance |
|---|---|
| Closed | Violet interlocking shutters |
| Opening | Shutters separate mechanically |
| Charged | Green recessed chamber brightens |
| Launching | Brief energy pulse behind departing craft |
| Recovering | Green light reduces |
| Destroyed | Dark open cavity with broken violet edges |

Do not represent launch bays as featureless circles.

Each should contain mechanical depth, segmented shutters and a recognizable internal production surface.

### 13.8 Exposed core

The manufacturing core is not simply a glowing orb.

It consists of:

- A large rounded polygonal green energy enclosure.
- Four violet retaining brackets.
- A dark central mechanical spindle.
- Two nested green energy channels.
- Small industrial clamps surrounding the energy source.

During the final phase, the retaining brackets detach or retract.

The core remains supported by damaged carrier structure, making the collapse visually believable.

### 13.9 Damage and destruction

#### Damage states

- Curved violet plates develop angular edge fractures.
- Green light escapes through damaged seams.
- Destroyed hatcheries become dark and inactive.
- One-sided mechanical damage causes restrained visual instability.
- Smoke emerges from manufacturing cavities.

#### Destruction sequence

- Hatchery shutters lose power.
- Green channels extinguish from outside inward.
- Exterior crescent sections separate.
- The central green mechanism contracts.
- The remaining chamber ruptures.
- Violet shell pieces drift outward.

The Broodforge should collapse in multiple stages rather than explode as one solid hull.

### 13.10 Modular asset list

| Asset | Purpose |
|---|---|
| boss_hive.svg | Persistent carrier structure |
| boss_hive_shell_outer.svg | Main violet armour |
| boss_hive_shell_fortress.svg | Reinforced revision armour |
| boss_hive_shell_sovereign.svg | Final carrier mantle |
| boss_hive_bay_left.svg | Left launch chamber |
| boss_hive_bay_right.svg | Right launch chamber |
| boss_hive_hatchery_ring.svg | Rotating internal hatchery |
| boss_hive_incubator.svg | Mine-release mechanism |
| boss_hive_lattice.svg | Energy beam machinery |
| boss_hive_core.svg | Central production chamber |
| boss_hive_damage.svg | Damage and broken-plate overlay |

### 13.11 Small-size acceptance

At 96 px:

- Main crescent structure remains obvious.
- Green production chamber remains clearly separated from purple shell.
- Two launch bays are readable.
- Major armour layers remain distinct.

At 64 px:

- Recognizable broad crescent silhouette.
- Visible central opening.
- Strong purple-green material identity.
- No confusion with Warden or ordinary Weaver geometry.

## 14. SVG art brief — Aurexion, the Stellar Heart

### 14.1 Primary asset

#### Asset: boss_final.svg

| Property | Specification |
|---|---|
| Canvas | 512 × 512 |
| Orientation | DOWN-facing mechanical architecture |
| Main silhouette | Broken concentric stellar containment crown |
| Main colour | Solar gold |
| Secondary material | Dark indigo-black machinery |
| Core colour | Incandescent white-gold |
| Supporting energy | Hot orange-red plasma |
| Visual identity | Artificial stellar engine of enormous scale |

The Stellar Heart should be the most memorable visual object in the game.

It must not look like a conventional spacecraft painted yellow.

Its identity is a captured miniature stellar phenomenon surrounded by a mechanical containment system.

### 14.2 Silhouette

Construct a layered circular structure with deliberately interrupted symmetry.

#### Major components

- A massive segmented outer containment crown.
- Four independent locking arms.
- A visible inner orbital ring.
- Two foundry extensions.
- A bright central stellar mass.
- Unequal radial mechanical projections.
- Short controlled solar plasma filaments.

The overall form may be circular, but it must not read as:

- A coin.
- A Star Core pickup.
- A conventional planet with a decorative ring.
- A perfectly symmetrical glowing sphere.
- A circular enemy spacecraft with wings attached.
- A friendly collectible energy orb.
- A flat sun icon with evenly distributed triangular rays.
- An oversized version of an ordinary enemy.
- A recognizable celestial character with facial features.

The Stellar Heart must feel like a **living stellar phenomenon contained inside a collapsing alien megastructure**.

Its identity comes from the contrast between three distinct silhouette layers:

1. A dense, unstable central stellar mass.
2. Broken mechanical containment structures.
3. Irregular outward-reaching plasma formations.

The containment structures should interrupt the circular outline at several points, establishing recognizable negative spaces.

Recommended silhouette characteristics:

- Three major containment crescents of unequal lengths.
- Six substantial mechanical anchor assemblies.
- An incomplete outer circumference.
- Two longer diagonal plasma extensions.
- A visibly disrupted lower containment section.
- A distinct central energy cavity.
- Unequal distances between individual armour sections.
- A clear downward-facing attack orientation despite the radial construction.

The lower portion of the silhouette must communicate where the most dangerous directed attacks originate.

The player should recognize the Stellar Heart even when its internal colour and surface details are removed.

---

### 14.3 Canvas composition

#### Primary asset specification

| Property | Specification |
|---|---|
| Primary asset | `boss_final.svg` |
| Canvas | 512 × 512 |
| Background | Transparent |
| Projection | Orthographic top-down |
| Orientation | Radial body with downward attack emphasis |
| Key light | Upper-left |
| Mechanical material | Ancient stellar-containment alloy |
| Energy material | Compressed stellar plasma |
| Main visual identity | Incandescent gold and white |
| Secondary identity | Dark violet containment machinery |
| Recommended pivot | 256, 256 |
| Primary readability test | 96 px |
| Minimum readability test | 64 px |

#### Composition zones

| Component | Approximate canvas region | Purpose |
|---|---|---|
| Central stellar cavity | Radius 0–54 | Primary vulnerable core |
| Inner plasma body | Radius 54–104 | Stellar energy mass |
| Inner containment frame | Radius 104–136 | Mechanical separation |
| Breakable containment plates | Radius 136–184 | Phase-specific shell structure |
| Outer anchor assemblies | Radius 184–220 | Distinctive mechanical silhouette |
| Plasma prominences | Radius 195–244 | Unstable energy extensions |
| Transparent safety margin | Remaining outer space | Prevent clipping |

These measurements describe visual composition rather than gameplay collision radii.

The actual collision and weak-point dimensions remain controlled by the authored encounter definition.

#### A. Central stellar cavity

The centre must not be a featureless white circle.

Construct it from:

- An irregular dark-gold compression boundary.
- A bright inner energy mass.
- Two or three overlapping plasma streams.
- A small near-white incandescent centre.
- A partially interrupted mechanical containment rim.

The brightest point should occupy no more than approximately 8–10% of the total canvas diameter.

This preserves contrast and prevents the entire centre from becoming visually indistinguishable.

The central cavity becomes progressively more visible as containment structures fail.

#### B. Inner plasma body

The plasma body is the visual connection between the mechanical shell and the vulnerable stellar core.

Use:

- Broad curved energy ribbons.
- Irregular overlapping plasma lobes.
- Two principal energy values.
- Restrained gold-white internal accents.
- Darker amber channels separating bright masses.

Avoid excessive thin, branching lightning details.

At gameplay resolution, the plasma body must read as a continuous energetic material rather than a cluster of unrelated particles.

#### C. Mechanical containment frame

The containment frame establishes the technological origin of the encounter.

Its design language should include:

- Heavy dark-violet structural material.
- Recessed blue-grey mechanical joints.
- Interrupted concentric rails.
- Large locking mechanisms.
- Broad bevelled plate surfaces.
- Narrow illuminated containment conduits.

The frame must appear physically capable of holding an extremely powerful stellar object.

It should look damaged and overloaded, but not randomly assembled.

#### D. Breakable containment plates

The plates form the most important phase-transition visual elements.

Each plate requires:

- A distinctive outer contour.
- A clearly visible separation from adjacent plates.
- A mechanical attachment point.
- A bright destruction seam.
- A darker underlying recess.
- A stable identity before and after damage.

Plate boundaries must remain recognizable when the entire asset is reduced to 96 px.

Do not represent separate gameplay plates through painted lines on a single inseparable body.

They must be independently removable visual components.

#### E. Outer anchor assemblies

Six large anchor assemblies establish the outer mechanical rhythm.

Each assembly consists of:

- A reinforced angular mounting block.
- A recessed central locking structure.
- A small illuminated conductor.
- A heavy outer bevel.
- An inward-facing containment connection.

The anchors should not all have identical dimensions.

Use three related structural designs distributed around the chassis to create controlled asymmetry.

An anchor must resemble structural machinery rather than an independent small spacecraft.

#### F. Plasma prominences

Plasma prominences are irregular releases of stellar material extending beyond the mechanical shell.

Recommended characteristics:

- Two large curved extensions.
- Three or four smaller contained energy tongues.
- Unequal lengths.
- Broad bases with tapered ends.
- Curved motion rather than straight radial spikes.

The longest extensions should favour upper-left and lower-right diagonal directions.

These elements should communicate instability without obscuring incoming projectiles.

Unless explicitly associated with an authored attack, plasma prominences are cosmetic and do not inflict contact damage.

#### G. Downward attack emphasis

Although the main body is radial, its lower region should establish a clear directional threat.

Include:

- A large broken containment opening near the bottom.
- Two angled mechanical guide structures.
- One concentrated energy channel.
- A visible aperture for major directed attack telegraphs.

This allows players to understand the orientation of the encounter without requiring an artificial arrow or permanent HUD indicator.

---

### 14.4 Exact palette

The Stellar Heart introduces a dedicated stellar colour identity.

Its principal colours are incandescent gold, pale white and deep violet.

The outer machinery should remain sufficiently dark to separate the bright plasma body from the Aurevex environment.

#### A. Containment machinery

| Role | HEX |
|---|---|
| Outer silhouette separation | `#17152B` |
| Deep mechanical recess | `#211E3D` |
| Lower-right structural shadow | `#302B50` |
| Main containment alloy | `#48436D` |
| Secondary mechanical surface | `#5D587F` |
| Lit mechanical plane | `#77749D` |
| Upper-left bevel | `#AAA9CC` |
| Rare metallic specular accent | `#D3D5EA` |

#### B. Ancient containment conduits

| Role | HEX |
|---|---|
| Inactive conductor | `#302D55` |
| Conductor shadow | `#4A3C81` |
| Active containment energy | `#8065D9` |
| Illuminated conduit | `#AB91FF` |
| Overloaded conduit | `#D5C5FF` |
| Peak containment discharge | `#EEE6FF` |

The violet containment energy should remain secondary to the stellar energy.

It must not become so visually dominant that the Stellar Heart appears to belong exclusively to the Lancer faction.

#### C. Stellar plasma

| Role | HEX |
|---|---|
| Deep plasma boundary | `#8B341E` |
| Compressed stellar shadow | `#B84920` |
| Outer plasma body | `#E96B25` |
| Main stellar orange | `#FF942B` |
| Main stellar gold | `#FFC443` |
| Illuminated plasma | `#FFE171` |
| Hot energy ribbon | `#FFF1A1` |
| Incandescent centre | `#FFF8D7` |
| Peak energy point | `#FFFDF2` |

#### D. Weak points and exposed core

| Role | HEX |
|---|---|
| Weak-point mechanical recess | `#392A35` |
| Inactive attachment housing | `#594052` |
| Vulnerable boundary | `#D96028` |
| Vulnerable surface | `#FFB73E` |
| Exposed weak-point centre | `#FFE98C` |
| Critical exposure accent | `#FFF8CF` |
| Broken attachment interior | `#241C31` |

#### E. Critical instability

| Role | HEX |
|---|---|
| Burned containment metal | `#392B39` |
| Deep structural fracture | `#5B302E` |
| Heated structural edge | `#B94B29` |
| Molten attachment point | `#F9792D` |
| Unstable plasma discharge | `#FFDA59` |
| Final compression point | `#FFFBE5` |

#### Palette hierarchy

| Visual component | Approximate initial visual coverage |
|---|---:|
| Dark containment machinery | 40% |
| Mid-value mechanical surfaces | 20% |
| Stellar orange and gold | 22% |
| Violet containment conduits | 8% |
| Pale incandescent energy | 6% |
| Bright highlights | 4% |

As the encounter progresses, the mechanical coverage decreases and stellar energy becomes more prominent.

During the final exposed state, the relative coverage may approach:

| Visual component | Approximate final visual coverage |
|---|---:|
| Remaining mechanical structure | 20% |
| Heated structural debris | 10% |
| Stellar orange and gold | 40% |
| Pale incandescent energy | 20% |
| Bright highlights | 10% |

These percentages are art-direction targets, not pixel-level requirements.

#### Colour restrictions

- Do not use pure white across large uninterrupted surfaces.
- Do not use large areas of fully saturated red as the primary energy colour.
- Do not introduce green organic surfaces.
- Do not give the stellar core a blue pickup-like glow.
- Do not use uniform yellow outlines around the entire asset.
- Do not represent physical armour and energy with identical values.
- Do not rely on additive blending alone to establish material identity.

The final encounter should remain readable when emissive presentation effects are disabled.

---

### 14.5 Revision and phase appearance

The Stellar Heart has a single encounter revision.

Its visual progression is communicated through damage, containment failure and increasing stellar exposure rather than separate revision models.

| Property | Specification |
|---|---|
| Boss ID | `final` |
| Revision | 1 |
| Chapter | 10 — `aurevex` |
| Base geometry | One shared stellar megastructure |
| Visual progression | Progressive containment failure |
| Reconstructed armour between phases | No |
| Persistent damage | Yes |
| Final appearance | Exposed unstable stellar core |

#### Phase appearance progression

The following seven visual states can be bound to the authored phase sequence. If the encounter uses six combat phases, the final critical appearance is activated within its last phase rather than creating an additional gameplay phase.

| Visual state | Containment appearance | Stellar appearance | Dominant visual cue |
|---|---|---|---|
| 1 — Contained | Outer shell substantially intact | Restricted central glow | Dark circular megastructure |
| 2 — Fractured | First major containment section removed | Thin plasma leakage | Visible structural opening |
| 3 — Destabilized | Additional shell gaps and damaged anchors | Wider orange energy channels | Asymmetric plasma movement |
| 4 — Overloaded | Several major plates missing | Large exposed plasma regions | Bright radial energy releases |
| 5 — Collapsing | Inner frame exposed | Broad gold-white stellar ribbons | Mechanical instability |
| 6 — Unbound | Most containment armour destroyed | Dominant stellar mass | Open central cavity |
| 7 — Critical | Only fragmented anchor structures remain | Near-white compressed central energy | Final instability |

Visual-state names are internal art-direction labels. They do not replace established phase names, localisation keys or gameplay phase identifiers.

#### State 1 — Contained

The opening presentation must establish the encounter's immense scale.

Visual characteristics:

- Complete primary silhouette.
- Nearly intact containment crescents.
- Six recognizable anchor assemblies.
- Restrained internal stellar motion.
- Stable violet mechanical conduits.
- Limited gold-white highlights.

The player should initially recognize a powerful artificial structure restraining a stellar phenomenon.

The central energy body should remain visible enough to establish the ultimate target.

#### State 2 — Fractured

Following the first major shell break:

- Remove the corresponding outer containment section.
- Reveal the darker underlying mechanical cavity.
- Add one pronounced orange plasma leak.
- Introduce a permanent heated edge around the break.
- Reduce illumination on disconnected conduits.

The missing component must remain absent for the rest of the encounter.

Avoid replacing the removed plate with an equally large explosion or persistent smoke cloud.

#### State 3 — Destabilized

At this stage, the containment system is visibly failing.

Add:

- A second significant structural opening.
- Uneven violet conduit illumination.
- Two separated heated structural regions.
- More visible internal plasma circulation.
- Small intermittent mechanical discharges.

The outline should now be noticeably asymmetric.

Remaining functional anchor assemblies must still be visually distinguishable from destroyed ones.

#### State 4 — Overloaded

The mechanical system can no longer distribute stellar pressure evenly.

Visual changes:

- Larger sections of the inner plasma body become visible.
- Remaining outer plates develop pronounced illuminated fractures.
- The upper-left mechanical rim becomes interrupted by heated damage.
- Plasma ribbons extend through broken structure gaps.
- The lower attack aperture becomes more prominent.

This is the point at which the entity should begin to read as a stellar phenomenon rather than a conventional mechanical opponent.

#### State 5 — Collapsing

The inner frame now carries most of the remaining containment load.

Visual characteristics:

- Substantial reduction in outer machinery.
- Exposed inner mechanical supports.
- Larger incandescent energy channels.
- Slow irregular alignment changes between remaining structural components.
- Small outward-moving fragments of heated alloy.

Cosmetic mechanical movement must never displace gameplay weak points independently of their registered simulation positions.

#### State 6 — Unbound

The stellar mass becomes the primary silhouette.

Visual characteristics:

- Most outer containment structures absent.
- Only major structural anchors and interrupted rails remain.
- Greater variation in the stellar boundary.
- Plasma prominences extend beyond the original outer frame.
- The central cavity remains permanently visible.
- Violet containment energy is weak or almost entirely extinguished.

The player should clearly understand that the original containment system has failed.

#### State 7 — Critical

The final appearance represents imminent stellar collapse.

Visual characteristics:

- A reduced, highly compressed central energy mass.
- Bright gold-white interior.
- Deep orange compression boundary.
- Fragmented dark mechanical remains.
- Short, irregular pulses propagating through the plasma body.
- A clearly visible central vulnerability.

The critical state must not become a featureless white disc.

Maintain at least three visible value regions:

1. Dark structural remains.
2. Saturated orange-gold plasma.
3. Pale incandescent centre.

#### Persistent visual-state rules

- Destroyed armour never visually regenerates.
- A later phase may increase plasma brightness but cannot restore disconnected conduits.
- Damage effects must follow the authoritative encounter state.
- Reloading a checkpoint or restoring an encounter state must reproduce the corresponding missing components.
- Cosmetic particles cannot determine whether a shell remains active.
- The visible weak-point state must always correspond to its actual damage eligibility.

---

### 14.6 Weak-point art

#### Design objective

The player must be able to distinguish four conditions without reading explanatory text:

1. Protected structure.
2. Active breakable weak point.
3. Destroyed containment component.
4. Exposed stellar core.

These conditions require different geometry as well as different colours.

#### A. Protected containment component

Visual characteristics:

- Opaque dark-violet mechanical plate.
- Complete reinforced edge.
- Closed central locking mechanism.
- Restrained violet conductor.
- No visible gold-white interior.

A protected component should communicate physical resistance rather than an invisible immunity field.

#### B. Active breakable weak point

Visual characteristics:

- Retracted locking assembly.
- Visible recessed gold energy cavity.
- Two short inward-facing mechanical brackets.
- A bright, interrupted vulnerability boundary.
- One restrained breathing pulse.

Recommended active weak-point composition:

| Component | Approximate proportion |
|---|---:|
| Mechanical housing | 45% |
| Recessed dark separation | 15% |
| Gold vulnerable surface | 30% |
| Pale central highlight | 10% |

The vulnerable region should remain visually identifiable even if its glow animation is temporarily disabled.

#### C. Damaged weak point

Damage escalation should use a maximum of three main visual thresholds.

| Remaining component HP | Visual condition |
|---|---|
| Above 60% | Intact active weak point |
| 30–60% | One major fracture and partial conductor failure |
| Below 30% | Multiple visible structural cracks and heated locking edges |
| 0% | Component detached or permanently broken |

Cracks should converge around mechanical stress points.

Avoid covering the weak point with dense random scratches.

#### D. Destroyed weak point

Once destroyed:

- Remove the bright vulnerable centre.
- Expose an irregular dark mechanical cavity.
- Retain two visibly broken attachment edges.
- Add one short-lived heated discharge.
- Disable the associated active targeting cue.
- Prevent further hit flashes on the removed component.

Destroyed weak points must never resemble available targets.

#### E. Exposed stellar core

The exposed core requires a stronger visual distinction than ordinary plate weak points.

Construct it from:

- A broad dark-amber boundary.
- An irregular gold energy mass.
- Two curved compression channels.
- A bright pale-yellow interior.
- A small near-white central point.
- Broken mechanical framing that directs attention inward.

The exposed core does not require a permanently drawn crosshair.

Its visual hierarchy should communicate vulnerability through contrast, framing and material separation.

#### Weak-point readability matrix

| Condition | Geometry | Colour | Motion |
|---|---|---|---|
| Protected | Closed reinforced plate | Dark violet | Minimal |
| Active | Open mechanical lock | Gold | Slow pulse |
| Damaged | Cracked attachment | Amber and gold | Intermittent discharge |
| Destroyed | Empty broken cavity | Dark desaturated metal | None |
| Exposed core | Large open energy cavity | Gold-white | Controlled compression |

#### Telegraph separation

Weak-point presentation must not conflict with attack preparation.

| Information | Presentation language |
|---|---|
| Vulnerability | Localized inward pulse |
| Attack preparation | Directional energy accumulation |
| Shell destruction | Outward structural separation |
| Temporary invulnerability | Closed or contracting containment geometry |
| Critical instability | Whole-body compression pulse |

Do not use the same visual effect for an incoming attack and an opportunity to deal damage.

#### Suggested weak-point assets

| Asset | Canvas | Purpose |
|---|---|---|
| `boss_final_lock_closed.svg` | 128 × 128 | Protected mechanical lock |
| `boss_final_lock_open.svg` | 128 × 128 | Vulnerable attachment |
| `boss_final_lock_damaged.svg` | 128 × 128 | Critical attachment damage |
| `boss_final_lock_broken.svg` | 128 × 128 | Destroyed attachment cavity |
| `boss_final_core_exposed.svg` | 512 × 512 | Final exposed stellar core |

The 128 × 128 lock assets are reusable modular details. Their placement is controlled by the main boss assembly.

---

### 14.7 Damage and destruction

#### A. Ordinary damage feedback

The Stellar Heart should respond to damage without repeatedly flashing its entire surface.

| Damage event | Presentation |
|---|---|
| Protected shell hit | Small metallic impact and short violet spark |
| Valid plate damage | Localized warm-white impact |
| Weak-point hit | Short gold contraction |
| Critical plate damage | Heated structural edge and visible crack |
| Core hit | Small inward plasma disturbance |
| Heavy radial damage | Wider localized energy ripple |

Recommended ordinary hit-flash duration: 0.05–0.08 seconds.

The flash should affect the struck component rather than the complete stellar body.

Do not obscure enemy projectiles during continuous player fire.

#### B. Shell-break presentation

Every destroyed major containment section should produce a recognizable mechanical failure.

Recommended presentation timeline:

| Relative time | Visual action |
|---|---|
| 0.00 s | Final fracture appears at the damaged component |
| 0.08 s | Mechanical locking points discharge |
| 0.18 s | The affected plate begins separating |
| 0.32 s | Major attachment breaks |
| 0.50 s | Plate moves away from the central body |
| 0.70 s | Underlying plasma expands into the opening |
| 0.90 s | Remaining structural edges settle into damaged appearance |
| 1.10 s | Residual sparks and small particles fade |

This is a presentation timeline within the authored phase-transition window.

It must not introduce additional simulation invulnerability or extend an already defined phase transition.

The gameplay layer controls when:

- The shell is destroyed.
- Its collision is removed.
- The phase changes.
- Rewards are released.
- The next attack becomes eligible.
- The player can damage the next target.

#### Shell debris

Large mechanical pieces should:

- Move away from the stellar centre.
- Rotate slowly.
- Lose brightness as they travel.
- Remain visually behind active projectiles.
- Fade before becoming persistent screen clutter.

Unless separately authored as physical hazards, broken armour pieces are cosmetic.

They do not:

- Damage players.
- Generate asteroid children.
- Occupy enemy slots.
- Grant additional destruction score.
- Drop extra pickups.
- Generate Nova Salvage.

#### C. Plasma instability

The degree of instability increases throughout the encounter.

| Encounter condition | Plasma behaviour |
|---|---|
| Containment intact | Slow internal circulation |
| First structural opening | One short directional leak |
| Multiple shell failures | Wider uneven plasma movement |
| Inner structure exposed | Broad curved energy streams |
| Final core exposed | Repeated compression and expansion |
| Fatal damage | Rapid contraction toward the centre |

The plasma boundary may visually expand slightly, but its decorative movement must not silently enlarge the gameplay collision region.

#### D. Critical damage state

When the final vulnerable core reaches its authored critical threshold:

- Increase the contrast between the core and the surrounding machinery.
- Dim remaining inactive structural conduits.
- Add two broad dark-amber compression channels.
- Introduce short gold-white pulses.
- Reduce decorative smoke near the central weak point.
- Preserve projectile and attack telegraph visibility.

The final state should feel more dangerous through deliberate visual rhythm, not simply greater screen brightness.

#### E. Final destruction sequence

The destruction of the Stellar Heart is the campaign's largest visual payoff.

It should communicate three successive events:

1. Mechanical containment failure.
2. Stellar compression.
3. Controlled energy release and stabilization.

The sequence should not resemble an ordinary enemy explosion enlarged to fill the playfield.

Use a dedicated presentation sequence synchronized to the authoritative defeat state.

##### Proposed destruction timeline

The following 7.5-second presentation can be fitted to the established final defeat sequence without changing its gameplay resolution rules.

| Time | Stage | Presentation |
|---|---|---|
| 0.00–0.40 s | Fatal interruption | Final core contracts; attack emitters extinguish |
| 0.40–1.20 s | Last mechanical failure | Remaining locks discharge in sequence |
| 1.20–2.10 s | Structural disintegration | Surviving containment anchors break away |
| 2.10–3.20 s | Stellar contraction | Plasma mass draws inward toward the centre |
| 3.20–3.70 s | Compression pause | A small intense stellar point remains |
| 3.70–4.50 s | Primary release | Large expanding gold-white energy wave |
| 4.50–5.60 s | Secondary release | Softer concentric amber and violet energy ripples |
| 5.60–6.60 s | Dissipation | Remaining structural silhouettes fade into heated debris |
| 6.60–7.50 s | Stabilization | Background illumination settles and the safe reward presentation remains visible |

The sequence is presentation-only after the authoritative fatal resolution.

It must not add another vulnerable phase or require additional player damage.

##### Stage 1 — Fatal interruption

Immediately communicate that the player has successfully defeated the target.

- Disable all active attack-emitter illumination.
- Stop directional firing telegraphs.
- Collapse the bright central cavity slightly.
- Remove active targeting markers.
- Briefly dim the entire mechanical structure.
- Stop ordinary damage-hit responses.

Avoid a prolonged period in which the defeated entity appears capable of firing again.

##### Stage 2 — Last mechanical failure

Remaining containment locks fail in rapid succession.

Use:

- Three to six small mechanical discharge effects.
- Short outward fragments.
- Violet conduit shutdown.
- Large structural separation.
- A controlled descending mechanical sound.

The separation should follow the existing assembly geometry.

Do not generate unrelated debris from empty regions.

##### Stage 3 — Stellar contraction

The outer plasma body compresses toward the centre.

Recommended visual progression:

- Reduce prominence length.
- Draw curved energy ribbons inward.
- Shrink the main plasma mass.
- Increase central contrast.
- Decrease surrounding decorative particles.

The central point should become brighter while the total illuminated screen area becomes smaller.

This creates anticipation without relying on repeated full-screen flashes.

##### Stage 4 — Compression pause

A short visual pause establishes contrast before the primary release.

At the smallest visible state:

- The core remains near-white.
- A thin gold boundary surrounds it.
- The remaining machinery appears dark and inactive.
- Only minimal outward motion remains.

The pause should last approximately 0.5 seconds.

Avoid a complete white or black screen.

##### Stage 5 — Primary energy release

The primary release should use an expanding ring rather than a large opaque circular overlay.

Recommended construction:

- A narrow near-white leading edge.
- A broader pale-gold inner band.
- An amber secondary boundary.
- A transparent interior.
- A small number of uneven energy fragments.

The wave expands beyond the playfield and fades.

It must not resemble a harmful projectile ring.

Its direction, colour treatment and lack of collision must clearly communicate victory.

##### Stage 6 — Secondary energy release

Two softer expanding rings follow the primary release.

| Ring | Colour family | Relative intensity |
|---|---|---:|
| Primary | Gold-white | 100% |
| Secondary | Warm amber | 55% |
| Residual containment | Pale violet | 30% |

Keep these effects behind the player ships and reward pickups.

The secondary releases should suggest that the surrounding stellar environment is returning to equilibrium.

##### Stage 7 — Stabilization

The remaining stellar environment settles into a calmer state.

- Remove offensive visual elements.
- Fade residual mechanical fragments.
- Restore ordinary background contrast.
- Reduce particle density.
- Present the established victory rewards.
- Preserve sufficient visibility for reward collection and campaign completion presentation.

The final visual impression should be one of release and achievement rather than continued danger.

#### F. Defeat-state safety

Once fatal defeat has been committed by gameplay:

- No additional boss attacks may begin.
- No pending attack may produce a delayed damaging projectile.
- No decorative plasma wave may damage a player.
- No detached armour piece may acquire gameplay collision.
- No additional shell-break reward may be duplicated.
- No second defeat event may be emitted.
- No presentation duration may change the authoritative victory result.

The existing simultaneous player-death arbitration remains authoritative.

#### G. Photosensitivity and reduced-effects mode

The final destruction sequence requires an accessible reduced-effects presentation.

| Effect | Standard | Reduced effects |
|---|---|---|
| Local impact flashes | Normal | Reduced intensity |
| Mechanical discharges | Multiple short effects | Fewer grouped effects |
| Screen shake | Short controlled impulses | Disabled or minimal |
| Stellar compression | Full motion | Reduced motion amplitude |
| Primary energy ring | Full presentation | Lower luminance and opacity |
| Secondary rings | Two | One |
| Particle density | Full | Approximately 35% |
| Full-screen white overlay | None | None |

Avoid rapid alternating full-screen luminance changes.

The defeat sequence must remain recognizable when screen shake, bloom-like presentation effects and high-density particles are disabled.

---

### 14.8 Modular asset list for `boss_final.svg`

The Stellar Heart should be constructed as a modular assembly rather than a single flattened image containing every possible damage state.

#### Primary assembly assets

| Asset | Canvas | Purpose | Priority |
|---|---|---|---|
| `boss_final.svg` | 512 × 512 | Primary structural chassis and intact reference composition | P0 |
| `boss_final_inner_frame.svg` | 512 × 512 | Inner containment structure | P0 |
| `boss_final_stellar_body.svg` | 512 × 512 | Main stellar plasma mass | P0 |
| `boss_final_core.svg` | 512 × 512 | Contained central energy cavity | P0 |
| `boss_final_core_exposed.svg` | 512 × 512 | Fully exposed vulnerable core | P0 |
| `boss_final_core_critical.svg` | 512 × 512 | Critically unstable core appearance | P1 |

#### Containment shell assets

| Asset | Canvas | Purpose | Priority |
|---|---|---|---|
| `boss_final_shell_a.svg` | 512 × 512 | First major containment crescent | P0 |
| `boss_final_shell_b.svg` | 512 × 512 | Second major containment crescent | P0 |
| `boss_final_shell_c.svg` | 512 × 512 | Third major containment crescent | P0 |
| `boss_final_anchor_a.svg` | 512 × 512 | Heavy primary anchor assembly | P0 |
| `boss_final_anchor_b.svg` | 512 × 512 | Secondary anchor assembly | P0 |
| `boss_final_anchor_c.svg` | 512 × 512 | Reinforced lower anchor assembly | P0 |
| `boss_final_inner_lock.svg` | 512 × 512 | Final internal containment assembly | P1 |
| `boss_final_lower_aperture.svg` | 512 × 512 | Directed attack aperture | P0 |

The three anchor designs may be instantiated in six placements.

Their orientation and upper-left illumination must remain consistent after placement.

If rotating an asset would produce visibly incorrect lighting, provide a separately lit orientation or an approved presentation-layer lighting treatment.

#### Weak-point assets

| Asset | Canvas | Purpose | Priority |
|---|---|---|---|
| `boss_final_lock_closed.svg` | 128 × 128 | Protected lock | P0 |
| `boss_final_lock_open.svg` | 128 × 128 | Active vulnerable lock | P0 |
| `boss_final_lock_damaged.svg` | 128 × 128 | Damaged vulnerable lock | P1 |
| `boss_final_lock_broken.svg` | 128 × 128 | Destroyed lock cavity | P0 |
| `boss_final_socket_burned.svg` | 128 × 128 | Permanent heated attachment damage | P1 |

#### Damage overlays

| Asset | Canvas | Purpose | Priority |
|---|---|---|---|
| `fx_final_shell_cracks_a.svg` | 512 × 512 | First shell fracture pattern | P1 |
| `fx_final_shell_cracks_b.svg` | 512 × 512 | Second shell fracture pattern | P1 |
| `fx_final_shell_cracks_c.svg` | 512 × 512 | Third shell fracture pattern | P1 |
| `fx_final_inner_frame_damage.svg` | 512 × 512 | Exposed structural damage | P1 |
| `fx_final_conduit_failure.svg` | 512 × 512 | Disconnected containment energy | P1 |
| `fx_final_molten_edges.svg` | 512 × 512 | Heated remaining attachment edges | P1 |

#### Plasma and energy assets

| Asset | Canvas | Purpose | Priority |
|---|---|---|---|
| `fx_final_plasma_ribbon_a.svg` | 512 × 512 | Broad internal plasma stream | P0 |
| `fx_final_plasma_ribbon_b.svg` | 512 × 512 | Secondary curved plasma stream | P0 |
| `fx_final_plasma_prominence_a.svg` | 512 × 512 | Major external energy extension | P1 |
| `fx_final_plasma_prominence_b.svg` | 512 × 512 | Secondary external energy extension | P1 |
| `fx_final_plasma_leak.svg` | 256 × 256 | Localized energy leakage | P1 |
| `fx_final_compression.svg` | 512 × 512 | Core compression presentation | P1 |
| `fx_final_energy_ring.svg` | 512 × 512 | Expanding destruction energy ring | P0 |

#### Attack telegraph assets

| Asset | Canvas | Purpose | Priority |
|---|---|---|---|
| `fx_final_emitter_charge.svg` | 128 × 128 | Localized firing-source charge | P0 |
| `fx_final_beam_aperture.svg` | 256 × 256 | Major directed beam preparation | P0 |
| `fx_final_radial_charge.svg` | 512 × 512 | Radial attack preparation | P0 |
| `fx_final_anchor_charge.svg` | 128 × 128 | Active mechanical emitter preparation | P1 |
| `fx_final_attack_origin.svg` | 128 × 128 | Energy projectile emission point | P1 |

Directional targeting lines, beam geometry and gameplay danger zones should be rendered by the presentation layer using authoritative attack parameters.

They should not be permanently painted into the boss SVG.

#### Destruction assets

| Asset | Canvas | Purpose | Priority |
|---|---|---|---|
| `fx_final_debris_large_a.svg` | 256 × 256 | Large curved structural fragment | P1 |
| `fx_final_debris_large_b.svg` | 256 × 256 | Broken anchor fragment | P1 |
| `fx_final_debris_small_a.svg` | 128 × 128 | Small dark mechanical debris | P2 |
| `fx_final_debris_small_b.svg` | 128 × 128 | Heated mechanical debris | P2 |
| `fx_final_stellar_point.svg` | 128 × 128 | Maximum compression point | P1 |
| `fx_final_release_secondary.svg` | 512 × 512 | Secondary release ring | P2 |
| `fx_final_residual_energy.svg` | 256 × 256 | Dissipating stellar energy | P2 |

#### Recommended rendering order

Back to front:

| Layer | Content |
|---:|---|
| 1 | Aurevex environment and distant stellar atmosphere |
| 2 | Rear cosmetic plasma prominences |
| 3 | Rear containment structure |
| 4 | Stellar plasma body |
| 5 | Internal energy ribbons |
| 6 | Central stellar cavity |
| 7 | Inner containment frame |
| 8 | Active outer shell components |
| 9 | Outer anchor assemblies |
| 10 | Local weak-point geometry |
| 11 | Damage and fracture overlays |
| 12 | Front plasma leakage |
| 13 | Attack preparation effects |
| 14 | Active gameplay projectiles and hazards |
| 15 | Player ships and immediate player effects |
| 16 | Encounter HUD and localized banners |

Reward pickups must remain sufficiently prominent over cosmetic effects.

Gameplay projectiles must never be hidden behind opaque decorative plasma.

#### Asset registration rules

- All 512 × 512 assembly layers use the same origin.
- Main assembly pivot remains at 256, 256.
- Shell removal must not require repositioning the entire boss.
- Weak-point attachments use authored local offsets.
- Non-interactive energy extensions do not define collision.
- Transparent areas contribute no gameplay information.
- Asset loading failures must not disable gameplay weak points.
- The procedural fallback must reproduce the essential silhouette and vulnerable regions.

#### SVG production restrictions

Every proposed asset must conform to the established pipeline:

- Transparent background.
- Inline attributes only.
- No embedded CSS.
- No scripts.
- No text elements.
- No externally embedded images.
- No SVG filters.
- No dependency on external fonts.
- No runtime SVG animation requirements.
- No raster texture dependency.
- Consistent upper-left mechanical key light.

Visible glow must be approximated through deliberately layered vector shapes, with optional additional presentation effects supplied by `app::GameScene`.

#### Production optimization

The initial playable implementation does not require every P1 or P2 asset.

Minimum P0 composition:

- Main chassis.
- Inner frame.
- Stellar body.
- Contained core.
- Exposed core.
- Three containment crescents.
- Three reusable anchor designs.
- Closed, open and broken weak-point states.
- Directed attack aperture.
- Two internal plasma ribbons.
- Required attack preparation indicators.
- Primary destruction ring.

Procedural particles and geometric presentation may temporarily replace lower-priority overlays.

Do not delay gameplay validation for purely cosmetic debris variations.

---

### 14.9 Small-size acceptance

The Stellar Heart is intended to appear substantially larger than an ordinary enemy during actual gameplay.

Nevertheless, its identity must survive reduction to 96 px and 64 px for:

- Encounter introduction graphics.
- Internal development previews.
- Asset browsers.
- Chapter presentation.
- Reduced-scale gameplay testing.
- Potential future collection or encounter-summary interfaces.

#### A. Acceptance at 96 px

At 96 × 96, the viewer must immediately recognize:

- An unstable stellar mass.
- A dark mechanical containment structure.
- An incomplete circular silhouette.
- At least three major containment components.
- A visible central energy cavity.
- Distinct mechanical and plasma materials.
- A downward-facing major attack aperture.
- At least one recognizable active weak point when applicable.

Minimum expected readability:

| Feature | Requirement at 96 px |
|---|---|
| Outer structural silhouette | Immediately recognizable |
| Main containment crescents | Individually distinguishable |
| Mechanical anchor groups | At least four recognizable structural masses |
| Stellar interior | Three distinct energy values |
| Active weak point | Clear localized opening |
| Damaged structure | At least one visible major fracture |
| Central core | Distinct from surrounding energy |
| External plasma extensions | Visible without obscuring body |

Fine mechanical seams may disappear at this size.

The loss of minor decorative details is acceptable if the major material and gameplay hierarchy remains intact.

#### B. Acceptance at 64 px

At 64 × 64, only the essential identity is required.

The viewer must still recognize:

- A bright stellar centre.
- Dark fragmented surrounding machinery.
- An irregular radial silhouette.
- At least two large structural interruptions.
- A visible difference between intact and exposed states.
- A clear distinction from a collectible pickup.

Minimum expected readability:

| Feature | Requirement at 64 px |
|---|---|
| Overall silhouette | Strong and distinct |
| Stellar core | Immediately visible |
| Mechanical containment | Dark, clearly separated structure |
| Main shell gaps | At least two readable interruptions |
| Plasma material | Gold-orange energy mass |
| Critical damage | Obvious loss of containment |
| Tiny fasteners | Not required |
| Small secondary cracks | Not required |
| Individual decorative conduits | Not required |

#### C. Black-silhouette test

Render the visible solid structure as a single black silhouette.

The result must not resemble:

- A perfect circle.
- A coin.
- A Star Core.
- A standard enemy ship.
- A flower with uniform petals.
- A conventional sun icon.

The asymmetry of the containment machinery and the interrupted circumference must remain evident.

#### D. Greyscale test

Convert the primary asset to greyscale.

The following regions must remain distinct:

1. Deep mechanical recesses.
2. Main containment alloy.
3. Illuminated mechanical bevels.
4. Main stellar energy body.
5. Bright central energy mass.

If shell boundaries disappear in greyscale, the asset requires additional value separation rather than increased colour saturation.

#### E. Damage-state comparison test

Display the following three states side by side:

- Initial containment.
- Mid-encounter structural failure.
- Final exposed core.

At 96 px, the player should identify their correct progression without labels.

At 64 px, the initial and final states must remain unmistakably different.

#### F. Gameplay-background test

Evaluate against:

- Deep-space dark backgrounds.
- Blue-grey asteroid environments.
- Purple energy environments.
- Bright orange stellar backgrounds.
- The approved Aurevex environment at maximum intended intensity.

The most difficult condition is the bright stellar background.

If the plasma body visually merges with Aurevex:

1. Strengthen the dark mechanical boundary.
2. Increase local background separation.
3. Reduce non-essential background luminance.
4. Reduce decorative plasma intensity.
5. Preserve vulnerable-core contrast.

Do not solve the problem by adding an oversized solid black outline around the complete entity.

#### G. Attack readability test

During a representative high-pressure attack:

- Enemy projectiles remain visible over the stellar surface.
- Beam preparation remains distinguishable from ordinary plasma motion.
- Vulnerable regions remain identifiable.
- Cosmetic particles do not conceal collision threats.
- Player projectiles remain distinguishable from hostile fire.
- Both co-op players remain visible.
- The segmented health display remains readable.
- Reduced-effects mode preserves every essential warning.

The final asset fails approval if its visual spectacle compromises ordinary survival decisions.

---

## 15. Production risks and open questions

### 15.1 Combat design risks

| Risk | Severity | Mitigation |
|---|---|---|
| Later encounters become excessive HP sponges | High | Validate practical damage output across all five weapons and eleven power levels |
| Repeated revisions feel like duplicated encounters | High | Require meaningful changes to phase composition, attack sequencing and armour layout |
| Breakable shells create excessive downtime | High | Limit transition duration and preserve visible progression |
| Phase rewards become impossible to collect safely | High | Provide protected collection intervals and predictable delivery positions |
| Co-op damage output trivializes early encounters | Medium | Validate the fixed 1.55× HP multiplier against actual combined damage |
| Eclipse encounters become unavoidable projectile walls | High | Validate attack overlap and enforce shot reservations |
| Sweeping beams generate unavoidable movement traps | High | Require readable warning, reachable escape lanes and non-overlapping lethal timing |
| Summoned enemies dominate the primary encounter | Medium | Cap simultaneous summons and prioritize essential attack reservations |
| Large visual effects obscure hostile projectiles | High | Enforce presentation-layer ordering and reduced-effects support |
| Final encounter becomes endurance without meaningful variation | High | Maintain distinct tactical identities across phases |

### 15.2 Reward and progression risks

| Risk | Severity | Mitigation |
|---|---|---|
| Ordinary relief stacks with encounter-specific relief | High | Use one authoritative encounter relief allocation |
| Co-op relief pickups are collected by the wrong player | High | Preserve owner-only pickup enforcement |
| Phase rewards create unintended random-drop overflow | Medium | Maintain independent explicit-reward accounting |
| Shell destruction grants duplicate score | High | Track each component's resolved state |
| Excess damage unintentionally skips required phases | High | Enforce authored phase-boundary damage handling |
| Final rewards disappear during victory presentation | Medium | Preserve pickup visibility and safe collection handling |
| Nova Bomb bypasses protected encounter geometry | High | Apply authored vulnerability and damage eligibility rules |
| Summoned enemies become an unlimited salvage source | Medium | Respect encounter-specific salvage eligibility and budgets |

### 15.3 Technical risks

| Risk | Severity | Mitigation |
|---|---|---|
| Ordinary chapter HP scaling is accidentally applied to encounter HP | High | Isolate the fixed encounter scaling calculation |
| Revision references resolve to incorrect definitions | High | Validate all nine campaign encounter references at load |
| Enemy-shot operating budget exceeds 104 | High | Reserve complete attack patterns before committing fire |
| Summon creation exceeds active entity budgets | High | Apply admission checks before spawning |
| Shell state differs between gameplay and presentation | High | Render from authoritative component state |
| Phase transition emits duplicate events | High | Make each phase transition atomic and idempotent |
| Fatal damage and player death produce inconsistent outcomes | High | Use deterministic same-step arbitration |
| Defeat presentation delays authoritative campaign progression | Medium | Separate gameplay outcome and presentation lifecycle |
| Mechanical anchor art rotates incorrectly under fixed lighting | Medium | Use separately lit variants or approved presentation treatment |
| Missing SVG assets prevent encounter completion | High | Maintain procedural fallbacks |
| Missing external configuration breaks campaign loading | High | Provide equivalent built-in defaults |
| Event additions change existing numeric values | High | Append after the complete accepted event registry |
| Persian encounter text exceeds HUD width | Medium | Validate localized text with actual font shaping |

### 15.4 Art-production risks

| Risk | Severity | Mitigation |
|---|---|---|
| Warden revisions differ only through recolouring | High | Use progressively added armour and weapon geometry |
| Hive becomes visually indistinguishable from ordinary formations | Medium | Preserve recognizable carrier silhouette and deployment bays |
| Stellar Heart resembles an oversized pickup | High | Emphasize irregular structural containment and negative space |
| Weak points are visible only through colour changes | High | Require open and closed mechanical geometry |
| Damage overlays create excessive SVG complexity | Medium | Prioritize major fractures and reuse modular assets |
| Repeated asset layers create excessive rendering cost | Medium | Cache static combinations where appropriate |
| Stellar background and final core merge visually | High | Preserve dark structural separation |
| Boss scale obscures playable space | High | Validate actual occupied collision footprint independently of decorative effects |

---

### 15.5 Open questions for playtesting

#### A. Encounter duration

The existing campaign architecture establishes the following duration targets:

| Encounter category | Target duration |
|---|---:|
| Standard chapter-ending encounter | 60–120 s |
| Final encounter | 150–240 s |

Validate these targets using the actual weapon system rather than theoretical maximum damage.

For every encounter revision, measure:

- Minimum expected entry power.
- Intended chapter entry power.
- Maximum available weapon power.
- Average firing uptime.
- Time lost to overheating.
- Time spent unable to damage the current target.
- Time spent repositioning.
- Time spent handling summons.
- Effective damage per second.
- Total encounter duration.

If an encounter consistently exceeds its duration target, investigate vulnerability uptime and attack overlap before reducing authored HP.

#### B. Phase pacing

A phase should last long enough for the player to understand its new behaviour.

It should not continue so long that the same pattern becomes repetitive.

Recommended evaluation:

| Observed behaviour | Possible adjustment |
|---|---|
| Phase ends before its characteristic attack begins | Review phase HP distribution or attack opening time |
| Identical pattern repeats excessively | Increase pattern variation or shorten phase |
| Long periods without valid damage opportunities | Increase vulnerability uptime |
| Players cannot identify phase changes | Strengthen mechanical separation and transition cues |
| Players miss most phase rewards | Improve reward delivery safety |
| Later phases feel easier than earlier phases | Review attack combinations rather than automatically increasing speed |

#### C. Weapon balance

Each of the five player weapons should offer a viable approach.

| Weapon | Intended encounter advantage |
|---|---|
| Pulse Repeater | Reliable precision and sustained weak-point damage |
| Nova Scatter | Strong coverage against wide targets and nearby summons |
| Prism Lance | Aligned component pressure and permitted penetration |
| Cinder Mortar | Clustered targets and permitted splash opportunities |
| Arc Coil | Management of summons and connected valid targets |

No weapon should automatically damage every overlapping shell component through a single unrestricted attack.

Conversely, no ordinary weapon should become functionally unusable because a particular encounter demands an unavailable counter.

#### D. Co-op pressure

Validate the fixed co-op HP multiplier under the following conditions:

- Two players at expected power.
- Two players at maximum power.
- One experienced and one inexperienced player.
- One player temporarily unavailable.
- Both players using the same weapon.
- Complementary weapon combinations.
- One player repeatedly overheating.
- One player concentrating exclusively on summons.

The objective is cooperative pressure rather than simply doubling projectile density.

Co-op encounters should preserve sufficient independent movement space for both ships.

#### E. Nova Bomb interaction

When Phase 6b becomes available, measure:

- Whether a bomb meaningfully reduces immediate projectile pressure.
- Whether its radial damage respects protected layers.
- Whether a bomb can unintentionally duplicate component damage.
- Whether activating a bomb during a transition creates contradictory state.
- Whether consecutive bombs trivialize meaningful phase mechanics.
- Whether boss-wave summons generate excessive replacement salvage.

The encounter must remain fully functional when Phase 6b is disabled.

#### F. Final encounter endurance

The Stellar Heart requires specific long-session testing.

Measure:

- Player fatigue during the final two phases.
- Visibility of the exposed core under sustained fire.
- Average time between meaningful vulnerability opportunities.
- Remaining shared lives at final encounter entry.
- Number of deaths caused by ambiguous attack presentation.
- Number of deaths caused by unavoidable overlapping patterns.
- Performance during high-density stellar effects.
- Player understanding of the final victory sequence.

The player should feel that success resulted from mastering the encounter rather than surviving random projectile combinations.

#### G. Revision identity

A successful revision must communicate more than increased HP.

For each later revision, verify that players can identify at least two meaningful differences from its earlier appearance:

- New armour structure.
- Different weak-point arrangement.
- Additional emitter geometry.
- Changed movement behaviour.
- New attack combination.
- Distinct phase progression.
- Modified summon composition.
- Different vulnerability timing.

This preserves the identity of three primary encounter archetypes while preventing repeated appearances from feeling like duplicate content.

---

## 16. Implementation recommendation

### 16.1 Suggested implementation order

| Step | Deliverable | Dependency |
|---:|---|---|
| 1 | Immutable boss definitions and revision lookup | Existing gameplay data loading |
| 2 | Encounter-specific HP calculation | Campaign difficulty and co-op state |
| 3 | Dedicated encounter runtime state | Existing simulation lifecycle |
| 4 | Phase thresholds and transition controller | Encounter runtime state |
| 5 | Breakable components and weak-point collision | Existing projectile damage pipeline |
| 6 | Protected geometry and vulnerability rules | Component-state model |
| 7 | Deterministic movement controller | Simulation timing |
| 8 | Shared attack-pattern scheduler | Existing enemy-shot system |
| 9 | Projectile reservations and attack admission | Operating budget accounting |
| 10 | Beam preparation and collision handling | Attack scheduler |
| 11 | Summon scheduling and retirement | Existing enemy pool |
| 12 | Explicit encounter rewards and owner-only relief | Existing pickup system |
| 13 | Defeat resolution and simultaneous-death arbitration | Existing player damage and campaign state |
| 14 | Warden revision 1 playable prototype | Core encounter framework |
| 15 | Warden revisions 2–4 | Validated first revision |
| 16 | Hive revision 1 playable prototype | Summon and carrier framework |
| 17 | Hive revisions 2–4 | Validated carrier behaviour |
| 18 | Stellar Heart revision 1 | Complete encounter framework |
| 19 | Campaign reference integration for all nine slots | All authored definitions |
| 20 | Endless cycle integration | Existing Endless lifecycle |
| 21 | Append-only event registration | Complete existing event registry |
| 22 | Encounter HUD and segmented health presentation | Authoritative phase state |
| 23 | English and Persian localisation | Existing catalogue infrastructure |
| 24 | Original sounds and music transitions | `app::GameScene` |
| 25 | Procedural encounter rendering | `app::GameScene` |
| 26 | Modular SVG production and asset integration | Approved art briefs |
| 27 | Reduced-effects and accessibility presentation | Completed presentation layer |
| 28 | Automated acceptance tests | All gameplay systems |
| 29 | Full balance testing across four difficulties | All nine encounter configurations |
| 30 | Performance, determinism and production validation | Complete integrated campaign |

### 16.2 Recommended development milestones

#### Milestone A — Encounter framework

Deliver:

- Encounter definition loading.
- Built-in defaults.
- Revision resolution.
- Authored HP calculation.
- Deterministic movement.
- Basic health and damage handling.
- Phase transitions.
- Component destruction.
- Attack scheduling.
- Authoritative defeat state.

Use simple procedural geometry initially.

Do not wait for completed SVG artwork.

**Exit criterion:** one encounter can progress through multiple phases, release its authorized rewards and resolve correctly without presentation dependencies.

#### Milestone B — Warden vertical slice

Deliver the complete first Warden configuration.

Include:

- Entry presentation.
- Readable primary silhouette.
- Initial armour structure.
- All authored attacks.
- Breakable weak points.
- Phase transition.
- Guaranteed rewards.
- Segmented health display.
- Defeat sequence.
- Campaign wave completion.

**Exit criterion:** the first chapter-ending encounter is enjoyable and fully playable in solo and local co-op across all four difficulty tiers.

Do not proceed directly to every later configuration before validating this first complete encounter.

#### Milestone C — Remaining Warden revisions

Deliver:

- Revision-specific configuration lookup.
- Additional armour arrangements.
- Advanced attack combinations.
- Later movement configurations.
- Revised health distributions.
- Expanded visual modules.

**Exit criterion:** all four Warden revisions remain recognizable as the same underlying archetype while presenting meaningfully different encounters.

#### Milestone D — Hive carrier framework

Deliver:

- Carrier movement.
- Deployment bays.
- Summon reservations.
- Summon retirement.
- Protected carrier sections.
- Multi-target damage handling.
- Carrier-specific attack sequences.

**Exit criterion:** summons, carrier attacks and weak points operate together without exceeding the established entity or projectile budgets.

#### Milestone E — Remaining Hive revisions

Deliver:

- All four carrier configurations.
- Revision-specific summon composition.
- Progressive armour layouts.
- Advanced attack patterns.
- Late-campaign pressure combinations.
- Complete carrier destruction presentation.

**Exit criterion:** every Hive revision resolves with no permanently active summoned enemies, orphaned attacks or blocked wave transitions.

#### Milestone F — Stellar Heart

Deliver:

- Stellar containment assembly.
- Full authored phase progression.
- Modular destruction states.
- Directed and radial attack combinations.
- Critical exposure behaviour.
- Final encounter reward handling.
- Authoritative victory sequence.
- Campaign completion integration.

**Exit criterion:** the final encounter provides a coherent 150–240-second climactic experience at intended Standard progression power.

#### Milestone G — Presentation and production validation

Deliver:

- Approved SVG assets.
- Original sound effects.
- Music transitions.
- English and Persian text.
- Reduced-effects mode.
- Presentation event integration.
- Performance validation.
- Balance and regression testing.

**Exit criterion:** all nine encounter configurations are production-ready, with no dependence on optional external data or unfinished presentation assets.

---

### 16.3 Minimum playable scope

The following systems are mandatory before the full campaign encounter architecture can be considered playable:

| System | Requirement |
|---|---|
| Three boss archetypes | Mandatory |
| Nine encounter configurations | Mandatory |
| Correct chapter references | Mandatory |
| Revision-specific authored HP | Mandatory |
| Difficulty scaling | Mandatory |
| Co-op scaling | Mandatory |
| Endless HP scaling | Mandatory |
| Multi-phase behaviour | Mandatory |
| Breakable shell components | Mandatory |
| Weak-point damage eligibility | Mandatory |
| Attack cooldown scheduler | Mandatory |
| Projectile budget protection | Mandatory |
| Summon management | Mandatory |
| Explicit encounter rewards | Mandatory |
| Owner-only relief handling | Mandatory |
| Defeat arbitration | Mandatory |
| Segmented health display | Mandatory |
| Basic attack telegraphs | Mandatory |
| Procedural rendering fallback | Mandatory |
| English and Persian localisation | Mandatory |

The following refinements may be completed after the first fully playable implementation:

| Refinement | Priority |
|---|---|
| Additional shell fracture variations | P1 |
| High-detail mechanical debris | P2 |
| Additional plasma prominence assets | P2 |
| Enhanced music intensity layers | P1 |
| Revision-specific ambient mechanical sounds | P2 |
| Expanded destruction particles | P2 |
| Additional cosmetic damage thresholds | P2 |
| Modular asset caching optimization | P1 |
| Advanced reduced-motion presentation | P1 |

The optional Sentinel feature and Phase 6b must not be prerequisites for successful encounter completion.

---

## 17. Final integration and definition of done

### 17.1 Campaign encounter reference audit

Before content lock, validate every accepted chapter reference against the immutable boss definition registry.

| Chapter | Chapter ID | Boss ID | Revision | Required result |
|---:|---|---|---:|---|
| 1 | `vesper_reach` | `warden` | 1 | Valid encounter |
| 2 | `nymora` | `warden` | 2 | Valid encounter |
| 3 | `kharos_drift` | `warden` | 3 | Valid encounter |
| 4 | `velith_crown` | `hive` | 1 | Valid encounter |
| 5 | `shatterveil` | `null` | — | No boss entity |
| 6 | `ossyra` | `hive` | 2 | Valid encounter |
| 7 | `theryn_forge` | `warden` | 4 | Valid encounter |
| 8 | `elaris_scar` | `hive` | 3 | Valid encounter |
| 9 | `caelith_gate` | `hive` | 4 | Valid encounter |
| 10 | `aurevex` | `final` | 1 | Valid final encounter |

Required totals:

| Property | Required value |
|---|---:|
| Chapters | 10 |
| Numbered waves | 100 |
| Primary boss archetypes | 3 |
| Warden encounter configurations | 4 |
| Hive encounter configurations | 4 |
| Stellar Heart encounter configurations | 1 |
| Total boss encounter slots | 9 |
| Hazard-only chapter finales | 1 |
| Missing encounter references | 0 |
| Invalid revision references | 0 |

Revision numbers identify encounter configurations, not separate enemy archetypes.

### 17.2 Scaling audit

Every campaign and Endless encounter must use the fixed encounter scaling policy.

| Scaling source | Required behaviour |
|---|---|
| Authored encounter HP | Use the selected revision's base value |
| Drift | 0.80× |
| Standard | 1.00× |
| Tempest | 1.18× |
| Eclipse | 1.36× |
| Solo | 1.00× |
| Two-player co-op | 1.55× |
| Endless | +10% per completed cycle |
| Endless cap | +60% |
| Ordinary chapter HP multiplier | Never applied |
| Ordinary enemy fire-rate multiplier | Never inherited |
| Elite modifier | Never applied to the boss itself |

Validate phase and component HP calculations against the resolved encounter total.

Rounding must not introduce missing or additional required encounter damage.

### 17.3 Configuration coverage

The minimum Campaign balance matrix contains:

| Dimension | Count |
|---|---:|
| Encounter configurations | 9 |
| Difficulty tiers | 4 |
| Player-count configurations | 2 |
| Basic Campaign combinations | 72 |

Testing all five player weapons individually across the basic matrix produces 360 primary weapon-and-encounter combinations.

Additional coverage is required for:

- Mixed co-op weapon combinations.
- Low-power entry.
- Expected-power entry.
- Maximum-power entry.
- Phase 6b enabled and disabled.
- Optional Sentinel enabled and disabled.
- Endless introductory cycle.
- Intermediate Endless cycles.
- Capped Endless scaling.
- Missing external data.
- Missing presentation assets.
- Reduced-effects presentation.

Automated simulation and targeted human playtesting should be combined rather than requiring every permutation to be manually completed.

### 17.4 Definition of done — gameplay

The gameplay implementation is complete when:

- All three primary boss archetypes are available through the encounter framework.
- All nine authored encounter configurations resolve correctly.
- Every configuration uses its intended authored HP.
- The fixed difficulty, co-op and Endless multipliers apply exactly once.
- Ordinary enemy chapter HP multipliers are never applied to encounter HP.
- Boss attack timings remain independent of ordinary enemy fire-rate scaling.
- Each encounter supports its authored phase progression.
- Breakable shell layers are independently damageable where authorized.
- Protected and exposed weak points behave consistently.
- Every required shell break produces the intended phase transition.
- No required phase is accidentally skipped.
- No destroyed shell component can be rewarded twice.
- Summons respect all active enemy budgets.
- All attack patterns respect the 104-shot operating budget.
- No encounter exceeds fixed pool capacities.
- Beam telegraphs and collision windows remain synchronized.
- Enrage behaviour remains bounded and readable.
- Guaranteed rewards are delivered through the approved reward system.
- Encounter-specific owner-only relief overrides ordinary relief rather than stacking.
- Eclipse preserves explicit encounter rewards under their definitions.
- Phase 6b remains optional.
- Sentinel remains optional.
- `bossDefeated` resolves correctly.
- Simultaneous fatal damage produces the approved deterministic result.
- Remaining hostile attacks cannot invalidate an already committed victory.
- Chapter 5 remains entirely hazard-only.
- The final encounter correctly initiates the established campaign completion lifecycle.

### 17.5 Definition of done — presentation

The presentation implementation is complete when:

- All primary enemy models use the approved 512 × 512 SVG pipeline.
- Warden, Hive and Stellar Heart have clearly distinct silhouettes.
- Every revision remains recognizable as its original archetype.
- Later revisions communicate their new capabilities through meaningful structural changes.
- All attack telegraphs are readable at normal gameplay scale.
- Shell states remain synchronized with authoritative gameplay state.
- Destroyed components remain visibly absent.
- Weak-point vulnerability is communicated through geometry and value contrast.
- The segmented health display matches actual phase progression.
- No decorative effect obscures essential hostile projectiles.
- Both player ships remain readable during co-op encounters.
- The Stellar Heart remains distinguishable from its stellar environment.
- The final victory sequence communicates success without introducing additional danger.
- Original sounds are integrated through `app::GameScene`.
- Music transitions reflect encounter intensity without affecting simulation timing.
- Reduced-effects presentation preserves all essential information.
- All English and Persian localisation keys exist in both catalogues.
- Placeholder sets match exactly.
- Persian glyph shaping and bidirectional layouts are validated.
- Missing production artwork falls back to functional procedural rendering.

### 17.6 Definition of done — technical integration

The technical implementation is complete when:

- All encounter data loads from `assets/data/gameplay.json`.
- Identical built-in definitions support operation without external data.
- Invalid definitions are handled deterministically.
- Encounter references use stable immutable numeric lookup IDs where required.
- Existing `GameEventType` values remain unchanged.
- New event values are appended after the accepted registry.
- No duplicate wave-clear event exists.
- `WaveCompleted` remains the single existing wave-completion event.
- Event consumption cannot duplicate score, rewards or phase transitions.
- Gameplay code remains independent of SDL3 and bgfx.
- Rendering, sounds and presentation particles remain owned by `app::GameScene`.
- Simulation results do not depend on rendering frequency.
- Repeating a deterministic encounter seed produces equivalent gameplay behaviour.
- All automated acceptance tests pass.
- All nine encounter references pass configuration validation.
- All operating budgets remain within their established limits.
- Campaign and Endless transition tests pass in solo and local co-op.

### 17.7 Final design acceptance

Phase 6d-2 is ready for implementation approval when the complete encounter system demonstrates the following design qualities:

| Design quality | Acceptance requirement |
|---|---|
| Identity | Three distinct original encounter archetypes |
| Progression | Nine meaningful encounter configurations |
| Readability | Clear attacks, vulnerabilities and phase transitions |
| Fairness | Avoidable damage and sufficient reaction time |
| Variety | Different tactical expectations across revisions |
| Reward | Meaningful guaranteed progression resources |
| Co-op | Balanced shared encounter pressure |
| Accessibility | Essential information remains visible without colour or excessive effects |
| Performance | Stable operation within established entity and projectile budgets |
| Independence | No mandatory dependency on unimplemented optional systems |
| Visual quality | Consistent premium stylized 2.5D art direction |
| Campaign climax | A distinctive, comprehensible and satisfying final stellar confrontation |

**The primary design principle is escalation through mechanics, not simply escalation through health.**

Every successive encounter should require the player to recognize something new, respond to changing battlefield conditions, master a different vulnerability opportunity and experience a visually meaningful victory.

The three boss archetypes should retain their identities throughout the campaign while growing in complexity, scale and dramatic importance.

The final confrontation at Aurevex should bring together the skills established throughout the preceding chapters and conclude the campaign with an unmistakable sense of achievement.

---

**End of Document #3 — Phase 6d-2: Boss Framework and Three Bosses.**

## 18. Local review notes (2026-12-21)

Reviewed against commit `c5d69f6` (Phase 6a + 6e implemented, 109/109 tests passing), `docs/CAMPAIGN_DESIGN.md` (Document #1) and `docs/HAZARDS_ENCOUNTERS_DESIGN.md` (Document #2). Accepted **as the design for the boss layer of Phase 6d-2 (slice 6d-2D)**; the points below are the reconciliations to apply while implementing it. The document was received in two parts: §1–§14.2 in a flattened paste (first review pass), then §14.2–§17 in a second paste at 18:03 (formatted Markdown, heading levels demoted one step). Section references are to the document above.

### 18.1 Claims verified against the code and Documents #1–#2

| Claim | Code / Documents today | Verdict |
|---|---|---|
| Encounter registry (§1.2): 9 encounters, 3 archetypes, chapter 5 null | Matches Document #1 §3.8 slots and revisions — warden rev 1 ch1, rev 2 ch2, rev 3 ch3, rev 4 ch7; hive rev 1 ch4, rev 2 ch6, rev 3 ch8, rev 4 ch9; final rev 1 ch10; HP 6,400 → 138,000; phases 2 / 3 / 3 / 3 / 4 / 4 / 4 / 4 / 7 | ✔ |
| Phase tables (§5.4–5.7, §6.6–6.9, §7.3): layer HP sums equal base HP | Checked programmatically for all 9 encounters: e.g. Warden R1 3,520 + 2,880 = 6,400; Hive R4 23,400 + 19,500 + 19,500 + 15,600 = 78,000; Final 22,080 + 20,700 + 20,700 + 19,320 + 19,320 + 19,320 + 16,560 = 138,000; HP-range percentages are contiguous (100–45–0, 100–65–30–0, …) | ✔ |
| HP reference tables (§1.6): 72 cells, 1P and 2P | Every cell equals round-half-up(base × difficulty 0.80 / 1.00 / 1.18 / 1.36 × co-op 1.00 / 1.55), 0 mismatches (e.g. Final R1 Eclipse 2P: 138,000 × 1.36 × 1.55 = 290,904) | ✔ |
| Worked example (§1.5): 58,000 × 1.18 × 1.55 × 1.20 = 127,298.4 → 127,298 | Arithmetic correct; Endless +10 %/cycle capped at +60 % and "round once" match Document #1 §5.6 | ✔ |
| Scaling exclusions (§1.5, repeated in the §17.2 scaling audit) | Matches Document #1 §5.1 / §5.5 / §5.6 (difficulty boss HP 0.80 / 1.00 / 1.18 / 1.36, co-op 1.55, Endless 1.00 → 1.60) and resolution C7 (`healthScalePerWave` only when `campaign.enabled == false`) | ✔ |
| Final phase weights (§7.3): 16 / 15 / 15 / 14 / 14 / 14 / 12 % | Sums to 100 %; layer HP 22,080 / 20,700 / 20,700 / 19,320 / 19,320 / 19,320 / 16,560 matches the weights; HUD segments (§10.8) quote the same split; the seven visual states of §14.5 map 1:1 onto the seven phases | ✔ |
| Boss score distribution (§4.6): 30 % across shell breaks, 70 % on defeat | Warden R2 example: 30 % × 8,000 = 2,400 → 1,200 + 1,200; final 5,600; total 8,000; shell-break counts in §4.3 equal phases − 1 for all 9 encounters (1 / 2 / 2 / 2 / 3 / 3 / 3 / 3 / 6) | ✔ |
| Encounter relief and Eclipse rule (§4.2) | Document #1 §4.5 / §5.5: encounter-specific relief overrides ordinary relief instead of stacking; Eclipse disables ordinary wave-start relief while explicitly guaranteed encounter rewards remain — the document cites §4.5 correctly | ✔ |
| Events (§10.1): append-only numeric ids, `WaveCompleted` stays the sole clear event, no duplicate `EnemyDestroyed` reward on `BossDefeated` | Matches resolutions C3 / C4 and the existing `GameEvent { type, position, playerIndex, value:int, archetype:int }`; 13 new values B+0 … B+12 (BossSpawned … BossRewardReleased) | ✔ |
| Operating budgets (§8.1, §8.2, §9.3): shared enemy-shot budget 104, combined actor budget 64, max summon score kills 24, max summon salvage 25 | Matches Document #1 §3.5 / §3.11 and Document #2 §5.9 (existing pools 128 / 128, operating budgets 64 / 104); the 25-unit salvage cap matches the existing Nova Bomb salvage counter (6b) | ✔ |
| Localisation (§10.9): 44 new keys | 6 names/titles + 13 banners + 8 HUD + 17 phase labels; 0 collisions with the 40 existing keys in `assets/localization/{en,fa}/strings.json`; `{phase}` / `{total}` / `{percent}` identical in both languages; all keys UPPER_SNAKE_CASE | ✔ (see E5–E7) |
| SVG rules (§11.2, repeated in §14.8): 512 × 512, transparent, DOWN-facing, upper-left key light, inline attributes only, no CSS / text / image / filter / scripts | Identical to `docs/ART_DIRECTION.md` and the `tools/review_sprite.py` manifest rules for `enemy_*.svg` (512 px, signature colours, forbidden elements) | ✔ |
| Modular asset lists: `boss_warden.svg` + 9 parts (§12.8), `boss_hive.svg` + 10 parts (§13.10), Stellar Heart 44 assets (§14.8) | 21 + 44 assets named consistently (`boss_<family>_<part>.svg` / `fx_final_*.svg`); Stellar Heart breakdown: P0 21 / P1 19 / P2 4; canvases 512² × 28, 256² × 5, 128² × 11; no duplicate names; `boss_final_core_exposed.svg` is listed in both §14.6 and §14.8 (same 512² asset) | ✔ |
| Stellar Heart palette (§14.4): 36 hex values in 5 tables | All 36 are valid 6-digit hex and unique; palette hierarchy sums to 100 % initially (40 + 20 + 22 + 8 + 6 + 4) and 100 % in the final exposed state (20 + 10 + 40 + 20 + 10); weak-point composition 45 + 15 + 30 + 10 = 100 % | ✔ |
| Presentation timelines (§14.7): shell-break 8 steps 0.00–1.10 s, destruction 9 stages 0.00–7.50 s | Shell-break timeline fits inside the authored shell-break + transition windows for every family (Warden 0.55 + 0.65 = 1.20 s, Hive 0.70 + 0.80 = 1.50 s, Stellar Heart 0.85 + 1.00 = 1.85 s); destruction stages are contiguous (0.00–0.40 … 6.60–7.50) | ✔ (see E11 for 7.5 s vs 7.0 s) |
| Risk register (§15): 39 risks | 10 combat + 8 reward/progression + 13 technical + 8 art-production rows (28 High, 11 Medium), each with a mitigation | ✔ |
| Implementation plan (§16): 30 steps, milestones A–G, 20 mandatory systems + 9 refinements | 30 numbered steps 1–30; 7 milestones with exit criteria; minimum playable scope lists 20 mandatory systems and 9 post-playable refinements | ✔ |
| Audit tables (§17.1, §17.3): chapter references, totals, coverage | 10 chapters with Document #1's ids (`vesper_reach, nymora, kharos_drift, velith_crown, shatterveil, ossyra, theryn_forge, elaris_scar, caelith_gate, aurevex`) and the registry's boss/revision, chapter 5 `null`; totals 10 / 100 / 3 / 4 / 4 / 1 / 9 / 1; 9 × 4 × 2 = 72 basic combinations, × 5 weapons = 360 | ✔ |
| Completion and pause (§8.6, §8.7, §17.4–§17.6): `bossDefeated` through the existing wave-objective pipeline, simulation-time timers, pause freezes cooldowns / enrage / reward timers, gameplay independent of SDL3 / bgfx | Consistent with `WaveCompleted` as the single clear event (C3), resolution C11 (pause timers) and the project layering (`gameplay` plain C++, presentation in `app::GameScene`) | ✔ |
| Nova Bomb interaction (§2.6, §15.5 E) | Consistent with Document #2 §1.7 and the 6b Nova rules: respects transition invulnerability and the overflow cap, never auto-kills a boss, does not cancel an already active beam; the encounter must stay fully functional with 6b disabled | ✔ |

### 18.2 Conflicts and gaps to resolve (E1–E11)

| # | Document (§) | Conflict | Resolution |
|---|---|---|---|
| E1 | Reference playfield 720 × 1280 (§3.2 projectile radii r5–r14, "155 units/s", §5.4 "65 units/s", "centre height 24%") | Same 9:16 portrait reference as Document #2 D1; the game's playfield is 32 × 18 world units (16:9, 40 px per unit at 1280 × 720) | Resolve once at 6d-2A together with D1 (lengths, radii, horizontal speeds and projectile speeds at 1 ref px = 32/720 units; vertical speeds as a fraction of playfield height; the normalised percentages — 27–73 % width, 24 % height, 66 % maximum descent — are directly usable). Convert boss projectile radii and speeds in the same pass as the player's bolts so relative readability is preserved. |
| E2 | **Resolved 2026-12-21 18:03** — the first paste ended mid-sentence in §14.2 "Silhouette" ("…must not read as: A coin. A Star Core pickup. A") | The remainder arrived in a follow-up paste and is now included: rest of the §14.2 Avoid list and silhouette characteristics, §14.3 Canvas composition, §14.4 Exact palette, §14.5 Revision and phase appearance (7 visual states), §14.6 Weak-point art, §14.7 Damage and destruction (shell-break and 7.5 s destruction timelines, reduced-effects table), §14.8 Modular asset list for `boss_final.svg` (44 assets), §14.9 Small-size acceptance, §15 Production risks and open questions (39 risks), §16 Implementation recommendation (30 steps, milestones A–G, minimum playable scope), §17 Final integration and definition of done (audit, scaling, coverage, three definitions of done, design acceptance) | No action. The document is complete (ends "End of Document #3 — Phase 6d-2: Boss Framework and Three Bosses"). §16 maps onto the slice order in §18.5; see E11 for the one timeline discrepancy it introduced. |
| E3 | Same-step tie on non-final bosses (§8.5: "Restore one valid player ship for continuation only when necessary") | Document #1 §4.7: only the final campaign encounter grants victory with no surviving player; earlier encounters "require a surviving player or valid respawn to continue" | Keep Document #1's rule for chapters 1–9 (boss defeat, score and chapter reward are committed, but the run ends as Game Over unless a ship or reserve life exists) and limit ship restoration to the final encounter; or amend Document #1 §4.7 to §8.5 for every boss. Decide at 6d-2D1 and record here. |
| E4 | `bosses.combat.contactDamage = 1` (§9.4) vs "Boss contact inflicts one normal player hit" (§2.5) | Existing collision damage is `enemyCollisionDamage = 30` through `damagePlayer` with invulnerability rules; a literal 1 HP contact would be a new damage type | Implement `contactDamage` as a **hit count** (1 = one normal hit via the existing pipeline, shields and invulnerability unchanged); rename the field (`contactHits`) or document the unit in the schema and validation. |
| E5 | Phase label catalogue (§10.9): 17 `BOSS_PHASE_*` keys | The encounter sections define 34 distinct phase names (27 Warden/Hive headings in §5.4–5.7 and §6.6–6.9, 7 Stellar Heart phases in §7.6–7.12). No key exists for Reactor Exposure, Reinforced Hull, Unstable Reactor, Heavy Suppression, Thermal Failure, Siege Mantle, Double Furnace, Iron Collapse, Open Launch Bays, Brood Core, Carrier Advance, Core Distress, Fortress Deployment, Heavy Launch Lattice, Fractured Fortress, Mass Deployment, Command Hatcheries, Constriction Protocol, Command Core Rupture; several keys are generic (`BOSS_PHASE_REACTOR` = "Exposed Reactor", `BOSS_PHASE_LATTICE` = "Energy Lattice" vs the phase "Heavy Launch Lattice", `BOSS_PHASE_HATCHERY` = "Rotating Hatchery" vs "Hatchery ring") | Decide at 6d-2D1: either author keys for every phase (+≈19 keys per language) or use the 17 generic labels for the HUD phase indicator and keep the authored phase names as internal documentation. Do not ship a HUD that falls back to raw keys. |
| E6 | `SCORE_*` named-bonus keys (§10.9: "No replacement of existing named SCORE_* bonus keys") | Document #1 §7.9 names the ten named bonuses and four score labels `BONUS_*`; resolution C8 recommends renaming them `SCORE_FLASH_CASCADE … SCORE_CYCLE_CLEAR` and leaving `BONUS_*` to pickup toasts. Document #3 silently assumes C8 was applied | Confirm C8 at 6d-1E so both documents agree; the existing `BONUS_*` keys are pickup toasts only. |
| E7 | Localisation copy inconsistencies (§10.9) | (a) `BANNER_FINAL_STABILIZED` Persian `اوروکس پایدار شد` vs Document #1 `CHAPTER_AUREVEX` Persian `اورِوِکس`; (b) `HUD_BOSS_HEALTH` Persian `سلامتی فرمانده` literally means "commander's health", not "Boss Health"; (c) `HUD_BOSS_ENRAGED` English "Overdrive" duplicates existing `HUD_OVERDRIVE` "Overdrive" while the Persian differs (`توان مضاعف` vs `اوردرایو`); (d) `BANNER_BOSS_REWARDS` "Supplies Released" / `تدارکات آزاد شد` repeats Document #2's proposed `TOAST_SUPPLY_RELEASED`; (e) `BOSS_HIVE_NAME` drops the article ("Myrath Broodforge" vs roster "The Myrath Broodforge") | (a) unify the Aurevex spelling (`اورِوِکس`); (b) change to `سلامت رئیس` / `جان رئیس`; (c) use distinct English copy ("Boss Overdrive" or "Enraged") or reuse `HUD_OVERDRIVE` on purpose; (d) acceptable (different key and context) but do not show both at once; (e) fine for a name label — keep the article out of `BOSS_HIVE_NAME`. |
| E8 | Data model shape (§9): `bosses.definitions[]`, `revisions[]`, `phases[]`, `attackDefinitions[]`, `rewardProfiles[]`, `difficultyTimings[]` are arrays with `id` + immutable `numericId` | `gameplay.json` today mixes arrays (`wave.formations`) and object maps (`enemies` keyed by archetype, D8); `bosses` is a free top-level key (existing: `tuning, rules, enemies, wave, weapons, pickups`) | Arrays are fine (mirrors `formations`); the loader and validation must key on `numericId` / `id`, never on array order (§9.5). Add `bosses` to `GameplayConfig` with identical built-in defaults (same policy as TD-013 / TD-016) and validate the §9.13 rules at load. |
| E9 | Independent boss difficulty timings (§3.4: cooldown 1.20 / 1.00 / 0.94 / 0.88, projectile speed 0.85 / 1.00 / 1.08 / 1.15, telegraph 1.20 / 1.00 / 0.95 / 0.90) | Document #1 §5.1 ordinary-enemy values are fire rate 0.80 / 1.00 / 1.14 / 1.28 and projectile speed 0.90 / 1.00 / 1.06 / 1.12; Document #2 added hazard speed 0.82 / 1.00 / 1.08 / 1.15 | Deliberate ("Boss attacks also do not inherit ordinary enemy fireRateMultiplier", §1.5) but creates a third parallel difficulty scale: keep `bosses.difficultyTimings` as the only source for boss attacks and never multiply it again by enemy difficulty values. |
| E10 | Enrage "incoming damage received by boss 1.10×" (§3.7) | Existing `enemyCollisionDamage` / weak-point multipliers are applied per hit; the phase overflow cap is 20 % of the next layer (§2.3) | Apply the enrage 1.10× to the final per-hit damage after weak-point and weapon-cap calculations and before the overflow cap; enrage must not change score, telegraphs, contact damage or budgets (§3.7 list). |
| E11 | Stellar Heart destruction presentation 7.5 s (§14.7 E, 0.00–7.50 s, 9 stages) vs authored destruction duration 7.0 s (§1.4 timing table, §9.5 `destructionDuration`) | The §14.7 timeline says it "can be fitted to the established final defeat sequence without changing its gameplay resolution rules"; §8.6 completes `bossDefeated` only after destruction finishes, rewards are delivered and the reward window (5.0 s for the Stellar Heart) expires | Presentation-only: either set the Stellar Heart's `destructionDuration` to 7.5 s or let the final stabilization stage (6.60–7.50 s) overlap the reward window. Gameplay victory commitment (§8.5) and `WaveCompleted` timing must not depend on the extra 0.5 s; record the chosen value in §9.5 when implementing 6d-2D4. |

### 18.3 Localisation budget

44 new keys per language (§10.9): 6 boss names/titles, 13 banners, 8 HUD keys and 17 phase labels; 0 collisions with the 40 existing keys → **84 keys** per catalogue once Document #3 is implemented. Together with Document #1's 85 keys and Document #2's 29 keys that is **198 keys per language** in total (plus ≈83 remaining wave titles if every wave gets its own name).

### 18.4 Notes for implementation and playtest (not conflicts)

- **Event count:** 13 new `GameEventType` values (B+0 … B+12) → **69** enum values in total once all three documents are implemented (15 existing + 30 Document #1 + 11 Document #2 + 13 Document #3). Assign explicit numbers in one registry and test that existing values do not move (`EncounterEventTest.ExistingGameEventTypeValuesRemainUnchanged`).
- **`GameEvent` payload unchanged:** `{ position, playerIndex, value:int, archetype:int }`; attack and weak-point references are validated numeric definition indices or packed numeric references, never strings (§10.1).
- **6b-dependent behaviour:** Nova Bomb interaction (§2.6), the 25-unit summon salvage cap (§4.5) and the §15.5 E playtest questions only activate with Phase 6b; keep them behind the 6b feature flag like the hazard hooks. The optional Sentinel and 6b must not be prerequisites for encounter completion (§16.3).
- **Boss contact = existing hit pipeline:** "one normal hit" means the existing `enemyCollisionDamage` (30) through `damagePlayer` with invulnerability handling (E4).
- **Art workload:** 21 modular SVGs are fully specified for Warden and Hive (`boss_warden.svg` + 9 parts, `boss_hive.svg` + 10 parts) and 44 for the Stellar Heart (§14.8; P0 21 / P1 19 / P2 4; `boss_final_core_exposed.svg` is one file listed twice) → **65 assets** at 512² / 256² / 128². Parts are registered overlays on a shared 512² canvas (main pivot 256, 256; lock assets 128² placed by the main assembly), so `tools/review_sprite.py` needs a modular / overlay mode (coverage, symmetry and centre-offset thresholds were tuned for full sprites — the same issue as the `fx_*` overlays in TD-018). The P0 minimum composition for the Stellar Heart is listed in §14.8; the §14.8 production-optimization note allows procedural particles / geometry to stand in for lower-priority overlays, and missing assets must fall back to functional procedural rendering. Signature colours for the manifest: Warden copper `#E67532` / `#FF9A3C` / `#FFB866`, reactor `#39A8DD` / `#69DAFA` / `#D7F8FF`; Hive violet `#8850BC` / `#B06CFF` / `#CC99FF`, green `#43B87E` / `#7CF29A` / `#B6FFD0`; Stellar Heart gold `#FFC443` / `#FF942B` / `#FFF8D7`, containment alloy `#48436D` / `#77749D` / `#AAA9CC`, conduits `#8065D9` / `#AB91FF` (§14.4).
- **Art delivery status (2026-12-21, `docs/ART_DIRECTION.md` §2/§5):** Warden batch delivered ten SVGs on the shared 512² canvas: the nine named §12.8 parts (`boss_warden`, `armor_front`, `battery_left/right`, `furnace`, `furnace_twin`, `thrusters`, `core`, `damage`) plus an **extra** `boss_warden_core_shutter.svg` (copper reactor shutter with blue slit, not in §12.8 — kept as an optional closed-reactor layer). `boss_warden_armor_siege.svg` (revision-4 heavy exterior) was omitted from the Batch 4 prompt list and arrived as a one-file addendum the same day (19:18) — accepted, so the Warden set is complete (11/11). `tools/review_sprite.py` now has MANIFEST entries for all eleven Warden names (copper `#E67532`, reactor `#39A8DD`, burnt `#382D32`) and exempts the modular parts from the symmetry check; each off-centre part still emits the expected centre-offset warning. Hive batch delivered all eleven §13.10 SVGs on the same 512² canvas (`boss_hive`, `shell_outer`, `shell_fortress`, `shell_sovereign`, `bay_left/right`, `hatchery_ring`, `incubator`, `lattice`, `core`, `damage`) — no deviation; manifest entries added (structural violet `#51406C`, shell violet `#B06CFF`, green `#43B87E`). **Stellar Heart batch 1 (34 of 44 §14.8 assets) accepted:** all 21 P0 files (`boss_final`, `boss_final_inner_frame`, `boss_final_stellar_body`, `boss_final_core`, `boss_final_core_exposed`, `boss_final_shell_a/b/c`, `boss_final_anchor_a/b/c`, `boss_final_lower_aperture`, `boss_final_lock_closed/open/broken`, `fx_final_plasma_ribbon_a/b`, `fx_final_energy_ring`, `fx_final_emitter_charge`, `fx_final_beam_aperture`, `fx_final_radial_charge`) plus 13 P1 files (`boss_final_core_critical`, `boss_final_inner_lock`, `boss_final_lock_damaged`, `boss_final_socket_burned`, `fx_final_shell_cracks_a/b/c`, `fx_final_inner_frame_damage`, `fx_final_conduit_failure`, `fx_final_molten_edges`, `fx_final_plasma_prominence_a/b`, `fx_final_plasma_leak`) — no name deviation; canvases 512² × 26, 256² × 2, 128² × 6 as listed in §14.8. `boss_final.svg` is the flattened intact reference composition; the modular layers rebuild it on the shared 512² canvas (pivot 256,256) with anchors authored at the top position and rotated into six placements, and the 128² locks / 256² beam aperture and plasma leak as standalone canvases. Manifest entries added for all 34 names (alloy `#77749D`, gold `#FFC443`, hot orange `#FF942B`, crack glow `#F9792D`, conduit `#8065D9`, burnt `#B94B29`) and symmetry exempted; registered overlays show the expected centre-offset warning. **Stellar Heart batch 2 (the remaining 10 files) accepted the same day:** P1 `fx_final_compression` (512), `fx_final_anchor_charge` (128), `fx_final_attack_origin` (128), `fx_final_debris_large_a/b` (256), `fx_final_stellar_point` (128); P2 `fx_final_debris_small_a/b` (128), `fx_final_release_secondary` (512), `fx_final_residual_energy` (256) — manifest entries added (gold `#FFC443`, hot orange `#FF942B`, alloy `#77749D`, violet `#AB91FF`), all pass (`fx_final_residual_energy` only a signature-share warning by design). **The Stellar Heart set is complete: 44/44** (P0 21 / P1 19 / P2 4; 512² × 28, 256² × 5, 128² × 11). The ten campaign map destination nodes (256²) are also delivered and pass review (see `docs/ART_DIRECTION.md` §2/§5). **Presentation / UI art pack (14 SVGs) accepted the same day:** three 1024×576 parallax background layers (`bg_space_far/mid/near`), the title key illustration (`menu_keyart.svg`) and ten 128² HUD/loadout icons (`ui_icon_pulse_repeater`, `ui_icon_nova_scatter`, `ui_icon_prism_lance`, `ui_icon_cinder_mortar`, `ui_icon_arc_coil`, `ui_icon_star_core`, `ui_icon_life`, `ui_icon_heat`, `ui_icon_boss`, `ui_icon_supplies`) — not boss art, added for the 2.5D-modern presentation pass (`docs/ART_DIRECTION.md` §2/§5, Batch 9). No art assets remain outstanding; only integration into the runtime/UI is pending.
- **HUD:** the segmented boss bar adds 22–28 units under the existing upper HUD (78–84 % of the logical playfield width, max 7 segments); `HUD_BOSS_PHASE` uses `{phase}` / `{total}`; keep the existing `HUD_WAVE` conflict C1 in mind (Document #1 adds `HUD_WAVE_PROGRESS`).
- **Audio:** 41 `sfx_*` ids and 7 `music_*` cues are specified (§10.3–§10.7); none exist yet — the build has no music pipeline, so these are briefs only.
- **Ordering nits:** the tables in §3.7 (enrage), §4.3 (shell-break rewards) and §4.6 (boss score) list Warden R4 / Hive rows out of chapter order; every value agrees with the registry (§1.2).
- **Delivered §15–§17 (second paste, 18:03):** the document's own 30-step order (§16.1) and milestones A–G (§16.2) map onto the slice order in §18.5 — steps 1–13 → 6d-2D1, steps 14–17 → 6d-2D2 / 6d-2D3, step 18 → 6d-2D4, steps 19–23 → 6d-2D1 / 6d-2D5, steps 24–27 → 6d-2D5, steps 28–30 → acceptance and balance. Milestones A–G are the exit criteria for the slices (A → 6d-2D1, B–C → 6d-2D2, D–E → 6d-2D3, F → 6d-2D4, G → 6d-2D5); the three definitions of done (§17.4–§17.6) and the design-acceptance table (§17.7) are the acceptance checklist. The §15.5 playtest questions (encounter duration 60–120 s / 150–240 s, phase pacing, weapon balance, co-op pressure, Nova Bomb, final-encounter endurance, revision identity) are tuning targets, not fixed values.
- **§14.5 fallback note:** "If the encounter uses six combat phases, the final critical appearance is activated within its last phase" — the accepted registry uses seven phases, so the seven visual states bind 1:1; keep the fallback only if the phase count ever changes.

### 18.5 Suggested slice order for 6d-2D

| Slice | Content | Depends on | Milestone (§16.2) |
|---|---|---|---|
| 6d-2D1 | Boss core framework: `bosses` config section + built-in defaults + §9.13 validation, encounter registry (9 encounters, numeric ids 1–3 / 1–9, §17.1 audit), lifecycle state machine and timings, layered HP with phase weights and 20 % overflow cap, collision regions / weak points / damage multipliers and weapon caps, attack scheduler (concurrency groups, telegraphs, difficulty timings), projectile families, movement patterns, beams, enrage, rewards / relief / score ledger, events B+0 … B+12, `WaveCompleted` integration | 6d-1B wave director, 6d-2A hazards (shared budgets and E1 conversion) | A |
| 6d-2D2 | Warden — Varkhul, the Iron Warden (revisions 1–4): W1–W10 attacks, per-revision phase scripts, rewards, defeat identity | 6d-2D1 | B, C |
| 6d-2D3 | Hive — The Myrath Broodforge (revisions 1–4): H1–H10 attacks, summon groups (existing Lancer / Weaver archetypes), incubator mines, launch sequences, summon score / salvage caps | 6d-2D1 (optional 6d-2C Sentinel support) | D, E |
| 6d-2D4 | Aurexion, the Stellar Heart: 7 phases, A1–A13 attacks, 7 visual states (§14.5), final destruction sequence (E11), campaign finale and `BossDefeated` → campaign completion | 6d-2D1, 6d-1C / 6d-1D campaign flow | F |
| 6d-2D5 | Presentation pass: boss HUD (segmented bar, palette, accessibility), 44 en/fa keys, boss music / SFX hooks, reduced-effects mode (§14.7 G), SVG art for `boss_warden*`, `boss_hive*`, `boss_final*` + `fx_final_*` (modular overlay mode in `review_sprite.py`) | 6d-2D2 … 6d-2D4 | G |
