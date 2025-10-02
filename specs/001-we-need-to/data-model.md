# Data Model: TF2 Bot AI Overhaul

**Feature**: 001-we-need-to
**Date**: 2025-10-02
**Status**: Complete

## Overview

This document defines the core entities, state machines, and relationships for the TF2 Bot AI overhaul system. All entities extend or integrate with existing Source SDK 2013 NextBot framework classes.

---

## 1. Entity Definitions

### 1.1 CTFBot (Extended Existing Entity)

**Extends**: `CTFPlayer` (via existing SDK implementation)

**Purpose**: AI-controlled player entity with difficulty scaling, behavioral state management, and class-specific tactics.

**Key Attributes**:
```cpp
class CTFBot : public CTFPlayer {
public:
    // Existing SDK attributes (preserved)
    INextBot *GetBotInterface();
    CTFBotVision *GetVision();
    CTFBotLocomotion *GetLocomotion();

    // New attributes (to be added)
    CTFBotDifficulty *GetDifficultyProfile();
    CTFBotTacticalSenses *GetTacticalSenses();
    BehavioralState GetCurrentState();
    CTFNavArea *GetCurrentObjective();

private:
    // New member variables
    CTFBotDifficulty *m_difficultyProfile;          // Aim accuracy, reaction time config
    CTFBotTacticalSenses *m_tacticalSenses;         // Cover detection, objective awareness
    BehavioralState m_currentBehaviorState;         // High-level AI state
    CHandle<CTFNavArea> m_hCurrentObjective;        // Active nav goal
    CountdownTimer m_behaviorUpdateTimer;           // Throttle behavior tree (0.1s)
    CountdownTimer m_stuckDetectionTimer;           // Position delta check (8.0s)
    Vector m_lastKnownPosition;                     // For stuck detection
    int m_stuckCounter;                             // Consecutive stuck detections
};
```

**Lifecycle**:
1. **Spawn**: `CTFBotManager::OnMapStart()` creates bot via `CreateBot()`
2. **Initialization**: `CTFBot::Spawn()` assigns team, class, difficulty profile
3. **Active**: `CTFBot::Update()` called every server tick (66 Hz)
4. **Death**: `CTFBot::Event_Killed()` triggers respawn timer
5. **Removal**: `CTFBotManager::OnLevelShutdown()` destroys bot entity

**Relationships**:
- 1:1 with `CTFBotDifficulty` (composition)
- 1:1 with `CTFBotTacticalSenses` (composition)
- 1:N with `CTFPlayer` (can target/heal multiple players)
- N:1 with `CTFBotSquad` (optional team coordination)
- 1:1 with `BehavioralState` (state machine)

---

### 1.2 CTFBotDifficulty (New Entity)

**Purpose**: Encapsulates difficulty-specific parameters for aim accuracy, reaction time, and tactical complexity.

**Attributes**:
```cpp
enum BotDifficulty {
    BOT_DIFFICULTY_EASY = 0,
    BOT_DIFFICULTY_NORMAL,
    BOT_DIFFICULTY_HARD,
    BOT_DIFFICULTY_EXPERT,
    BOT_DIFFICULTY_IMPOSSIBLE
};

class CTFBotDifficulty {
public:
    BotDifficulty GetLevel();
    float GetAimSpreadDegrees();             // Cone of fire angle
    float GetReactionTimeSeconds();          // Threat response delay
    bool CanUseAdvancedMovement();           // Rocket-jump, sticky-jump
    float GetCoverSeekingThreshold();        // HP % to retreat
    float GetTargetLeadPrediction();         // Projectile lead accuracy (0.0-1.0)

    // Class-specific modifiers
    float GetClassAimModifier(TFClass class); // Sniper +10%, Heavy -5%, etc.

private:
    BotDifficulty m_level;
    float m_aimSpread;                       // Base spread in degrees
    float m_reactionTime;                    // Base reaction delay in seconds
    bool m_advancedMovement;                 // Enable explosive jumping
    float m_coverThreshold;                  // HP threshold for retreat
};
```

**Lifecycle**:
- **Creation**: Instantiated in `CTFBot::Spawn()` based on ConVar or explicit assignment
- **Immutable**: Difficulty doesn't change during bot lifetime (requires respawn to change)

**Relationships**:
- 1:1 with `CTFBot` (owned by bot)
- N:1 global mapping (many bots can share same difficulty level, but each has own instance)

**Difficulty Profiles** (from research.md):

| Difficulty | Aim Spread | Reaction Time | Advanced Movement | Cover Threshold |
|-----------|-----------|---------------|------------------|----------------|
| Easy      | 10°       | 0.65s         | No               | 100 HP         |
| Normal    | 6°        | 0.40s         | No               | 80 HP          |
| Hard      | 3°        | 0.22s         | Yes              | 60 HP          |
| Expert    | 1°        | 0.12s         | Yes              | 50 HP (class-dependent) |
| Impossible| 0.25°     | 0.07s         | Yes              | 30 HP          |

---

### 1.3 BehavioralState (State Machine)

**Purpose**: High-level AI goal driving decision-making and behavior tree selection.

**States**:
```cpp
enum BehavioralState {
    STATE_IDLE = 0,              // No objective, wandering
    STATE_ATTACKING_OBJECTIVE,   // Moving to capture point / push payload
    STATE_DEFENDING_OBJECTIVE,   // Holding defensive position
    STATE_ENGAGING_ENEMY,        // Active combat with target
    STATE_RETREATING,            // Low health, seeking cover
    STATE_SEEKING_HEALTH,        // Moving to health pack / dispenser
    STATE_SEEKING_AMMO,          // Moving to ammo pack / dispenser
    STATE_BUILDING,              // Engineer placing/upgrading structures
    STATE_SUPPORTING_TEAM,       // Medic healing, Spy infiltrating
    STATE_STUCK_RECOVERY         // Failsafe state for navigation failure
};
```

**State Transitions**:
```
[IDLE] → (Objective Available) → [ATTACKING_OBJECTIVE]
[ATTACKING_OBJECTIVE] → (Enemy Detected) → [ENGAGING_ENEMY]
[ENGAGING_ENEMY] → (HP < Threshold) → [RETREATING]
[RETREATING] → (Safe & HP Low) → [SEEKING_HEALTH]
[SEEKING_HEALTH] → (HP Restored) → [IDLE] → [ATTACKING_OBJECTIVE]
[*] → (Stuck Detected) → [STUCK_RECOVERY] → (Respawn) → [IDLE]

[IDLE] → (Is Medic & Injured Ally) → [SUPPORTING_TEAM]
[IDLE] → (Is Engineer & No Buildings) → [BUILDING]
```

**Transition Logic** (evaluated in `CTFBotIntention::Update()`):
```cpp
BehavioralState DetermineBehaviorState(CTFBot *bot) {
    // Emergency states (highest priority)
    if (bot->IsStuck()) {
        return STATE_STUCK_RECOVERY;
    }

    if (bot->GetHealth() < bot->GetDifficultyProfile()->GetCoverSeekingThreshold()) {
        if (bot->IsUnderFire()) {
            return STATE_RETREATING;
        }
        return STATE_SEEKING_HEALTH;
    }

    // Combat state
    CTFPlayer *threat = bot->GetVision()->GetPrimaryThreat();
    if (threat && threat->IsAlive() && bot->IsInCombatRange(threat)) {
        return STATE_ENGAGING_ENEMY;
    }

    // Class-specific utility states
    if (bot->GetPlayerClass()->GetClassIndex() == TF_CLASS_MEDIC) {
        CTFPlayer *patient = FindInjuredTeammate(bot);
        if (patient) {
            return STATE_SUPPORTING_TEAM;
        }
    }

    if (bot->GetPlayerClass()->GetClassIndex() == TF_CLASS_ENGINEER) {
        if (!bot->HasActiveSentry()) {
            return STATE_BUILDING;
        }
    }

    // Default objective-based states
    CTFNavArea *objective = bot->GetTacticalSenses()->GetPriorityObjective();
    if (objective) {
        if (bot->IsDefendingObjective(objective)) {
            return STATE_DEFENDING_OBJECTIVE;
        }
        return STATE_ATTACKING_OBJECTIVE;
    }

    return STATE_IDLE;
}
```

**Lifecycle**:
- **Update Interval**: Evaluated every 0.1 seconds (performance optimization)
- **Persistence**: State persists until transition condition met
- **Reset**: Returns to IDLE on death/respawn

---

### 1.4 CTFBotTacticalSenses (New Entity)

**Purpose**: High-level awareness of game state (objectives, cover, threats) to inform behavior decisions.

**Attributes**:
```cpp
class CTFBotTacticalSenses {
public:
    // Objective awareness
    CTFNavArea *GetPriorityObjective();              // Current capture point / payload
    float GetDistanceToObjective();
    bool IsObjectiveContested();

    // Cover detection
    CTFNavArea *FindNearestCover(Vector from, Vector threat);
    bool IsInCover(Vector from, Vector threat);
    float GetCoverQuality(CTFNavArea *area);         // 0.0-1.0 rating

    // Threat analysis
    int GetNearbyEnemyCount(float radius);
    int GetNearbyAllyCount(float radius);
    bool HasNumbersAdvantage();
    CTFPlayer *GetHighestPriorityThreat();           // Medic > Heavy > others

    // Resource awareness
    CBaseEntity *FindNearestHealthPack();
    CBaseEntity *FindNearestAmmoPack();
    CBaseEntity *FindNearestDispenser();

    // Engineer-specific
    CTFNavArea *ScoreSentryPlacement();              // Best sentry location
    CTFNavArea *ScoreDispenserPlacement();
    CTFNavArea *ScoreTeleporterExit();

private:
    CTFBot *m_owner;
    CUtlVector<CTFNavArea*> m_objectiveAreas;        // Cached objective nav areas
    CUtlVector<CTFNavArea*> m_coverAreas;            // Cached cover spots (line-of-sight tested)
    CountdownTimer m_objectiveUpdateTimer;           // Refresh every 1.0s
    CountdownTimer m_coverUpdateTimer;               // Refresh every 0.5s
};
```

**Lifecycle**:
- **Creation**: Instantiated in `CTFBot::Spawn()`
- **Update**: Caches refreshed at intervals (not every tick)
- **Destruction**: Cleaned up in `CTFBot` destructor

**Relationships**:
- 1:1 with `CTFBot` (composition)
- N:M with `CTFNavArea` (queries multiple nav areas)
- Reads global `CNavMesh` singleton

**Key Algorithms**:
- **Cover Detection**: Raytrace from threat to nav area center, blocked = cover
- **Objective Priority**: Closest uncaptured control point, or payload cart position
- **Sentry Scoring**: See research.md §6.1 (distance to objective, sightlines, exposure)

---

### 1.5 CTFNavArea (Extended Existing Entity)

**Extends**: `CNavArea` (Source SDK base class)

**Purpose**: TF2-specific navigation area with attributes for objectives, cover, and tactical positions.

**TF2-Specific Attributes** (already in SDK, documented for reference):
```cpp
enum TFNavAttributeType {
    TF_NAV_BLOCKED = 0,
    TF_NAV_SPAWN_ROOM_RED,
    TF_NAV_SPAWN_ROOM_BLUE,
    TF_NAV_CONTROL_POINT,
    TF_NAV_SNIPER_SPOT,
    TF_NAV_SENTRY_SPOT,
    TF_NAV_ESCAPE_ROUTE,
    TF_NAV_HEALTH,
    TF_NAV_AMMO,
    // ... more attributes in SDK
};

class CTFNavArea : public CNavArea {
public:
    // Existing SDK methods (used by bot AI)
    bool HasTFAttributes(TFNavAttributeType flags);
    void SetTFAttributes(TFNavAttributeType flags);
    float GetDistanceToControlPoint(int team);
    bool IsValidForWandering();

    // Potential new methods (to be added if needed)
    float GetCoverRating();                          // Pre-computed cover quality
    int GetSightlineCount();                         // Number of visible nav areas
    bool IsExposedToSniperSpots();
};
```

**Relationships**:
- N:M with `CTFBot` (many bots path through same areas)
- 1:N with adjacent `CTFNavArea` (connections for pathfinding)
- N:1 with `CNavMesh` (all areas stored in global mesh)

**Lifecycle**:
- **Creation**: Generated via `nav_generate` command or loaded from `.nav` file
- **Runtime**: Read-only during gameplay (except dynamic attributes like blocked)
- **Persistence**: Saved to `maps/<mapname>.nav` file

---

### 1.6 CTFObjective (Abstract Entity)

**Purpose**: Unified interface for game-mode-specific objectives (capture points, payload, CTF intel).

**Hierarchy**:
```cpp
class CTFObjective {
public:
    virtual Vector GetWorldPosition() = 0;
    virtual int GetOwningTeam() = 0;
    virtual bool IsContested() = 0;
    virtual float GetCaptureProgress() = 0;           // 0.0-1.0
    virtual CTFNavArea *GetObjectiveNavArea() = 0;

    // Specific objective types
    enum ObjectiveType {
        OBJECTIVE_CONTROL_POINT,
        OBJECTIVE_PAYLOAD,
        OBJECTIVE_CTF_INTEL,
        OBJECTIVE_PLAYER_DESTRUCTION,
        OBJECTIVE_ATTACK_DEFEND
    };

    virtual ObjectiveType GetType() = 0;
};

// Concrete implementations (simplified - actual SDK has these)
class CTFControlPoint : public CTFObjective, public CBaseEntity {
    // Existing SDK class - we adapt to CTFObjective interface
};

class CTFPayloadCart : public CTFObjective, public CBaseEntity {
    // Existing SDK class
};

class CTFIntel : public CTFObjective, public CBaseEntity {
    // Capture the Flag intelligence briefcase
};
```

**Relationships**:
- N:M with `CTFBot` (multiple bots target same objective)
- 1:N with `CTFNavArea` (objectives have one primary nav area, may span multiple)
- Managed by game mode logic (e.g., `CTFGameRules`)

**Lifecycle**:
- **Creation**: Map entities instantiated on level load
- **State Changes**: Captured, contested, reset by game logic
- **Destruction**: Level shutdown

---

## 2. Relationship Diagram

```
┌─────────────────────────────────────────────────────────────────┐
│                         CTFBotManager                           │
│  (Singleton - spawns/destroys bots, global difficulty config)  │
└────────────────────────┬────────────────────────────────────────┘
                         │ Manages (1:N)
                         ▼
              ┌──────────────────────┐
              │       CTFBot         │◄────────┐
              │  (Player + AI)       │         │
              └──┬────────┬────────┬─┘         │
                 │        │        │           │
    Composition  │        │        │           │ Targets (N:M)
         (1:1)   │        │        │           │
                 ▼        ▼        ▼           │
    ┌──────────────┐  ┌─────────────────┐     │
    │ CTFBotDiff-  │  │ CTFBotTactical  │     │
    │   iculty     │  │    Senses       │     │
    └──────────────┘  └────────┬────────┘     │
                                │              │
                      Queries   │              │
                         (N:M)  │              │
                                ▼              │
                       ┌─────────────────┐     │
                       │  CTFNavArea     │     │
                       │  (Nav Mesh)     │     │
                       └────────┬────────┘     │
                                │              │
                       Contains │              │
                         (1:N)  │              │
                                ▼              │
                       ┌─────────────────┐     │
                       │  CTFObjective   │─────┘
                       │  (Abstract)     │
                       └─────────────────┘
                                △
                                │ Implements
                    ┌───────────┼───────────┐
                    │           │           │
            ┌───────┴──────┐    │   ┌──────┴──────┐
            │ CTFControl   │    │   │  CTFPayload │
            │    Point     │    │   │    Cart     │
            └──────────────┘    │   └─────────────┘
                                │
                        ┌───────┴──────┐
                        │   CTFIntel   │
                        │   (CTF Flag) │
                        └──────────────┘
```

---

## 3. Data Flow

### 3.1 Per-Tick Update Sequence (66 Hz)

```
Server Tick (15.15ms budget)
│
├─► CTFBot::Update() [0.5ms per bot]
│   │
│   ├─► CTFBotVision::Update()
│   │   └─► Scan for entities in FOV, update threat database
│   │
│   ├─► CTFBotIntention::Update() [every 0.1s, not every tick]
│   │   ├─► Evaluate BehavioralState transitions
│   │   ├─► Select behavior tree node
│   │   └─► Query CTFBotTacticalSenses for nav goals
│   │
│   ├─► CTFBotLocomotion::Update()
│   │   ├─► Follow Path to objective
│   │   └─► Execute movement (walking, jumping)
│   │
│   └─► CTFBotBody::Update()
│       ├─► Apply aim adjustments (CTFBotDifficulty spread)
│       └─► Fire weapon if in combat state
│
└─► [Repeat for all bots]
```

**Optimization Notes**:
- Vision updates every tick (required for threat response)
- Intention updates throttled to 0.1s (behavior tree evaluation)
- Path replanning throttled to 0.5s (unless path blocked)

---

### 3.2 Behavioral State Machine Flow

```
[Bot Spawns] → STATE_IDLE
      │
      ├─► GetTacticalSenses()->GetPriorityObjective()
      │   └─► Returns CTFNavArea* for nearest uncaptured point
      │
      ├─► SetBehaviorState(STATE_ATTACKING_OBJECTIVE)
      │   └─► Behavior tree selects AttackObjectiveAction
      │
      ├─► GetLocomotion()->ComputePathToArea(objective)
      │   └─► A* pathfind on CNavMesh
      │
      └─► [Bot moves toward objective]
            │
            ├─► GetVision()->DetectEnemy(enemy)
            │   └─► Add to threat database with reaction delay
            │
            ├─► [Reaction time expires]
            │   └─► SetBehaviorState(STATE_ENGAGING_ENEMY)
            │       └─► Behavior tree selects CombatAction
            │
            └─► [HP drops below threshold]
                └─► SetBehaviorState(STATE_RETREATING)
                    └─► Behavior tree selects RetreatAction
                        └─► GetTacticalSenses()->FindNearestCover()
```

---

## 4. Validation Rules

### 4.1 Entity Invariants

**CTFBot**:
- MUST have valid `CTFBotDifficulty` instance (not null)
- MUST have valid `CTFBotTacticalSenses` instance (not null)
- `m_currentBehaviorState` MUST be valid enum value (0-9)
- `m_stuckCounter` MUST reset to 0 when position changes >10 units

**CTFBotDifficulty**:
- `m_aimSpread` MUST be in range [0.0, 15.0] degrees
- `m_reactionTime` MUST be in range [0.05, 1.0] seconds
- `m_coverThreshold` MUST be in range [0.0, maxhealth]

**CTFNavArea**:
- MUST have at least one connection (isolated areas are invalid)
- Control point areas MUST have `TF_NAV_CONTROL_POINT` attribute
- Spawn room areas MUST have `TF_NAV_SPAWN_ROOM_*` attribute

**CTFObjective**:
- `GetWorldPosition()` MUST return valid world coordinates
- `GetObjectiveNavArea()` MUST return nav area within 512 units of world position

---

### 4.2 State Machine Constraints

**BehavioralState Transitions**:
- MUST NOT transition from `STATE_STUCK_RECOVERY` to any state except `STATE_IDLE` (after respawn)
- MUST transition to `STATE_RETREATING` if HP < threshold AND under fire (safety rule)
- MUST reset to `STATE_IDLE` on death/respawn

**Combat Rules**:
- Bot in `STATE_ENGAGING_ENEMY` MUST have valid target (not null, alive, enemy team)
- Bot in `STATE_SEEKING_HEALTH` MUST have HP < maxhealth
- Medic bot in `STATE_SUPPORTING_TEAM` MUST have valid patient (not null, ally, injured)

---

## 5. Performance Considerations

### 5.1 Memory Footprint

**Per-Bot Overhead**:
- `CTFBot` base: ~2KB (SDK existing size)
- `CTFBotDifficulty`: ~64 bytes (5 floats + enum)
- `CTFBotTacticalSenses`: ~512 bytes (cached nav areas, timers)
- **Total per bot**: ~2.6KB

**20 Bots Total**: ~52KB (negligible compared to map data)

---

### 5.2 Computation Optimization

**Amortization Strategy**:
- Update 5 bots per tick (20 bots = 4 ticks = 60ms cycle)
- Each bot gets 0.5ms × 4 ticks = 2.0ms per cycle
- Allows more complex behavior tree evaluation

**Caching**:
- `CTFBotTacticalSenses` caches objective/cover queries (1.0s refresh)
- Navigation paths cached until blocked or timeout
- Threat database persists between frames

**Spatial Partitioning**:
- Use `CNavMesh::GetNearestNavArea()` for O(log n) queries
- Avoid iterating all entities (use Source SDK's entity query system)

---

## 6. Testing Contracts

### 6.1 Unit Test Targets

**CTFBotDifficulty**:
- `TestAimSpreadCalculation()`: Verify cone angles match specification
- `TestReactionTimeDelays()`: Verify threat database delays correct
- `TestClassModifiers()`: Verify Sniper +10%, Heavy -5%, etc.

**BehavioralState**:
- `TestStateTransitions()`: Verify all legal transitions
- `TestIllegalTransitions()`: Verify stuck recovery isolation
- `TestPriorityOrdering()`: Emergency states override others

**CTFBotTacticalSenses**:
- `TestObjectiveDetection()`: Verify closest control point found
- `TestCoverDetection()`: Verify raycast-based cover calculation
- `TestSentryScoring()`: Verify placement algorithm scores

---

### 6.2 Integration Test Scenarios

**Scenario 1 - Bot Pathfinding**:
1. Spawn bot at RED spawn on `cp_dustbowl`
2. Assert bot computes path to first capture point
3. Assert bot reaches point within 30 seconds

**Scenario 2 - Combat Engagement**:
1. Spawn bot and enemy player 500 units apart
2. Assert bot detects enemy within reaction time
3. Assert bot fires weapon within 0.5 seconds after detection

**Scenario 3 - Difficulty Scaling**:
1. Spawn Easy bot, spawn target player
2. Measure 50 shots, calculate hit percentage
3. Assert hit rate is 30-50% (Easy accuracy range)
4. Repeat for all difficulties

**Scenario 4 - Engineer Building Placement**:
1. Spawn Engineer bot on control point map
2. Assert sentry placement within 1000 units of point
3. Assert placement has >5.0 score (from scoring algorithm)

---

## 7. Future Extensions

**Potential Additions** (out of scope for initial implementation):

1. **CTFBotSquad**: Team coordination entity for synchronized pushes
2. **CTFBotPersonality**: Playstyle variants (aggressive, defensive, support-focused)
3. **CTFBotLearning**: Machine learning integration for adaptive behavior
4. **CTFBotVoiceCommand**: Enhanced voice line selection for team communication

**Extensibility Points**:
- `BehavioralState` enum is extensible (add new states without breaking existing)
- `CTFObjective` interface supports new game modes (Robot Destruction, Mannpower, etc.)
- `CTFBotDifficulty` can add new parameters (strafing aggression, retreat distance, etc.)

---

## References

- Source SDK NextBot: `src/game/server/NextBot/` (INextBot.h, Path.h)
- TF2 Bot Implementation: `src/game/server/tf/bot/` (tf_bot.h, tf_bot_manager.h)
- Navigation Mesh: `src/game/server/tf/nav_mesh/tf_nav_area.h`

**Completion Date**: 2025-10-02
**Next Artifact**: Contract Definitions (`contracts/`)
