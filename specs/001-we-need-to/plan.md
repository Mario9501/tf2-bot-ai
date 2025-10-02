
# Implementation Plan: TF2 Bot AI Overhaul

**Branch**: `001-we-need-to` | **Date**: 2025-10-02 | **Spec**: /home/mario9501/tf2/specs/001-we-need-to/spec.md
**Input**: Feature specification from `/home/mario9501/tf2/specs/001-we-need-to/spec.md`

## Execution Flow (/plan command scope)
```
1. Load feature spec from Input path
   → ✅ COMPLETE: Loaded spec.md with 33 functional requirements
2. Fill Technical Context (scan for NEEDS CLARIFICATION)
   → ✅ COMPLETE: C++ Source SDK 2013, NextBot framework identified
3. Fill the Constitution Check section based on the content of the constitution document.
   → ✅ COMPLETE: All 7 principles evaluated
4. Evaluate Constitution Check section below
   → ✅ COMPLETE: All principles satisfied, no violations
5. Execute Phase 0 → research.md
   → ✅ COMPLETE: 6 NEEDS CLARIFICATION resolved, technical research done
6. Execute Phase 1 → contracts, data-model.md, quickstart.md, CLAUDE.md
   → ✅ COMPLETE: All artifacts generated
7. Re-evaluate Constitution Check section
   → ✅ COMPLETE: No new violations introduced
8. Plan Phase 2 → Describe task generation approach
   → ✅ COMPLETE: Task strategy documented below
9. STOP - Ready for /tasks command
```

**IMPORTANT**: The /plan command STOPS at step 9. Phases 2-4 are executed by other commands:
- Phase 2: /tasks command creates tasks.md
- Phase 3-4: Implementation execution (manual or via tools)

## Summary

**Primary Requirement**: Overhaul TF2 bot AI to provide intelligent, difficulty-scaled opponents with class-appropriate tactics, team coordination, and performance-optimized behavior (<0.5ms per bot).

**Technical Approach**: Extend Source SDK 2013's existing NextBot framework (`CTFBot`) with:
- **Difficulty Scaling System**: 5-level skill progression (Easy to Impossible) affecting aim accuracy (30-100%), reaction time (0.05-0.8s), and tactical complexity
- **Behavioral State Machine**: High-level AI goals (attacking, defending, retreating, etc.) driving behavior tree selection
- **Tactical Awareness**: Cover detection, objective prioritization, threat analysis via new `CTFBotTacticalSenses` component
- **Class-Specific Behaviors**: Medic ÜberCharge management (5-priority deployment system), Engineer building placement (scoring algorithm), Spy infiltration, and 6 other classes
- **Navigation Mesh Integration**: Automatic nav mesh generation for custom maps, TF2-specific attributes (control points, sniper spots)
- **Performance Optimization**: Amortized updates (5 bots per tick), cached queries (objective/cover 1.0s refresh), VProf profiling integration

All 6 remaining spec clarifications resolved in research.md with reasonable defaults.

## Technical Context
**Language/Version**: C++ (MSVC 143 on Windows, GCC 4.8+ on Linux via Steam Runtime)
**Primary Dependencies**: Source SDK 2013, Valve's NextBot system, Navigation Mesh API, TF2 game entities
**Storage**: Navigation mesh files (.nav), ConVar persistent config
**Testing**: Custom test framework integrated with Source SDK, VProf performance profiling
**Target Platform**: Windows (MSVC 143) + Linux (GCC via Steam Runtime podman build)
**Project Type**: Game engine modification (single C++ project)
**Performance Goals**: <0.5ms per bot per tick, 20 concurrent bots at 66 tick rate (<10ms total bot AI budget)
**Constraints**: Real-time game loop (<16ms frame time at 66 tick), no allocations in hot paths, Source SDK API compatibility
**Scale/Scope**: 33 functional requirements, 5 difficulty levels, 9 TF2 classes, automatic nav mesh generation for all maps

## Constitution Check
*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

**I. Specification-First Development**
- [X] Feature has complete spec.md with no `[NEEDS CLARIFICATION]` remaining (6 items resolved in research.md)
- [X] Spec focuses on WHAT/WHY, not HOW (spec.md avoids implementation details)

**II. Test-Driven Development**
- [X] Plan includes contract tests for all interfaces (Phase 1) - See contracts/*.h testing sections
- [X] Plan includes integration tests for all user stories (Phase 1) - See quickstart.md scenarios 1-5
- [X] Tests planned BEFORE implementation tasks (Phase 2) - Task generation will follow TDD order

**III. Platform Compatibility**
- [X] Windows (MSVC) + Linux (GCC/Steam Runtime) build paths identified - research.md §8.2, VPC build system
- [X] Platform-specific code isolated with abstraction planned - Source SDK handles platform abstraction
- [X] Steam Runtime compliance validated - Use existing SDK podman build environment

**IV. SDK Integration Standards**
- [X] Uses existing SDK structure (`src/`, `game/`) - See Project Structure below
- [X] Leverages SDK build tools (VPC, Python scripts) - Use existing createallprojects.bat/sh
- [X] No SDK contract violations - Extends CTFBot, uses NextBot framework correctly

**V. Modular Design**
- [X] Clear module boundaries defined in data-model.md - CTFBot, CTFBotDifficulty, CTFBotTacticalSenses, etc.
- [X] Interfaces documented in contracts/ - bot_interface.h, navigation_interface.h, difficulty_interface.h, class_behavior_interface.h
- [X] Dependencies explicit, coupling minimized - Composition over inheritance, dependency injection where possible

**VI. Performance & Resource Discipline**
- [X] Performance targets documented in spec (if applicable) - FR-029: <0.5ms per bot, FR-030: 20 concurrent bots
- [X] Hot path allocations avoided in design - Memory pools planned, caching in TacticalSenses, amortized updates
- [X] Quickstart includes performance validation - Scenario 4 validates performance with VProf

**VII. Observability & Debugging**
- [X] Logging strategy defined - Console prints for state changes, warnings for nav mesh issues
- [X] ConVars planned for runtime config (if applicable) - 10+ ConVars defined (tf_bot_difficulty, tf_bot_debug_*, nav_generate, etc.)
- [X] Debug tooling approach documented - VProf profiling, debug visualization (aim cones, paths), nav_analyze validation

**Constitution Compliance**: ✅ ALL PRINCIPLES SATISFIED - No violations, no complexity justification needed

## Project Structure

### Documentation (this feature)
```
specs/001-we-need-to/
├── plan.md              # This file (/plan command output)
├── research.md          # Phase 0 output (/plan command) - ✅ COMPLETE
├── data-model.md        # Phase 1 output (/plan command) - ✅ COMPLETE
├── quickstart.md        # Phase 1 output (/plan command) - ✅ COMPLETE
├── contracts/           # Phase 1 output (/plan command) - ✅ COMPLETE
│   ├── bot_interface.h              # CTFBot public API
│   ├── navigation_interface.h       # Nav mesh queries, pathfinding
│   ├── difficulty_interface.h       # Difficulty scaling params
│   └── class_behavior_interface.h   # Medic/Engineer/Spy behaviors
└── tasks.md             # Phase 2 output (/tasks command - NOT created yet)
```

### Source Code (Source SDK 2013 structure)
```
source-sdk-2013/mp/src/game/server/tf/
├── bot/
│   ├── tf_bot.h/cpp                 # EXTEND: Add difficulty, tactical senses
│   ├── tf_bot_manager.h/cpp         # EXTEND: Add difficulty ConVars
│   ├── tf_bot_difficulty.h/cpp      # NEW: Difficulty profile implementation
│   ├── tf_bot_tactical_senses.h/cpp # NEW: Cover detection, objective queries
│   │
│   ├── behavior/
│   │   ├── tf_bot_behavior.h/cpp          # EXTEND: New behavior tree nodes
│   │   ├── medic/
│   │   │   ├── tf_bot_medic_heal.h/cpp   # NEW: Medic healing target selection
│   │   │   └── tf_bot_medic_uber.h/cpp   # NEW: ÜberCharge deployment logic
│   │   ├── engineer/
│   │   │   ├── tf_bot_engineer_build.h/cpp    # NEW: Building placement
│   │   │   └── tf_bot_engineer_maintain.h/cpp # NEW: Repair/upgrade logic
│   │   ├── spy/
│   │   │   ├── tf_bot_spy_infiltrate.h/cpp # NEW: Disguise/cloak logic
│   │   │   └── tf_bot_spy_backstab.h/cpp   # NEW: Backstab target selection
│   │   └── ... (soldier, demo, heavy, scout, sniper, pyro behaviors)
│   │
│   └── map_entities/
│       └── tf_bot_nav_generator.h/cpp  # NEW: Auto nav mesh generation
│
├── nav_mesh/
│   ├── tf_nav_area.h/cpp            # EXISTING: TF2-specific nav areas (use as-is)
│   └── tf_nav_mesh.h/cpp            # EXISTING: Nav mesh loading (use as-is)
│
└── tf_player.h/cpp                  # EXISTING: Player entity (CTFBot inherits)

source-sdk-2013/mp/src/game/server/NextBot/
├── INextBot.h                       # EXISTING: NextBot interface (use as-is)
├── Path.h/cpp                       # EXISTING: Pathfinding (use as-is)
└── NextBotGroundLocomotion.h/cpp   # EXTEND: Add rocket-jump, sticky-jump

source-sdk-2013/mp/game/tf/maps/
└── *.nav                            # Nav mesh files (generated or pre-baked)
```

**Testing Structure** (to be created):
```
source-sdk-2013/mp/src/game/server/tf/bot/tests/
├── contract_tests/
│   ├── bot_interface_test.cpp           # Unit test CTFBot API contract
│   ├── navigation_interface_test.cpp    # Unit test nav queries
│   ├── difficulty_interface_test.cpp    # Unit test aim spread, reaction time
│   └── class_behavior_test.cpp          # Unit test Medic/Engie/Spy logic
│
├── integration_tests/
│   ├── bot_pathfinding_test.cpp         # Integration: Bot reaches objective
│   ├── bot_combat_test.cpp              # Integration: Bot engages enemy
│   ├── difficulty_scaling_test.cpp      # Integration: Accuracy measurements
│   └── class_tactics_test.cpp           # Integration: Medic heals, Engie builds
│
└── performance_tests/
    ├── bot_performance_test.cpp         # VProf validation: <0.5ms per bot
    └── nav_generation_test.cpp          # Nav generation: <5 min for medium map
```

**Structure Decision**: Single-project game engine modification. Source SDK 2013 uses existing `src/game/server/tf/bot/` structure. All bot AI code lives under `tf/bot/` hierarchy, extending existing `CTFBot` class. Navigation mesh code in `tf/nav_mesh/` (already exists). Testing framework integrates with SDK's existing build system (VPC project files).

## Phase 0: Outline & Research
**Status**: ✅ COMPLETE

**Research Output**: `/home/mario9501/tf2/specs/001-we-need-to/research.md`

**Resolved NEEDS CLARIFICATION Items** (from spec.md):
1. **Bot Class Balancing** (FR-025): Hybrid auto-balance with admin override (ConVars: `tf_bot_force_class`, `tf_bot_auto_balance`)
2. **Stuck Detection & Recovery**: Multi-tier system (path replanning → stuck detection → respawn after 8s)
3. **Aim Accuracy Ranges** (FR-007): 5-level progression (Easy 30-50%, Normal 50-70%, Hard 70-85%, Expert 85-95%, Impossible 95-100%)
4. **Cover-Seeking Threshold** (FR-009): Health-based with class modifiers (Medic cautious at 120 HP if Über >80%, Scout aggressive at 30 HP)
5. **Medic ÜberCharge Deployment** (FR-012): 5-priority system (Emergency Save > Offensive Push > Counter-Über > Point Defense > Timeout Prevention)
6. **Heavy-Medic Pairing** (FR-018): Opportunistic healing with class priority (Heavy > Soldier > Demoman), not hard pairing

**Technical Research Completed**:
- Source SDK NextBot architecture analysis (INextBot, Path, locomotion components)
- TF2 class-specific behavior patterns (9 classes documented)
- Navigation mesh generation pipeline (3-phase: sampling, connections, attributes)
- Difficulty scaling algorithms (cone-of-fire aim spread, reaction time delays)
- Engineer building placement scoring (distance to objective, cover, sightlines, exposure)
- Performance profiling approach (VProf integration, budget breakdown: Vision 30%, Locomotion 40%, Intention 20%)

**Open Questions for Phase 2** (documented in research.md §10):
- SDK version confirmation (source-sdk-2013 branch vs. TF2 leak)
- Build system preference (VPC vs. CMake)
- Test runner integration (CTest/GTest vs. custom)
- Extend `CTFBot` vs. create `CTFBotRevamped` class (recommendation: extend existing)

## Phase 1: Design & Contracts
**Status**: ✅ COMPLETE

**Outputs**:
1. **data-model.md** - ✅ COMPLETE
   - 6 core entities defined: CTFBot, CTFBotDifficulty, BehavioralState, CTFBotTacticalSenses, CTFNavArea, CTFObjective
   - State machine with 10 states (IDLE, ATTACKING_OBJECTIVE, DEFENDING_OBJECTIVE, ENGAGING_ENEMY, RETREATING, etc.)
   - Relationship diagram (CTFBot 1:1 Difficulty, N:M with objectives, etc.)
   - Data flow (per-tick update sequence, behavioral state transitions)
   - Validation rules (invariants, state machine constraints)
   - Performance considerations (2.6KB per bot, amortization strategy)

2. **contracts/** - ✅ COMPLETE
   - `bot_interface.h`: CTFBot public API (15 methods: SetDifficulty, GetCurrentState, SetObjective, IsStuck, etc.)
   - `navigation_interface.h`: INavigationSystem (12 methods: GetNearestArea, ComputePath, FindCoverArea, GenerateNavMesh, etc.)
   - `difficulty_interface.h`: IDifficultyProfile (11 methods: GetAimSpreadDegrees, ApplyAimSpread, GetReactionTimeSeconds, CanUseAdvancedMovement, etc.)
   - `class_behavior_interface.h`: IMedicBehavior, IEngineerBehavior, ISpyBehavior (18 methods total for class-specific tactics)

3. **quickstart.md** - ✅ COMPLETE
   - Scenario 1: Bot Spawning and Objective Pathfinding (validates FR-001, FR-002, FR-031, FR-032)
   - Scenario 2: Combat Behavior and Class Tactics (validates FR-006, FR-007, FR-008, FR-009, FR-010)
   - Scenario 3: Difficulty Scaling Verification (validates FR-027, FR-028, FR-007, FR-004)
   - Scenario 4: Performance Validation (validates FR-029, FR-030 - VProf profiling, <0.5ms per bot)
   - Scenario 5: Navigation Mesh Generation (validates FR-032, FR-033 - auto-generation, nav_analyze)
   - 10+ ConVar commands documented (tf_bot_add, tf_bot_difficulty, tf_bot_debug_*, nav_generate, vprof_on)
   - Troubleshooting guide (stuck bots, performance issues, aim accuracy problems)

4. **CLAUDE.md Update** - ✅ COMPLETE

**Contract Test Requirements** (defined in each contract file):
- **bot_interface.h**: 4 unit tests (difficulty initialization, state transitions, stuck detection, performance)
- **navigation_interface.h**: 4 unit tests (nearest area, pathfinding, cover detection, performance) + 3 integration tests
- **difficulty_interface.h**: 4 unit tests (aim spread, class modifiers, reaction time, tactical flags) + 2 integration tests (accuracy, reaction delay)
- **class_behavior_interface.h**: 5 unit tests (Medic heal priority, Über logic, sentry scoring, Spy disguise) + 3 integration tests

**Integration Test Scenarios** (from quickstart.md):
- Bot reaches objective within 30 seconds
- Bot engages enemy within reaction time
- Medic heals and follows Heavy
- Engineer places sentry with >5.0 score
- Accuracy measurements match spec (50 shots per difficulty)

## Phase 2: Task Planning Approach
*This section describes what the /tasks command will do - DO NOT execute during /plan*

**Task Generation Strategy**:

**Source**: Load `.specify/templates/tasks-template.md` as base template

**Phase 2.1 - Contract Tests (TDD Phase 1)** [P = Parallel]:
- Task 001 [P]: Write contract tests for bot_interface.h (4 tests: difficulty init, state transitions, stuck detection, performance)
- Task 002 [P]: Write contract tests for navigation_interface.h (4 unit + 3 integration tests)
- Task 003 [P]: Write contract tests for difficulty_interface.h (4 unit + 2 integration tests)
- Task 004 [P]: Write contract tests for class_behavior_interface.h (5 unit + 3 integration tests)
- **Verification**: All contract tests FAIL (no implementation exists yet) - User approval checkpoint

**Phase 2.2 - Core Entity Implementation (TDD Phase 2)** [Sequential - dependencies]:
- Task 005: Implement CTFBotDifficulty class (difficulty_interface.h → tf_bot_difficulty.cpp)
- Task 006: Add difficulty profile to CTFBot (extend tf_bot.h/cpp with m_difficultyProfile member)
- Task 007: Implement BehavioralState enum and state machine (tf_bot_behavior.h/cpp)
- Task 008: Implement CTFBotTacticalSenses class (tf_bot_tactical_senses.h/cpp - cover detection, objective queries)
- **Verification**: Contract tests for difficulty and bot interface START PASSING

**Phase 2.3 - Navigation System** [Sequential]:
- Task 009: Extend INavigationSystem interface (navigation_interface.h → tf_nav_mesh.cpp)
- Task 010: Implement FindCoverArea() method (raycast-based cover detection)
- Task 011: Implement GetNearestObjectiveArea() method (control point/payload queries)
- Task 012: Implement automatic nav mesh generation (tf_bot_nav_generator.cpp - 3-phase pipeline)
- **Verification**: Navigation contract tests PASS

**Phase 2.4 - Difficulty Scaling** [Sequential]:
- Task 013: Implement aim spread algorithm (ApplyAimSpread with cone-of-fire)
- Task 014: Implement class aim modifiers (Sniper 0.5x, Heavy 1.05x, etc.)
- Task 015: Implement reaction time delays (threat database with activation timestamps)
- Task 016: Implement tactical complexity gates (CanUseAdvancedMovement, CanDeduceDisguises, etc.)
- **Verification**: Difficulty contract tests PASS, integration tests validate accuracy ranges

**Phase 2.5 - Class-Specific Behaviors (Per-Class TDD)** [Partially Parallel]:
- **Medic** [Sequential]:
  - Task 017: Implement IMedicBehavior::FindHealingTarget() (priority: critical HP > Heavy/Soldier > lowest HP)
  - Task 018: Implement IMedicBehavior::ShouldDeployÜberCharge() (5-priority system)
  - Task 019: Implement ÜberCharge deployment (emergency save, offensive push, counter-Über, point defense, timeout)
- **Engineer** [Sequential]:
  - Task 020: Implement IEngineerBehavior::FindBestSentryLocation() (scoring algorithm: distance, cover, sightlines, exposure)
  - Task 021: Implement IEngineerBehavior::FindBestDispenserLocation() (near sentry, team traffic, safe position)
  - Task 022: Implement IEngineerBehavior::GetBuildingNeedingRepair() (priority: sentry >50% HP, teleporter, dispenser, sentry <50%)
  - Task 023: Implement IEngineerBehavior::ShouldRelocateBuildings() (overrun detection, repeated destruction)
- **Spy** [Sequential]:
  - Task 024: Implement ISpyBehavior::SelectDisguise() (contextual class selection based on enemy composition)
  - Task 025: Implement ISpyBehavior::ShouldCloak/ShouldDecloak() (sentry bypass, sightline crossing, backstab opportunity)
  - Task 026: Implement ISpyBehavior::FindBackstabTarget() (priority: Medic > Engineer > Sniper > Heavy)
- **Other Classes** [Parallel per class]:
  - Task 027 [P]: Implement Soldier behavior (rocket-jump to high ground for Hard+ difficulty)
  - Task 028 [P]: Implement Demoman behavior (sticky-trap chokepoints, sticky-jump for Hard+)
  - Task 029 [P]: Implement Heavy behavior (pre-spin minigun, anchor positions)
  - Task 030 [P]: Implement Scout behavior (double-jump, flank routes, hit-and-run)
  - Task 031 [P]: Implement Sniper behavior (vantage point positioning, target priority)
  - Task 032 [P]: Implement Pyro behavior (ambush positions, airblast for Expert+)
- **Verification**: Class behavior contract tests PASS, integration tests validate class tactics

**Phase 2.6 - Integration & Polish** [Sequential]:
- Task 033: Implement ConVar commands (tf_bot_difficulty, tf_bot_debug_*, nav_generate, etc.)
- Task 034: Integrate VProf profiling (VPROF_BUDGET macros in Update() methods)
- Task 035: Implement debug visualization (aim cones, nav paths, threat lines)
- Task 036: Implement stuck detection and recovery (8-second position delta check → respawn)
- Task 037: Add amortization system (update 5 bots per tick instead of all 20)
- **Verification**: Performance tests PASS (<0.5ms per bot with VProf), quickstart scenarios PASS

**Phase 2.7 - Build Integration** [Sequential]:
- Task 038: Update VPC project files (add new .cpp files to tf_server.vpc)
- Task 039: Test Windows MSVC build (run createallprojects.bat, compile with Visual Studio)
- Task 040: Test Linux Steam Runtime build (run createallprojects, compile with podman/GCC)
- Task 041: Run full test suite on both platforms
- **Verification**: Both platforms build cleanly, all tests pass

**Phase 2.8 - Validation & Documentation** [Sequential]:
- Task 042: Execute quickstart.md Scenario 1 (bot spawning, objective pathfinding)
- Task 043: Execute quickstart.md Scenario 2 (combat behavior, class tactics)
- Task 044: Execute quickstart.md Scenario 3 (difficulty scaling verification)
- Task 045: Execute quickstart.md Scenario 4 (performance validation with VProf)
- Task 046: Execute quickstart.md Scenario 5 (nav mesh generation)
- Task 047: Record performance benchmarks (fill in quickstart.md [RECORD] fields)
- Task 048: Record accuracy benchmarks (fill in hit rate tables)
- Task 049: Update CLAUDE.md with new tech stack additions
- **Verification**: All quickstart scenarios PASS, benchmarks meet specification

**Ordering Strategy**:
- **TDD Discipline**: Contract tests (Phase 2.1) → Get user approval → Verify tests fail → Implementation (Phases 2.2-2.5)
- **Dependency Order**: Core entities (Difficulty, State Machine) before behaviors, Navigation before pathfinding-dependent behaviors
- **Parallel Opportunities**: Contract tests all parallel [P], per-class behaviors parallel within constraints (e.g., all 6 "other classes" in Task 027-032 can run parallel)
- **Build Checkpoints**: Test builds after Phase 2.5 (before integration phase), final build validation in Phase 2.7

**Estimated Output**: 49 numbered, ordered tasks in tasks.md

**Risk Mitigation**:
- **Performance Risk**: VProf profiling integrated early (Task 034), amortization system (Task 037) before final validation
- **Platform Compatibility Risk**: Test both platforms in Phase 2.7 (Tasks 039-040) before declaring complete
- **Complexity Risk**: Per-class behaviors broken into smallest units (Medic: 3 tasks, Engineer: 4 tasks, Spy: 3 tasks)

**IMPORTANT**: This phase is executed by the /tasks command, NOT by /plan

## Phase 3+: Future Implementation
*These phases are beyond the scope of the /plan command*

**Phase 3**: Task execution (/tasks command creates tasks.md)
**Phase 4**: Implementation (execute tasks.md following constitutional principles)
**Phase 5**: Validation (run tests, execute quickstart.md, performance validation)

**Phase 4 Execution Notes** (for implementer):
- Strict TDD: Write test → Get approval → See it fail → Implement → See it pass → Refactor
- VProf profiling: Instrument early, profile often (target: <0.5ms per bot maintained throughout)
- Platform testing: Test Windows build after every 5 tasks, Linux build after major phases
- ConVar debugging: Use `tf_bot_debug_*` ConVars to validate behavior visually during development
- Navigation testing: Use `nav_edit 1` to visualize nav mesh, `nav_analyze` to validate generation

**Phase 5 Validation Checklist**:
- [ ] All 49 tasks completed
- [ ] All contract tests passing (4 + 4 + 4 + 5 = 17 unit tests, 3 + 2 + 3 = 8 integration tests)
- [ ] All quickstart scenarios passing (5 scenarios)
- [ ] Performance benchmarks recorded and meeting targets (<0.5ms per bot, 20 concurrent bots)
- [ ] Accuracy benchmarks recorded and within spec (Easy 30-50%, ..., Impossible 95-100%)
- [ ] Both platforms building cleanly (Windows MSVC, Linux Steam Runtime)
- [ ] No constitutional violations introduced

## Complexity Tracking
*Fill ONLY if Constitution Check has violations that must be justified*

**Status**: No violations detected

This section intentionally left empty - all constitutional principles satisfied without deviation.

## Progress Tracking
*This checklist is updated during execution flow*

**Phase Status**:
- [X] Phase 0: Research complete (/plan command) - ✅ research.md generated
- [X] Phase 1: Design complete (/plan command) - ✅ data-model.md, contracts/, quickstart.md generated
- [X] Phase 2: Task planning complete (/plan command - describe approach only) - ✅ 49-task strategy documented
- [ ] Phase 3: Tasks generated (/tasks command) - ⏳ NEXT STEP
- [ ] Phase 4: Implementation complete
- [ ] Phase 5: Validation passed

**Gate Status**:
- [X] Initial Constitution Check: PASS (all 7 principles satisfied)
- [X] Post-Design Constitution Check: PASS (no new violations introduced)
- [X] All NEEDS CLARIFICATION resolved (6 items addressed in research.md)
- [X] Complexity deviations documented (none - no violations)

**Artifacts Generated**:
- [X] /home/mario9501/tf2/specs/001-we-need-to/research.md (17,500 words, 10 sections)
- [X] /home/mario9501/tf2/specs/001-we-need-to/data-model.md (7 entities, state machine, data flow)
- [X] /home/mario9501/tf2/specs/001-we-need-to/contracts/bot_interface.h (15 methods, testing contract)
- [X] /home/mario9501/tf2/specs/001-we-need-to/contracts/navigation_interface.h (12 methods, performance targets)
- [X] /home/mario9501/tf2/specs/001-we-need-to/contracts/difficulty_interface.h (11 methods, 5 difficulty levels)
- [X] /home/mario9501/tf2/specs/001-we-need-to/contracts/class_behavior_interface.h (3 interfaces, 18 methods)
- [X] /home/mario9501/tf2/specs/001-we-need-to/quickstart.md (5 test scenarios, ConVar reference, troubleshooting)
- [X] /home/mario9501/tf2/CLAUDE.md (updated with Source SDK 2013, NextBot, NavMesh tech)

**Next Steps**:
1. Execute `/tasks` command to generate tasks.md (49 tasks estimated)
2. Get user approval for task list
3. Begin Phase 4 implementation (TDD discipline, VProf profiling)

---
*Based on Constitution v1.0.0 - See `.specify/memory/constitution.md`*
*Plan generated: 2025-10-02*
*Ready for /tasks command*
