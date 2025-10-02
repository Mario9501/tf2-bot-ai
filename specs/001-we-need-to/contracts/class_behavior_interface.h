/**
 * Class-Specific Behavior Contracts
 *
 * Feature: 001-we-need-to (TF2 Bot AI Overhaul)
 * Purpose: Defines interfaces for TF2 class-specific tactical behaviors
 *
 * Contract Rules:
 * - All behaviors MUST respect difficulty scaling (reaction time, accuracy)
 * - Medic ÜberCharge logic MUST follow priority system (research.md §1.5)
 * - Engineer building placement MUST use scoring algorithm (research.md §6)
 * - Spy disguise selection MUST be contextual (enemy class distribution)
 *
 * Testing Contract:
 * - Unit tests MUST verify behavior decision logic (placement scoring, Über triggers)
 * - Integration tests MUST verify in-game behavior (Medic follows Heavy, Engie builds)
 * - Performance tests MUST verify behavior evaluation <0.1ms per Update()
 */

#ifndef TF_CLASS_BEHAVIOR_INTERFACE_H
#define TF_CLASS_BEHAVIOR_INTERFACE_H

#include "game/server/tf/tf_shareddefs.h"

// Forward declarations
class CTFBot;
class CTFPlayer;
class CTFNavArea;
class CBaseEntity;
class Vector;

// ============================================================================
// MEDIC BEHAVIOR INTERFACE
// ============================================================================

/**
 * Interface: IMedicBehavior
 *
 * Purpose: Defines Medic-specific healing and ÜberCharge management
 * Lifecycle: Instantiated per Medic bot, updated every tick
 *
 * Requirements:
 * - FR-011: Heal injured teammates and build ÜberCharge
 * - FR-012: Deploy ÜberCharge strategically (priority system)
 * - FR-018: Coordinate with Heavy (opportunistic pairing)
 */
class IMedicBehavior {
public:
    virtual ~IMedicBehavior() {}

    // === Healing Target Selection ===

    /**
     * FindHealingTarget
     *
     * Preconditions:
     * - bot MUST be Medic class
     * - Medigun MUST be active weapon
     *
     * Postconditions:
     * - Returns null if no valid targets within 600 units
     * - Returns highest-priority injured ally
     *
     * Returns:
     * @return Player to heal (prioritized by injury + class)
     *
     * Priority Algorithm:
     * 1. Critical HP (<50 HP): Highest priority (life-saving)
     * 2. Heavy/Soldier pushing forward: Über build targets
     * 3. Lowest HP percentage: General healing
     * 4. Ignore: Full HP players, Spies (breaks disguise)
     *
     * Performance:
     * - O(n) where n = nearby teammates (typically <10)
     *
     * Usage:
     *   CTFPlayer *target = medicBehavior->FindHealingTarget();
     *   if (target) {
     *       bot->SetHealTarget(target);
     *       bot->SetBehaviorState(STATE_SUPPORTING_TEAM);
     *   }
     */
    virtual CTFPlayer* FindHealingTarget() = 0;

    /**
     * ShouldFollowTarget
     *
     * Preconditions:
     * - target MUST be current heal target (not null)
     *
     * Postconditions:
     * - Returns true if Medic should path toward target
     * - Returns false if target should come to Medic (Medic in danger)
     *
     * Parameters:
     * @param target - Current heal target
     *
     * Returns:
     * @return True if safe to follow
     *
     * Logic:
     * - Follow if: Target >300 units away, no nearby enemies, HP >80
     * - Stay if: Under fire, HP <50, enemies within 300 units
     *
     * Usage:
     *   if (medicBehavior->ShouldFollowTarget(m_healTarget)) {
     *       bot->GetLocomotion()->PathToPlayer(m_healTarget);
     *   } else {
     *       bot->CallForHelp(); // "Help!" voice command
     *   }
     */
    virtual bool ShouldFollowTarget(CTFPlayer* target) = 0;

    // === ÜberCharge Management ===

    /**
     * GetÜberChargePercent
     *
     * Preconditions:
     * - bot MUST be Medic
     *
     * Postconditions:
     * - Returns charge percentage [0.0, 100.0]
     *
     * Returns:
     * @return ÜberCharge percentage
     *
     * Performance:
     * - O(1) - reads weapon state
     */
    virtual float GetÜberChargePercent() const = 0;

    /**
     * ShouldDeployÜberCharge
     *
     * Preconditions:
     * - GetÜberChargePercent() >= 70% (minimum for consideration)
     *
     * Postconditions:
     * - Returns true if any deployment condition met (see priority system)
     *
     * Returns:
     * @return True if Über should be activated now
     *
     * Priority System (from research.md §1.5):
     * 1. Emergency Save (100%): Pocket patient <50 HP AND under fire
     * 2. Offensive Push (>80%): Numbers advantage + near objective
     * 3. Defensive Counter (>70%): Enemy Über deployed within 700 units
     * 4. Critical Point Defense (>90%): Losing contested point <10s to cap
     * 5. Timeout Prevention (100% held >30s): Deploy on next push
     *
     * Never Deploy:
     * - No allies within 300 units (wasted Über)
     * - Pocket is Spy (disguise breaks)
     * - Setup time or humiliation phase
     *
     * Usage:
     *   if (medicBehavior->ShouldDeployÜberCharge()) {
     *       bot->PressAltFire(); // Activate ÜberCharge
     *   }
     */
    virtual bool ShouldDeployÜberCharge() = 0;

    /**
     * GetÜberTarget
     *
     * Preconditions:
     * - Called when deploying Über
     *
     * Postconditions:
     * - Returns best ally to Über (prioritizes Heavy/Soldier/Demoman)
     * - Returns current heal target if no better option
     *
     * Returns:
     * @return Player to receive ÜberCharge
     *
     * Priority:
     * 1. Heavy with >150 HP (tank + DPS)
     * 2. Soldier/Demoman with >100 HP (explosive damage)
     * 3. Current heal target (fallback)
     *
     * Performance:
     * - O(n) where n = nearby allies (typically <5)
     */
    virtual CTFPlayer* GetÜberTarget() = 0;

    /**
     * DetectEnemyÜber
     *
     * Preconditions:
     * - None
     *
     * Postconditions:
     * - Returns true if enemy Medic deployed Über within 700 units
     *
     * Returns:
     * @return True if counter-Über needed
     *
     * Detection:
     * - Check enemy players for invulnerability effect
     * - Range: 700 units (close enough to counter-push)
     *
     * Usage:
     *   if (medicBehavior->DetectEnemyÜber() && GetÜberChargePercent() >= 70) {
     *       ShouldDeployÜberCharge(); // Counter-Über trigger
     *   }
     */
    virtual bool DetectEnemyÜber() = 0;
};

// ============================================================================
// ENGINEER BEHAVIOR INTERFACE
// ============================================================================

/**
 * Interface: IEngineerBehavior
 *
 * Purpose: Defines Engineer-specific building placement and maintenance
 * Lifecycle: Instantiated per Engineer bot, updated every tick
 *
 * Requirements:
 * - FR-013: Intelligent building placement (sentry, dispenser, teleporter)
 * - FR-014: Upgrade priority based on threat and team needs
 * - FR-015: Respond to building damage (repair or relocate)
 */
class IEngineerBehavior {
public:
    virtual ~IEngineerBehavior() {}

    // === Building Placement ===

    /**
     * FindBestSentryLocation
     *
     * Preconditions:
     * - bot MUST be Engineer
     * - MUST have 130 metal (sentry build cost)
     *
     * Postconditions:
     * - Returns null if no valid locations (unlikely)
     * - Returns nav area with highest sentry score
     *
     * Returns:
     * @return Optimal sentry placement location
     *
     * Scoring Algorithm (from research.md §6.1):
     * score = 0.0
     * score += distance_to_objective / 100.0  (closer is better, max +10)
     * score += cover_from_angles              (corner coverage, 0-5)
     * score += has_height_advantage ? 5.0     (high ground bonus)
     * score += sightline_to_objective / 10.0  (vision range, max +10)
     * score -= exposure_to_sniper_spots * 2.0 (vulnerability, -0 to -10)
     * score -= is_narrow_choke ? 5.0          (easy to spam)
     * score -= distance_to_team / 50.0        (isolated sentries die, -0 to -5)
     *
     * Constraints:
     * - Minimum 512 units from other sentries (avoid overlap)
     * - Must have ammo source within 1000 units (dispenser or ammo pack)
     * - Avoid predictable spots (immediately outside spawn)
     * - Relocate if destroyed >2 times in 60s (spot is predictable)
     *
     * Performance:
     * - O(n) where n = nav areas near objective (typically 50-100)
     * - Cache results for 5.0 seconds (expensive calculation)
     *
     * Usage:
     *   CTFNavArea *location = engiBehavior->FindBestSentryLocation();
     *   if (location) {
     *       bot->PathToArea(location);
     *       bot->BuildSentry(location->GetCenter());
     *   }
     */
    virtual CTFNavArea* FindBestSentryLocation() = 0;

    /**
     * FindBestDispenserLocation
     *
     * Preconditions:
     * - bot MUST be Engineer
     * - MUST have 100 metal (dispenser build cost)
     *
     * Postconditions:
     * - Returns nav area near sentry or high-traffic area
     *
     * Returns:
     * @return Optimal dispenser placement location
     *
     * Priority (from research.md §6.2):
     * 1. Near Sentry (256-512 units): Sustain Engineer repairs
     * 2. Team Cluster: Heavy/Soldier frequent path (traffic heat map)
     * 3. Safe Location: Behind cover, not front-line exposed
     *
     * Scoring:
     * - Teammate traffic density (path heat map, requires nav mesh analysis)
     * - Distance to sentry (optimal: 384 units)
     * - Cover from enemy fire (raycast check)
     *
     * Usage:
     *   CTFNavArea *location = engiBehavior->FindBestDispenserLocation();
     *   if (location) {
     *       bot->BuildDispenser(location->GetCenter());
     *   }
     */
    virtual CTFNavArea* FindBestDispenserLocation() = 0;

    /**
     * FindBestTeleporterExitLocation
     *
     * Preconditions:
     * - bot MUST be Engineer
     * - MUST have 50 metal (teleporter build cost)
     *
     * Postconditions:
     * - Returns nav area near front line, hidden from sightlines
     *
     * Returns:
     * @return Optimal teleporter exit placement
     *
     * Criteria (from research.md §6.3):
     * 1. Near active front line (not objective - too exposed)
     * 2. Hidden from obvious sightlines (corner, behind prop)
     * 3. Close to dispenser for synergy (optional)
     *
     * Usage:
     *   CTFNavArea *exit = engiBehavior->FindBestTeleporterExitLocation();
     *   if (exit) {
     *       bot->BuildTeleporterExit(exit->GetCenter());
     *   }
     */
    virtual CTFNavArea* FindBestTeleporterExitLocation() = 0;

    // === Building Maintenance ===

    /**
     * GetBuildingNeedingRepair
     *
     * Preconditions:
     * - bot MUST be Engineer
     *
     * Postconditions:
     * - Returns null if all buildings healthy or none exist
     * - Returns building taking damage or below 100% HP
     *
     * Returns:
     * @return Building entity to repair (sentry, dispenser, or teleporter)
     *
     * Priority (from research.md §6.4):
     * 1. Sentry at >50% health (keep firing)
     * 2. Teleporter exit (preserve team mobility)
     * 3. Dispenser (sustain team)
     * 4. Sentry at <50% health (likely lost, consider rebuild)
     *
     * Usage:
     *   CBaseEntity *building = engiBehavior->GetBuildingNeedingRepair();
     *   if (building) {
     *       bot->PathToEntity(building);
     *       bot->RepairBuilding(building);
     *   }
     */
    virtual CBaseEntity* GetBuildingNeedingRepair() = 0;

    /**
     * GetBuildingToUpgrade
     *
     * Preconditions:
     * - bot MUST be Engineer
     * - MUST have >200 metal (upgrade requires metal)
     *
     * Postconditions:
     * - Returns null if all buildings max level or none exist
     * - Returns building with highest upgrade priority
     *
     * Returns:
     * @return Building entity to upgrade
     *
     * Upgrade Priority:
     * - Sentry to L2 (range + DPS increase)
     * - Teleporter exit (faster team reinforcement)
     * - Dispenser (healing rate increase)
     * - Sentry L3 (rockets + max DPS)
     *
     * Usage:
     *   CBaseEntity *building = engiBehavior->GetBuildingToUpgrade();
     *   if (building) {
     *       bot->UpgradeBuilding(building);
     *   }
     */
    virtual CBaseEntity* GetBuildingToUpgrade() = 0;

    /**
     * ShouldRelocateBuildings
     *
     * Preconditions:
     * - bot MUST be Engineer with active buildings
     *
     * Postconditions:
     * - Returns true if position overrun or buildings repeatedly destroyed
     *
     * Returns:
     * @return True if Engineer should pack up and move
     *
     * Relocation Triggers (from research.md §6.4):
     * - Position overrun (>3 enemies, no allies within 500 units)
     * - Building destroyed >2 times in 60 seconds (predictable spot)
     * - Team objective moved (payload advanced, point captured)
     *
     * Usage:
     *   if (engiBehavior->ShouldRelocateBuildings()) {
     *       bot->PackUpBuildings();
     *       CTFNavArea *newLocation = engiBehavior->FindBestSentryLocation();
     *       bot->PathToArea(newLocation);
     *   }
     */
    virtual bool ShouldRelocateBuildings() = 0;

    /**
     * HasActiveSentry
     *
     * Preconditions:
     * - None
     *
     * Postconditions:
     * - Returns true if Engineer has built sentry (any level)
     *
     * Returns:
     * @return True if sentry exists
     *
     * Performance:
     * - O(1) - checks entity handle
     */
    virtual bool HasActiveSentry() const = 0;
};

// ============================================================================
// SPY BEHAVIOR INTERFACE
// ============================================================================

/**
 * Interface: ISpyBehavior
 *
 * Purpose: Defines Spy-specific disguise, cloaking, and infiltration
 * Lifecycle: Instantiated per Spy bot, updated every tick
 *
 * Requirements:
 * - FR-016: Use disguises and cloaking to infiltrate enemy lines
 */
class ISpyBehavior {
public:
    virtual ~ISpyBehavior() {}

    // === Disguise Management ===

    /**
     * SelectDisguise
     *
     * Preconditions:
     * - bot MUST be Spy class
     * - Called when spawning or after backstab (disguise broken)
     *
     * Postconditions:
     * - Returns enemy class to disguise as (contextual selection)
     *
     * Returns:
     * @return TFClass enum (enemy team)
     *
     * Selection Logic:
     * - Analyze enemy team composition
     * - Prefer common classes (Soldier, Scout, Medic)
     * - Avoid Spy disguise (suspicious)
     * - Match team size (disguise as class with 2+ players)
     *
     * Usage:
     *   int disguiseClass = spyBehavior->SelectDisguise();
     *   bot->Disguise(TF_TEAM_ENEMY, disguiseClass);
     */
    virtual int SelectDisguise() = 0;

    /**
     * ShouldCloak
     *
     * Preconditions:
     * - bot MUST be Spy
     * - Cloak meter >10% (minimum for meaningful cloak)
     *
     * Postconditions:
     * - Returns true if Spy should activate cloak
     *
     * Returns:
     * @return True if cloaking beneficial
     *
     * Cloak Triggers:
     * - Passing enemy sentry (can't disguise past sentries)
     * - Crossing open area (sightline exposure)
     * - Escaping after backstab (break line-of-sight)
     *
     * Usage:
     *   if (spyBehavior->ShouldCloak()) {
     *       bot->ActivateCloak();
     *   }
     */
    virtual bool ShouldCloak() = 0;

    /**
     * ShouldDecloak
     *
     * Preconditions:
     * - bot MUST be Spy
     * - Currently cloaked
     *
     * Postconditions:
     * - Returns true if Spy should deactivate cloak
     *
     * Returns:
     * @return True if decloaking safe/necessary
     *
     * Decloak Triggers:
     * - Backstab opportunity (enemy within 128 units, back exposed)
     * - Cloak meter <10% (forced decloak incoming)
     * - Safe position reached (behind enemy lines, no enemies in sight)
     *
     * Usage:
     *   if (spyBehavior->ShouldDecloak()) {
     *       bot->DeactivateCloak();
     *   }
     */
    virtual bool ShouldDecloak() = 0;

    // === Backstab Target Selection ===

    /**
     * FindBackstabTarget
     *
     * Preconditions:
     * - bot MUST be Spy
     * - NOT cloaked (can't attack while cloaked)
     *
     * Postconditions:
     * - Returns null if no backstab opportunities
     * - Returns highest-priority target with back exposed
     *
     * Returns:
     * @return Enemy player to backstab
     *
     * Priority:
     * 1. Medics (especially with Über >80%)
     * 2. Engineers (near buildings)
     * 3. Snipers (stationary, easy backstab)
     * 4. Heavy (high-value target)
     *
     * Criteria:
     * - Enemy within 128 units (backstab range)
     * - Enemy back exposed (>150° from facing direction)
     * - No other enemies watching (avoid detection)
     *
     * Performance:
     * - O(n) where n = visible enemies (typically <5)
     *
     * Usage:
     *   CTFPlayer *target = spyBehavior->FindBackstabTarget();
     *   if (target) {
     *       bot->PathToPlayer(target);
     *       bot->Backstab(target);
     *   }
     */
    virtual CTFPlayer* FindBackstabTarget() = 0;

    /**
     * FindSappingTarget
     *
     * Preconditions:
     * - bot MUST be Spy
     * - Has sapper equipped
     *
     * Postconditions:
     * - Returns null if no buildings nearby or Engineer defending
     * - Returns building to sap
     *
     * Returns:
     * @return Engineer building entity (sentry, dispenser, teleporter)
     *
     * Priority:
     * 1. Sentry (biggest threat)
     * 2. Teleporter (deny team reinforcement)
     * 3. Dispenser (least critical)
     *
     * Conditions:
     * - Engineer dead or distracted (>500 units away)
     * - No enemies watching building
     *
     * Usage:
     *   CBaseEntity *building = spyBehavior->FindSappingTarget();
     *   if (building) {
     *       bot->SapBuilding(building);
     *   }
     */
    virtual CBaseEntity* FindSappingTarget() = 0;
};

/**
 * Factory Functions
 *
 * Purpose: Instantiate class-specific behavior handlers
 *
 * Usage:
 *   if (bot->GetClass() == TF_CLASS_MEDIC) {
 *       IMedicBehavior *medic = CreateMedicBehavior(bot);
 *       medic->FindHealingTarget();
 *   }
 */
extern IMedicBehavior* CreateMedicBehavior(CTFBot* bot);
extern IEngineerBehavior* CreateEngineerBehavior(CTFBot* bot);
extern ISpyBehavior* CreateSpyBehavior(CTFBot* bot);

/**
 * Testing Contract
 *
 * Unit Tests (contract_tests/class_behavior_test.cpp):
 * - TestMedicHealPriority(): Verify critical HP patient selected over others
 * - TestÜberDeploymentLogic(): Verify emergency save triggers at 100%
 * - TestSentryScoring(): Verify scoring algorithm values
 * - TestEngineerUpgradePriority(): Verify sentry L2 before teleporter
 * - TestSpyDisguiseSelection(): Verify common class selection
 *
 * Integration Tests (integration_tests/class_behavior_test.cpp):
 * - TestMedicFollowsHeavy(): Spawn Medic + Heavy, verify Medic paths toward Heavy
 * - TestEngineerBuildsSentry(): Spawn Engineer on control point map, verify sentry placed
 * - TestSpyBackstab(): Spawn Spy + enemy, verify backstab when opportunity arises
 *
 * Performance Tests (performance_tests/class_behavior_perf_test.cpp):
 * - TestSentryLocationCaching(): Verify FindBestSentryLocation() cached for 5s
 * - TestHealTargetSelection(): Verify FindHealingTarget() <0.05ms
 */

#endif // TF_CLASS_BEHAVIOR_INTERFACE_H
