<!--
Sync Impact Report:
Version: 0.0.0 → 1.0.0 (Initial constitution - MAJOR bump for first release)
Modified principles: N/A (initial creation)
Added sections:
  - Core Principles (I. Specification-First, II. TDD, III. Platform Compatibility,
    IV. SDK Integration, V. Modular Design, VI. Performance, VII. Observability)
  - Development Workflow (planning sequence, branching, documentation)
  - Quality Assurance (testing levels, build requirements, review gates)
  - Governance (amendment procedure, versioning, compliance)
Templates requiring updates:
  ✅ .specify/templates/plan-template.md (Constitution Check section updated with all 7 principles)
  ✅ .specify/templates/spec-template.md (No changes needed - generic requirements model)
  ✅ .specify/templates/tasks-template.md (No changes needed - task categories already align)
  ✅ .claude/commands/*.md (Verified - agent name references are examples only)
Agent guidance files:
  ⚠ No agent-specific files exist yet (CLAUDE.md, GEMINI.md, etc.)
  → Will be created by /plan command when first feature is specified
Follow-up TODOs: None
-->

# TF2 Source SDK Constitution

## Core Principles

### I. Specification-First Development
Every feature MUST begin with a complete specification document before any implementation.

**Rules:**
- Write spec.md in `/specs/[###-feature-name]/` before coding
- Specs describe WHAT and WHY, never HOW
- All ambiguities MUST be marked with `[NEEDS CLARIFICATION: question]`
- Specs are written for stakeholders, not developers
- Use `/clarify` command to resolve underspecified areas before planning

**Rationale:** Prevents implementation churn from unclear requirements. Ensures all stakeholders understand scope before resources are committed.

### II. Test-Driven Development (NON-NEGOTIABLE)
All code MUST be driven by failing tests written before implementation.

**Rules:**
- Write tests → Get user approval → Verify tests fail → Implement
- Red-Green-Refactor cycle strictly enforced
- Contract tests for all API boundaries
- Integration tests for all user stories
- NO implementation without corresponding failing test
- Tests committed separately from implementation

**Rationale:** TDD ensures correctness, prevents regressions, and serves as living documentation. Game engine code has complex state; tests prevent subtle bugs.

### III. Platform Compatibility
Code MUST build and run identically on Windows (MSVC) and Linux (GCC/Steam Runtime).

**Rules:**
- Test on both platforms before merging
- Use platform abstraction for OS-specific code
- Build scripts MUST support both platforms (`createallprojects.bat`, `buildallprojects`)
- No platform-exclusive dependencies without justification
- Steam Runtime compliance mandatory for distribution

**Rationale:** Source SDK targets multi-platform distribution. Platform-specific bugs are costly to debug post-release.

### IV. SDK Integration Standards
All engine modifications MUST respect Valve's SDK contracts and build systems.

**Rules:**
- Preserve existing SDK project structure (`src/`, `game/`)
- Use SDK-provided build tools (VPC, Python scripts)
- Document deviations from default SDK patterns
- Test against vanilla SDK installation via Steam
- License compliance with SOURCE 1 SDK LICENSE

**Rationale:** Maintains upgrade path for SDK updates. Ensures compatibility with existing tools and mod community.

### V. Modular Design
Features MUST be designed as independent, testable modules with clear interfaces.

**Rules:**
- Each feature has defined contract (public API surface)
- Minimize coupling between game systems
- Document dependencies in data-model.md
- Interfaces defined before implementation
- Avoid global state; prefer dependency injection

**Rationale:** Game engine complexity requires isolation. Modular code enables parallel development and simplifies testing.

### VI. Performance & Resource Discipline
Code MUST meet performance targets appropriate for real-time game execution.

**Rules:**
- Profile before optimizing
- No allocations in hot paths (game loop, rendering)
- Memory pools for frequent allocations
- Document performance targets in spec (e.g., <16ms frame time)
- Validate performance in quickstart.md scenarios

**Rationale:** Source Engine is real-time; performance regressions directly impact player experience. Pre-defined targets prevent scope creep.

### VII. Observability & Debugging
All critical paths MUST be debuggable via logs, console commands, and developer tools.

**Rules:**
- Structured logging for state changes
- ConVars for runtime configuration
- Debug visualization for spatial/gameplay systems
- Error messages include actionable context
- Support Source's existing debugging tools (VProf, ConVar system)

**Rationale:** Game bugs are often state-dependent and hard to reproduce. Observability reduces time-to-fix.

## Development Workflow

**Planning Sequence:**
1. `/specify` - Create feature specification from requirements
2. `/clarify` - Resolve ambiguities via targeted questions
3. `/plan` - Generate implementation plan (research, contracts, data model)
4. `/tasks` - Create ordered, executable task list
5. `/implement` - Execute tasks following TDD discipline
6. `/analyze` - Validate cross-artifact consistency

**Branching:**
- Feature branches: `[###-feature-name]` format
- Branch naming matches spec directory
- One branch per specification

**Documentation:**
- Specs in `/specs/[###-feature-name]/spec.md`
- Plans in `/specs/[###-feature-name]/plan.md`
- Tasks in `/specs/[###-feature-name]/tasks.md`
- Research, contracts, data models co-located

## Quality Assurance

**Testing Levels:**
1. **Contract tests**: Verify public API contracts (MUST for all interfaces)
2. **Integration tests**: Validate user scenarios (MUST for all features)
3. **Unit tests**: Cover edge cases and validation logic (SHOULD)
4. **Performance tests**: Validate targets from spec (MUST if performance-critical)

**Build Requirements:**
- Clean builds on both platforms before merge
- All tests passing
- No warnings at default warning level
- Linter/formatter compliance if configured

**Review Gates:**
- Specification approved before planning
- Tests approved before implementation
- Constitution compliance verified
- Performance validation for critical paths

## Governance

**Amendment Procedure:**
1. Propose changes via documented rationale
2. Update `.specify/memory/constitution.md`
3. Run `/constitution` to propagate to templates
4. Update agent guidance files (`.claude/CLAUDE.md`, etc.)
5. Increment version per semantic versioning rules

**Versioning Policy:**
- **MAJOR**: Principle removal, backward-incompatible governance changes
- **MINOR**: New principle added, material guidance expansion
- **PATCH**: Clarifications, wording improvements, typo fixes

**Compliance:**
- All PRs/reviews MUST verify constitutional compliance
- Violations require explicit justification in Complexity Tracking
- `/analyze` command validates cross-artifact consistency
- Constitution supersedes all other practices

**Complexity Justification:**
When constitutional violations are unavoidable:
1. Document in plan.md Complexity Tracking table
2. Explain why needed
3. Justify why simpler alternative insufficient
4. Demonstrate mitigation strategy

**Version**: 1.0.0 | **Ratified**: 2025-10-02 | **Last Amended**: 2025-10-02
