# Tasks: TF2 Bot AI Overhaul

**Feature**: 001-we-need-to
**Branch**: `001-we-need-to`
**Input**: Design documents from `/home/mario9501/tf2/specs/001-we-need-to/`
**Prerequisites**: plan.md, research.md, data-model.md, contracts/, quickstart.md

## Execution Flow

This tasks.md file defines 70 ordered tasks following strict TDD discipline:

1. **Phase 1: Setup** (T001-T005) - Project structure, build configuration
2. **Phase 2: Contract Tests (TDD Red Phase)** (T006-T009) - Write tests that MUST FAIL
3. **Phase 3: Data Model Implementation** (T010-T016) - Core entities
4. **Phase 4: Integration Tests (TDD Red Phase)** (T017-T021) - Write tests that MUST FAIL
5. **Phase 5: Core Implementations** (T022-T051) - Make tests GREEN
6. **Phase 6: Integration Hooks** (T052-T059) - Wire into TF2 game systems
7. **Phase 7: Build Integration** (T060-T063) - Cross-platform builds
8. **Phase 8: Performance Validation & Polish** (T064-T070) - Optimize and document

**CRITICAL TDD GATES**:
- **GATE 1** (After T009): All contract tests compiled and FAILING - User approval required
- **GATE 2** (After T021): All integration tests compiled and FAILING - User approval required
- **GATE 3** (After T051): All tests PASSING - User approval before integration
- **GATE 4** (After T063): Clean builds on both platforms - User approval before validation

---

## Format: `[ID] [P?] Description`

- **[P]**: Can run in parallel (different files, no dependencies)
- Task numbers: T001-T070 (sequential across all phases)
- File paths: Absolute paths using Source SDK structure

---

## Phase 1: Setup & Build Configuration

**Goal**: Create directory structure, integrate test framework, update build scripts

- [X] **T001** Create bot AI directory structure
  - **Files**:
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/`
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/behavior/`
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tests/contract_tests/`
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tests/integration_tests/`
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tests/performance_tests/`
  - **Verification**: All directories exist
  - **Dependencies**: None

- [X] **T002** Create test framework integration files
  - **Files**:
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tests/test_framework.h`
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tests/test_framework.cpp`
  - **Purpose**: Minimal test harness (assert macros, test runner, VProf integration)
  - **Verification**: Test framework compiles standalone
  - **Dependencies**: T001

- [X] **T003** [P] Update VPC build scripts for Windows (MSVC 143)
  - **Files**:
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/server_tf.vpc`
  - **Changes**: Add bot AI source paths, test framework conditionals
  - **Verification**: `createallprojects.bat` runs without errors
  - **Dependencies**: T001

- [X] **T004** [P] Update VPC build scripts for Linux (Steam Runtime)
  - **Files**:
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/server_tf.vpc`
  - **Changes**: Add GCC-specific compiler flags, test framework conditionals
  - **Verification**: `./createallprojects` runs without errors
  - **Dependencies**: T001

- [X] **T005** Create placeholder header files for contract interfaces
  - **Files**:
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tf_bot_difficulty.h` (empty stub)
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tf_bot_tactical_senses.h` (empty stub)
  - **Purpose**: Allow contract tests to compile (implementations come later)
  - **Verification**: Headers exist, compile with empty class definitions
  - **Dependencies**: T001

---

## Phase 2: Contract Tests (TDD Red Phase - MUST FAIL)

**CRITICAL**: These tests MUST be written and MUST FAIL before ANY implementation in Phase 5

**Goal**: Write unit tests for all 4 contract interfaces, verify they compile and FAIL

- [X] **T006** [P] Write contract tests for `bot_interface.h`
  - **File**: `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tests/contract_tests/bot_interface_test.cpp`
  - **Tests**:
    - `TestDifficultyInitialization()`: Verify `GetDifficultyProfile()` non-null after `SetDifficulty()`
    - `TestInvalidStateTransition()`: Verify `STUCK_RECOVERY` -> non-`IDLE` blocked
    - `TestStuckDetection()`: Verify position delta <10 units over 8 seconds triggers stuck
    - `TestPerformanceContract()`: Verify `Update()` completes <0.5ms (VProf stub)
  - **Verification**: Compiles, all tests FAIL (no implementation exists)
  - **Dependencies**: T002, T005

- [X] **T007** [P] Write contract tests for `navigation_interface.h`
  - **File**: `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tests/contract_tests/navigation_interface_test.cpp`
  - **Tests**:
    - `TestGetNearestArea()`: Verify returns closest area within `maxDistance`
    - `TestComputePath()`: Verify A* returns valid waypoints (mock nav mesh with 3-5 areas)
    - `TestFindCoverArea()`: Verify raycast-based cover detection
    - `TestPathfindingPerformance()`: Verify <0.2ms for typical paths (VProf stub)
  - **Integration Tests**:
    - `TestRealMapNavigation()`: Load `cp_dustbowl.nav`, verify bot paths to point A
    - `TestCrossMapPathfinding()`: RED spawn to BLU spawn
    - `TestObjectiveUpdates()`: Verify objective changes when point captured
  - **Verification**: Compiles, all tests FAIL
  - **Dependencies**: T002, T005

- [X] **T008** [P] Write contract tests for `difficulty_interface.h`
  - **File**: `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tests/contract_tests/difficulty_interface_test.cpp`
  - **Tests**:
    - `TestAimSpreadRanges()`: Verify each difficulty within ±5% of spec (Easy 10°, Expert 1°, etc.)
    - `TestClassModifiers()`: Verify Sniper 0.5x, Heavy 1.05x
    - `TestReactionTimes()`: Verify delays match spec ±10ms (Easy 0.65s, Expert 0.12s)
    - `TestTacticalFlags()`: Verify `CanUseAdvancedMovement()` true for Hard+
  - **Integration Tests**:
    - `TestAccuracyMeasurement()`: Spawn bot, stationary target, measure 50 shots
    - `TestReactionDelay()`: Spawn enemy, measure time until bot fires
  - **Verification**: Compiles, all tests FAIL
  - **Dependencies**: T002, T005

- [X] **T009** [P] Write contract tests for `class_behavior_interface.h`
  - **File**: `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tests/contract_tests/class_behavior_test.cpp`
  - **Tests**:
    - `TestMedicHealPriority()`: Verify critical HP patient selected over others
    - `TestÜberDeploymentLogic()`: Verify emergency save triggers at 100%
    - `TestSentryScoring()`: Verify scoring algorithm values (distance, cover, sightlines)
    - `TestEngineerUpgradePriority()`: Verify sentry L2 before teleporter
    - `TestSpyDisguiseSelection()`: Verify common class selection (avoid Spy disguise)
  - **Integration Tests**:
    - `TestMedicFollowsHeavy()`: Spawn Medic + Heavy, verify Medic paths toward Heavy
    - `TestEngineerBuildsSentry()`: Verify sentry placed within 1000u of objective
    - `TestSpyBackstab()`: Verify backstab when opportunity arises
  - **Verification**: Compiles, all tests FAIL
  - **Dependencies**: T002, T005

**GATE 1 CHECKPOINT**:
- Run all contract tests (T006-T009)
- Verify ALL tests compile successfully
- Verify ALL tests FAIL (no implementations exist yet)
- **USER APPROVAL REQUIRED** before proceeding to Phase 3

---

## Phase 3: Data Model Implementation

**Goal**: Implement core entities from `data-model.md` to make contract tests start passing

- [ ] **T010** [P] Implement `CTFBotDifficulty` class
  - **Files**:
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tf_bot_difficulty.h` (replace stub)
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tf_bot_difficulty.cpp`
  - **Implementation**:
    - `BotDifficulty` enum (Easy, Normal, Hard, Expert, Impossible)
    - `CTFBotDifficulty` class with aim spread, reaction time, tactical flags
    - Factory function `CreateDifficultyProfile(BotDifficulty)`
  - **Verification**: `difficulty_interface_test.cpp` tests start passing
  - **Dependencies**: T009

- [ ] **T011** Extend `CTFBot` class with difficulty profile member
  - **Files**:
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tf_bot.h` (extend existing)
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tf_bot.cpp` (extend existing)
  - **Changes**:
    - Add `CTFBotDifficulty *m_difficultyProfile` member
    - Add `SetDifficulty()`, `GetDifficultyProfile()` methods
    - Initialize in `Spawn()`, cleanup in destructor
  - **Verification**: `bot_interface_test.cpp` difficulty tests pass
  - **Dependencies**: T010

- [ ] **T012** [P] Implement `BehavioralState` enum and state machine
  - **Files**:
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/behavior/tf_bot_behavior.h` (extend existing)
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/behavior/tf_bot_behavior.cpp` (extend existing)
  - **Implementation**:
    - `BehavioralState` enum (10 states: IDLE, ATTACKING_OBJECTIVE, DEFENDING_OBJECTIVE, etc.)
    - State transition validation (STUCK_RECOVERY -> IDLE only)
    - `DetermineBehaviorState()` function (per data-model.md transition logic)
  - **Verification**: `bot_interface_test.cpp` state transition tests pass
  - **Dependencies**: T011

- [ ] **T013** [P] Implement `CTFBotTacticalSenses` class
  - **Files**:
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tf_bot_tactical_senses.h` (replace stub)
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tf_bot_tactical_senses.cpp`
  - **Implementation**:
    - Objective awareness (`GetPriorityObjective()`)
    - Cover detection (`FindNearestCover()` - raycast stub)
    - Threat analysis (`GetNearbyEnemyCount()`, `HasNumbersAdvantage()`)
    - Caching timers (objective 1.0s, cover 0.5s refresh)
  - **Verification**: Cover detection tests pass (mock raycasts)
  - **Dependencies**: T002

- [ ] **T014** Add tactical senses to `CTFBot`
  - **Files**:
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tf_bot.h` (extend)
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tf_bot.cpp` (extend)
  - **Changes**:
    - Add `CTFBotTacticalSenses *m_tacticalSenses` member
    - Add `GetTacticalSenses()` accessor
    - Initialize in `Spawn()`, cleanup in destructor
  - **Verification**: `bot_interface_test.cpp` tactical senses tests pass
  - **Dependencies**: T013

- [ ] **T015** [P] Extend `CTFNavArea` with TF2-specific attributes
  - **Files**:
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/nav_mesh/tf_nav_area.h` (extend existing)
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/nav_mesh/tf_nav_area.cpp` (extend existing)
  - **Changes**:
    - Add `GetCoverRating()` method (pre-computed cover quality)
    - Add `GetSightlineCount()` method (visibility analysis)
    - Add `IsExposedToSniperSpots()` flag
  - **Verification**: Nav area tests pass (create test nav mesh)
  - **Dependencies**: T002

- [ ] **T016** [P] Implement `CTFObjective` abstract interface
  - **Files**:
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tf_bot_objective.h`
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tf_bot_objective.cpp`
  - **Implementation**:
    - Abstract `CTFObjective` interface
    - Adapter wrappers for existing `CTFControlPoint`, `CTFPayloadCart`, `CTFIntel` classes
  - **Verification**: Objective queries return valid nav areas
  - **Dependencies**: T015

---

## Phase 4: Integration Tests (TDD Red Phase - MUST FAIL)

**CRITICAL**: These tests MUST be written and MUST FAIL before implementations in Phase 5

**Goal**: Write integration tests for 5 quickstart.md scenarios, verify they compile and FAIL

- [ ] **T017** [P] Write integration test: Bot Spawning and Objective Pathfinding (Scenario 1)
  - **File**: `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tests/integration_tests/bot_pathfinding_test.cpp`
  - **Tests**:
    - `TestBotSpawn()`: Spawn bot, verify difficulty initialized
    - `TestNavMeshLoaded()`: Load `cp_dustbowl.nav`, verify areas exist
    - `TestObjectivePathfinding()`: Verify bot paths to Control Point A within 30 seconds
    - `TestStuckDetection()`: Trap bot, verify respawn after 8 seconds
  - **Verification**: Compiles, tests FAIL (no pathfinding implementation)
  - **Dependencies**: T016

- [ ] **T018** [P] Write integration test: Combat Behavior and Class Tactics (Scenario 2)
  - **File**: `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tests/integration_tests/bot_combat_test.cpp`
  - **Tests**:
    - `TestCombatEngagement()`: Spawn bot + enemy, verify state -> ENGAGING_ENEMY within reaction time
    - `TestDifficultyScaling()`: Easy vs Expert accuracy measurement (50 shots)
    - `TestRetreatBehavior()`: Damage bot to <50 HP, verify state -> RETREATING
    - `TestMedicHeavyPairing()`: Spawn Medic + Heavy, verify Medic follows
  - **Verification**: Compiles, tests FAIL (no combat logic)
  - **Dependencies**: T016

- [ ] **T019** [P] Write integration test: Difficulty Scaling Verification (Scenario 3)
  - **File**: `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tests/integration_tests/difficulty_scaling_test.cpp`
  - **Tests**:
    - `TestAimAccuracy()`: Spawn all 5 difficulties, measure hit rate (50 shots per difficulty)
    - `TestReactionTime()`: Measure time from enemy detection to weapon fire
    - `TestAdvancedMovement()`: Verify Hard+ Soldier uses rocket-jump to high ground
  - **Verification**: Compiles, tests FAIL (no aim/reaction implementations)
  - **Dependencies**: T010

- [ ] **T020** [P] Write integration test: Performance Validation (Scenario 4)
  - **File**: `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tests/integration_tests/bot_performance_test.cpp`
  - **Tests**:
    - `TestSingleBotPerformance()`: VProf 1 bot Update() <0.5ms
    - `Test20BotScaling()`: VProf 20 bots total <10ms
    - `TestCombatPerformance()`: 20 bots in teamfight, verify no frame spikes >20ms
  - **Verification**: Compiles, tests FAIL (no performance optimizations)
  - **Dependencies**: T002 (VProf integration)

- [ ] **T021** [P] Write integration test: Navigation Mesh Generation (Scenario 5)
  - **File**: `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tests/integration_tests/nav_generation_test.cpp`
  - **Tests**:
    - `TestAutoGeneration()`: Delete .nav file, enable `tf_bot_nav_auto_generate`, verify mesh generated <5 min
    - `TestNavAnalyze()`: Run validation, verify no isolated areas
    - `TestBotSpawnAfterGen()`: Spawn bot, verify pathfinding works with generated mesh
  - **Verification**: Compiles, tests FAIL (no generation implementation)
  - **Dependencies**: T015

**GATE 2 CHECKPOINT**:
- Run all integration tests (T017-T021)
- Verify ALL tests compile successfully
- Verify ALL tests FAIL (no implementations exist yet)
- **USER APPROVAL REQUIRED** before proceeding to Phase 5

---

## Phase 5: Core Implementations (Make Tests GREEN)

**Goal**: Implement AI systems to make all tests pass, following TDD green phase

### Phase 5.1: Navigation System (T022-T026)

- [ ] **T022** Implement `INavigationSystem` interface
  - **Files**:
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/navigation/tf_bot_navigation.h`
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/navigation/tf_bot_navigation.cpp`
  - **Implementation**:
    - Singleton accessor `GetNavigationSystem()`
    - `OnMapStart()`: Load .nav file or trigger generation
    - `ValidateNavMesh()`: Check for isolated areas
    - `IsNavMeshLoaded()`: Check singleton state
  - **Verification**: `navigation_interface_test.cpp` initialization tests pass
  - **Dependencies**: T015

- [ ] **T023** Implement nav area queries
  - **File**: `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/navigation/tf_bot_navigation.cpp` (extend)
  - **Implementation**:
    - `GetNearestArea()`: Spatial hash grid lookup (O(log n))
    - `GetAreaByID()`: Hash map lookup (O(1))
    - `GetAreasWithAttribute()`: Filter + distance sort
  - **Verification**: `navigation_interface_test.cpp` query tests pass
  - **Dependencies**: T022

- [ ] **T024** Implement pathfinding (A* algorithm)
  - **File**: `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/navigation/tf_bot_navigation.cpp` (extend)
  - **Implementation**:
    - `ComputePath()`: A* search with Euclidean heuristic
    - `ComputePathToPosition()`: Convenience wrapper
    - Team-specific area filtering (spawn rooms, one-way doors)
  - **Verification**: `navigation_interface_test.cpp` pathfinding tests pass, <0.2ms per path
  - **Dependencies**: T023

- [ ] **T025** Implement cover detection
  - **File**: `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/navigation/tf_bot_navigation.cpp` (extend)
  - **Implementation**:
    - `FindCoverArea()`: Raycast from threat to area centers
    - Iterate areas within searchRadius, test line-of-sight
    - Return closest area with blocked raycast
  - **Verification**: `navigation_interface_test.cpp` cover tests pass
  - **Dependencies**: T024

- [ ] **T026** Implement objective area queries
  - **File**: `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/navigation/tf_bot_navigation.cpp` (extend)
  - **Implementation**:
    - `GetNearestObjectiveArea()`: Query control points, payload, CTF intel
    - Game mode logic (CP: uncaptured points, Payload: cart position, CTF: enemy intel)
  - **Verification**: `navigation_interface_test.cpp` objective tests pass, integration test T017 passes
  - **Dependencies**: T025

### Phase 5.2: Difficulty Scaling (T027-T030)

- [ ] **T027** Implement aim spread algorithm
  - **File**: `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tf_bot_difficulty.cpp` (extend)
  - **Implementation**:
    - `ApplyAimSpread()`: Cone-of-fire calculation (random pitch/yaw within spread angle)
    - Rotate ideal aim vector by random angles
    - Apply class modifiers (Sniper 0.5x, Heavy 1.05x, etc.)
  - **Verification**: `difficulty_interface_test.cpp` aim tests pass
  - **Dependencies**: T010

- [ ] **T028** Implement class aim modifiers
  - **File**: `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tf_bot_difficulty.cpp` (extend)
  - **Implementation**:
    - `GetClassAimModifier()`: Lookup table for 9 TF2 classes
    - Modifiers: Sniper 0.5x, Scout 0.95x, Soldier 1.0x, Heavy 1.05x, Pyro 1.10x
  - **Verification**: `difficulty_interface_test.cpp` class modifier tests pass
  - **Dependencies**: T027

- [ ] **T029** Implement reaction time delays
  - **File**: `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tf_bot_difficulty.cpp` (extend)
  - **Implementation**:
    - `GetThreatActivationTime()`: Add reaction delay to detection time
    - Integrate with threat database (enemy added with activation timestamp)
    - Bot only reacts after `gpGlobals->curtime >= activation_time`
  - **Verification**: `difficulty_interface_test.cpp` reaction time tests pass, integration test T019 passes
  - **Dependencies**: T028

- [ ] **T030** Implement tactical complexity gates
  - **File**: `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tf_bot_difficulty.cpp` (extend)
  - **Implementation**:
    - `CanUseAdvancedMovement()`: Return `difficulty >= HARD`
    - `GetCoverSeekingThreshold()`: HP thresholds (Easy 100, Impossible 30)
    - `GetTargetLeadPrediction()`: Projectile lead (Easy 0.0, Impossible 1.0)
    - `CanDeduceDisguises()`: Return `difficulty >= EXPERT`
    - `CanAirblastProjectiles()`: Return `difficulty >= EXPERT`
  - **Verification**: `difficulty_interface_test.cpp` tactical flag tests pass
  - **Dependencies**: T029

### Phase 5.3: Combat Behavior (T031-T035)

- [ ] **T031** Implement target prioritization
  - **Files**:
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tf_bot_vision.h` (extend existing)
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tf_bot_vision.cpp` (extend existing)
  - **Implementation**:
    - `GetPrimaryThreat()`: Score threats (Medics highest, then class-based)
    - Threat database with activation timestamps (reaction time gating)
    - Cache highest-priority threat between vision updates
  - **Verification**: Combat engagement tests pass (bot targets correct enemy)
  - **Dependencies**: T029

- [ ] **T032** Implement weapon selection logic
  - **Files**:
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/behavior/tf_bot_combat.h`
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/behavior/tf_bot_combat.cpp`
  - **Implementation**:
    - `SelectWeapon()`: Choose primary/secondary based on range and ammo
    - `IsInCombatRange()`: Class-specific ranges (Scout 512u, Sniper 2048u, Heavy 1024u)
    - `FireWeapon()`: Apply aim spread, check ammo, execute fire
  - **Verification**: Bots fire weapons at correct ranges
  - **Dependencies**: T031

- [ ] **T033** Implement cover-seeking behavior
  - **Files**:
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/behavior/tf_bot_retreat.h`
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/behavior/tf_bot_retreat.cpp`
  - **Implementation**:
    - `RetreatAction`: Path to cover area from `FindCoverArea()`
    - Trigger when `HP < GetCoverSeekingThreshold()` AND `IsUnderFire()`
    - Transition to `SEEKING_HEALTH` when in cover
  - **Verification**: Integration test T018 retreat behavior passes
  - **Dependencies**: T025 (cover detection)

- [ ] **T034** Implement combat state transitions
  - **File**: `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/behavior/tf_bot_behavior.cpp` (extend)
  - **Implementation**:
    - `DetermineBehaviorState()`: Evaluate state machine (per data-model.md)
    - Emergency states (stuck, retreating) override combat
    - Combat state (`ENGAGING_ENEMY`) when threat detected and in range
  - **Verification**: Integration test T018 combat engagement passes
  - **Dependencies**: T031, T032, T033

- [ ] **T035** Implement resource management (health/ammo seeking)
  - **Files**:
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/behavior/tf_bot_seek_health.h`
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/behavior/tf_bot_seek_health.cpp`
  - **Implementation**:
    - `SeekHealthAction`: Find nearest health pack or dispenser
    - `SeekAmmoAction`: Find nearest ammo pack or dispenser
    - Transition to `IDLE` when resource obtained
  - **Verification**: Bots path to health packs when injured
  - **Dependencies**: T023 (nav area queries)

### Phase 5.4: Class-Specific Behaviors (T036-T048)

#### Medic Behavior (T036-T038)

- [ ] **T036** Implement Medic healing target selection
  - **Files**:
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/behavior/medic/tf_bot_medic_heal.h`
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/behavior/medic/tf_bot_medic_heal.cpp`
  - **Implementation**:
    - `IMedicBehavior::FindHealingTarget()`: Priority (critical HP > Heavy/Soldier > lowest HP)
    - `ShouldFollowTarget()`: Safety check (under fire, enemies nearby)
  - **Verification**: `class_behavior_test.cpp` Medic heal priority tests pass
  - **Dependencies**: T009

- [ ] **T037** Implement ÜberCharge deployment logic
  - **Files**:
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/behavior/medic/tf_bot_medic_uber.h`
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/behavior/medic/tf_bot_medic_uber.cpp`
  - **Implementation**:
    - `ShouldDeployÜberCharge()`: 5-priority system (emergency save, offensive push, counter-Über, point defense, timeout)
    - `GetÜberTarget()`: Prioritize Heavy > Soldier > Demoman
    - `DetectEnemyÜber()`: Scan enemies for invulnerability effect
  - **Verification**: `class_behavior_test.cpp` Über deployment tests pass
  - **Dependencies**: T036

- [ ] **T038** Integrate Medic behavior into state machine
  - **File**: `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/behavior/tf_bot_behavior.cpp` (extend)
  - **Implementation**:
    - Add `STATE_SUPPORTING_TEAM` for Medic healing
    - Medic bots select `HealTeammatesAction` when injured allies detected
  - **Verification**: Integration test T018 Medic-Heavy pairing passes
  - **Dependencies**: T037

#### Engineer Behavior (T039-T042)

- [ ] **T039** Implement Engineer building placement scoring
  - **Files**:
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/behavior/engineer/tf_bot_engineer_build.h`
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/behavior/engineer/tf_bot_engineer_build.cpp`
  - **Implementation**:
    - `IEngineerBehavior::FindBestSentryLocation()`: Scoring algorithm (distance, cover, sightlines, exposure)
    - `FindBestDispenserLocation()`: Near sentry (256-512u), team traffic, safe position
    - `FindBestTeleporterExitLocation()`: Near front line, hidden, close to dispenser
  - **Verification**: `class_behavior_test.cpp` sentry scoring tests pass
  - **Dependencies**: T025 (cover detection)

- [ ] **T040** Implement Engineer building maintenance
  - **Files**:
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/behavior/engineer/tf_bot_engineer_maintain.h`
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/behavior/engineer/tf_bot_engineer_maintain.cpp`
  - **Implementation**:
    - `GetBuildingNeedingRepair()`: Repair priority (sentry >50% HP, teleporter, dispenser, sentry <50%)
    - `GetBuildingToUpgrade()`: Upgrade priority (sentry L2, teleporter exit, dispenser, sentry L3)
    - `ShouldRelocateBuildings()`: Relocation triggers (overrun, destroyed >2x in 60s)
  - **Verification**: `class_behavior_test.cpp` upgrade priority tests pass
  - **Dependencies**: T039

- [ ] **T041** Implement Engineer state machine integration
  - **File**: `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/behavior/tf_bot_behavior.cpp` (extend)
  - **Implementation**:
    - Add `STATE_BUILDING` for Engineer construction
    - Engineer bots select `BuildStructuresAction` when no sentry active
  - **Verification**: Integration test `TestEngineerBuildsSentry()` passes
  - **Dependencies**: T040

- [ ] **T042** Implement Engineer metal management
  - **File**: `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/behavior/engineer/tf_bot_engineer_maintain.cpp` (extend)
  - **Implementation**:
    - Reserve 130 metal for emergency rebuilds
    - Prioritize ammo pickups over scrap metal (faster)
    - Don't over-upgrade (L2 sufficient for mobile defense)
  - **Verification**: Engineer bots maintain metal reserve
  - **Dependencies**: T041

#### Spy Behavior (T043-T045)

- [ ] **T043** Implement Spy disguise selection
  - **Files**:
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/behavior/spy/tf_bot_spy_infiltrate.h`
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/behavior/spy/tf_bot_spy_infiltrate.cpp`
  - **Implementation**:
    - `ISpyBehavior::SelectDisguise()`: Contextual class selection (match enemy composition)
    - Prefer common classes (Soldier, Scout, Medic)
    - Avoid Spy disguise (suspicious)
  - **Verification**: `class_behavior_test.cpp` disguise selection tests pass
  - **Dependencies**: T009

- [ ] **T044** Implement Spy cloaking logic
  - **File**: `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/behavior/spy/tf_bot_spy_infiltrate.cpp` (extend)
  - **Implementation**:
    - `ShouldCloak()`: Passing sentry, crossing open area, escaping backstab
    - `ShouldDecloak()`: Backstab opportunity, cloak meter <10%, safe position
  - **Verification**: Spy bots cloak to bypass sentries
  - **Dependencies**: T043

- [ ] **T045** Implement Spy backstab target selection
  - **Files**:
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/behavior/spy/tf_bot_spy_backstab.h`
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/behavior/spy/tf_bot_spy_backstab.cpp`
  - **Implementation**:
    - `FindBackstabTarget()`: Priority (Medic > Engineer > Sniper > Heavy)
    - Criteria: Enemy within 128u, back exposed (>150° from facing), no watchers
    - `FindSappingTarget()`: Sap buildings when Engineer dead/distracted
  - **Verification**: Integration test `TestSpyBackstab()` passes
  - **Dependencies**: T044

#### Other Classes (T046-T048) - Parallel Implementation

- [ ] **T046** [P] Implement Soldier behavior (rocket-jump to high ground)
  - **Files**:
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/behavior/soldier/tf_bot_soldier.h`
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/behavior/soldier/tf_bot_soldier.cpp`
  - **Implementation**:
    - Rocket-jump to high ground (Hard+ difficulty, `CanUseAdvancedMovement()`)
    - Splash damage positioning (target clusters, chokepoints)
  - **Verification**: Soldier bots rocket-jump on Hard+ difficulty
  - **Dependencies**: T030

- [ ] **T047** [P] Implement Demoman behavior (sticky-trap chokepoints)
  - **Files**:
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/behavior/demoman/tf_bot_demoman.h`
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/behavior/demoman/tf_bot_demoman.cpp`
  - **Implementation**:
    - Sticky-trap chokepoints and objectives
    - Sticky-jump for flanking (Hard+ difficulty)
  - **Verification**: Demoman bots place sticky traps
  - **Dependencies**: T030

- [ ] **T048** [P] Implement remaining classes (Scout, Heavy, Sniper, Pyro)
  - **Files**:
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/behavior/scout/tf_bot_scout.h/cpp`
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/behavior/heavy/tf_bot_heavy.h/cpp`
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/behavior/sniper/tf_bot_sniper.h/cpp`
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/behavior/pyro/tf_bot_pyro.h/cpp`
  - **Implementation**:
    - Scout: Double-jump, flank routes, hit-and-run
    - Heavy: Pre-spin minigun, anchor positions, protect Medic
    - Sniper: Vantage point positioning, target priority (Medic > Heavy > others)
    - Pyro: Ambush positions, airblast for Expert+ difficulty
  - **Verification**: All class-specific behaviors functional
  - **Dependencies**: T030

### Phase 5.5: Navigation Mesh Generation (T049-T051)

- [ ] **T049** Implement automatic nav mesh generation (Phase 1: Sampling)
  - **Files**:
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/map_entities/tf_bot_nav_generator.h`
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/map_entities/tf_bot_nav_generator.cpp`
  - **Implementation**:
    - Grid-walk algorithm: Spawn AI walkers at player spawns
    - Walker drops nav seeds every 128 units
    - Flood-fill walkable surfaces from seeds (collision detection)
    - Generate `CNavArea` polygons from contiguous regions
  - **Verification**: Generates basic nav mesh (2-3 minutes for medium map)
  - **Dependencies**: T015

- [ ] **T050** Implement nav mesh generation (Phase 2 & 3: Connections & Attributes)
  - **File**: `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/map_entities/tf_bot_nav_generator.cpp` (extend)
  - **Implementation**:
    - **Phase 2**: Connect adjacent areas, mark jumpable connections, detect ladders
    - **Phase 3**: Tag TF2 attributes (control points, sniper spots, spawn rooms)
  - **Verification**: Generated mesh passes `nav_analyze` validation
  - **Dependencies**: T049

- [ ] **T051** Implement nav mesh save/load
  - **File**: `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/map_entities/tf_bot_nav_generator.cpp` (extend)
  - **Implementation**:
    - Save to `maps/<mapname>.nav` (persist to disk)
    - Load on map start (check for existing .nav file)
    - Auto-generation fallback if `tf_bot_nav_auto_generate=1`
  - **Verification**: Integration test T021 nav generation passes
  - **Dependencies**: T050

**GATE 3 CHECKPOINT**:
- Run all contract tests (T006-T009) - Verify ALL PASSING
- Run all integration tests (T017-T021) - Verify ALL PASSING
- **USER APPROVAL REQUIRED** before proceeding to Phase 6

---

## Phase 6: Integration Hooks (Wire into TF2 Systems)

**Goal**: Connect bot AI to existing TF2 game systems (CTFBotManager, CTFGameRules, spawn, objectives)

- [ ] **T052** Integrate `CTFBot::Update()` with game loop
  - **File**: `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tf_bot.cpp` (extend)
  - **Implementation**:
    - `CTFBot::Update()`: Call vision, intention, locomotion components
    - Add VProf instrumentation (`VPROF_BUDGET("CTFBot::Update", "TF2Bots")`)
    - Throttle behavior evaluation (0.1s interval, not every tick)
  - **Verification**: Bots update every tick without errors
  - **Dependencies**: T034

- [ ] **T053** Hook into `CTFBotManager` spawn system
  - **Files**:
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tf_bot_manager.h` (extend existing)
    - `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tf_bot_manager.cpp` (extend existing)
  - **Implementation**:
    - Add ConVars: `tf_bot_difficulty`, `tf_bot_force_class`, `tf_bot_auto_balance`
    - `CreateBot()`: Assign difficulty based on ConVar or explicit parameter
    - `OnMapStart()`: Call `GetNavigationSystem()->OnMapStart()`
  - **Verification**: `tf_bot_add` command spawns bots with correct difficulty
  - **Dependencies**: T052

- [ ] **T054** Hook into TF2 game modes (CTFGameRules integration)
  - **File**: `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/tf_gamerules.cpp` (extend existing)
  - **Implementation**:
    - Bots query `CTFGameRules` for game mode (Control Points, Payload, CTF)
    - `GetNearestObjectiveArea()` uses game mode logic (uncaptured points, cart position, intel)
  - **Verification**: Bots path to correct objectives in different game modes
  - **Dependencies**: T026

- [ ] **T055** Hook into spawn system
  - **File**: `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tf_bot.cpp` (extend)
  - **Implementation**:
    - `CTFBot::Spawn()`: Initialize difficulty profile, tactical senses
    - Assign team and class (auto-balance if `tf_bot_auto_balance=1`)
    - Reset stuck detection, clear objective
  - **Verification**: Bots spawn with initialized components
  - **Dependencies**: T053

- [ ] **T056** Hook into objective system (capture points, payload, intel)
  - **File**: `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tf_bot.cpp` (extend)
  - **Implementation**:
    - Bots query objectives via `GetTacticalSenses()->GetPriorityObjective()`
    - Objectives update dynamically (payload moves, point captured)
  - **Verification**: Bots change objectives when game state changes
  - **Dependencies**: T054

- [ ] **T057** Implement stuck detection and recovery
  - **File**: `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tf_bot.cpp` (extend)
  - **Implementation**:
    - Track position delta every 1.0 second
    - If delta <10 units over 8 seconds, increment stuck counter
    - First stuck: Replan path with relaxed constraints
    - Second stuck: Force respawn via `ForceRespawn()`
  - **Verification**: Integration test T017 stuck detection passes
  - **Dependencies**: T024 (pathfinding)

- [ ] **T058** Implement amortization system (update 5 bots per tick)
  - **File**: `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tf_bot_manager.cpp` (extend)
  - **Implementation**:
    - Maintain bot update queue (round-robin)
    - Update 5 bots per tick (20 bots = 4 ticks = 60ms cycle)
    - Each bot gets 0.5ms × 4 ticks = 2.0ms per cycle
  - **Verification**: Performance improves, more complex behavior possible
  - **Dependencies**: T052

- [ ] **T059** Verify all integration tests pass
  - **Tests**: Run T017-T021
  - **Verification**: All integration tests PASSING
  - **Dependencies**: T052-T058

**GATE 4 CHECKPOINT**:
- Verify all integration hooks functional
- Verify all tests passing (contract + integration)
- **USER APPROVAL REQUIRED** before proceeding to Phase 7

---

## Phase 7: Build Integration (Cross-Platform Compilation)

**Goal**: Ensure clean builds on both Windows (MSVC 143) and Linux (Steam Runtime)

- [ ] **T060** Add all source files to VPC project
  - **File**: `/home/mario9501/tf2/source-sdk-2013/mp/src/game/server/server_tf.vpc` (extend)
  - **Changes**:
    - Add all new .cpp files from T010-T051
    - Add test framework files (T002)
    - Conditionally include tests (DEBUG builds only)
  - **Verification**: VPC regeneration succeeds
  - **Dependencies**: T051

- [ ] **T061** Build on Windows (MSVC 143)
  - **Commands**:
    - Run `createallprojects.bat`
    - Compile with Visual Studio 2022 (MSVC 143)
  - **Verification**: Clean build, no warnings, server_tf.dll produced
  - **Dependencies**: T060

- [ ] **T062** Build on Linux (Steam Runtime)
  - **Commands**:
    - Run `./createallprojects`
    - Compile with GCC in podman/Steam Runtime container
  - **Verification**: Clean build, no warnings, server_tf.so produced
  - **Dependencies**: T060

- [ ] **T063** Run full test suite on both platforms
  - **Tests**: Execute all contract + integration tests
  - **Verification**: ALL tests pass on both Windows and Linux
  - **Dependencies**: T061, T062

**GATE 5 CHECKPOINT**:
- Verify both platform binaries exist
- Verify both platforms pass all tests
- **USER APPROVAL REQUIRED** before proceeding to Phase 8

---

## Phase 8: Performance Validation & Polish

**Goal**: Execute quickstart.md scenarios, optimize performance, update documentation

- [ ] **T064** Execute quickstart.md Scenario 1 (Bot Spawning and Objective Pathfinding)
  - **Steps**: Follow `/home/mario9501/tf2/specs/001-we-need-to/quickstart.md` Scenario 1
  - **Verification**:
    - Bot spawns without error
    - Navigation mesh loads <2 seconds
    - Bot paths to objective within 30 seconds
    - Stuck detection triggers respawn after 8 seconds
  - **Dependencies**: T063

- [ ] **T065** Execute quickstart.md Scenario 2 (Combat Behavior and Class Tactics)
  - **Steps**: Follow quickstart.md Scenario 2
  - **Verification**:
    - Bots engage enemies within reaction time (0.3-0.5s for Normal)
    - Aim accuracy matches difficulty spec (Easy 30-50%, Expert 85-95%)
    - Bots retreat when HP < threshold
    - Medic heals and follows Heavy
  - **Dependencies**: T064

- [ ] **T066** Execute quickstart.md Scenario 3 (Difficulty Scaling Verification)
  - **Steps**: Follow quickstart.md Scenario 3
  - **Verification**:
    - Aim accuracy within ±5% of specification for all 5 difficulties
    - Reaction time within ±10% of specification
    - Advanced movement only enabled for Hard+ difficulties
  - **Record**: Fill in accuracy and reaction time tables in quickstart.md
  - **Dependencies**: T065

- [ ] **T067** Execute quickstart.md Scenario 4 (Performance Validation)
  - **Steps**: Follow quickstart.md Scenario 4
  - **Verification**:
    - 20 bots: <0.5ms per bot average (<10ms total)
    - No frame time spikes >20ms (4ms overage acceptable)
    - VProf breakdown matches budget allocation (Vision 30%, Locomotion 40%, Intention 20%)
  - **Record**: Fill in performance benchmark table in quickstart.md
  - **Dependencies**: T066

- [ ] **T068** Execute quickstart.md Scenario 5 (Navigation Mesh Generation)
  - **Steps**: Follow quickstart.md Scenario 5
  - **Verification**:
    - Auto-generation completes within 5 minutes (medium map)
    - Generated mesh passes `nav_analyze` validation (no isolated areas)
    - Bots spawn and path to objectives using generated mesh
    - Generated .nav file saved to maps/ directory
  - **Dependencies**: T067

- [ ] **T069** Performance optimization (if needed)
  - **Condition**: If T067 fails (performance target not met)
  - **Optimizations**:
    - Increase amortization (update 3 bots per tick instead of 5)
    - Reduce vision FOV or entity query range
    - Reduce path update frequency
    - Implement LOD system (distant bots use simplified behavior)
  - **Verification**: Re-run T067, verify performance targets met
  - **Dependencies**: T068

- [ ] **T070** Update CLAUDE.md with final tech stack
  - **File**: `/home/mario9501/tf2/CLAUDE.md`
  - **Changes**:
    - Add all new directories to Project Structure
    - Document ConVar commands (tf_bot_*, nav_*)
    - Add performance targets and validation steps
  - **Verification**: CLAUDE.md reflects final implementation
  - **Dependencies**: T069

---

## Dependencies

### Critical Path (Sequential Dependencies)

```
Setup Phase:
T001 → T002 → T005

Contract Tests (must fail first):
T005 → T006, T007, T008, T009 → GATE 1

Data Models:
T009 → T010 → T011 → T012, T013, T014 → T015 → T016

Integration Tests (must fail first):
T016 → T017, T018, T019, T020, T021 → GATE 2

Navigation System:
T015 → T022 → T023 → T024 → T025 → T026

Difficulty Scaling:
T010 → T027 → T028 → T029 → T030

Combat Behavior:
T029 → T031 → T032 → T033 → T034 → T035

Class Behaviors:
  Medic: T009 → T036 → T037 → T038
  Engineer: T025 → T039 → T040 → T041 → T042
  Spy: T009 → T043 → T044 → T045
  Others: T030 → T046, T047, T048 (parallel)

Nav Generation:
T015 → T049 → T050 → T051 → GATE 3

Integration:
T034 → T052 → T053 → T054 → T055 → T056 → T057 → T058 → T059 → GATE 4

Build:
T051 → T060 → T061, T062 (parallel) → T063 → GATE 5

Validation:
T063 → T064 → T065 → T066 → T067 → T068 → T069 → T070
```

### Parallel Opportunities

**Phase 1 (Setup)**:
- T003 [P] and T004 [P]: VPC scripts for Windows and Linux (independent files)

**Phase 2 (Contract Tests)**:
- T006 [P], T007 [P], T008 [P], T009 [P]: All contract tests (different files)

**Phase 3 (Data Models)**:
- T012 [P], T013 [P], T015 [P], T016 [P]: Independent entity implementations

**Phase 4 (Integration Tests)**:
- T017 [P], T018 [P], T019 [P], T020 [P], T021 [P]: All integration tests (different files)

**Phase 5 (Class Behaviors)**:
- T046 [P], T047 [P], T048 [P]: Soldier, Demoman, and other classes (independent files)

**Phase 7 (Build)**:
- T061 [P] and T062 [P]: Windows and Linux builds (different platforms)

---

## Parallel Execution Examples

### Example 1: Contract Tests (Phase 2)

```bash
# Launch T006-T009 in parallel (different files):
Task T006: "Write contract tests for bot_interface.h in /home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tests/contract_tests/bot_interface_test.cpp"
Task T007: "Write contract tests for navigation_interface.h in /home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tests/contract_tests/navigation_interface_test.cpp"
Task T008: "Write contract tests for difficulty_interface.h in /home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tests/contract_tests/difficulty_interface_test.cpp"
Task T009: "Write contract tests for class_behavior_interface.h in /home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tests/contract_tests/class_behavior_test.cpp"
```

### Example 2: Data Models (Phase 3)

```bash
# Launch T012, T013, T015, T016 in parallel (independent entities):
Task T012: "Implement BehavioralState enum in /home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/behavior/tf_bot_behavior.h/cpp"
Task T013: "Implement CTFBotTacticalSenses in /home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tf_bot_tactical_senses.h/cpp"
Task T015: "Extend CTFNavArea in /home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/nav_mesh/tf_nav_area.h/cpp"
Task T016: "Implement CTFObjective interface in /home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/tf_bot_objective.h/cpp"
```

### Example 3: Class Behaviors (Phase 5.4)

```bash
# Launch T046-T048 in parallel (different classes, different files):
Task T046: "Implement Soldier behavior in /home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/behavior/soldier/tf_bot_soldier.h/cpp"
Task T047: "Implement Demoman behavior in /home/mario9501/tf2/source-sdk-2013/mp/src/game/server/tf/bot/behavior/demoman/tf_bot_demoman.h/cpp"
Task T048: "Implement Scout/Heavy/Sniper/Pyro behaviors in multiple files"
```

---

## Estimated Effort Table

| Phase | Tasks | Estimated Hours | Parallelization | Actual Hours (Wall Clock) |
|-------|-------|----------------|-----------------|---------------------------|
| 1: Setup | T001-T005 | 6h | Low (2 parallel) | ~4h |
| 2: Contract Tests | T006-T009 | 16h | High (4 parallel) | ~4h |
| 3: Data Models | T010-T016 | 14h | Medium (3-4 parallel) | ~5h |
| 4: Integration Tests | T017-T021 | 15h | High (5 parallel) | ~3h |
| 5.1: Navigation | T022-T026 | 20h | Low (sequential) | ~20h |
| 5.2: Difficulty | T027-T030 | 10h | Low (sequential) | ~10h |
| 5.3: Combat | T031-T035 | 15h | Low (sequential) | ~15h |
| 5.4: Class Behaviors | T036-T048 | 40h | High (3-4 parallel per group) | ~15h |
| 5.5: Nav Generation | T049-T051 | 12h | Low (sequential) | ~12h |
| 6: Integration | T052-T059 | 16h | Low (sequential) | ~16h |
| 7: Build | T060-T063 | 8h | Medium (2 parallel) | ~5h |
| 8: Validation | T064-T070 | 14h | Low (sequential) | ~14h |
| **TOTAL** | **70 tasks** | **186h** | **High parallelization** | **~120h** |

**Notes**:
- Sequential hours: 186h (if one person works alone)
- Wall clock hours: ~120h (with parallelization)
- **35% time savings** from parallel execution
- Actual time may vary based on debugging, optimization needs

---

## Completion Criteria

**All Tasks Checked Off**:
- [ ] All 70 tasks completed (T001-T070)

**All Tests Passing**:
- [ ] All contract tests pass (T006-T009)
- [ ] All integration tests pass (T017-T021)
- [ ] All quickstart scenarios pass (T064-T068)

**Clean Builds**:
- [ ] Windows (MSVC 143) builds without errors
- [ ] Linux (Steam Runtime) builds without errors
- [ ] Both platforms pass all tests

**Performance Validation**:
- [ ] Per-bot update time: <0.5ms (T067)
- [ ] 20 bots total time: <10ms (T067)
- [ ] No frame spikes >20ms (T067)
- [ ] VProf breakdown matches budget allocation (T067)

**Accuracy Validation**:
- [ ] Easy: 30-50% hit rate (T066)
- [ ] Normal: 50-70% hit rate (T066)
- [ ] Hard: 70-85% hit rate (T066)
- [ ] Expert: 85-95% hit rate (T066)
- [ ] Impossible: 95-100% hit rate (T066)

**Reaction Time Validation**:
- [ ] Easy: 0.5-0.8s (T066)
- [ ] Normal: 0.3-0.5s (T066)
- [ ] Hard: 0.15-0.3s (T066)
- [ ] Expert: 0.10-0.15s (T066)
- [ ] Impossible: 0.05-0.10s (T066)

**Constitutional Compliance**:
- [ ] All 7 principles satisfied (verified in plan.md)
- [ ] No violations introduced during implementation
- [ ] TDD discipline followed (tests before implementation)
- [ ] Platform compatibility verified (both Windows and Linux)

**Documentation**:
- [ ] quickstart.md benchmarks recorded (T066-T068)
- [ ] CLAUDE.md updated with final tech stack (T070)
- [ ] All ConVar commands documented (T070)

---

## TDD Discipline Enforcement

**CRITICAL GATES**:

1. **GATE 1** (After T009): Contract tests compiled and FAILING
   - Verify all tests compile successfully
   - Verify all tests FAIL (no implementation exists)
   - **USER MUST APPROVE** before T010 begins
   - If tests pass prematurely: STOP, fix tests to fail

2. **GATE 2** (After T021): Integration tests compiled and FAILING
   - Verify all tests compile successfully
   - Verify all tests FAIL (no implementation exists)
   - **USER MUST APPROVE** before T022 begins
   - If tests pass prematurely: STOP, fix tests to fail

3. **GATE 3** (After T051): All tests PASSING
   - Verify all contract tests pass (T006-T009)
   - Verify all integration tests pass (T017-T021)
   - **USER MUST APPROVE** before T052 begins
   - If tests fail: STOP, fix implementations

4. **GATE 4** (After T063): Clean builds on both platforms
   - Verify Windows build passes all tests
   - Verify Linux build passes all tests
   - **USER MUST APPROVE** before T064 begins
   - If builds fail: STOP, fix platform issues

**TDD Order Enforcement**:
- Tests MUST be written first (Phase 2 before Phase 5)
- Tests MUST fail initially (verify no accidental passing)
- Implementation makes tests GREEN (one-by-one verification)
- Refactoring only after tests pass (maintain test coverage)

---

## Notes

**File Path Conventions**:
- All paths are absolute, rooted at `/home/mario9501/tf2/`
- Source SDK structure: `source-sdk-2013/mp/src/game/server/tf/`
- Test structure: `source-sdk-2013/mp/src/game/server/tf/bot/tests/`

**Avoid Common Pitfalls**:
- Don't modify same file in parallel tasks (conflicts)
- Don't skip GATE checkpoints (TDD discipline critical)
- Don't implement before tests exist (violates TDD)
- Don't commit broken builds (verify after each task)

**Commit Strategy**:
- Commit after each task completion
- Include task ID in commit message (e.g., "[T010] Implement CTFBotDifficulty")
- Run tests before committing (verify no regressions)

**VProf Profiling**:
- Use `VPROF_BUDGET(name, group)` macros throughout
- Profile early and often (T020, T052, T067)
- Target: <0.5ms per bot maintained throughout development

**Platform Testing**:
- Test Windows build after every 5 tasks (catch MSVC issues early)
- Test Linux build after every 10 tasks (catch GCC issues)
- Run full test suite on both platforms before major gates

---

**Completion Date**: [RECORD AFTER T070]
**Total Tasks**: 70
**Estimated Sequential Time**: 186 hours
**Estimated Parallel Time**: ~120 hours (35% savings)
**Ready for /implement command**: Yes
