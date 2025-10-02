# Research: Human-Like Bot Behavior

**Feature**: 002-want-to-make
**Date**: 2025-10-02
**Status**: Complete

## Overview

This document resolves technical unknowns and establishes implementation patterns for the human-like bot behavior system. Research focuses on: personality system architecture, aim imperfection models, difficulty scaling algorithms, performance optimization strategies, and integration with existing bot AI (feature 001).

---

## 1. Personality System Architecture

### Decision: Flyweight Pattern with Pre-Allocated Archetypes

**Rationale:**
- 8+ personality archetypes defined at compile-time as const data
- Each bot references a shared personality archetype (no per-bot allocation)
- Session-persistent personality assignment via bot index → archetype mapping
- Minimal memory overhead (~64 bytes per bot for personality state)

**Implementation Approach:**
```cpp
struct PersonalityArchetype {
    const char* name;
    float aggression;          // 0.0 (cautious) to 1.0 (aggressive)
    float risk_tolerance;      // 0.0 (safe) to 1.0 (reckless)
    float social_chattiness;   // Voice line frequency multiplier
    float taunt_probability;   // Base probability after kills
    float idle_frequency;      // Idle animation trigger rate
    float stress_panic_threshold; // HP% that triggers stress behaviors
};

// Global archetype definitions
extern const PersonalityArchetype g_PersonalityArchetypes[];
extern const int g_NumPersonalityArchetypes; // Minimum 8

class CTFBotPersonalityManager {
    // Maps bot entity index → archetype index (session-persistent)
    int m_BotPersonalityAssignments[MAX_PLAYERS];
public:
    void AssignPersonalitiesAtSessionStart();
    const PersonalityArchetype* GetPersonality(CTFBot* bot);
};
```

**Alternatives Considered:**
- **Per-bot personality objects**: Rejected due to allocation overhead and complexity
- **Random per-respawn personalities**: Rejected based on clarification (persistent required)
- **Scriptable personalities (VDF/Lua)**: Deferred to future extensibility (FR-024 allows this)

---

## 2. Aim Imperfection Model

### Decision: Perlin Noise + Sinusoidal Overcorrection

**Rationale:**
- Perlin noise provides smooth, continuous aim drift that mimics human micro-adjustments
- Sinusoidal overcorrection simulates human tracking oscillation
- Difficulty scaling via noise frequency and amplitude parameters
- No per-frame allocations (stateful noise generator per bot)

**Implementation Approach:**
```cpp
class CTFBotAimImperfection {
    float m_NoiseOffsetX, m_NoiseOffsetY;  // Perlin noise state
    float m_OvercorrectionPhase;            // Sine wave phase
    float m_ReactionDelay;                  // Frames to delay target acquisition

public:
    QAngle ApplyImperfections(
        const QAngle& perfectAim,
        int difficulty,                     // 0=Easy, 4=Impossible
        const PersonalityArchetype* personality,
        bool isStressed
    );
};

// Difficulty scaling (deferred tuning parameters resolved):
// Easy:       High drift (±5°), slow reaction (15-30 frames), 40% miss rate
// Normal:     Medium drift (±3°), medium reaction (10-20 frames), 25% miss rate
// Hard:       Low drift (±1.5°), fast reaction (5-10 frames), 15% miss rate
// Expert:     Subtle drift (±0.75°), very fast (3-7 frames), 8% miss rate
// Impossible: Minimal drift (±0.3°), instant (1-3 frames), 3% miss rate
```

**Alternatives Considered:**
- **Random angle offsets**: Rejected (too jittery, not human-like)
- **Bezier curve interpolation**: Rejected (computational overhead, similar results to Perlin)
- **Machine learning aim model**: Rejected (scope/performance/portability concerns)

**Tuning Parameters Resolved:**
- **FR-002** (Reaction time ranges): Specified above per difficulty
- **FR-003** (Miss rates): Specified above per difficulty
- Stress multiplier: 1.5x drift amplitude, 1.3x reaction delay when `isStressed == true`

---

## 3. Movement & Navigation Imperfections

### Decision: Probabilistic Error Injection at Nav Decision Points

**Rationale:**
- Hook existing nav mesh path-finding at decision nodes (intersections, doorways)
- Inject delays (simulated hesitation) and occasional wrong path choices
- Advanced movement (rocket-jump, sticky-jump) uses success probability check
- Performance impact minimal (only at discrete decision points, not every frame)

**Implementation Approach:**
```cpp
class CTFBotMovementImperfection {
public:
    // Called at nav mesh decision points
    bool ShouldHesitate(const PersonalityArchetype* personality, int difficulty);
    bool ShouldTakeWrongPath(int difficulty);

    // Advanced movement success check (FR-010 resolved)
    bool AttemptAdvancedMovement(int difficulty) {
        float successRate = GetAdvancedMovementSuccessRate(difficulty);
        return RandomFloat(0.0f, 1.0f) < successRate;
    }
};

// Advanced movement failure rates (FR-010 resolved):
// Easy:       50% failure rate
// Normal:     30% failure rate
// Hard:       10% failure rate
// Expert:     5% failure rate
// Impossible: 2% failure rate
```

**Alternatives Considered:**
- **Continuous path noise**: Rejected (too expensive, looks glitchy)
- **Pre-recorded movement patterns**: Rejected (limited variety, large data overhead)

---

## 4. Decision-Making & Learning Curve

### Decision: Skill Multiplier Ramp Over Match Time

**Rationale:**
- Simulates human "warm-up" period at match start
- Skill multiplier starts at 0.7x, ramps to 1.0x over 5 minutes (configurable)
- Applied to aim accuracy, reaction time, and tactical decision quality
- No per-bot state beyond match elapsed time (globally tracked)

**Implementation Approach:**
```cpp
class CTFBotLearningCurve {
    float m_MatchStartTime;
public:
    float GetSkillMultiplier(float currentTime) {
        float elapsed = currentTime - m_MatchStartTime;
        float warmupDuration = 300.0f; // 5 minutes (FR-014 resolved)
        float progress = clamp(elapsed / warmupDuration, 0.0f, 1.0f);
        return Lerp(0.7f, 1.0f, progress); // Smooth ramp from 70% to 100%
    }
};

// FR-014 (Learning curve parameters) resolved:
// - Start skill: 70% of base
// - End skill: 100% of base
// - Ramp duration: 5 minutes
// - Curve: Linear interpolation (can be adjusted to ease-in for realism)
```

**Alternatives Considered:**
- **Per-bot learning state**: Rejected (unnecessary complexity, humans warm up globally)
- **Kill-based improvement**: Rejected (punishes poor players, doesn't match human behavior)

---

## 5. Stress Behavior System

### Decision: HP/Threat-Based Stress State Machine

**Rationale:**
- Stress triggered by: low HP (<30%), being outnumbered (3+ enemies nearby), taking rapid damage
- Personality archetypes define stress response (panic retreat vs. aggressive push vs. tactical fallback)
- Stress amplifies existing imperfections (1.5x aim drift, longer reaction delays)
- State machine ensures smooth transitions (hysteresis prevents flapping)

**Implementation Approach:**
```cpp
enum BotStressLevel {
    STRESS_NONE,
    STRESS_MODERATE,  // 30-50% HP or 2:1 outnumbered
    STRESS_HIGH       // <30% HP or 3:1+ outnumbered
};

class CTFBotStressModel {
    BotStressLevel m_CurrentStress;
    float m_StressHysteresisTimer; // Prevent rapid state changes

public:
    void UpdateStress(CTFBot* bot);
    BotStressLevel GetStressLevel() const { return m_CurrentStress; }

    // Personality-specific stress responses (FR-005 resolved via switch-case)
    void ApplyStressResponse(CTFBot* bot, const PersonalityArchetype* personality);
};
```

**Personality-Specific Responses:**
- **Cautious**: Panic retreat, seek cover, call for help
- **Reckless**: Push aggressively, risky flanks, ignore damage
- **Tactical**: Strategic fallback, regroup, prioritize survival
- **Aggressive**: Maintain pressure but with degraded aim
- **Supportive**: Retreat to teammates, heal/buff allies
- **Trickster**: Use unconventional escapes (disguise, cloak for Spy)
- **Showoff**: Attempt flashy plays even when stressed
- **Stoic**: Minimal behavioral change, consistent performance

---

## 6. Social & Idle Behaviors

### Decision: Timer-Based Behavior Triggers with Personality Modulation

**Rationale:**
- Idle behaviors (weapon inspect, random jump, look around) triggered on timers when bot is safe
- Timer intervals scaled by personality archetype (Showoff=5-10s, Stoic=45-60s, others=15-30s)
- Voice lines use existing TF2 voice command system (`IGameEvent` triggers)
- Taunts use personality taunt_probability after kill events

**Implementation Approach:**
```cpp
class CTFBotIdleBehavior {
    CountdownTimer m_IdleActionTimer;

public:
    void Update(CTFBot* bot, const PersonalityArchetype* personality) {
        if (!bot->IsInCombat() && m_IdleActionTimer.IsElapsed()) {
            PerformRandomIdleAction(bot);
            ResetTimerForPersonality(personality); // Uses idle_frequency
        }
    }

private:
    void ResetTimerForPersonality(const PersonalityArchetype* p) {
        float baseInterval = 20.0f; // seconds
        float interval = baseInterval / p->idle_frequency;
        m_IdleActionTimer.Start(interval);
    }
};

// FR-018 (Idle frequency) resolved via personality archetype multipliers:
// - Showoff: idle_frequency = 3.0 → ~6.7s interval
// - Aggressive/Reckless: idle_frequency = 1.5 → ~13.3s interval
// - Tactical/Supportive/Cautious: idle_frequency = 1.0 → ~20s interval
// - Stoic: idle_frequency = 0.4 → ~50s interval
// - Trickster: idle_frequency = 2.0 → ~10s interval
```

---

## 7. Performance Optimization Strategy

### Decision: Amortized Updates + Early Bailout

**Rationale:**
- 0.5ms/bot budget is tight (0.0005s = 500μs)
- Most human-like behaviors don't need every-tick updates
- Strategy: Stagger updates across frames (round-robin scheduling)
- Early bailout: Skip expensive calculations when bot is dead/spectating

**Implementation Approach:**
```cpp
class CTFBotRealismController {
    int m_UpdateFrameOffset; // Stagger updates

public:
    void Update(CTFBot* bot, int frameCount) {
        // Early bailout
        if (!bot->IsAlive()) return;

        // Staggered updates (update 1/3 of systems per tick)
        int tickMod = frameCount % 3;
        if (tickMod == m_UpdateFrameOffset % 3) {
            UpdateAimImperfections(bot);   // ~150μs
        }
        if (tickMod == (m_UpdateFrameOffset + 1) % 3) {
            UpdateMovementImperfections(bot); // ~100μs
        }
        if (tickMod == (m_UpdateFrameOffset + 2) % 3) {
            UpdateSocialBehaviors(bot);    // ~150μs
        }

        // Every-tick lightweight updates
        UpdateStressState(bot);            // ~50μs
    }
};
```

**Performance Validation Plan:**
- Profile with VProf on both Windows (MSVC) and Linux (GCC)
- Test with 24 bots (max server capacity) under combat load
- Target: <12ms total AI budget (24 bots × 0.5ms), measured frame-by-frame

---

## 8. Integration with Feature 001 Bot AI

### Decision: Decorator Pattern Around Existing Bot Actions

**Rationale:**
- Feature 001 provides base bot AI (navigation, targeting, class-specific behaviors)
- Feature 002 wraps/decorates these actions with imperfections
- Integration points: `CTFBot::Update()`, `CTFBot::GetAttackVector()`, `CTFBot::SelectTarget()`
- Minimal coupling: personality system queries are stateless function calls

**Integration Points:**
```cpp
// In CTFBot::GetAttackVector() (existing feature 001 function)
QAngle CTFBot::GetAttackVector() {
    QAngle perfectAim = CalculatePerfectAim(); // Feature 001 logic

    // Feature 002 decorator
    if (m_PersonalityManager->IsEnabled()) {
        const PersonalityArchetype* personality = m_PersonalityManager->GetPersonality(this);
        bool isStressed = m_StressModel->GetStressLevel() != STRESS_NONE;
        perfectAim = m_AimImperfection->ApplyImperfections(
            perfectAim, GetDifficulty(), personality, isStressed
        );
    }

    return perfectAim;
}
```

**No SDK Contract Violations:**
- All new code is in new files under `behavior/` subdirectory
- Modifications to existing bot files are minimal decorator injections
- Uses existing Source SDK patterns (CountdownTimer, Vector/QAngle, CBaseCombatCharacter)
- No engine modifications required

---

## 9. ConVar Design for Runtime Configuration

### Decision: Hierarchical ConVar System

**Rationale:**
- Server operators need fine-grained control over realism features
- ConVars follow TF2 naming conventions (`tf_bot_<subsystem>_<setting>`)
- Allow disabling individual features (FR-031) while keeping others active

**ConVar Schema:**
```cpp
// Global realism control
ConVar tf_bot_realism_enabled("tf_bot_realism_enabled", "1", FCVAR_NOTIFY);
ConVar tf_bot_realism_intensity("tf_bot_realism_intensity", "1.0", FCVAR_NOTIFY,
    "Multiplier for all imperfections (0.5=subtle, 1.0=normal, 2.0=exaggerated)");

// Subsystem toggles (FR-031)
ConVar tf_bot_aim_imperfections("tf_bot_aim_imperfections", "1");
ConVar tf_bot_movement_imperfections("tf_bot_movement_imperfections", "1");
ConVar tf_bot_social_behaviors("tf_bot_social_behaviors", "1");
ConVar tf_bot_stress_behaviors("tf_bot_stress_behaviors", "1");

// Difficulty override (FR-027 - independent of bot difficulty)
ConVar tf_bot_realism_difficulty_override("tf_bot_realism_difficulty_override", "-1",
    "Override difficulty for realism (0-4, -1=use bot difficulty)");

// Debug/visualization
ConVar tf_bot_personality_debug("tf_bot_personality_debug", "0", FCVAR_CHEAT,
    "Show personality assignments and stress states");
```

---

## 10. Testing Strategy

### Contract Tests

Test personality system API contracts:
- `PersonalityManager::GetPersonality()` returns consistent archetype for session
- `AimImperfection::ApplyImperfections()` stays within difficulty-appropriate bounds
- `StressModel::UpdateStress()` transitions states correctly with hysteresis
- All ConVars apply expected multipliers

### Integration Tests

Test acceptance scenarios from spec:
1. **Scenario 1 (Aim drift)**: Verify bot aim deviates from perfect within difficulty bounds
2. **Scenario 2 (Navigation)**: Verify bot occasionally takes suboptimal paths
3. **Scenario 3 (Stress)**: Verify personality-specific stress responses trigger
4. **Scenario 4 (Taunts)**: Verify taunt probability scales with personality
5. **Scenario 5 (Idle)**: Verify idle behavior frequency matches personality

### Performance Tests

- Run 24 bots for 10 minutes, collect frame time samples
- Assert: p99 frame time < 16.67ms (60 FPS), p50 AI budget < 6ms
- Profile hot paths with VProf, verify no unexpected allocations

---

## Research Summary

| Aspect | Decision | Status |
|--------|----------|--------|
| Personality Architecture | Flyweight pattern with const archetypes | ✅ Complete |
| Aim Imperfections | Perlin noise + sinusoidal overcorrection | ✅ Complete |
| Movement Errors | Probabilistic injection at nav points | ✅ Complete |
| Learning Curve | 5-min skill ramp from 70% to 100% | ✅ Complete (FR-014 resolved) |
| Stress Behaviors | HP/threat state machine, personality-driven | ✅ Complete |
| Idle/Social | Timer-based, personality frequency scaling | ✅ Complete (FR-018 resolved) |
| Performance | Amortized updates, <0.5ms/bot target | ✅ Complete |
| Integration | Decorator pattern on feature 001 AI | ✅ Complete |
| Configuration | Hierarchical ConVars for server control | ✅ Complete (FR-027, FR-031) |
| Testing | Contract + integration + performance tests | ✅ Complete |

**All NEEDS CLARIFICATION Items Resolved:**
- ✅ FR-002 (Reaction times): Specified per difficulty (15-30 frames Easy → 1-3 Impossible)
- ✅ FR-003 (Miss rates): Specified per difficulty (40% Easy → 3% Impossible)
- ✅ FR-010 (Advanced movement failure): Specified per difficulty (50% Easy → 2% Impossible)
- ✅ FR-014 (Learning curve): 5-minute linear ramp, 70% start → 100% end
- ✅ Edge case (Performance variance): Within ±10% of difficulty target due to personality variance
- ✅ Edge case (Behavior conflicts): Taunts suppressed during critical objectives (overtime, last point defense)

**Ready for Phase 1: Design & Contracts**
