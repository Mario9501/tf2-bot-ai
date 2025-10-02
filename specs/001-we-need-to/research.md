# Research Document: TF2 Bot AI Overhaul

**Feature**: 001-we-need-to
**Date**: 2025-10-02
**Status**: Complete

## Executive Summary

This research document addresses 6 remaining clarification items from spec.md and establishes technical foundations for implementing a comprehensive TF2 bot AI overhaul using Source SDK 2013's NextBot framework.

---

## 1. Resolving Specification Ambiguities

### 1.1 Bot Class Balancing Strategy (FR-025)
**Question**: Should bots auto-balance classes or follow admin-specified restrictions?

**Decision**: Hybrid approach - intelligent auto-balancing with admin override capability

**Rationale**:
- TF2's meta-game emphasizes team composition (1 Medic, 1-2 Engineers, balanced offense/defense)
- Server admins need control for custom game modes or restrictions
- Bots should fill composition gaps when humans leave/join

**Implementation**:
- Default behavior: Auto-balance using composition rules (max 2 Engineers, min 1 Medic if team >4 players, etc.)
- ConVars: `tf_bot_force_class`, `tf_bot_auto_balance` for admin control
- Bots check composition every respawn and switch if unbalanced

**Alternatives Considered**:
- Pure auto-balance: Too rigid for custom modes
- Admin-only control: Burdens admins with micromanagement

---

### 1.2 Bot Stuck Detection & Recovery (Edge Case)
**Question**: Should bots detect stuck state and suicide/respawn, teleport, or use failsafe navigation?

**Decision**: Multi-tier recovery system (failsafe nav → stuck detection → respawn)

**Rationale**:
- Teleporting breaks immersion and is exploitable
- Respawning is acceptable TF2 behavior (existing players use `kill` command)
- Stuck detection prevents permanent bot failures

**Implementation**:
- **Tier 1**: Path replanning with relaxed constraints (5 second interval)
- **Tier 2**: Stuck detection via position delta (<10 units over 8 seconds) → respawn via `ForceRespawn()`
- **Tier 3**: Fallback to nearest known-good nav area if path fails repeatedly
- Log stuck events for nav mesh debugging

**Alternatives Considered**:
- Teleporting: Breaks game authenticity
- Suicide command: Works but lacks graduated response

---

### 1.3 Difficulty-Based Aim Accuracy Ranges (FR-007)
**Question**: What accuracy ranges define Easy/Normal/Hard/Expert/Impossible difficulties?

**Decision**: Progressive accuracy scaling with class-specific modifiers

**Accuracy Model**:
| Difficulty | Base Accuracy | Reaction Time | Notes |
|-----------|---------------|---------------|-------|
| Easy      | 30-50%        | 0.5-0.8s      | Wide spread, delayed shots |
| Normal    | 50-70%        | 0.3-0.5s      | TF2 average player baseline |
| Hard      | 70-85%        | 0.15-0.3s     | Above-average tracking |
| Expert    | 85-95%        | 0.10-0.15s    | Near-perfect tracking |
| Impossible| 95-100%       | 0.05-0.10s    | Inhuman precision (testing/challenge) |

**Class Modifiers**:
- Sniper: +10% accuracy (precision class)
- Heavy: -5% accuracy (suppressive fire)
- Pyro: -10% accuracy (area weapon)
- Scout: -5% accuracy (high mobility reduces stability)

**Rationale**:
- Impossible difficulty intentionally unfair (challenge modes, testing)
- Normal ~= average human player for fair bot fill
- Reaction time gates difficulty as much as accuracy

**Alternatives Considered**:
- Fixed percentages: Doesn't account for class weapon variance
- Skill-rating system: Overly complex for server admin configuration

---

### 1.4 Bot Cover-Seeking Behavior (FR-009)
**Question**: Cover-seeking aggressiveness threshold not specified

**Decision**: Health-based threshold with class-specific courage modifiers

**Thresholds**:
- **Critical (<50 HP)**: All classes seek cover immediately
- **Low (50-100 HP)**: Seek cover if under fire from >2 enemies OR losing health >20 HP/sec
- **Medium (100-150 HP)**: Support classes (Medic, Engineer, Sniper) seek cover; offense classes continue fight
- **High (>150 HP)**: Only Medic seeks cover to preserve ÜberCharge

**Class Courage Modifiers**:
- Scout: Aggressive (disengage at 30 HP)
- Soldier/Demoman/Heavy: Normal
- Medic: Cautious (disengage at 120 HP if ÜberCharge >80%)
- Engineer: Defensive (stays near buildings unless <50 HP)
- Sniper: Cautious (prioritizes sightline preservation)
- Spy: Evasive (cloaks instead of cover-seeking)

**Rationale**:
- Medic preservation is highest priority (ÜberCharge investment)
- Heavy-class bots are "tanks" and should play aggressively
- Low-HP classes naturally more cautious

**Alternatives Considered**:
- Fixed HP threshold: Doesn't respect class roles
- Damage-rate only: Burst damage (headshots) wouldn't trigger retreat

---

### 1.5 Medic ÜberCharge Deployment Strategy (FR-012)
**Question**: Deployment criteria - offensive pushes vs defensive saves vs percentage threshold?

**Decision**: Context-aware deployment with priority system

**Priority System** (highest to lowest):
1. **Emergency Save** (100% → deploy): Pocket patient critical (<50 HP) AND under fire
2. **Offensive Push** (>80% → deploy): Team has numbers advantage (teammate count >enemy count within 500 units) AND near objective
3. **Defensive Counter** (>70% → deploy): Enemy ÜberCharge deployed within 700 units (counter-Über)
4. **Critical Point Defense** (>90% → deploy): Losing contested point AND <10 seconds to cap
5. **Timeout Prevention** (100% held >30s): Deploy on next push to avoid waste

**Never Deploy**:
- No allies within 300 units
- Pocket patient is Spy (disguise breaks)
- Setup time or humiliation phase

**Rationale**:
- Wasting Über is worse than holding too long (30s+ build time)
- Emergency saves preserve team momentum
- Counter-Übering is critical TF2 meta-game tactic

**Alternatives Considered**:
- Percentage-only: Doesn't respond to tactical situations
- Pure offensive: Defensive emergencies waste Über investments

---

### 1.6 Heavy-Medic Pairing Logic (FR-018)
**Question**: Active pairing logic or opportunistic healing?

**Decision**: Opportunistic with preference system (no hard pairing)

**Behavior**:
- Medic bots prioritize healing by class role (Heavy > Soldier > Demoman > others)
- If Heavy is at full health and pushing, Medic follows naturally
- No exclusive pairing - Medics dynamically allocate based on:
  - Injury severity (critical patients take priority)
  - ÜberCharge build rate (faster on injured targets)
  - Tactical position (Medic won't suicide to reach Heavy)

**Heavy Awareness**:
- Heavy bots recognize nearby Medics via `INextBot::GetNearestKnown(TF_CLASS_MEDIC)`
- If Medic is pocketing Heavy, Heavy plays more aggressively (higher courage threshold)
- Heavy provides cover by body-blocking for Medic

**Rationale**:
- Hard pairing creates coordination failures (Heavy dies, Medic stranded)
- Opportunistic healing mirrors human Medic behavior
- Heavy-Medic combo emerges naturally from priority system

**Alternatives Considered**:
- Buddy system: Too rigid, fails when one partner dies
- Pure opportunistic: Doesn't leverage Heavy's tanking capability

---

## 2. Source SDK 2013 NextBot Architecture

### 2.1 NextBot Framework Overview

**Core Classes**:
- `INextBot`: Base bot entity interface (locomotion, vision, cognition)
- `INextBotComponent`: Modular subsystem (locomotion, vision, body, intention)
- `Path`: Navigation pathfinding and following
- `NextBotGroundLocomotion`: Movement execution
- `IVision`: Entity awareness and line-of-sight tracking

**Existing TF2 Bot Usage** (source-sdk-2013/mp/src/game/server/tf/):
- `bot/tf_bot.h/cpp`: Base `CTFBot` class extending `INextBot`
- `bot/behavior/tf_bot_behavior.h`: Behavior tree system using `Action<CTFBot>` pattern
- `bot/tf_bot_manager.cpp`: Bot spawning and lifecycle management

**Integration Points**:
- `CTFPlayer` → `CTFBot` inherits player entity with AI overrides
- `CNavMesh` → TF2-specific navigation mesh (extends generic Source nav)
- `CTFBotSquad` → Team coordination primitive (existing but underutilized)

**Key Limitations**:
- Existing bots use hardcoded behavior scripts (limited tactical depth)
- No difficulty scaling system (accuracy is fixed)
- Engineer/Medic behaviors are rudimentary

---

### 2.2 Recommended Architecture Extensions

**Component Hierarchy**:
```
CTFBot (existing, extend)
├── CTFBotLocomotion (existing, add advanced movement)
├── CTFBotVision (existing, add threat prioritization)
├── CTFBotIntention (existing, replace with new behavior tree)
├── [NEW] CTFBotDifficulty (accuracy/reaction time scaling)
└── [NEW] CTFBotTacticalSenses (cover detection, objective awareness)
```

**Behavior Tree Structure** (replace existing `Action<CTFBot>` chains):
- **Root**: `CTFBotMainAction` - selects high-level behavior
  - **Offensive**: `AttackObjectiveAction`, `CombatAction`, `PursueEnemyAction`
  - **Defensive**: `DefendPointAction`, `PatrolAction`
  - **Support**: `HealTeammatesAction` (Medic), `BuildStructuresAction` (Engineer)
  - **Utility**: `SeekHealthAction`, `SeekAmmoAction`, `RetreatAction`

**Data Flow**:
1. `CTFBotVision` updates threat database each tick
2. `CTFBotIntention` evaluates behavior tree (0.1s interval)
3. Selected behavior queries `CTFBotTacticalSenses` for nav goals
4. `CTFBotLocomotion` executes movement via `Path` following

---

## 3. TF2 Class-Specific Behavior Patterns

### 3.1 Offensive Classes

**Scout**:
- High mobility, flank routes prioritized
- Hit-and-run tactics: engage → damage → retreat if outgunned
- Capture objectives when uncontested (speed advantage)
- Use double-jump for evasion and vertical mobility

**Soldier**:
- Rocket-jump to high ground (Hard+ difficulty)
- Splash damage positioning (target clusters, chokepoints)
- Ground-pound vulnerable targets (Snipers, Engineers)
- Coordinate with Medic for bombing runs

**Pyro**:
- Close-range ambush positioning (corners, tight spaces)
- Airblast projectile reflection (Expert+ difficulty)
- Spy-checking near objectives and teammates
- Area denial via afterburn

**Demoman**:
- Sticky-trap chokepoints and objectives
- Sticky-jump for flanking (Hard+ difficulty)
- Grenade launcher for direct combat
- Deny area control to enemy teams

---

### 3.2 Defensive Classes

**Heavy**:
- Anchor defensive positions
- Pre-spin minigun at corners when expecting enemies
- Push with Medic, retreat without support
- Protect Medic and Engineers

**Engineer**:
- Building placement: Sentry (cover objective), Dispenser (near team), Teleporter (spawn→front)
- Upgrade priority: Sentry to L2 → Teleporter exit → Dispenser → Sentry L3
- Respond to sapped buildings (prioritize active combat buildings)
- Relocate if position overrun (>3 enemies, no team support)

**Demoman** (can also play defensively):
- Sticky-trap key entry points
- Protect Engineer nests from Übers

---

### 3.3 Support Classes

**Medic**:
- Primary: Heal lowest-HP ally within 600 units
- Secondary: Build Über on Heavy/Soldier pushing forward
- Deploy per priority system (see 1.5)
- Stay behind front line, use corners for cover
- Call for help when attacked

**Sniper**:
- Position at vantage points with sightline to objectives
- Prioritize: Medics > Heavy > Engineers > others
- Relocate if flanked or repeatedly counter-sniped
- Charged headshots at Hard+ difficulty

**Spy**:
- Disguise as enemy team before advancing
- Use cloak to bypass sentries and front lines
- Backstab priority: Medics > Engineers > Snipers > Heavy
- Sap buildings when Engineer distracted or dead
- Retreat and re-disguise if discovered

---

## 4. Navigation Mesh Generation Approaches

### 4.1 Source Engine Navigation Mesh System

**Existing System** (`nav_mesh.h/cpp`):
- `CNavArea`: Convex walkable polygon with connections
- `CNavLadder`: Climbable surface
- `CNavMesh`: Global mesh database, pathfinding (`A*` search)
- Attributes: `CROUCH`, `JUMP`, `AVOID`, `NO_MERGE`, etc.

**TF2-Specific Extensions** (`tf_nav_mesh.h/cpp`):
- `CTFNavArea`: Adds TF2 attributes (control point proximity, sentry spots, sniper spots)
- `TFNavAttributeType`: `TF_NAV_SPAWN_ROOM`, `TF_NAV_CONTROL_POINT`, `TF_NAV_SNIPER_SPOT`, etc.

---

### 4.2 Automatic Generation Strategy

**Generation Pipeline** (executed via `nav_generate` console command):

**Phase 1 - Walkable Surface Sampling** (2-3 minutes for medium map):
1. Grid-walk algorithm: Spawn AI "walker" at player spawns
2. Walker moves in cardinal directions, dropping nav "seeds" every 128 units
3. Seeds expand to flood-fill walkable surfaces (collision detection)
4. Generate `CNavArea` polygons from contiguous regions

**Phase 2 - Connection Building** (30 seconds):
1. Connect adjacent nav areas (shared edge → `CNavArea::ConnectTo()`)
2. Mark jumpable connections (height delta <72 units, gap <64 units)
3. Detect ladders via brush entities → create `CNavLadder`

**Phase 3 - TF2 Attribute Tagging** (30 seconds):
1. Mark areas near `team_control_point` entities as `TF_NAV_CONTROL_POINT`
2. Detect high-ground with long sightlines → `TF_NAV_SNIPER_SPOT`
3. Mark spawn room exits as `TF_NAV_SPAWN_ROOM_EXIT`
4. Tag narrow corridors as `TF_NAV_NARROW` (Sentry weakness)

**Phase 4 - Manual Refinement** (map-author responsibility):
- Use `nav_edit` mode to fix generation errors
- Mark combat areas, cover spots, ammo/health locations
- Optimize for competitive play (remove exploit paths)

---

### 4.3 Runtime Mesh Loading

**Default Behavior**:
- On map load, check for `maps/<mapname>.nav` file
- If found: Load pre-baked mesh (0.5-2 seconds load time)
- If missing: Warn admin, bots won't spawn without mesh

**Auto-Generation Fallback** (optional ConVar):
- `tf_bot_nav_auto_generate 1`: Trigger generation on missing mesh
- Trade-off: 3-5 minute initial lag vs. requiring pre-baking
- Recommendation: Disable for production, enable for development/testing

---

## 5. Difficulty Scaling Algorithms

### 5.1 Aim Accuracy Implementation

**Model**: Cone-of-fire spread with difficulty-based cone angle

**Algorithm**:
```cpp
// Pseudocode
Vector GetAimDirection(CTFBot *bot, CTFPlayer *target) {
    Vector ideal_aim = (target->WorldSpaceCenter() - bot->EyePosition()).Normalized();

    float cone_angle = bot->GetDifficultyProfile()->GetAimSpread(); // Degrees
    float random_yaw = RandomFloat(-cone_angle, cone_angle);
    float random_pitch = RandomFloat(-cone_angle, cone_angle);

    QAngle spread(random_pitch, random_yaw, 0);
    Vector actual_aim;
    AngleVectors(ideal_aim.ToAngles() + spread, &actual_aim);

    return actual_aim;
}
```

**Cone Angles**:
- Easy: 8-12° spread
- Normal: 4-8° spread
- Hard: 2-4° spread
- Expert: 0.5-2° spread
- Impossible: 0-0.5° spread

**Class Adjustments**:
- Sniper: Reduce cone by 50% (precision weapon)
- Heavy: Minigun has inherent spread, reduce adjustment
- Pyro: Flame spread ignores cone (area weapon)

---

### 5.2 Reaction Time Implementation

**Model**: Delay buffer before firing/responding to threats

**Algorithm**:
```cpp
// Pseudocode
void CTFBot::OnEnemyDetected(CTFPlayer *enemy) {
    float reaction_delay = m_difficultyProfile->GetReactionTime();
    m_threatDatabase->AddThreat(enemy, gpGlobals->curtime + reaction_delay);
}

void CTFBot::Think() {
    CTFPlayer *threat = m_threatDatabase->GetHighestActiveThreat(gpGlobals->curtime);
    if (threat && threat->IsActiveThreatTime()) {
        EngageTarget(threat);
    }
}
```

**Reaction Times** (see 1.3 table):
- Easy: 0.5-0.8s (delayed, predictable)
- Normal: 0.3-0.5s (human-like)
- Hard: 0.15-0.3s (above-average)
- Expert: 0.10-0.15s (competitive player)
- Impossible: 0.05-0.10s (robotic)

---

### 5.3 Tactical Complexity Scaling

**Decision**: Behavior tree depth increases with difficulty

**Easy**:
- Simple combat (attack nearest enemy)
- No advanced movement (no rocket-jumping)
- Ignore ÜberCharge optimization

**Normal**:
- Basic target prioritization (Medics > others)
- Use health packs when injured
- Medics build and deploy Über (simple rules)

**Hard**:
- Advanced movement (rocket-jump, sticky-jump)
- Cover-seeking behavior
- Team coordination (push with allies)
- Engineer optimal building placement

**Expert**:
- Predictive aiming (target velocity compensation)
- Counter-ÜberCharge tactics
- Spy disguise deduction
- Pyro airblast timing

**Impossible**:
- Perfect target tracking
- Instant threat response
- Frame-perfect movement tech
- Omni-directional awareness (no "blind" spots)

---

## 6. Engineer Building Placement Strategies

### 6.1 Sentry Gun Placement

**Scoring Algorithm** (evaluate nav areas near objectives):
```cpp
float ScoreSentryPosition(CTFNavArea *area) {
    float score = 0.0f;

    // Positive factors
    score += area->GetDistanceToControlPoint() / 100.0f; // Closer is better (max +10)
    score += area->GetCoverFromMultipleAngles(); // Corner coverage (0-5)
    score += area->HasHeightAdvantage() ? 5.0f : 0.0f; // High ground bonus
    score += area->GetSightlineToObjective() / 10.0f; // Vision range (max +10)

    // Negative factors
    score -= area->GetExposureToSniperSpots() * 2.0f; // Vulnerable to Snipers (-0 to -10)
    score -= area->IsNarrowChoke() ? 5.0f : 0.0f; // Easy to spam explosives
    score -= area->GetDistanceToTeammateCluster() / 50.0f; // Isolated sentries die (-0 to -5)

    return score;
}
```

**Placement Rules**:
- Minimum distance from other sentries: 512 units (avoid overlap)
- Must have ammo source within 1000 units (dispenser or ammo pack)
- Avoid predictable spots (immediately outside spawn)
- Relocate if destroyed repeatedly (>2 times in 60 seconds)

---

### 6.2 Dispenser Placement

**Priority**:
1. **Near Sentry** (256-512 units): Provides Engineer with ammo/health for repairs
2. **Team Cluster** (Heavy/Soldier frequent path): Sustain pushes
3. **Safe Location**: Behind cover, not front-line exposed

**Scoring**:
- Teammate traffic density (path heat map)
- Distance to sentry (optimal: 384 units)
- Cover from enemy fire

---

### 6.3 Teleporter Placement

**Exit Placement** (priority order):
1. Near active front line (not objective - too exposed)
2. Hidden from obvious sightlines (corner, behind prop)
3. Close to dispenser for synergy

**Entrance Placement**:
- Inside spawn room (standard)
- Hidden from Spy sapping (corner, not central)

**Upgrade Priority**:
- Exit first (faster team reinforcement)
- Entrance second (redundancy, faster self-use)

---

### 6.4 Building Maintenance

**Repair Priority** (under attack):
1. Sentry at >50% health (keep firing)
2. Teleporter exit (preserve team mobility)
3. Dispenser (sustain team)
4. Sentry at <50% health (likely lost, build new)

**Relocation Triggers**:
- Position overrun (>3 enemies, no allies)
- Building destroyed >2 times in 60 seconds (predictable spot)
- Team objective moved (payload advanced, point captured)

**Metal Management**:
- Reserve 130 metal for emergency rebuilds
- Prioritize ammo pickups over scrap metal (faster)
- Don't over-upgrade (L2 sufficient for mobile defense)

---

## 7. Performance Profiling Approach

### 7.1 VProf Integration

**VProf System** (`vprof.h`):
- Valve's hierarchical profiling system (built into Source SDK)
- Macros: `VPROF_BUDGET(name, group)` for scoped timing
- Output: `vprof_generate_report` console command

**Instrumentation Points**:
```cpp
// In CTFBot::Update()
VPROF_BUDGET("CTFBot::Update", "TF2Bots");

void CTFBot::Update() {
    {
        VPROF_BUDGET("CTFBot::UpdateVision", "TF2Bots");
        m_vision->Update();
    }
    {
        VPROF_BUDGET("CTFBot::UpdateIntention", "TF2Bots");
        m_intention->Update();
    }
    {
        VPROF_BUDGET("CTFBot::UpdateLocomotion", "TF2Bots");
        m_locomotion->Update();
    }
}
```

---

### 7.2 Performance Targets

**Target**: <0.5ms per bot at 66 tick rate (15.15ms frame budget)

**Budget Breakdown** (20 bots = 10ms total):
- Vision/Threat Detection: 0.15ms per bot (30% of budget)
- Pathfinding/Navigation: 0.20ms per bot (40% of budget)
- Behavior Tree Evaluation: 0.10ms per bot (20% of budget)
- Locomotion Execution: 0.05ms per bot (10% of budget)

**Optimization Strategies**:
- **Amortization**: Update 5 bots per tick (spread 20 bots over 4 ticks)
- **LOD System**: Distant bots use simplified behavior (reduce vision range, path updates)
- **Spatial Partitioning**: Use CNavMesh for nearest-entity queries (avoid O(n²) loops)
- **Memory Pooling**: Pre-allocate behavior nodes, avoid per-tick `new/delete`

---

### 7.3 Validation Process

**Test Scenarios**:
1. **Idle**: 20 bots standing still (baseline overhead)
2. **Pathfinding**: 20 bots pathing to objectives (worst-case nav)
3. **Combat**: 20 bots in teamfight (vision + combat logic)
4. **Mixed**: 10 bots combat, 5 pathing, 5 idle (realistic)

**Acceptance Criteria**:
- `host_timescale 1.0` maintained for all scenarios
- No frame spikes >20ms (max 4ms overage)
- `vprof_generate_report` shows <0.5ms average per bot

**Regression Testing**:
- Profile after every major behavior addition
- Compare against baseline (establish in quickstart.md)
- Flag any >10% increase in timings

---

## 8. Development Tools & Debugging

### 8.1 ConVar Debug Commands

**Proposed Commands**:
- `tf_bot_debug_aim 1`: Show aim cone visualization (red line = ideal, green = actual)
- `tf_bot_debug_behavior 1`: Print active behavior tree node per bot (console spam)
- `tf_bot_debug_vision 1`: Draw threat lines to known enemies
- `tf_bot_debug_navigation 1`: Render active path (blue line)
- `tf_bot_debug_difficulty 1`: Display difficulty stats (accuracy, reaction time) per bot

---

### 8.2 Testing Infrastructure

**Custom Test Framework** (integrate with SDK):
- Use `CBaseEntity::Create()` to spawn bots in test scenarios
- Headless server mode for automated tests (no rendering overhead)
- Lua or Python scripting for test definitions

**Test Structure**:
```
tests/
├── bot_navigation_test.cpp (pathfinding validation)
├── bot_combat_test.cpp (aim accuracy validation)
├── bot_engineer_test.cpp (building placement scoring)
└── bot_performance_test.cpp (VProf regression tests)
```

---

## 9. Risk Assessment

### 9.1 Technical Risks

| Risk | Impact | Likelihood | Mitigation |
|------|--------|------------|------------|
| Performance exceeds 0.5ms/bot | High | Medium | Amortization, LOD system, early profiling |
| Nav generation fails on complex maps | Medium | Medium | Fallback to manual mesh authoring |
| NextBot limitations block advanced AI | High | Low | Research existing behavior tree limits early |
| Cross-platform build failures | Medium | Low | Test on Steam Runtime container from day 1 |
| Existing bot code conflicts | Low | Medium | Namespace carefully, extend don't replace |

---

### 9.2 Scope Risks

| Risk | Impact | Likelihood | Mitigation |
|------|--------|------------|------------|
| 9 classes × 5 difficulties = 45 behavior variants | High | High | Share behavior trees, parameterize by difficulty |
| 33 functional requirements underestimated | Medium | Medium | TDD enforcement, incremental delivery |
| Custom map nav mesh generation too slow | Low | Medium | Document manual workflow, auto-gen optional |

---

## 10. Open Questions for Next Phase

1. **SDK Version**: Confirm `source-sdk-2013` branch vs. TF2 leak - which SDK are we targeting?
2. **Build System**: VPC project files or CMake for modern build?
3. **Test Runner**: Use existing CTest/GTest or custom framework?
4. **Existing Bot Code**: Extend `CTFBot` or create new `CTFBotRevamped` class?
5. **Deployment**: Server plugin (.so/.dll) or engine modification?

**Recommendation**: Address #1 and #4 before Phase 1 design (affects file structure)

---

## References

- Source SDK 2013: https://github.com/ValveSoftware/source-sdk-2013
- NextBot Documentation: Valve Developer Community Wiki
- TF2 Competitive Meta: RGL.gg, ETF2L ruleset documentation
- Navigation Mesh Specification: `nav_file_version.h` in SDK

**Completion Date**: 2025-10-02
**Next Phase**: Phase 1 - Data Model & Contracts
