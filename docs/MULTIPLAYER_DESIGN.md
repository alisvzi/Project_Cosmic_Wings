# Multiplayer Design — Local Co-op

## Initial scope
- Local multiplayer only.
- One or two active players.
- One shared screen and shared camera.
- No split-screen in the initial release.
- No online networking in the initial release.

## Player independence
Each player has a stable PlayerId and independent:
- input action map
- transform and movement state
- health and shield
- weapon and upgrade state
- special ability cooldown/state
- animation and damage feedback

## Shared session
The session owns:
- wave progression
- enemy population
- boss state
- shared score (with optional contribution statistics)
- difficulty settings
- session pause/result state

## Initial keyboard defaults
Player 1: WASD, Space to fire, Left Shift for special.
Player 2: Arrow keys, Enter to fire, Right Shift for special.

All bindings must be reconfigurable. Support two controllers and keyboard/controller combinations. Verify simultaneous keyboard input on target hardware; allow remapping if keyboard rollover limitations prevent a desired combination.

## Design decisions still required
- Whether a player can revive the other.
- Shared lives versus individual lives.
- Continue rules after one player is defeated.
- Power-up ownership and pickup fairness.
- Whether score is purely shared or also tracks per-player contribution.

Do not silently decide these rules; propose defaults and document the decision before implementation.

## Adopted defaults (implemented in Phase 3 — TD-013)

The Phase 3 decision gate adopted the proposals below as the current rules, implemented in `gameplay::GameSession` and `gameplay::GameplayConfig` (tuning lives in `assets/data/gameplay.json`):

- **Lives:** Shared pool of 3 lives per session (single-player uses the same pool model with 1 active player), configurable per player count.
- **One player defeated:** If a life remains, the defeated ship respawns after a short delay (2.0 s) at the bottom-centre of the playfield with brief invulnerability (1.5 s). If no lives remain, the ship is `Defeated`; the session enters game-over when all active ships are defeated.
- **Revive:** No mid-wave manual revive in the initial version; co-op revive may be revisited after the vertical slice.
- **Pickup ownership:** Pickups are collected by whichever ship touches them. A per-player "last hit by" memory is not used; fairness is handled by alternating drop lanes/seeds in data-driven wave definitions.
- **Score:** One shared score plus optional per-player contribution counters (shots fired, damage dealt, deaths) stored in session stats for the results screen; controlled by `SessionRules::trackContributions`.
- **Initial invulnerability:** Both ships start with 1.5 s of invulnerability after spawn/reset.

**Implementation status (Phase 3, verified 2026-12-20):** input isolation, simultaneous move/fire, shared lives, respawn and game-over rules are covered by `tests/input_tests.cpp` and `tests/gameplay_tests.cpp` (49/49 ctest pass on `windows-mingw`). Still open for the product owner: whether one player should be able to revive the other, and whether pickups need explicit fairness rules once waves exist (Phase 5).

## Phase 5 status (cooperative vertical slice — TD-015)

- **Shared score with per-player contribution:** destroying an enemy credits the shared score and the owning player's `damageDealt` counter (`GameSession::awardScore(points, playerIndex)`); the wave-clear bonus is shared and unattributed (`playerIndex = -1`). Covered by `TwoPlayerCoopTracksContributionsIndependently`.
- **Independent player HUD states:** each player row shows its own `HUD_HP` / `HUD_SHIELD`, overdrive state, or `HUD_RESPAWN {seconds}` / `HUD_DEFEATED`; damage from enemy shots and enemy body collisions is applied per slot (`damagePlayer`), and invulnerable ships (initial spawn / respawn) ignore it. Both players share the same enemy waves, score and life pool; a single-player session uses the same code path with one active slot (`SinglePlayerCompletesWaveWithoutCoopPartner`).
- **Shared lives unchanged:** 3 shared lives, 2.0 s respawn delay, 1.5 s invulnerability; a destroying hit consumes one shared life.
- **Still open:** mid-wave revive, pickup ownership/fairness (no pickups yet — Phase 6), and per-player difficulty scaling (not planned for the vertical slice).
