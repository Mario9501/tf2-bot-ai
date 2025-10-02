# Quickstart: Human-Like Bot Behavior Validation

**Feature**: 002-want-to-make
**Date**: 2025-10-02
**Purpose**: Verify human-like bot behavior system integration and functionality

---

## Prerequisites

- TF2 Source SDK 2013 compiled with feature 001 (Bot AI base system) + feature 002 (Human-Like Behavior)
- Windows (MSVC 2022) OR Linux (Steam Runtime via podman)
- Test map: `cp_badlands` (official Valve map with navigation mesh)
- Minimum 8 bots for personality diversity testing

---

## Quick Validation (5 minutes)

### Step 1: Launch Server with Bots

```bash
# Windows
cd game/tf/bin
srcds.exe -console +map cp_badlands +tf_bot_quota 8 +tf_bot_difficulty 2

# Linux (Steam Runtime)
podman run --rm -it tf2-server \
  -console +map cp_badlands +tf_bot_quota 8 +tf_bot_difficulty 2
```

**Expected Output**:
- 8 bots spawn on both teams
- Console shows personality assignments: `"Bot #1 assigned personality: Aggressive"`
- No errors or warnings about personality system

---

### Step 2: Verify Personality Assignments

```
> tf_bot_personality_debug 1
```

**Expected Output**:
```
Bot "Scout" (entindex 2) -> Personality: Aggressive (aggression=0.9, stress_response=PUSH_HARDER)
Bot "Soldier" (entindex 3) -> Personality: Tactical (aggression=0.5, stress_response=STRATEGIC_RETREAT)
Bot "Pyro" (entindex 4) -> Personality: Reckless (aggression=0.8, stress_response=RISKY_PLAY)
... (all 8 bots listed with unique personalities)
```

**Pass Criteria**:
- ✅ All 8 bots have assigned personalities
- ✅ Personalities are diverse (at least 6 different archetypes represented)
- ✅ No two bots have identical personality assignments (unless > 8 bots)

---

### Step 3: Observe Aim Imperfections (Easy Difficulty)

```
> tf_bot_quota 2
> tf_bot_difficulty 0  # Easy
> sv_cheats 1
> buddha  # Make yourself invulnerable
```

Stand in front of an enemy bot and observe firing:

**Expected Behavior**:
- ✅ Bot aim visibly drifts around your position (±5° oscillation)
- ✅ Bot misses ~40% of shots even at close range
- ✅ Bot has noticeable delay (0.25-0.5s) when you strafe/move
- ✅ Aim imperfections are smooth (no sudden jumps)

---

### Step 4: Test Stress Behaviors

```
> tf_bot_quota 4
> hurtme -200  # Reduce your HP to trigger bot stress
```

Damage an enemy bot to 20% HP:

**Expected Behavior**:
- ✅ Bot stress state changes to HIGH (check console with `tf_bot_personality_debug 1`)
- ✅ **Cautious** bots retreat and seek cover
- ✅ **Reckless** bots push aggressively despite low HP
- ✅ **Tactical** bots fall back strategically to teammates
- ✅ Stressed bots have 1.5x worse aim (more drift/overcorrection)

---

### Step 5: Verify Idle Behaviors

```
> mp_tournament 1
> mp_tournament_readymode 1  # Freeze game in waiting mode
```

Observe bots during setup time (no combat):

**Expected Behavior** (within 60 seconds):
- ✅ **Showoff** personality bots perform weapon inspections every 5-10 seconds
- ✅ **Stoic** personality bots rarely idle (once per 45-60 seconds)
- ✅ Bots perform random jumps, crouches, look-around animations
- ✅ Bots use voice lines contextually (e.g., "Go Go Go" before round start)

---

### Step 6: Test Difficulty Scaling

```
> tf_bot_kick all
> tf_bot_add 1 scout
> tf_bot_difficulty 4  # Impossible
```

Engage the Impossible difficulty bot:

**Expected Behavior**:
- ✅ Aim drift is minimal (±0.3°, barely noticeable)
- ✅ Bot tracks targets almost instantly (1-3 frame delay)
- ✅ Bot still exhibits subtle imperfections (occasional overcorrection)
- ✅ Miss rate is low (~3%) but not zero (not perfectly robotic)

---

### Step 7: Performance Validation

```
> tf_bot_quota 24  # Max server capacity
> tf_bot_difficulty 2  # Normal
> host_timescale 1
> cl_showfps 1
> net_graph 3
```

Let bots fight for 5 minutes:

**Expected Metrics**:
- ✅ Server FPS ≥ 60 consistently (p99 frame time ≤ 16.67ms)
- ✅ CPU usage for bot AI ≤ 15% total (24 bots × 0.5ms = 12ms budget)
- ✅ No frame time spikes > 33ms (no stuttering)
- ✅ Memory usage stable (no leaks over 5-minute test)

**Profiling Command** (if performance issues):
```
> vprof_on
> vprof_generate_report
```

Review `vprof_report.txt` for hot paths in personality/realism systems.

---

## Integration Test Scenarios

### Scenario 1: Aim Drift Verification (Acceptance Scenario #1)

**Setup**:
```
map cp_badlands
tf_bot_add 1 soldier red
sv_cheats 1
god
noclip
```

**Test Procedure**:
1. Position yourself 10 meters in front of red Soldier bot
2. Observe bot's crosshair (use `r_drawothermodels 2` wireframe mode)
3. Record aim position for 10 seconds

**Pass Criteria**:
- Aim oscillates smoothly around your center mass
- Drift amplitude matches difficulty setting (±5° for Easy, ±0.3° for Impossible)
- No sudden jumps > 10° in single frame
- Overcorrection visible as sinusoidal wobble

---

### Scenario 2: Navigation Errors (Acceptance Scenario #2)

**Setup**:
```
map cp_badlands
tf_bot_add 4 scout blue
tf_bot_difficulty 0  # Easy for high error rate
```

**Test Procedure**:
1. Spectate blue team bots navigating to capture point
2. Observe path choices at intersections (3-4 decision points per route)
3. Count navigation errors over 5 bot journeys (20-25 total decisions)

**Pass Criteria**:
- ✅ At least 2-3 wrong path choices observed (10-15% error rate)
- ✅ Bots pause briefly at doorways/intersections (hesitation visible)
- ✅ Bots occasionally bump into walls or stop to reorient
- ✅ Errors feel natural, not glitchy (smooth recovery)

---

### Scenario 3: Personality-Specific Stress (Acceptance Scenario #3)

**Setup**:
```
map cp_badlands
tf_bot_add 1 heavy red Cautious  # Force Cautious personality
tf_bot_add 1 soldier red Reckless  # Force Reckless personality
tf_bot_personality_debug 1
```

**Test Procedure**:
1. Damage Cautious Heavy to 25% HP
2. Damage Reckless Soldier to 25% HP
3. Observe behavioral differences

**Pass Criteria**:
- ✅ Cautious Heavy retreats, seeks cover, calls "Help!"
- ✅ Reckless Soldier pushes forward, attempts risky rocket-jumps
- ✅ Stress state visible in console: `Bot #X stress: HIGH (response=PANIC_RETREAT)`
- ✅ Behaviors revert after HP restored

---

### Scenario 4: Taunting Probability (Acceptance Scenario #4)

**Setup**:
```
map cp_badlands
tf_bot_add 1 scout blue Showoff  # High taunt probability
tf_bot_add 1 scout blue Stoic    # Low taunt probability
tf_bot_quota_mode fill
```

**Test Procedure**:
1. Spectate both bots
2. Count taunts over 20 kills per bot

**Pass Criteria**:
- ✅ Showoff bot taunts ~16/20 kills (80% taunt_probability=0.8)
- ✅ Stoic bot taunts ~0-1/20 kills (2% taunt_probability=0.02)
- ✅ Taunts only occur in safe situations (not during active combat)

---

### Scenario 5: Idle Animation Frequency (Acceptance Scenario #5)

**Setup**:
```
map cp_badlands
mp_tournament 1
mp_tournament_readymode 1
tf_bot_add 1 sniper red Showoff
tf_bot_add 1 sniper red Stoic
```

**Test Procedure**:
1. Observe both bots for 60 seconds during setup freeze
2. Count idle animations (weapon inspect, jumps, look-arounds)

**Pass Criteria**:
- ✅ Showoff Sniper performs 6-10 idle actions in 60s (~9s interval)
- ✅ Stoic Sniper performs 1-2 idle actions in 60s (~50s interval)
- ✅ Actions are varied (not same animation repeated)

---

## Configuration Validation

### Test ConVar Toggles (FR-031)

```
# Disable specific features individually
tf_bot_aim_imperfections 0  # Bots now have perfect aim
tf_bot_movement_imperfections 0  # Bots navigate optimally
tf_bot_social_behaviors 0  # No idle animations or voice lines
tf_bot_stress_behaviors 0  # Stress has no behavioral effect

# Re-enable
tf_bot_aim_imperfections 1
tf_bot_movement_imperfections 1
tf_bot_social_behaviors 1
tf_bot_stress_behaviors 1
```

**Pass Criteria**:
- ✅ Each ConVar disables/enables corresponding behavior immediately
- ✅ Disabling aim_imperfections → bots have perfect tracking (0% miss rate)
- ✅ Disabling movement_imperfections → bots take optimal paths always
- ✅ Disabling social_behaviors → no idle animations observed

---

### Test Realism Intensity Scaling (FR-027)

```
tf_bot_realism_intensity 0.5  # Subtle imperfections
tf_bot_realism_intensity 1.0  # Normal (default)
tf_bot_realism_intensity 2.0  # Exaggerated imperfections
```

**Pass Criteria**:
- ✅ Intensity 0.5: Aim drift halved, error rates reduced
- ✅ Intensity 2.0: Aim drift doubled, bots appear more chaotic
- ✅ All personality behaviors scale proportionally

---

## Performance Benchmarks

### CPU Budget Test

**Command**:
```
map cp_badlands
tf_bot_quota 24
tf_bot_difficulty 2
host_timescale 1
vprof_on
```

Run for 300 seconds (5 minutes), then:
```
vprof_generate_report
```

**Pass Criteria**:
- ✅ `CTFBotRealismController::Update` total time < 12ms per frame (24 bots × 0.5ms)
- ✅ `CTFBotAimImperfection::ApplyImperfections` < 0.15ms per call
- ✅ `CTFBotStressModel::UpdateStress` < 0.05ms per call
- ✅ No functions exceed individual 0.5ms budget

---

### Memory Leak Test

**Command**:
```
map cp_badlands
tf_bot_quota 24
host_timescale 4  # Speed up time 4x
```

Run for 30 minutes real-time (2 hours game time), monitor memory:

**Pass Criteria**:
- ✅ Memory usage stable (< 50MB increase over 30 minutes)
- ✅ No crash or instability
- ✅ Performance consistent (no degradation over time)

---

## Troubleshooting

### Bots Not Receiving Personalities

**Check**:
```
> tf_bot_realism_enabled
> tf_bot_personality_debug 1
```

**Fix**: Ensure `tf_bot_realism_enabled 1` and restart match

---

### Performance Issues (FPS < 60)

**Check**:
```
> vprof_on
> vprof_generate_report
```

**Fix**: Review `vprof_report.txt`, identify hot paths, optimize expensive functions

---

### Aim Imperfections Too Strong/Weak

**Adjust**:
```
> tf_bot_realism_intensity 0.7  # Reduce if too chaotic
> tf_bot_realism_intensity 1.3  # Increase if too subtle
```

---

## Success Criteria Summary

| Test | Pass Threshold | Current Status |
|------|---------------|----------------|
| Personality Assignment | All 8 bots unique | [PENDING] |
| Aim Drift (Easy) | ±5° oscillation, 40% miss rate | [PENDING] |
| Stress Behaviors | Personality-specific responses trigger | [PENDING] |
| Idle Frequency | Showoff 6-10/min, Stoic 1-2/min | [PENDING] |
| Difficulty Scaling | Impossible: ±0.3° drift, 3% miss | [PENDING] |
| Performance | 24 bots @ 60 FPS, <12ms AI budget | [PENDING] |
| ConVar Toggles | Immediate effect on behavior | [PENDING] |
| Memory Stability | <50MB growth over 30min | [PENDING] |

**Final Validation**: All 8 tests pass → Feature ready for production

---

**Estimated Time**: 30-45 minutes for complete validation
