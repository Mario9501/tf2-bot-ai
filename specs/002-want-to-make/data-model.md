# Data Model: Human-Like Bot Behavior

**Feature**: 002-want-to-make
**Date**: 2025-10-02
**Status**: Complete

## Overview

This document defines the data structures, relationships, state machines, and validation rules for the human-like bot behavior system. All entities are designed for zero-allocation operation in game loop hot paths.

---

## Entity Definitions

### 1. PersonalityArchetype

**Purpose**: Immutable definition of a bot personality type (compiled const data).

**Fields**:
| Field | Type | Range/Constraints | Description |
|-------|------|-------------------|-------------|
| `name` | `const char*` | Non-null, max 32 chars | Human-readable archetype name (e.g., "Aggressive") |
| `aggression` | `float` | [0.0, 1.0] | Combat aggressiveness (0=defensive, 1=always pushing) |
| `risk_tolerance` | `float` | [0.0, 1.0] | Willingness to take risky plays (0=safe, 1=reckless) |
| `social_chattiness` | `float` | [0.0, 3.0] | Voice line frequency multiplier |
| `taunt_probability` | `float` | [0.0, 1.0] | Base probability of taunting after kills |
| `idle_frequency` | `float` | [0.1, 5.0] | Idle behavior trigger rate multiplier |
| `stress_panic_threshold` | `float` | [0.0, 1.0] | HP percentage that triggers stress behaviors |
| `stress_response` | `enum` | See StressResponse enum | Defines behavior under stress |

**Validation**:
- All float fields must be within specified ranges
- `name` must be unique across all archetypes
- Minimum 8 archetypes must be defined globally

**Lifecycle**: Static const data, initialized at compile time, never modified.

**Example Instances**:
```cpp
const PersonalityArchetype g_PersonalityArchetypes[] = {
    // name,        aggr, risk, chat, taunt, idle, stress_thresh, stress_resp
    {"Aggressive",  0.9,  0.6,  1.5,  0.3,   1.5,  0.4,           STRESS_PUSH_HARDER},
    {"Reckless",    0.8,  1.0,  2.0,  0.5,   1.8,  0.2,           STRESS_RISKY_PLAY},
    {"Tactical",    0.5,  0.3,  1.0,  0.1,   1.0,  0.5,           STRESS_STRATEGIC_RETREAT},
    {"Cautious",    0.3,  0.1,  0.8,  0.05,  0.9,  0.7,           STRESS_PANIC_RETREAT},
    {"Supportive",  0.4,  0.2,  2.0,  0.15,  1.2,  0.6,           STRESS_SEEK_TEAMMATES},
    {"Trickster",   0.6,  0.7,  1.8,  0.4,   2.0,  0.5,           STRESS_UNCONVENTIONAL},
    {"Showoff",     0.7,  0.5,  3.0,  0.8,   3.0,  0.4,           STRESS_FLASHY_PLAYS},
    {"Stoic",       0.5,  0.4,  0.5,  0.02,  0.4,  0.3,           STRESS_MINIMAL_CHANGE}
};
```

---

### 2. BotPersonalityState

**Purpose**: Per-bot instance data linking bot to assigned personality (lightweight, session-persistent).

**Fields**:
| Field | Type | Constraints | Description |
|-------|------|-------------|-------------|
| `archetype_index` | `int` | [0, num_archetypes-1] | Index into global archetypes array |
| `assigned_at_session_start` | `bool` | - | True if personality was assigned during session init |

**Relationships**:
- One-to-one with `CTFBot` (via entity index mapping)
- Many-to-one with `PersonalityArchetype` (many bots can share same archetype)

**Validation**:
- `archetype_index` must be valid index into `g_PersonalityArchetypes[]`
- Assignment must occur exactly once per session (enforced by `assigned_at_session_start` flag)

**Lifecycle**: Created at bot spawn, persists across respawns, destroyed when bot disconnects.

**State Transitions**:
```
[Bot Spawned] → [Unassigned]
  ↓ (session start)
[Assign Personality] → [Assigned]
  ↓ (stays assigned through all respawns)
[Bot Death/Respawn] → [Assigned] (no change)
  ↓ (bot disconnects)
[Destroyed]
```

---

### 3. StressLevel (enum)

**Purpose**: Represents bot's current stress state.

**Values**:
| Value | Numeric | Trigger Conditions |
|-------|---------|-------------------|
| `STRESS_NONE` | 0 | HP > 50%, not outnumbered |
| `STRESS_MODERATE` | 1 | HP 30-50% OR 2:1 outnumbered |
| `STRESS_HIGH` | 2 | HP < 30% OR 3:1+ outnumbered OR taking rapid damage |

**Validation**: State transitions use hysteresis (5% HP buffer) to prevent flapping.

**State Transitions**:
```
       +5% HP buffer
NONE ←→ MODERATE ←→ HIGH
       -5% HP buffer

Outnumber ratio also contributes to transitions
```

---

### 4. StressResponse (enum)

**Purpose**: Defines how a personality archetype reacts to stress.

**Values**:
| Value | Behavior Description |
|-------|---------------------|
| `STRESS_PANIC_RETREAT` | Flee combat, seek cover, call for help |
| `STRESS_PUSH_HARDER` | Increase aggression, maintain pressure |
| `STRESS_RISKY_PLAY` | Attempt flanks, ignore safety |
| `STRESS_STRATEGIC_RETREAT` | Tactical fallback, regroup with team |
| `STRESS_SEEK_TEAMMATES` | Retreat to nearest ally, provide support |
| `STRESS_UNCONVENTIONAL` | Use class-specific tricks (Spy cloak, Soldier rocket-jump escape) |
| `STRESS_FLASHY_PLAYS` | Attempt high-risk/high-reward actions |
| `STRESS_MINIMAL_CHANGE` | Maintain composure, minor behavioral changes only |

**Relationship**: Each `PersonalityArchetype` has exactly one `StressResponse` defined.

---

### 5. AimImperfectionState

**Purpose**: Per-bot state for aim drift calculations (mutable, updated per tick).

**Fields**:
| Field | Type | Constraints | Description |
|-------|------|-------------|-------------|
| `noise_offset_x` | `float` | - | Perlin noise X offset (evolves over time) |
| `noise_offset_y` | `float` | - | Perlin noise Y offset (evolves over time) |
| `overcorrection_phase` | `float` | [0, 2π] | Sinusoidal overcorrection phase |
| `reaction_delay_frames` | `int` | [0, 30] | Frames remaining before reacting to new target |
| `current_difficulty` | `int` | [0, 4] | Cached difficulty level (Easy=0, Impossible=4) |

**Validation**:
- Noise offsets updated incrementally (no sudden jumps)
- Reaction delay decrements to zero (never negative)

**Lifecycle**: Created with bot, updated every tick during aim calculations, destroyed with bot.

**State Transitions**: Continuous evolution, no discrete states.

---

### 6. MovementImperfectionState

**Purpose**: Tracks navigation error state and advanced movement attempts.

**Fields**:
| Field | Type | Constraints | Description |
|-------|------|-------------|-------------|
| `hesitation_timer` | `CountdownTimer` | - | Time remaining before resuming movement at nav point |
| `wrong_path_cooldown` | `CountdownTimer` | - | Cooldown before next wrong-path attempt (prevents spam) |
| `last_advanced_move_attempt` | `float` | - | Game time of last rocket-jump/sticky-jump attempt |
| `advanced_move_cooldown` | `float` | [2.0, 10.0] | Seconds between advanced movement attempts |

**Validation**:
- Hesitation timer [0, 2.0] seconds
- Wrong path cooldown ≥ 5.0 seconds (prevents repeated errors)
- Advanced move cooldown based on personality and difficulty

**Lifecycle**: Created with bot, reset on map change, destroyed with bot.

---

### 7. SocialBehaviorState

**Purpose**: Tracks idle animation and voice line timers.

**Fields**:
| Field | Type | Constraints | Description |
|-------|------|-------------|-------------|
| `idle_action_timer` | `CountdownTimer` | - | Time until next idle animation (weapon inspect, etc.) |
| `voice_line_cooldown` | `CountdownTimer` | - | Cooldown between voice commands |
| `taunt_probability_accumulator` | `float` | [0.0, 1.0] | Builds up kill streak taunt pressure |
| `last_idle_action` | `enum` | See IdleAction enum | Prevents repeating same idle action consecutively |

**Validation**:
- Idle timer interval scales with personality `idle_frequency` (see research.md)
- Voice cooldown minimum 3.0 seconds (prevents spam)
- Taunt accumulator resets after taunt performed

**Lifecycle**: Created with bot, updated when bot is safe (not in combat), destroyed with bot.

---

### 8. LearningCurveState

**Purpose**: Global state tracking match start time for skill ramp calculation.

**Fields**:
| Field | Type | Constraints | Description |
|-------|------|-------------|-------------|
| `match_start_time` | `float` | - | Game time when current match started |
| `warmup_duration` | `float` | [60.0, 600.0] | Seconds for skill ramp (default 300.0 = 5 minutes) |

**Validation**:
- `match_start_time` set during round start event
- `warmup_duration` configurable via ConVar

**Lifecycle**: Singleton, reset on map change or round restart.

**Skill Multiplier Calculation**:
```cpp
float GetSkillMultiplier(float currentTime) {
    float elapsed = currentTime - match_start_time;
    float progress = clamp(elapsed / warmup_duration, 0.0f, 1.0f);
    return Lerp(0.7f, 1.0f, progress); // 70% → 100%
}
```

---

### 9. RealismConfig

**Purpose**: Server-wide configuration for realism system (ConVar-driven).

**Fields**:
| Field | Type | Default | Description |
|-------|------|---------|-------------|
| `enabled` | `bool` | true | Master enable/disable for all realism features |
| `intensity_multiplier` | `float` | 1.0 | Global scaling for all imperfections |
| `aim_imperfections_enabled` | `bool` | true | Toggle aim drift/overcorrection |
| `movement_imperfections_enabled` | `bool` | true | Toggle navigation errors |
| `social_behaviors_enabled` | `bool` | true | Toggle idle animations/voice lines |
| `stress_behaviors_enabled` | `bool` | true | Toggle stress response system |
| `difficulty_override` | `int` | -1 | Force all bots to specific difficulty (-1 = use bot difficulty) |
| `personality_debug` | `bool` | false | Show personality assignments in console |

**Validation**:
- `intensity_multiplier` clamped to [0.1, 3.0] (extreme values could break game play)
- `difficulty_override` must be -1 or [0, 4]

**Lifecycle**: Singleton, updated via ConVar callbacks, persists across matches.

---

## Entity Relationships Diagram

```
                    ┌──────────────────────┐
                    │ LearningCurveState   │
                    │  (Singleton)         │
                    └──────────────────────┘
                             │
                             │ provides skill multiplier
                             ↓
   ┌──────────────────┐   ┌──────────────────────┐
   │ RealismConfig    │→  │ CTFBot (existing)    │
   │  (Singleton)     │   │  + personality state │
   └──────────────────┘   └──────────────────────┘
         ↑                          │
         │                          │ 1:1
         │ reads                    ↓
         │                 ┌──────────────────────┐
         │                 │ BotPersonalityState  │
         │                 │  - archetype_index   │
         │                 └──────────────────────┘
         │                          │
         │                          │ N:1
         │                          ↓
         │                 ┌──────────────────────┐
         │                 │ PersonalityArchetype │
         │                 │  (const, 8+ types)   │
         │                 └──────────────────────┘
         │                          │
         └──────────────────────────┘ defines behavior parameters for:
                                      │
           ┌──────────────────────────┼───────────────────────────┐
           ↓                          ↓                           ↓
  ┌─────────────────────┐   ┌──────────────────────┐   ┌──────────────────────┐
  │ AimImperfectionState│   │ MovementImperfection │   │ SocialBehaviorState  │
  │  - noise offsets    │   │  - hesitation timer  │   │  - idle timer        │
  │  - reaction delay   │   │  - path error state  │   │  - voice cooldown    │
  └─────────────────────┘   └──────────────────────┘   └──────────────────────┘
           ↑                          ↑                           ↑
           └──────────────────────────┴───────────────────────────┘
                         influenced by StressLevel
                                      │
                                      ↓
                             ┌──────────────────────┐
                             │ StressLevel (enum)   │
                             │  NONE/MODERATE/HIGH  │
                             └──────────────────────┘
```

---

## Validation Rules Summary

| Entity | Key Validation | Enforcement Point |
|--------|---------------|-------------------|
| PersonalityArchetype | All floats in valid ranges | Compile-time assert |
| BotPersonalityState | Archetype index valid | Assignment function |
| StressLevel | Hysteresis on transitions | UpdateStress() |
| AimImperfectionState | Noise offsets don't jump | ApplyImperfections() |
| MovementImperfectionState | Timers don't go negative | CountdownTimer class |
| SocialBehaviorState | Idle intervals > 0.1s | ResetIdleTimer() |
| LearningCurveState | Match time monotonic | SetMatchStartTime() |
| RealismConfig | Multiplier [0.1, 3.0] | ConVar callback |

---

## Data Volume Estimates

**Per-Bot Memory Overhead**:
- `BotPersonalityState`: 8 bytes (int + bool + padding)
- `AimImperfectionState`: 20 bytes (4 floats + 1 int)
- `MovementImperfectionState`: 40 bytes (2 CountdownTimers + 2 floats)
- `SocialBehaviorState`: 36 bytes (2 CountdownTimers + float + enum)
- **Total per bot**: ~104 bytes

**Global Memory**:
- `PersonalityArchetypes[]`: 8 archetypes × 32 bytes = 256 bytes (const data)
- `LearningCurveState`: 8 bytes
- `RealismConfig`: 12 bytes
- **Total global**: ~276 bytes

**24 Bots Total**:
- Per-bot: 24 × 104 = 2,496 bytes (~2.4 KB)
- Global: 276 bytes
- **Total**: ~2.7 KB (negligible memory impact)

---

## State Persistence

**Session-Persistent** (survives respawns):
- `BotPersonalityState::archetype_index`

**Match-Persistent** (survives rounds):
- `LearningCurveState::match_start_time` (resets on map change)

**Transient** (resets on death):
- `StressLevel` (recalculates on respawn)
- `AimImperfectionState::reaction_delay_frames` (resets to new target)

**Server-Persistent** (configurable, saved across maps):
- `RealismConfig` (ConVar-backed)

---

## Dependencies on Feature 001 Bot AI

**Required Interfaces from Feature 001**:
- `CTFBot::GetDifficulty()` → int difficulty level [0-4]
- `CTFBot::IsInCombat()` → bool for idle behavior gating
- `CTFBot::GetHealth() / GetMaxHealth()` → float for stress calculation
- `CTFBot::GetEnemiesInRange(radius)` → int count for outnumber detection
- `CTFBot::CalculatePerfectAim()` → QAngle for aim decorator pattern
- `CTFBot::SelectNextNavNode()` → navigation decision point for movement errors

**Assumptions**:
- Feature 001 provides clean separation between decision-making and execution
- No global state conflicts between features
- Both features respect 0.5ms/bot combined budget

---

## Testing Validation Points

**Contract Tests**:
1. Verify `PersonalityArchetype` fields are within valid ranges (compile-time assert)
2. Verify `BotPersonalityState` assignment is idempotent for session
3. Verify `StressLevel` transitions respect hysteresis (no flapping within 1 second)
4. Verify `AimImperfectionState` produces continuous noise (no sudden jumps > 10°)
5. Verify `LearningCurveState` skill multiplier ramps correctly [0.7, 1.0]

**Integration Tests**:
1. Spawn 24 bots, verify all receive unique personalities
2. Damage bot to 29% HP, verify stress transitions to HIGH within 2 frames
3. Enable/disable ConVars, verify immediate behavior changes
4. Measure per-bot update time, assert < 0.5ms p99

---

**Status**: All entities defined, relationships documented, validation rules specified. Ready for contract generation (Phase 1 next step).
