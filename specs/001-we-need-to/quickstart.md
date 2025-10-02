# Quickstart Guide: TF2 Bot AI Overhaul

**Feature**: 001-we-need-to
**Date**: 2025-10-02
**Purpose**: Validate bot AI implementation via 5 critical test scenarios

## Overview

This quickstart validates the TF2 Bot AI overhaul through hands-on testing scenarios. Each scenario corresponds to functional requirements from spec.md and tests specific behavioral capabilities.

**Prerequisites**:
- TF2 dedicated server (Windows or Linux/Steam Runtime)
- Source SDK 2013 MP build (with bot AI implementation)
- Test maps: `cp_dustbowl`, `pl_badwater`, `ctf_2fort`
- Developer mode enabled (`developer 1`)

**Performance Baseline** (establish on first run):
- Target: <0.5ms per bot per tick
- Test: 20 concurrent bots at 66 tick rate
- Measurement: VProf profiling (`vprof_generate_report`)

---

## Test Scenario 1: Bot Spawning and Objective Pathfinding

**Validates**: FR-001, FR-002, FR-031, FR-032

**Purpose**: Verify bots spawn correctly, load navigation mesh, and path to objectives.

### Setup
```bash
# Launch TF2 dedicated server
./srcds_run -game tf -console +map cp_dustbowl

# In server console
sv_cheats 1
mp_waitingforplayers_cancel 1
developer 1
```

### Test Steps

**1.1 Spawn Single Bot**
```
tf_bot_add scout red
```

**Expected Outcome**:
- Bot spawns at RED team spawn
- Console prints: "Bot 'Scout #1' joined RED team"
- Bot difficulty defaults to Normal (verify: `tf_bot_debug_difficulty 1`)

**1.2 Verify Navigation Mesh Loaded**
```
nav_edit 1
```

**Expected Outcome**:
- Green nav mesh outlines visible in-game
- Console prints: "Loaded 1247 nav areas from maps/cp_dustbowl.nav"
- No errors or warnings

**1.3 Verify Objective Pathfinding**
```
tf_bot_debug_navigation 1
tf_bot_debug_behavior 1
```

**Expected Outcome**:
- Blue path line drawn from bot to Control Point A
- Console prints: "Scout #1: STATE_ATTACKING_OBJECTIVE -> cp_A"
- Bot walks toward point A, reaches within 30 seconds

**1.4 Test Stuck Detection**
```
# Trap bot in corner with props (physics manipulation)
ent_fire prop_physics* kill  # Clean up to unblock
```

**Expected Outcome**:
- If bot stuck >8 seconds, console prints: "Scout #1: Stuck detected, respawning"
- Bot respawns at spawn point, continues objective

**Success Criteria**:
- ✅ Bot spawns without error
- ✅ Navigation mesh loads (<2 seconds)
- ✅ Bot paths to objective within 30 seconds
- ✅ Stuck detection triggers respawn after 8 seconds

---

## Test Scenario 2: Combat Behavior and Class Tactics

**Validates**: FR-006, FR-007, FR-008, FR-009, FR-010

**Purpose**: Verify bots engage enemies with class-appropriate tactics and difficulty-scaled accuracy.

### Setup
```bash
# Load map and spawn bots
map cp_badwater
mp_waitingforplayers_cancel 1
sv_cheats 1
developer 1

# Spawn test bots
tf_bot_add soldier red normal
tf_bot_add heavy blu normal
```

### Test Steps

**2.1 Test Combat Engagement**
```
# Teleport bots near each other
bot_teleport soldier heavy  # Custom test command (or manual positioning)
tf_bot_debug_aim 1
tf_bot_debug_behavior 1
```

**Expected Outcome**:
- Soldier detects Heavy within reaction time (0.3-0.5s for Normal difficulty)
- Console prints: "Soldier #1: STATE_ENGAGING_ENEMY -> Heavy #1"
- Soldier fires rockets at Heavy
- Aim visualization shows green cone within 6° of red ideal line (Normal difficulty)

**2.2 Test Difficulty Scaling (Easy vs Expert)**
```
# Spawn Easy and Expert bots for comparison
tf_bot_add scout red easy
tf_bot_add scout blu expert

# Position 500 units apart with stationary target
bot_refill  # Full health/ammo
```

**Expected Outcome**:
- Easy bot (10° spread): Misses frequently, wide shot spread
- Expert bot (1° spread): Lands most shots, tight grouping
- Measure over 20 shots:
  - Easy: 30-50% hit rate
  - Expert: 85-95% hit rate

**2.3 Test Retreat Behavior**
```
# Damage bot to below cover threshold
hurtme 80  # Target bot, reduce to <50 HP
```

**Expected Outcome**:
- Bot state changes to STATE_RETREATING
- Console prints: "Heavy #1: STATE_RETREATING -> seeking cover"
- Blue path line shows navigation to cover area (behind corner/wall)
- Bot reaches cover, then transitions to STATE_SEEKING_HEALTH

**2.4 Test Class-Specific Tactics**
```
# Spawn Medic + Heavy
tf_bot_add medic red normal
tf_bot_add heavy red normal
```

**Expected Outcome**:
- Medic finds Heavy as healing target (priority: Heavy > others)
- Medic follows Heavy, maintaining heal beam
- Heavy plays more aggressively (higher courage threshold with Medic)
- Medic retreats if Heavy dies, seeks new target

**Success Criteria**:
- ✅ Bots engage enemies within reaction time (0.3-0.5s for Normal)
- ✅ Aim accuracy matches difficulty spec (Easy 30-50%, Expert 85-95%)
- ✅ Bots retreat when HP < threshold
- ✅ Medic heals and follows Heavy

---

## Test Scenario 3: Difficulty Scaling Verification

**Validates**: FR-027, FR-028, FR-007, FR-004

**Purpose**: Verify all 5 difficulty levels scale aim, reaction time, and advanced movement.

### Setup
```bash
map cp_dustbowl
sv_cheats 1
developer 1
tf_bot_debug_difficulty 1
tf_bot_debug_aim 1
```

### Test Steps

**3.1 Spawn All Difficulty Levels**
```
tf_bot_add soldier red 0   # Easy
tf_bot_add soldier red 1   # Normal
tf_bot_add soldier red 2   # Hard
tf_bot_add soldier red 3   # Expert
tf_bot_add soldier red 4   # Impossible

# Spawn stationary target for accuracy test
tf_bot_add heavy blu normal
bot_command heavy "taunt"  # Force stationary
```

**3.2 Measure Aim Accuracy**
```
# Over 50 shots per difficulty, record hit rate
bot_refill  # Reset ammo
# Manual observation or automated test harness
```

**Expected Outcome** (hit rate against stationary target at 512 units):

| Difficulty | Aim Spread | Expected Hit Rate | Measured Hit Rate |
|-----------|-----------|------------------|------------------|
| Easy      | 10°       | 30-50%           | [RECORD]         |
| Normal    | 6°        | 50-70%           | [RECORD]         |
| Hard      | 3°        | 70-85%           | [RECORD]         |
| Expert    | 1°        | 85-95%           | [RECORD]         |
| Impossible| 0.25°     | 95-100%          | [RECORD]         |

**3.3 Measure Reaction Time**
```
# Spawn enemy in front of bot, measure time until bot fires
tf_bot_add scout blu normal
# Teleport in front of Soldier bot
# Record time from spawn to first shot
```

**Expected Outcome** (time from enemy detection to weapon fire):

| Difficulty | Specified Reaction | Measured Reaction |
|-----------|-------------------|------------------|
| Easy      | 0.5-0.8s          | [RECORD]         |
| Normal    | 0.3-0.5s          | [RECORD]         |
| Hard      | 0.15-0.3s         | [RECORD]         |
| Expert    | 0.10-0.15s        | [RECORD]         |
| Impossible| 0.05-0.10s        | [RECORD]         |

**3.4 Test Advanced Movement (Rocket-Jumping)**
```
# Test Hard+ difficulty Soldier rocket-jumping to high ground
tf_bot_add soldier red hard
# Observe on map with high ground (badwater last point)
```

**Expected Outcome**:
- Hard/Expert/Impossible Soldier: Uses rocket-jump to reach high ground
- Easy/Normal Soldier: Uses stairs/ramps only, no rocket-jumping

**Success Criteria**:
- ✅ Aim accuracy within ±5% of specification for all difficulties
- ✅ Reaction time within ±10% of specification for all difficulties
- ✅ Advanced movement only enabled for Hard+ difficulties
- ✅ Difficulty settings configurable via ConVar

---

## Test Scenario 4: Performance Validation (0.5ms per bot)

**Validates**: FR-029, FR-030

**Purpose**: Verify bot AI performance stays within 0.5ms budget per bot per tick.

### Setup
```bash
map cp_badwater
sv_cheats 1
developer 1
mp_waitingforplayers_cancel 1

# Enable VProf profiling
vprof_on 1
vprof_scope 0  # Profile all threads
```

### Test Steps

**4.1 Baseline (No Bots)**
```
# Record baseline server performance
vprof_reset
# Wait 10 seconds
vprof_generate_report
```

**Expected Outcome**:
- Record baseline frame time (typically 1-2ms at 66 tick)
- Save report: baseline.vprof

**4.2 Scale Test (20 Concurrent Bots)**
```
# Spawn 20 bots (10 per team)
tf_bot_add 10 red
tf_bot_add 10 blu

# Let bots path and engage for 60 seconds
wait 60

vprof_reset
wait 10  # Profile window
vprof_generate_report
```

**Expected Outcome** (from VProf report):

```
TF2Bots Budget:
├── CTFBot::Update (TOTAL for 20 bots)     10.00ms  (target: <10ms)
│   ├── CTFBot::UpdateVision               3.00ms   (30% of budget)
│   ├── CTFBot::UpdateIntention            2.00ms   (20% of budget)
│   ├── CTFBot::UpdateLocomotion           4.00ms   (40% of budget)
│   └── Overhead                           1.00ms   (10% of budget)
│
└── Per-Bot Average                        0.50ms   ✅ PASS
```

**4.3 Stress Test (30 Bots - Expected Failure)**
```
tf_bot_add 10 red
tf_bot_add 10 blu
# Now 30 total bots

vprof_reset
wait 10
vprof_generate_report
```

**Expected Outcome**:
- Per-bot average: ~0.50ms (target maintained)
- Total: 15ms (66 tick = 15.15ms budget, near limit)
- Frame time may spike to 18-20ms (slight lag acceptable)

**4.4 Worst-Case Test (All Bots in Combat)**
```
# Force all bots into teamfight (small area)
bot_teleport_all badwater_last_point
```

**Expected Outcome**:
- Vision system most stressed (20 bots × 19 potential targets = 380 checks)
- Pathfinding stable (combat reduces movement updates)
- Target: Maintain <0.5ms per bot even in teamfight

**Success Criteria**:
- ✅ 20 bots: <0.5ms per bot average (<10ms total)
- ✅ No frame time spikes >20ms (4ms overage acceptable)
- ✅ Server remains responsive (commands execute <100ms)
- ✅ VProf breakdown matches budget allocation (Vision 30%, Locomotion 40%, etc.)

---

## Test Scenario 5: Navigation Mesh Generation on Custom Map

**Validates**: FR-032, FR-033

**Purpose**: Verify automatic navigation mesh generation for maps without pre-built .nav files.

### Setup
```bash
# Install custom map without .nav file (or delete existing .nav)
# Example: cp_custom_test.bsp
map cp_custom_test

sv_cheats 1
developer 1
```

### Test Steps

**5.1 Test Auto-Generation Disabled (Default)**
```
tf_bot_nav_auto_generate 0
tf_bot_add scout red
```

**Expected Outcome**:
- Console prints: "WARNING: No navigation mesh for cp_custom_test.nav"
- Console prints: "Cannot spawn bots without navigation mesh (set tf_bot_nav_auto_generate 1 to enable)"
- Bot spawn fails

**5.2 Trigger Automatic Generation**
```
tf_bot_nav_auto_generate 1
changelevel cp_custom_test  # Reload map
```

**Expected Outcome**:
- Console prints: "Generating navigation mesh for cp_custom_test..."
- Console prints: "Phase 1/3: Sampling walkable surfaces... (0%)"
- Progress updates every 10 seconds
- **Phase 1 (Sampling)**: 2-3 minutes
- **Phase 2 (Connections)**: 30 seconds
- **Phase 3 (TF2 Attributes)**: 30 seconds
- Console prints: "Navigation mesh generation complete (1284 areas)"
- Console prints: "Saved maps/cp_custom_test.nav"

**5.3 Validate Generated Mesh**
```
nav_analyze
```

**Expected Outcome**:
- Console prints: "Analyzing navigation mesh..."
- Console prints: "✅ All areas connected (no isolated areas)"
- Console prints: "✅ Control point attributes detected: 3 areas"
- Console prints: "✅ Spawn room attributes detected: 4 areas"
- Console prints: "⚠ Manual refinement recommended for competitive play"

**5.4 Test Bot Spawn After Generation**
```
tf_bot_add scout red
tf_bot_debug_navigation 1
```

**Expected Outcome**:
- Bot spawns successfully
- Bot paths to control point using generated nav mesh
- Path may be suboptimal (generation is best-effort, not perfect)

**5.5 Manual Refinement (Optional)**
```
nav_edit 1
# Use nav editing tools to:
# - Mark sniper spots (nav_mark_attribute SNIPER_SPOT)
# - Mark sentry spots (nav_mark_attribute SENTRY_SPOT)
# - Remove bad connections (nav_disconnect)
# - Add cover attributes
nav_save  # Save refined mesh
```

**Success Criteria**:
- ✅ Auto-generation completes within 5 minutes (medium map)
- ✅ Generated mesh passes nav_analyze validation (no isolated areas)
- ✅ Bots spawn and path to objectives using generated mesh
- ✅ Generated .nav file saved to maps/ directory (persists across restarts)

---

## Performance Benchmark Results (Record After Implementation)

| Metric | Target | Actual | Status |
|--------|--------|--------|--------|
| Per-Bot Update Time | <0.5ms | [RECORD] | [PASS/FAIL] |
| 20 Bots Total Time | <10ms | [RECORD] | [PASS/FAIL] |
| Vision Update Time | <0.15ms | [RECORD] | [PASS/FAIL] |
| Pathfinding Time | <0.20ms | [RECORD] | [PASS/FAIL] |
| Intention Update Time | <0.10ms | [RECORD] | [PASS/FAIL] |
| Nav Mesh Load Time | <2s | [RECORD] | [PASS/FAIL] |
| Nav Generation Time (medium map) | <5min | [RECORD] | [PASS/FAIL] |

---

## Accuracy Benchmark Results (Record After Implementation)

| Difficulty | Target Hit Rate | Actual Hit Rate | Status |
|-----------|----------------|----------------|--------|
| Easy      | 30-50%         | [RECORD]       | [PASS/FAIL] |
| Normal    | 50-70%         | [RECORD]       | [PASS/FAIL] |
| Hard      | 70-85%         | [RECORD]       | [PASS/FAIL] |
| Expert    | 85-95%         | [RECORD]       | [PASS/FAIL] |
| Impossible| 95-100%        | [RECORD]       | [PASS/FAIL] |

**Test Conditions**:
- Stationary Heavy target at 512 units
- 50 shots per difficulty level
- Class: Soldier (hitscan soldier secondary or rockets with splash)
- Measured via automated test harness

---

## Reaction Time Benchmark Results (Record After Implementation)

| Difficulty | Target Reaction | Actual Reaction | Status |
|-----------|----------------|----------------|--------|
| Easy      | 0.5-0.8s       | [RECORD]       | [PASS/FAIL] |
| Normal    | 0.3-0.5s       | [RECORD]       | [PASS/FAIL] |
| Hard      | 0.15-0.3s      | [RECORD]       | [PASS/FAIL] |
| Expert    | 0.10-0.15s     | [RECORD]       | [PASS/FAIL] |
| Impossible| 0.05-0.10s     | [RECORD]       | [PASS/FAIL] |

**Test Conditions**:
- Enemy spawned 300 units in front of bot
- Time measured from enemy visibility to first weapon fire
- Averaged over 10 trials per difficulty

---

## ConVar Reference (Testing Commands)

### Core Bot Commands
```
tf_bot_add <count> <team> <class> <difficulty>
  Spawn bots (team: red/blu, class: scout/soldier/etc, difficulty: 0-4)

tf_bot_kick <name|all>
  Remove bots

tf_bot_difficulty <0-4>
  Set default difficulty (0=Easy, 1=Normal, 2=Hard, 3=Expert, 4=Impossible)

tf_bot_force_class <classname>
  Force all bots to specific class (empty = auto-balance)

tf_bot_auto_balance <0-1>
  Enable intelligent team composition balancing (default: 1)
```

### Debug Visualization
```
tf_bot_debug_behavior <0-1>
  Print behavioral state to console (default: 0)

tf_bot_debug_aim <0-1>
  Visualize aim cone (red=ideal, green=actual) (default: 0)

tf_bot_debug_navigation <0-1>
  Visualize bot paths (blue line to objective) (default: 0)

tf_bot_debug_difficulty <0-1>
  Display difficulty stats above bot (default: 0)

tf_bot_debug_vision <0-1>
  Draw threat lines to known enemies (default: 0)
```

### Navigation Mesh
```
tf_bot_nav_auto_generate <0-1>
  Enable automatic nav mesh generation (default: 0)

nav_generate
  Manually trigger nav mesh generation

nav_analyze
  Validate existing nav mesh (check for errors)

nav_edit <0-1>
  Toggle nav mesh editing mode

nav_save
  Save nav mesh to maps/<mapname>.nav
```

### Performance Profiling
```
vprof_on <0-1>
  Enable VProf profiling system

vprof_reset
  Clear profiling data

vprof_generate_report
  Print profiling report to console

vprof_dump_spikes <threshold_ms>
  Log frame time spikes above threshold
```

---

## Troubleshooting

### Issue: Bots Don't Spawn
**Symptoms**: "Cannot spawn bot" error

**Diagnosis**:
```
nav_edit 1  # Check if nav mesh loaded
```

**Solution**:
- If no green mesh visible: Enable `tf_bot_nav_auto_generate 1` and reload map
- If mesh visible but bots fail: Check team balance (maxplayers exceeded?)

---

### Issue: Bots Get Stuck Frequently
**Symptoms**: Bots respawn repeatedly, console spam "Stuck detected"

**Diagnosis**:
```
nav_analyze  # Check for navigation mesh errors
```

**Solution**:
- If isolated areas found: Use `nav_edit` to add connections
- If bad connections found: Use `nav_disconnect` to remove
- Regenerate mesh: `nav_delete` + `nav_generate`

---

### Issue: Performance Degradation (>0.5ms per bot)
**Symptoms**: Frame time spikes, server lag with 20+ bots

**Diagnosis**:
```
vprof_on 1
vprof_reset
# Wait 10 seconds
vprof_generate_report
```

**Solution**:
- Check Vision budget: If >0.15ms, reduce FOV or entity query range
- Check Locomotion budget: If >0.20ms, reduce path update frequency
- Enable amortization: Update 5 bots per tick instead of all 20

---

### Issue: Aim Accuracy Too High/Low
**Symptoms**: Easy bots landing all shots, or Expert bots missing

**Diagnosis**:
```
tf_bot_debug_aim 1
tf_bot_debug_difficulty 1
```

**Solution**:
- Verify aim spread values match spec (10° Easy, 1° Expert)
- Check class modifiers (Sniper should have 0.5x spread)
- Verify RNG seeding (ensure randomness not deterministic)

---

## Completion Checklist

**All Scenarios Completed**:
- [ ] Scenario 1: Bot Spawning and Objective Pathfinding
- [ ] Scenario 2: Combat Behavior and Class Tactics
- [ ] Scenario 3: Difficulty Scaling Verification
- [ ] Scenario 4: Performance Validation (0.5ms per bot)
- [ ] Scenario 5: Navigation Mesh Generation

**Benchmarks Recorded**:
- [ ] Performance metrics captured in VProf
- [ ] Accuracy measurements for all 5 difficulties
- [ ] Reaction time measurements for all 5 difficulties

**Issues Documented**:
- [ ] All failures documented with reproduction steps
- [ ] Performance bottlenecks identified and logged
- [ ] Navigation mesh errors cataloged

**Validation**:
- [ ] All functional requirements validated (FR-001 through FR-033)
- [ ] All edge cases tested (stuck detection, mesh generation failures)
- [ ] Performance targets met (<0.5ms per bot, 20 concurrent bots)

---

**Completion Date**: [RECORD AFTER IMPLEMENTATION]
**Tested By**: [NAME]
**Platform**: [Windows MSVC / Linux Steam Runtime]
**Overall Status**: [PASS / FAIL with issues]
