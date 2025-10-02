/**
 * CTFBot Public API Contract
 *
 * Feature: 001-we-need-to (TF2 Bot AI Overhaul)
 * Purpose: Defines public interface for AI-controlled TF2 bots with difficulty scaling
 *
 * Contract Rules:
 * - All methods MUST be const-correct (getter methods marked const)
 * - Difficulty profile MUST NOT be null after Spawn() completes
 * - Behavioral state MUST be valid enum value at all times
 * - Performance MUST stay within 0.5ms per Update() call
 *
 * Testing Contract:
 * - Unit tests MUST mock CTFPlayer base class
 * - Integration tests MUST verify state transitions
 * - Performance tests MUST profile Update() with VProf
 */

#ifndef TF_BOT_INTERFACE_H
#define TF_BOT_INTERFACE_H

#include "game/server/tf/tf_player.h"
#include "game/server/NextBot/NextBot.h"

// Forward declarations
class CTFBotDifficulty;
class CTFBotTacticalSenses;
class CTFNavArea;
enum BehavioralState;

/**
 * Interface: ICTFBot
 *
 * Purpose: Defines contract for AI-controlled player entity
 * Extends: CTFPlayer (Source SDK TF2 player class)
 *
 * Lifecycle:
 * 1. CTFBotManager::CreateBot() instantiates bot
 * 2. Spawn() initializes difficulty and tactical senses (MUST complete without error)
 * 3. Update() called every server tick (66 Hz)
 * 4. Event_Killed() triggers respawn sequence
 * 5. Destructor cleans up components
 */
class ICTFBot {
public:
    virtual ~ICTFBot() {}

    // === Initialization (MUST be called in Spawn()) ===

    /**
     * SetDifficulty
     *
     * Preconditions:
     * - difficulty MUST be valid enum value (0-4)
     * - MUST be called during Spawn() before first Update()
     *
     * Postconditions:
     * - GetDifficultyProfile() returns non-null
     * - Aim accuracy and reaction time configured per difficulty
     *
     * Parameters:
     * @param difficulty - Skill level (Easy, Normal, Hard, Expert, Impossible)
     */
    virtual void SetDifficulty(BotDifficulty difficulty) = 0;

    /**
     * GetDifficultyProfile
     *
     * Preconditions:
     * - Spawn() has completed (difficulty initialized)
     *
     * Postconditions:
     * - MUST return non-null pointer
     *
     * Returns:
     * @return Difficulty configuration (aim spread, reaction time, etc.)
     */
    virtual CTFBotDifficulty* GetDifficultyProfile() const = 0;

    // === Behavioral State Machine ===

    /**
     * GetCurrentState
     *
     * Preconditions:
     * - None (always valid after construction)
     *
     * Postconditions:
     * - MUST return valid BehavioralState enum value (0-9)
     *
     * Returns:
     * @return Current high-level AI goal (attacking, defending, retreating, etc.)
     *
     * Performance:
     * - O(1) - direct member access
     */
    virtual BehavioralState GetCurrentState() const = 0;

    /**
     * SetBehaviorState
     *
     * Preconditions:
     * - newState MUST be valid enum value
     * - If current state is STUCK_RECOVERY, newState MUST be IDLE (enforced)
     *
     * Postconditions:
     * - GetCurrentState() returns newState
     * - Behavior tree re-evaluates active action node
     *
     * Parameters:
     * @param newState - Desired behavioral state
     *
     * Side Effects:
     * - May cancel active behavior (e.g., path following)
     * - Logs state transition if tf_bot_debug_behavior is enabled
     */
    virtual void SetBehaviorState(BehavioralState newState) = 0;

    // === Objective & Navigation ===

    /**
     * GetCurrentObjective
     *
     * Preconditions:
     * - None (may be null if no objective available)
     *
     * Postconditions:
     * - Returns null if no active objective (IDLE state)
     * - Returns valid nav area if in ATTACKING/DEFENDING_OBJECTIVE state
     *
     * Returns:
     * @return Navigation area for current objective (capture point, payload, etc.)
     */
    virtual CTFNavArea* GetCurrentObjective() const = 0;

    /**
     * SetObjective
     *
     * Preconditions:
     * - objective may be null (clears objective)
     * - If non-null, objective MUST be valid nav area on current map
     *
     * Postconditions:
     * - GetCurrentObjective() returns objective
     * - Path recomputed to objective on next locomotion update
     *
     * Parameters:
     * @param objective - Target nav area (control point, payload checkpoint, etc.)
     *
     * Performance:
     * - O(1) - sets handle, pathfinding deferred to next locomotion tick
     */
    virtual void SetObjective(CTFNavArea* objective) = 0;

    /**
     * GetTacticalSenses
     *
     * Preconditions:
     * - Spawn() has completed
     *
     * Postconditions:
     * - MUST return non-null pointer
     *
     * Returns:
     * @return Tactical awareness component (cover detection, objective queries)
     *
     * Usage:
     *   CTFNavArea* cover = bot->GetTacticalSenses()->FindNearestCover(myPos, threatPos);
     */
    virtual CTFBotTacticalSenses* GetTacticalSenses() const = 0;

    // === Combat & Threat Management ===

    /**
     * GetPrimaryThreat
     *
     * Preconditions:
     * - None (may return null if no threats detected)
     *
     * Postconditions:
     * - Returns null if no known enemies
     * - Returns highest-priority threat if multiple enemies known
     *
     * Returns:
     * @return Enemy player to engage (prioritizes Medics, then class-based scoring)
     *
     * Performance:
     * - O(n) where n = number of known threats (typically <5)
     * - Cached between vision updates (not recomputed every call)
     */
    virtual CTFPlayer* GetPrimaryThreat() const = 0;

    /**
     * IsUnderFire
     *
     * Preconditions:
     * - None
     *
     * Postconditions:
     * - Returns true if damaged in last 2 seconds
     *
     * Returns:
     * @return True if recently took damage (triggers retreat behavior)
     *
     * Performance:
     * - O(1) - checks timestamp
     */
    virtual bool IsUnderFire() const = 0;

    /**
     * IsInCombatRange
     *
     * Preconditions:
     * - target MUST NOT be null
     * - target MUST be alive
     *
     * Postconditions:
     * - Returns true if target within effective weapon range
     *
     * Parameters:
     * @param target - Enemy player to check range against
     *
     * Returns:
     * @return True if target within optimal engagement distance for current weapon
     *
     * Implementation Notes:
     * - Range varies by class (Scout 512u, Sniper 2048u, Heavy 1024u, etc.)
     */
    virtual bool IsInCombatRange(CTFPlayer* target) const = 0;

    // === Stuck Detection & Recovery ===

    /**
     * IsStuck
     *
     * Preconditions:
     * - None
     *
     * Postconditions:
     * - Returns true if position delta <10 units over last 8 seconds
     * - Side effect: Increments stuck counter if stuck detected
     *
     * Returns:
     * @return True if bot is unable to make progress (triggers respawn)
     *
     * Performance:
     * - O(1) - checks cached position delta
     *
     * Recovery Behavior:
     * - First detection: Replan path with relaxed constraints
     * - Second detection: Force respawn via ForceRespawn()
     */
    virtual bool IsStuck() const = 0;

    /**
     * ResetStuckDetection
     *
     * Preconditions:
     * - None
     *
     * Postconditions:
     * - Stuck counter reset to 0
     * - Last known position updated to current position
     *
     * Usage:
     * - Called after successful path completion
     * - Called after respawn
     */
    virtual void ResetStuckDetection() = 0;

    // === Performance & Debugging ===

    /**
     * Update
     *
     * Preconditions:
     * - Spawn() has completed
     * - Called every server tick (66 Hz)
     *
     * Postconditions:
     * - Vision, intention, locomotion components updated
     * - Behavioral state evaluated (if 0.1s timer expired)
     * - MUST complete within 0.5ms (performance contract)
     *
     * Performance Targets:
     * - Vision: 0.15ms (30% of budget)
     * - Intention: 0.10ms (20% of budget)
     * - Locomotion: 0.20ms (40% of budget)
     * - Overhead: 0.05ms (10% of budget)
     *
     * Profiling:
     *   VPROF_BUDGET("CTFBot::Update", "TF2Bots");
     */
    virtual void Update() = 0;

    /**
     * GetDebugString
     *
     * Preconditions:
     * - None
     *
     * Postconditions:
     * - Returns human-readable state for debugging
     *
     * Returns:
     * @return String like "Bot[Scout/Hard]: STATE_ENGAGING_ENEMY -> Soldier#42"
     *
     * Usage:
     * - Called by tf_bot_debug_behavior ConVar
     * - Printed to console every 0.5 seconds per bot
     */
    virtual const char* GetDebugString() const = 0;
};

/**
 * ConVar Interface (console commands)
 *
 * These ConVars control bot behavior at runtime:
 *
 * tf_bot_difficulty <0-4>
 *   Global default difficulty for new bots
 *   0=Easy, 1=Normal, 2=Hard, 3=Expert, 4=Impossible
 *
 * tf_bot_force_class <classname>
 *   Override class selection (scout, soldier, pyro, demo, heavy, engineer, medic, sniper, spy)
 *   Empty string = auto-balance
 *
 * tf_bot_auto_balance <0-1>
 *   Enable intelligent team composition balancing
 *   Default: 1 (enabled)
 *
 * tf_bot_debug_behavior <0-1>
 *   Print behavioral state to console
 *   Default: 0 (disabled)
 *
 * tf_bot_debug_aim <0-1>
 *   Visualize aim cone (red=ideal, green=actual)
 *   Default: 0 (disabled)
 */

/**
 * Testing Contract
 *
 * Unit Tests (contract_tests/bot_interface_test.cpp):
 * - TestDifficultyInitialization(): Verify GetDifficultyProfile() non-null after SetDifficulty()
 * - TestInvalidStateTransition(): Verify STUCK_RECOVERY -> non-IDLE blocked
 * - TestNullObjectiveHandling(): Verify SetObjective(null) clears objective
 * - TestPerformanceContract(): Verify Update() completes <0.5ms (VProf)
 *
 * Integration Tests (integration_tests/bot_behavior_test.cpp):
 * - TestCombatEngagement(): Spawn bot + enemy, verify state transitions
 * - TestObjectivePathfinding(): Verify bot reaches objective within 30s
 * - TestStuckRecovery(): Trap bot, verify respawn after 8s
 *
 * Mocking Requirements:
 * - Mock CTFPlayer base class (GetHealth(), GetPlayerClass(), etc.)
 * - Mock CNavMesh for pathfinding tests
 * - Mock IVision for threat detection tests
 */

#endif // TF_BOT_INTERFACE_H
