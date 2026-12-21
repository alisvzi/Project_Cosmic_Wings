# Weapons, Power-ups and Progression — Design

Phase 6 turns the single fixed gun of Phase 5 into the classic arcade
weapon/power-up loop: **enemies drop rewards; rewards upgrade firepower or
switch the weapon; losing a ship costs firepower; firing builds heat**. The
reference model is *Chicken Invaders* (CI), whose rules are documented on the
community wiki; this document records what CI does, then translates it into
Cosmic Wings' own fiction, names and data. Nothing proprietary is copied —
only the system design, with original names, art and numbers.

Related: `MASTER_PROMPT.md` (original identity, co-op fairness, data-driven
definitions, en/fa localisation), `docs/ART_DIRECTION.md` (pickup sprite
briefs), `docs/ROADMAP.md` (Phase 6 checklist), `assets/data/gameplay.json`
(`weapons` and `pickups` sections).

## 1. What Chicken Invaders does (research summary)

Sources: `chickeninvaders.fandom.com` pages *Powerup*, *Atomic Powerup*,
*Gift*, *Weapons*, *Overheat*, *Food*, *Missile*, *Satellites*, *Bonuses*
and the per-weapon pages (e.g. *Ion Blaster*).

| Mechanic | CI behaviour |
| --- | --- |
| Power-up drops | Destroyed enemies (and bosses) sometimes drop a power-up. At most **2 power-ups per regular wave** (more with extra players); they fall down the screen and are lost if missed. Collecting **any** power-up empties the overheat bar. |
| Atomic Powerup (default drop) | Looks like an atom with orbiting streaks. Gives **+1 firepower level (⚡)** to the current weapon; score `1,000 + 100 × (firepower + 1)`. Only **one Atomic per wave** if two gifts have not already spawned. At maximum firepower (⚡20) the player earns the **"Max Power!"** bonus. |
| Gift (weapon drop) | A spinning wrapped box; the **box/ribbon colour pair identifies the weapon** inside. Collecting it **switches** the weapon to that one (at ⚡0). If it is already the equipped weapon, it instead gives **+1 firepower** like an Atomic. Gifts have per-weapon scores (1,000–13,000; flat 8,000 in *Universe*). |
| Weapons | Unlimited ammo, heat-limited. 15 weapons in *Universe* (Ion Blaster, Neutron Gun, Laser Cannon, Vulcan Chaingun, Lightning Fryer, Plasma Rifle, Utensil Poker, …). Each weapon has **power levels** (⚡0–⚡20) at which its **firing pattern changes**: more bullets, wider spread, extra outlets, bigger shots. Example, Ion Blaster: ⚡0 one small shot → ⚡1 two → ⚡2 three → ⚡3 mid outlets at ±5.5° → ⚡4 ±11.5° → … ⚡9 ten small shots → ⚡10 one big + ten small → ⚡11 (⚡20) three big + ten small. |
| Overheat | The heat bar fills per shot (faster with auto-fire); near full it warns; when full the weapon locks out for about **3 s**. Superweapons are unaffected. Any power-up resets the bar. |
| Losing a life | Firepower is **halved**; from *Revenge of the Yolk* onwards, above ⚡10 the player loses a flat **5 levels** instead of halving. The weapon itself is kept. |
| Charity | If a player's firepower is below the requirement for the current wave, the game spawns a **batch of 6 Atomic Powerups** (9 on boss waves) in that player's **engine colour**, collectible **only by that player**. |
| Food → Missile | Most destroyed chickens drop food; a food counter (25 units in early games, 50 from ROTY) fills and awards one **Missile** superweapon: a metal egg that flies to the screen centre and detonates, clearing bullets and damaging everything. |
| Satellites | Limited-ammo helpers from Alien Containers/bosses; evaporate if not collected within 10 s; lost on death. |
| Bonuses | Named score bonuses: *Max Power!*, *Weapon Switch* (gift), *Firepower* (Atomic or same-weapon gift), *Charity*, *Multi-kill*, *Appetite*, *Clean Sweep*, … |

The pattern that matters for Cosmic Wings is the **three-way interaction**:

1. **Firepower** is a per-player level that rises with Star Cores and falls on
   death.
2. **Weapon identity** changes only through colour-coded Beacon drops; every
   weapon's power curve is its own pattern table.
3. **Heat** limits sustained fire and is reset by any pickup, so pickups are
   both offence and sustain.

## 2. Cosmic Wings mapping

Cosmic Wings keeps its own fiction: Raptor starfighters (players) against
Drone / Weaver / Lancer alien craft whose energy weapons are *laser eggs*. The
pickups are therefore salvage from the aliens, not food or gifts.

| Chicken Invaders | Cosmic Wings | Notes |
| --- | --- | --- |
| Atomic Powerup | **Star Core** (`StarCore`) | Glowing core with three orbiting motes. +1 power level to the current weapon, resets heat. |
| Gift | **Weapon Beacon** (`WeaponBeacon`) | Spinning supply pod; its box/ribbon colour pair encodes the weapon. Switches weapon, or +1 power level if it is already equipped. |
| Firepower ⚡0–⚡20 | **Power level 0–10** | Eleven levels per weapon; every level is an explicit volley table. |
| 15 weapons | **5 original weapons** | One starter plus one per archetype allowed by `MASTER_PROMPT.md`: spread, focused laser, explosive, chain-energy. |
| Overheat | **Heat / Overheat** | Same rule: per-shot heat, 3 s lockout at full, any pickup resets. |
| Losing a life halves firepower | **Death penalty** | Above half power (level > 5) lose 3 levels; otherwise halve (floor). |
| Charity batch | **Relief drop** | At wave start, under-powered players receive 6 owner-only Star Cores. |
| "Max Power!" bonus | **"Full Power!"** | Once per player per session when at max level. |
| Food → Missile | **Nova Salvage → Nova Bomb** (Phase 6b) | Designed below; not implemented in this slice. |
| Satellites | **Wingman pods** (Phase 6c) | Out of scope for this slice. |
| Named bonuses | **Firepower / Weapon Switch / Full Power / Relief** | Emitted as events and scored; banner UI is Phase 7. |

### 2.1 Weapons

All five weapons are original; stats live in `assets/data/gameplay.json`
(`weapons.defs`), with identical defaults in `src/gameplay/Weapon.cpp` so the
game runs without data files.

| Weapon | Id | Role | Accent | Box / Ribbon | Base dmg | Interval | Speed | Heat/shot | Gift score | CI analogue |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| **Pulse Repeater** | `pulse_repeater` | Starter spread blaster; adds outlets and widens spread; big shot at max | `#96E1FF` | `#1C4A66` / `#D6F4FF` | 10 | 0.16 s | 26 | 0.035 | 1,000 | Ion Blaster |
| **Nova Scatter** | `nova_scatter` | Short-range pellet fan; enormous close damage, falls off with distance | `#FFD24A` | `#6A4A12` / `#FFE9A8` | 8 | 0.34 s | 24 | 0.070 | 1,000 | Neutron Gun / Corn Shotgun |
| **Prism Lance** | `prism_lance` | Focused piercing lance; single column, pierces lines of enemies | `#FF6BD6` | `#5C1E4C` / `#FFB3EC` | 26 | 0.42 s | 34 | 0.120 | 1,200 | Laser Cannon / Absolver Beam |
| **Cinder Mortar** | `cinder_mortar` | Slow shells with splash damage; clears packs | `#FF6A4A` | `#5E1E14` / `#FFB39E` | 18 | 0.55 s | 20 | 0.160 | 1,200 | Explosive shells |
| **Arc Coil** | `arc_coil` | Short-range bolts that chain to nearby enemies | `#5CF2C8` | `#125248` / `#B8FFEE` | 12 | 0.22 s | 22 | 0.060 | 1,200 | Lightning Fryer |

Projectile traits (per shot, so any weapon can use them):

- `pierce` — enemies the shot passes through before retiring (default 1).
- `splashRadius` + `splashDamageScale` — on impact, damages other enemies
  within the radius for a fraction of the shot damage.
- `chainCount` + `chainRange` + `chainDamageScale` — on impact, arcs to the
  nearest un-hit enemies within range.
- `visual` — `bolt`, `heavy`, `lance`, `mortar`, `arc` (presentation only).

### 2.2 Power level tables (summary; exact volleys are in `gameplay.json`)

Every weapon has 11 levels (0–10). The pattern changes at each level, never
just the damage number.

**Pulse Repeater** — more barrels, wider outlets, heavy shot at 10.

| Level | Volley |
| --- | --- |
| 0 | 1 centre pulse |
| 1 | 2 parallel (±0.22) |
| 2 | 3 parallel |
| 3 | 3 with outer outlets at ±5.5° |
| 4 | 3 with outer outlets at ±11.5° |
| 5 | 2 centre + 2 at ±13° |
| 6 | 3 (+6°) + 2 at ±14° |
| 7 | 3 (+6°) + 2 at ±16° |
| 8 | 2 centre + 2 (±8°) + 2 (±18°) |
| 9 | 8 small: 2 centre + 3 pairs at ±6°, ±13°, ±20° |
| 10 | 1 heavy centre (×3.2 damage, ×1.9 radius) + the 8 small shots of level 9 |

**Nova Scatter** — fan half-angle and pellet count.

| Level | Volley |
| --- | --- |
| 0 | 3 pellets: −8°, 0°, +8° |
| 1 | 4: ±4°, ±12° |
| 2 | 5: 0°, ±8°, ±16° |
| 3 | 5: 0°, ±10°, ±20° |
| 4 | 6: ±5°, ±15°, ±25° |
| 5 | 7: 0°, ±10°, ±20°, ±30° |
| 6 | 7, centre pellet ×1.4 damage |
| 7 | 9: 0°, ±8°, ±16°, ±24°, ±32° |
| 8 | 9, centre pellet ×1.6 damage, ×1.3 radius |
| 9 | 11: 0°, ±7°, ±14°, ±21°, ±28°, ±35° |
| 10 | Heavy slug (×2.2 damage, ×1.5 radius) + the 11 pellets of level 9 |

**Prism Lance** — pierce count, then parallel lances, then a huge beam.

| Level | Volley |
| --- | --- |
| 0 | 1 lance, pierce 1 |
| 1 | 1 lance, ×1.2 damage |
| 2 | 1 lance, ×1.4 damage, pierce 2 |
| 3 | 1 lance, ×1.6 damage, ×1.2 radius, pierce 2 |
| 4 | 2 lances (±0.28), ×1.3, pierce 2 |
| 5 | 2 lances, ×1.5, pierce 2 |
| 6 | 2 lances, ×1.7, pierce 3 |
| 7 | 3 lances (±0.4, 0), ×1.5, pierce 3 |
| 8 | 3 lances, ×1.8, pierce 3 |
| 9 | 3 lances, ×2.0, ×1.3 radius, pierce 4 |
| 10 | Huge centre beam (×4.0 damage, ×2.0 radius, pierce 8) + 2 side lances (×1.6, pierce 3) |

**Cinder Mortar** — shell count and splash radius.

| Level | Volley |
| --- | --- |
| 0 | 1 shell, splash 1.6 |
| 1 | 1 shell, splash 1.9, ×1.15 damage |
| 2 | 1 shell, splash 2.2, ×1.3 damage |
| 3 | 2 shells (±0.45), splash 1.8 |
| 4 | 2 shells, splash 2.1, ×1.15 damage |
| 5 | 2 shells, splash 2.4, ×1.3 damage |
| 6 | 3 shells (±0.6, 0), splash 1.9 |
| 7 | 3 shells, splash 2.2, ×1.15 damage |
| 8 | 3 shells, splash 2.5, ×1.3 damage |
| 9 | 3 shells with a heavy centre (×2.2 damage, ×1.6 radius, splash 2.8) |
| 10 | Heavy centre (×2.8 damage, ×1.8 radius, splash 3.4) + 2 side shells (×1.4, splash 2.4) |

**Arc Coil** — chain count, range and extra bolts.

| Level | Volley |
| --- | --- |
| 0 | 1 bolt, chain 1, range 3.0 |
| 1 | 1 bolt, chain 2, range 3.2 |
| 2 | 1 bolt, chain 2, range 3.6, ×1.15 damage |
| 3 | 2 bolts (±0.35), chain 2, range 3.4 |
| 4 | 2 bolts, chain 3, range 3.8 |
| 5 | 2 bolts, chain 3, range 4.2, ×1.2 damage |
| 6 | 3 bolts (±0.55, 0), chain 3, range 4.2 |
| 7 | 3 bolts, chain 4, range 4.5, ×1.15 damage |
| 8 | 3 bolts, chain 5, range 4.8, ×1.25 damage |
| 9 | 4 bolts (±0.7, ±0.23), chain 5, range 5.0 |
| 10 | 4 bolts, chain 7, range 6.0, ×1.6 damage, chain ×0.75 |

### 2.3 Pickups and drop rules

| Rule | Value | JSON key (`pickups`) |
| --- | --- | --- |
| Drop chance per destroyed enemy (while budget remains) | 10 % | `dropChance` |
| Power-ups per wave (total) | 2 | `maxDropsPerWave` |
| Star Cores per wave (max) | 1 | — (fixed rule) |
| Share of drops that are cores (when allowed) | 50 % | `coreChance` |
| Fall speed / sway | 2.6 u/s / 0.9 u, 1.3 rad/s | `fallSpeed`, `swayAmplitude`, `swayFrequency` |
| Pickup radius / lifetime | 0.62 u / 14 s | `pickupRadius`, `lifetime` |
| Star Core score | `500 + 100 × new level` | `coreScoreBase`, `coreScorePerLevel` |
| Weapon Beacon score | per weapon (1,000–1,200) | `giftScore` on each weapon |
| Full Power bonus | 5,000, once per player per session | `maxPowerBonus` |
| Death penalty | level > 5 → −3 levels, else floor(level / 2) | `deathPenaltyHighThreshold`, `deathPenaltyHighLoss` |
| Relief drop requirement | `min(10, 1 × (wave − 1))` | `charityBaseLevel`, `charityPerWave` |
| Relief drop batch | 6 cores, owner-only, slower fall | `charityBatch`, `charityFallSpeed`, `charitySpawnSpread`, `charityStartHeight`, `charityRowSpacing` |
| Heat cooling / lockout | 0.10 / s, 3.0 s | `tuning.heatCoolPerSecond`, `tuning.overheatDuration` |

Collection rules:

- A pickup is collected when its radius overlaps a living player's ship
  radius; an owner-restricted pickup (relief drop) ignores every other player.
- **Star Core:** +1 power level of the current weapon (capped at 10), resets
  heat, score `500 + 100 × level`, emits `PickupCollected`; if the level rose,
  also `PowerUpgraded`. Reaching level 10 for the first time this session (per
  player) awards `maxPowerBonus` and emits `MaxPowerReached`.
- **Weapon Beacon:** if its weapon equals the equipped one → identical to a
  Star Core but with the weapon's `giftScore`; otherwise the weapon is swapped
  in at level 0, heat is reset, score is `giftScore`, and `WeaponChanged` is
  emitted. A beacon of the new weapon does not award Full Power on the spot
  unless the level is already at max (impossible at level 0).
- Pickups that fall below the playfield or exceed their lifetime are lost
  silently (no score, no penalty) — same as CI.
- Drops are rolled only for enemies destroyed by player fire (not ramming).

### 2.4 Heat and overheat

- `heat` is 0–1 per player; each shot adds the weapon's `heatPerShot`
  (Pulse 0.035, Nova 0.07, Prism 0.12, Cinder 0.16, Arc 0.06).
- When a shot pushes `heat` to 1.0 the shot still fires, then the weapon is
  **overheated** for `overheatDuration` (3 s): `canFire()` is false and
  `PlayerOverheated` is emitted.
- When the lockout ends `heat` resets to 0. Otherwise heat cools at
  `heatCoolPerSecond` (0.10 / s), so holding the trigger on the Pulse
  Repeater overheats after ≈ 8–9 s of continuous fire, while tapping keeps
  the bar low.
- Any pickup resets heat and cancels an overheat lockout.
- Overdrive (the existing special ability) still obeys `canFire()`, so it
  cannot bypass an overheat lockout; it simply heats the weapon faster
  because it fires faster.

### 2.5 Co-op rules

- Weapon, power level, heat and Full Power bonus are **per player**; one
  player's death, pickup or weapon change never alters the partner's state
  (`MASTER_PROMPT.md`: independent weapon/upgrade state, pickup ownership).
- Shared score still receives every pickup's points, attributed to the
  collecting player's contribution (subject to `rules.trackContributions`).
- Relief drops are the only owner-restricted pickups; normal cores and
  beacons can be grabbed by either player (and the faster ship can "steal" a
  drop — CI co-op works the same way; the fairness lever is the per-player
  relief drop).

### 2.6 Events and audio

New `GameEventType` values (drained by `GameScene`):

| Event | `value` | `archetype` |
| --- | --- | --- |
| `PickupCollected` | score awarded | `PickupType` (0 core, 1 beacon) |
| `WeaponChanged` | `WeaponType` | new power level |
| `PowerUpgraded` | new power level | `WeaponType` |
| `MaxPowerReached` | bonus score | `WeaponType` |
| `PlayerOverheated` | 0 | 0 |
| `ProjectileBurst` | splash radius × 100 | shot `visual` |

Two new synthesised sounds: `Pickup` (bright two-note chime) and `Overheat`
(short descending buzz).

### 2.7 HUD and localisation

Per-player HUD row 3 shows `WEAPON_<ID>` + `HUD_POWER` (`{level}/{max}`) and
appends `HUD_OVERHEAT` while locked out. New keys in both `en` and `fa`
catalogs:

`WEAPON_PULSE_REPEATER`, `WEAPON_NOVA_SCATTER`, `WEAPON_PRISM_LANCE`,
`WEAPON_CINDER_MORTAR`, `WEAPON_ARC_COIL`, `HUD_POWER`, `HUD_OVERHEAT`,
`PICKUP_STAR_CORE`, `PICKUP_WEAPON_BEACON`, `BONUS_FIREPOWER`,
`BONUS_WEAPON_SWITCH`, `BONUS_FULL_POWER`, `BONUS_RELIEF`.

## 3. Data model

```json
"weapons": {
  "maxLevel": 10,
  "starter": "pulse_repeater",
  "defs": {
    "pulse_repeater": {
      "nameKey": "WEAPON_PULSE_REPEATER",
      "accent": [150, 225, 255], "box": [28, 74, 102], "ribbon": [214, 244, 255],
      "damage": 10, "fireInterval": 0.16, "projectileSpeed": 26,
      "projectileRadius": 0.2, "projectileLifetime": 2.4,
      "heatPerShot": 0.035, "giftScore": 1000,
      "levels": [
        {"shots": [{"x": 0, "y": 0.85, "angle": 0, "damage": 1, "radius": 1, "speed": 1}]}
      ]
    }
  }
},
"pickups": { "dropChance": 0.10, "maxDropsPerWave": 2, "coreChance": 0.5, "...": "..." }
```

Shot keys are all optional except none (defaults: `x` 0, `y` 0.85, `angle` 0,
`damage`/`radius`/`speed` 1, `pierce` 1, `splash` 0, `chain` 0, `visual`
`"bolt"`). `splash` is the splash radius in world units, `chainRange` the arc
range, `chainDamage` / `splashDamage` override the weapon-level fractions.
Parsing normalises every weapon to exactly `maxLevel + 1` levels (padding with
the last level or truncating) and clamps all values.

Code touchpoints:

- `src/gameplay/Weapon.h/.cpp` — `WeaponType`, `ShotSpec`, `WeaponLevel`,
  `WeaponDef`, `WeaponCatalog`, defaults and parse helpers.
- `src/gameplay/Pickup.h/.cpp` — `PickupType`, `PickupTuning`, `Pickup`,
  `PickupPool`.
- `src/gameplay/Player.h/.cpp` — `WeaponState{type, level, damage,
  fireInterval, projectileSpeed}`, heat/overheat, `equipWeapon`,
  `upgradeWeapon`, `applyDeathPenalty`, `resetHeat`.
- `src/gameplay/GameSession.h/.cpp` — volley firing, pickups, drops, relief
  drops, splash/chain/pierce resolution, wave drop budget.
- `src/gameplay/ProjectilePool.h` — `Projectile` traits (`pierce`,
  `splashRadius`, `chainCount`, `visual`, `hitMask`).
- `src/app/GameScene.h/.cpp` — pickup drawing, HUD row, event handling.
- `src/audio/Audio.h/.cpp` — `Pickup`, `Overheat` effects.

## 4. Pickup art briefs (for the external SVG model)

128 × 128 canvas, transparent background, centred, no text, same upper-left
key light and emissive language as the accepted sprites (see
`docs/ART_DIRECTION.md` §3). Both families must read at 32 px and must not be
confusable with the round enemy laser eggs or the thin player bolts.

- **`pickup_star_core.svg`** — a luminous white-cyan energy core: a round
  pearl-white centre with a soft radial halo, enclosed by a thin faceted ring
  and **three small orbiting motes** (one gold, one cyan, one white) at 120°
  apart. No atom symbol, no text, no wings.
- **`pickup_beacon_<weapon>.svg`** (5 files) — a spinning **supply pod**: a
  chamfered square crate seen top-down with a diagonal ribbon cross and a
  small bow/loop at the centre; the crate body uses the weapon's **box**
  colour, the ribbon uses its **ribbon** colour, and a thin emissive seam in
  the weapon's **accent** colour glows between body and ribbon. Geometry is
  identical across the five files; only the three colours change. Palettes:
  - `pickup_beacon_pulse_repeater.svg` — box `#1C4A66`, ribbon `#D6F4FF`, accent `#96E1FF`
  - `pickup_beacon_nova_scatter.svg` — box `#6A4A12`, ribbon `#FFE9A8`, accent `#FFD24A`
  - `pickup_beacon_prism_lance.svg` — box `#5C1E4C`, ribbon `#FFB3EC`, accent `#FF6BD6`
  - `pickup_beacon_cinder_mortar.svg` — box `#5E1E14`, ribbon `#FFB39E`, accent `#FF6A4A`
  - `pickup_beacon_arc_coil.svg` — box `#125248`, ribbon `#B8FFEE`, accent `#5CF2C8`

Until these SVGs are delivered the scene draws procedural stand-ins (glowing
orb + orbiting motes for cores; tinted crate + ribbon for beacons) so the
gameplay loop is fully playable. Status: `pickup_star_core.svg` is delivered,
accepted and wired (`assets/art/png/pickup_star_core_64.png`, procedural
fallback kept); the five beacon SVGs are still pending.

## 5. Staged plan

| Slice | Content | Status |
| --- | --- | --- |
| **6a** | Weapon catalog with power levels, volley patterns, heat/overheat, Star Core, Weapon Beacon, drop budget, death penalty, relief drops, Full Power bonus, HUD row, sounds, tests | **Implemented** (2026-12-21, TD-016) |
| 6b | **Nova Salvage → Nova Bomb**: destroyed enemies drop salvage shards; a 25-unit counter fills and grants one Nova Bomb (egg-shaped shell flies to the screen centre, clears enemy shots, heavy radial damage); counter persists per session, shared co-op pool | Designed, not implemented |
| 6c | **Wingman pods** (satellite analogue): rare drops from elite/boss enemies, dock to the wing for 20 s, fire a weaker copy of the owner's volley, lost on death | Designed, not implemented |
| 6d | Boss waves with guaranteed Beacon + Relief drops (9 cores), multi-kill / no-pickup / clean-sweep bonuses, difficulty tiers (weapon-drop chance, relief off on hardest) | Planned |
| 6e | Pickup sprites from the SVG model (`pickup_star_core.svg`, five `pickup_beacon_*.svg`), rasterised to 64 px PNGs | Briefs above |
