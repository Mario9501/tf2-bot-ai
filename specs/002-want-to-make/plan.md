
# Implementation Plan: Human-Like Bot Behavior

**Branch**: `002-want-to-make` | **Date**: 2025-10-02 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `/home/mario9501/tf2/specs/002-want-to-make/spec.md`

## Execution Flow (/plan command scope)
```
1. Load feature spec from Input path
   → If not found: ERROR "No feature spec at {path}"
2. Fill Technical Context (scan for NEEDS CLARIFICATION)
   → Detect Project Type from file system structure or context (web=frontend+backend, mobile=app+api)
   → Set Structure Decision based on project type
3. Fill the Constitution Check section based on the content of the constitution document.
4. Evaluate Constitution Check section below
   → If violations exist: Document in Complexity Tracking
   → If no justification possible: ERROR "Simplify approach first"
   → Update Progress Tracking: Initial Constitution Check
5. Execute Phase 0 → research.md
   → If NEEDS CLARIFICATION remain: ERROR "Resolve unknowns"
6. Execute Phase 1 → contracts, data-model.md, quickstart.md, agent-specific template file (e.g., `CLAUDE.md` for Claude Code, `.github/copilot-instructions.md` for GitHub Copilot, `GEMINI.md` for Gemini CLI, `QWEN.md` for Qwen Code or `AGENTS.md` for opencode).
7. Re-evaluate Constitution Check section
   → If new violations: Refactor design, return to Phase 1
   → Update Progress Tracking: Post-Design Constitution Check
8. Plan Phase 2 → Describe task generation approach (DO NOT create tasks.md)
9. STOP - Ready for /tasks command
```

**IMPORTANT**: The /plan command STOPS at step 7. Phases 2-4 are executed by other commands:
- Phase 2: /tasks command creates tasks.md
- Phase 3-4: Implementation execution (manual or via tools)

## Summary
Enhance TF2 bot AI with human-like imperfections and personality-driven behaviors to create more immersive and realistic gameplay. System supports 8+ personality archetypes with persistent identities, difficulty-scaled realism (Easy=high variance, Hard=subtle quirks), and personality-based stress responses, idle behaviors, and social interactions. Builds on feature 001 bot AI foundation while maintaining 0.5ms/bot performance budget.

## Technical Context
**Language/Version**: C++ (MSVC 143 / GCC compatible with Source SDK 2013)
**Primary Dependencies**: Source SDK 2013, existing bot AI system (feature 001), Source Engine game loop
**Storage**: In-memory bot state, personality profiles loaded at session start, optional config files for personality definitions
**Testing**: Source SDK test framework, contract tests for personality system API, integration tests for human-like behaviors
**Target Platform**: Windows (MSVC, VS 2022) + Linux (GCC, Steam Runtime via podman)
**Project Type**: single (game engine modification within Source SDK structure)
**Performance Goals**: ≤0.5ms CPU per bot per tick, 66 tick server rate, support 20+ concurrent bots
**Constraints**: Must integrate with existing bot AI (feature 001), no new allocations in game loop hot paths, Steam Runtime compliance mandatory
**Scale/Scope**: 8+ personality archetypes, 5 difficulty levels, 31 functional requirements across aim, movement, decision-making, social, and personality systems

## Constitution Check
*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

**I. Specification-First Development**
- [⚠] Feature has complete spec.md with no `[NEEDS CLARIFICATION]` remaining - **6 low-impact tuning parameters deferred to implementation**
- [X] Spec focuses on WHAT/WHY, not HOW

**II. Test-Driven Development**
- [X] Plan includes contract tests for all interfaces (quickstart.md defines contract validation)
- [X] Plan includes integration tests for all user stories (quickstart.md Scenarios 1-5 map to acceptance scenarios)
- [PHASE 2] Tests planned BEFORE implementation tasks (Phase 2)

**III. Platform Compatibility**
- [X] Windows (MSVC) + Linux (GCC/Steam Runtime) build paths identified
- [X] Platform-specific code isolated with abstraction planned (personality system, aim model modules)
- [X] Steam Runtime compliance validated (builds on existing SDK compliance from feature 001)

**IV. SDK Integration Standards**
- [X] Uses existing SDK structure (`source-sdk-2013/src/game/server/tf/bot/`)
- [X] Leverages SDK build tools (VPC will be updated for new personality modules)
- [X] No SDK contract violations (extends existing bot classes, no engine modifications)

**V. Modular Design**
- [X] Clear module boundaries defined in data-model.md (personality/, realism/, social/, stress/ subdirectories)
- [X] Interfaces documented in contracts/ (personality_manager.h, aim_imperfection.h, stress_model.h)
- [X] Dependencies explicit: personality system → aim model → bot behavior state → existing bot AI

**VI. Performance & Resource Discipline**
- [X] Performance targets documented in spec (0.5ms/bot/tick, 20+ bots @ 66 tick)
- [X] Hot path allocations avoided in design (pre-allocated personality profiles, reuse behavior state)
- [X] Quickstart includes performance validation (VProf profiling, 24-bot stress test, memory leak test)

**VII. Observability & Debugging**
- [X] Logging strategy defined (personality assignments, stress state changes, realism parameter adjustments)
- [X] ConVars planned for runtime config (tf_bot_personality_<archetype>, tf_bot_realism_intensity)
- [X] Debug tooling approach documented (ConVar toggles, personality visualization, stress behavior logging)

## Project Structure

### Documentation (this feature)
```
specs/[###-feature]/
├── plan.md              # This file (/plan command output)
├── research.md          # Phase 0 output (/plan command)
├── data-model.md        # Phase 1 output (/plan command)
├── quickstart.md        # Phase 1 output (/plan command)
├── contracts/           # Phase 1 output (/plan command)
└── tasks.md             # Phase 2 output (/tasks command - NOT created by /plan)
```

### Source Code (repository root)
```
source-sdk-2013/src/game/server/tf/bot/
├── behavior/
│   ├── personality/
│   │   ├── tf_bot_personality.h                    # Personality profile data structure
│   │   ├── tf_bot_personality.cpp
│   │   ├── tf_bot_personality_manager.h            # Session-wide personality assignment
│   │   ├── tf_bot_personality_manager.cpp
│   │   └── personality_archetypes.cpp              # 8+ archetype definitions
│   ├── realism/
│   │   ├── tf_bot_aim_imperfection.h              # Aim drift, overcorrection models
│   │   ├── tf_bot_aim_imperfection.cpp
│   │   ├── tf_bot_movement_imperfection.h         # Navigation errors, hesitation
│   │   ├── tf_bot_movement_imperfection.cpp
│   │   ├── tf_bot_decision_imperfection.h         # Tactical mistakes, suboptimal choices
│   │   ├── tf_bot_decision_imperfection.cpp
│   │   └── tf_bot_realism_config.h                # ConVar-driven realism settings
│   ├── social/
│   │   ├── tf_bot_idle_behavior.h                 # Weapon inspection, random actions
│   │   ├── tf_bot_idle_behavior.cpp
│   │   ├── tf_bot_social_behavior.h               # Voice lines, taunts, teammate awareness
│   │   └── tf_bot_social_behavior.cpp
│   └── stress/
│       ├── tf_bot_stress_model.h                  # Stress state tracking
│       ├── tf_bot_stress_model.cpp
│       └── tf_bot_stress_behaviors.cpp            # Personality-specific stress responses
└── tf_bot.h / tf_bot.cpp (modifications)          # Integration points with existing bot AI

source-sdk-2013/src/game/server/tf/bot_controller/
└── tf_bot_controller.cpp (modifications)          # Game loop tick integration

source-sdk-2013/src/game/shared/tf/
└── tf_gamerules.cpp (modifications)               # Bot personality initialization at match start

source-sdk-2013/game/tf/scripts/
└── bot_personalities.txt                           # VDF config for personality archetypes (optional)
```

**Structure Decision**: Single project structure within Source SDK. New human-like behavior modules are organized under `server/tf/bot/behavior/` with subdirectories for personality, realism, social, and stress systems. This maintains SDK conventions while creating clear module boundaries. Integration points modify existing bot classes (`tf_bot.h/cpp`) and game initialization (`tf_gamerules.cpp`) minimally to inject personality-driven behaviors.

## Phase 0: Outline & Research
1. **Extract unknowns from Technical Context** above:
   - For each NEEDS CLARIFICATION → research task
   - For each dependency → best practices task
   - For each integration → patterns task

2. **Generate and dispatch research agents**:
   ```
   For each unknown in Technical Context:
     Task: "Research {unknown} for {feature context}"
   For each technology choice:
     Task: "Find best practices for {tech} in {domain}"
   ```

3. **Consolidate findings** in `research.md` using format:
   - Decision: [what was chosen]
   - Rationale: [why chosen]
   - Alternatives considered: [what else evaluated]

**Output**: research.md with all NEEDS CLARIFICATION resolved

## Phase 1: Design & Contracts
*Prerequisites: research.md complete*

1. **Extract entities from feature spec** → `data-model.md`:
   - Entity name, fields, relationships
   - Validation rules from requirements
   - State transitions if applicable

2. **Generate API contracts** from functional requirements:
   - For each user action → endpoint
   - Use standard REST/GraphQL patterns
   - Output OpenAPI/GraphQL schema to `/contracts/`

3. **Generate contract tests** from contracts:
   - One test file per endpoint
   - Assert request/response schemas
   - Tests must fail (no implementation yet)

4. **Extract test scenarios** from user stories:
   - Each story → integration test scenario
   - Quickstart test = story validation steps

5. **Update agent file incrementally** (O(1) operation):
   - Run `.specify/scripts/bash/update-agent-context.sh claude`
     **IMPORTANT**: Execute it exactly as specified above. Do not add or remove any arguments.
   - If exists: Add only NEW tech from current plan
   - Preserve manual additions between markers
   - Update recent changes (keep last 3)
   - Keep under 150 lines for token efficiency
   - Output to repository root

**Output**: data-model.md, /contracts/*, failing tests, quickstart.md, agent-specific file

## Phase 2: Task Planning Approach
*This section describes what the /tasks command will do - DO NOT execute during /plan*

**Task Generation Strategy**:
1. **Contract Test Tasks** (from contracts/ directory):
   - Task: Write contract tests for `CTFBotPersonalityManager` interface [P]
   - Task: Write contract tests for `CTFBotAimImperfection` interface [P]
   - Task: Write contract tests for `CTFBotStressModel` interface [P]
   - Task: Verify all contract tests fail (no implementation yet)

2. **Data Model Implementation Tasks** (from data-model.md):
   - Task: Implement `PersonalityArchetype` struct with 8+ archetypes [P]
   - Task: Implement `BotPersonalityState` and assignment logic [P]
   - Task: Implement `AimImperfectionState` with Perlin noise generator [P]
   - Task: Implement `MovementImperfectionState` with nav error injection [P]
   - Task: Implement `SocialBehaviorState` with timer-based behaviors [P]
   - Task: Implement `StressLevel` state machine with hysteresis [P]
   - Task: Implement `LearningCurveState` singleton with skill ramp [P]
   - Task: Implement `RealismConfig` ConVar system [P]

3. **Integration Test Tasks** (from quickstart.md scenarios):
   - Task: Write integration test for Scenario 1 (aim drift verification)
   - Task: Write integration test for Scenario 2 (navigation errors)
   - Task: Write integration test for Scenario 3 (personality-specific stress)
   - Task: Write integration test for Scenario 4 (taunting probability)
   - Task: Write integration test for Scenario 5 (idle animation frequency)
   - Task: Verify all integration tests fail

4. **Implementation Tasks** (TDD: make tests pass):
   - Task: Implement `CTFBotPersonalityManager::AssignPersonalitiesAtSessionStart()`
   - Task: Implement `CTFBotPersonalityManager::GetPersonality()` O(1) lookup
   - Task: Implement `CTFBotAimImperfection::ApplyImperfections()` with Perlin noise
   - Task: Implement `CTFBotAimImperfection::OnNewTargetAcquired()` reaction delay
   - Task: Implement `CTFBotStressModel::UpdateStress()` with HP/outnumber detection
   - Task: Implement `CTFBotStressModel::ApplyStressResponse()` personality-specific behaviors
   - Task: Implement `CTFBotMovementImperfection` nav error injection at decision points
   - Task: Implement `CTFBotIdleBehavior` timer-based idle animations
   - Task: Implement `CTFBotSocialBehavior` voice lines and taunts
   - Task: Integrate realism controller into `CTFBot::Update()` game loop
   - Task: Add ConVar definitions and callbacks
   - Task: Update VPC build script for new source files

5. **Integration Tasks**:
   - Task: Hook personality assignment into `CTFGameRules::State_Enter_RoundRunning()`
   - Task: Decorate `CTFBot::GetAttackVector()` with aim imperfections
   - Task: Inject movement errors into `CTFBot::SelectNextNavNode()`
   - Task: Verify all integration tests pass
   - Task: Verify all contract tests pass

6. **Performance Validation**:
   - Task: Profile with VProf, verify <0.5ms per bot
   - Task: Run 24-bot stress test, verify 60 FPS sustained
   - Task: Run memory leak test (30-minute session)
   - Task: Execute full quickstart.md validation suite

**Ordering Strategy**:
- **Phase 1**: Contract tests (tasks 1-4) - fail first (TDD red)
- **Phase 2**: Data models (tasks 5-12) - parallel implementation [P]
- **Phase 3**: Integration tests (tasks 13-18) - fail first (TDD red)
- **Phase 4**: Core implementations (tasks 19-30) - sequential, make tests green
- **Phase 5**: Integration hooks (tasks 31-35) - sequential, depends on Phase 4
- **Phase 6**: Performance validation (tasks 36-39) - final gate

**Dependency Order**:
```
Contract Tests (1-4)
    ↓
Data Models (5-12) [all parallel]
    ↓
Integration Tests (13-18)
    ↓
Core Impls (19-30) → Personality Manager (19-20) → Aim Impl (21-22) → Stress Impl (23-24) → Movement/Social (25-28) → ConVars (29-30)
    ↓
Integration Hooks (31-35) → Game Init (31) → Aim Decorator (32) → Nav Injection (33) → Test Validation (34-35)
    ↓
Performance (36-39) [final validation]
```

**Estimated Output**: ~39 numbered, ordered tasks in tasks.md

**IMPORTANT**: This phase is executed by the /tasks command, NOT by /plan

## Phase 3+: Future Implementation
*These phases are beyond the scope of the /plan command*

**Phase 3**: Task execution (/tasks command creates tasks.md)  
**Phase 4**: Implementation (execute tasks.md following constitutional principles)  
**Phase 5**: Validation (run tests, execute quickstart.md, performance validation)

## Complexity Tracking
*Fill ONLY if Constitution Check has violations that must be justified*

**No constitutional violations detected.**

This feature follows all constitutional principles:
- ✅ Specification-first (spec.md completed with clarifications)
- ✅ TDD approach (contract & integration tests defined before implementation)
- ✅ Platform compatibility (Windows MSVC + Linux GCC paths identified)
- ✅ SDK integration (uses existing structure, no contract violations)
- ✅ Modular design (clear module boundaries, documented interfaces)
- ✅ Performance discipline (0.5ms budget, no hot-path allocations)
- ✅ Observability (ConVars, logging, debugging tools planned)

**Deferred Tuning Parameters** (6 items from spec):
These are implementation-time tuning values resolved in research.md, not architectural decisions requiring constitutional exception:
1. Reaction time ranges (specified: 15-30 frames Easy → 1-3 Impossible)
2. Miss rates (specified: 40% Easy → 3% Impossible)
3. Advanced movement failure rates (specified: 50% Easy → 2% Impossible)
4. Learning curve parameters (specified: 5-min ramp, 70%→100%)
5. Performance variance (specified: ±10% due to personality variance)
6. Behavior conflict resolution (specified: suppress taunts during critical objectives)


## Progress Tracking
*This checklist is updated during execution flow*

**Phase Status**:
- [X] Phase 0: Research complete (/plan command) - research.md generated
- [X] Phase 1: Design complete (/plan command) - data-model.md, contracts/, quickstart.md, CLAUDE.md generated
- [X] Phase 2: Task planning complete (/plan command - describe approach only)
- [ ] Phase 3: Tasks generated (/tasks command)
- [ ] Phase 4: Implementation complete
- [ ] Phase 5: Validation passed

**Gate Status**:
- [X] Initial Constitution Check: PASS (⚠ with 6 deferred tuning parameters)
- [X] Post-Design Constitution Check: PASS (all design artifacts complete)
- [⚠] All NEEDS CLARIFICATION resolved (6 low-impact tuning parameters resolved in research.md)
- [X] Complexity deviations documented (no constitutional violations - straightforward modular design)

---
*Based on Constitution v1.0.0 - See `.specify/memory/constitution.md`*
