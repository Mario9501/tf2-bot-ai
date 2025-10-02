/**
 * Difficulty Scaling Contract
 *
 * Feature: 001-we-need-to (TF2 Bot AI Overhaul)
 * Purpose: Defines interface for bot difficulty configuration and scaling
 *
 * Contract Rules:
 * - Difficulty settings MUST be immutable after bot spawn (no mid-life changes)
 * - Aim spread MUST be applied before weapon fire (not post-hoc accuracy reduction)
 * - Reaction time MUST delay threat response, not visibility detection
 * - Class modifiers MUST stack multiplicatively with base difficulty
 *
 * Testing Contract:
 * - Unit tests MUST verify accuracy ranges within ±5% of specification
 * - Integration tests MUST measure actual hit rate over 50+ shots
 * - Performance tests MUST verify aim calculations <0.05ms per shot
 */

#ifndef TF_BOT_DIFFICULTY_INTERFACE_H
#define TF_BOT_DIFFICULTY_INTERFACE_H

#include "public/mathlib/vector.h"

// Forward declarations
class CTFBot;
class CTFPlayer;
class QAngle;

/**
 * Enum: BotDifficulty
 *
 * Purpose: Defines 5-level skill progression from Easy to Impossible
 *
 * Values:
 * - EASY: 30-50% accuracy, 0.5-0.8s reaction, no advanced movement
 * - NORMAL: 50-70% accuracy, 0.3-0.5s reaction, baseline TF2 player
 * - HARD: 70-85% accuracy, 0.15-0.3s reaction, rocket-jump/sticky-jump enabled
 * - EXPERT: 85-95% accuracy, 0.10-0.15s reaction, near-perfect tracking
 * - IMPOSSIBLE: 95-100% accuracy, 0.05-0.10s reaction, inhuman precision
 */
enum BotDifficulty {
    BOT_DIFFICULTY_EASY = 0,
    BOT_DIFFICULTY_NORMAL = 1,
    BOT_DIFFICULTY_HARD = 2,
    BOT_DIFFICULTY_EXPERT = 3,
    BOT_DIFFICULTY_IMPOSSIBLE = 4,

    BOT_DIFFICULTY_COUNT = 5
};

/**
 * Interface: IDifficultyProfile
 *
 * Purpose: Encapsulates difficulty-specific parameters for aim, reaction, and tactics
 * Lifecycle: Instantiated once per bot in Spawn(), immutable thereafter
 */
class IDifficultyProfile {
public:
    virtual ~IDifficultyProfile() {}

    // === Core Difficulty Properties ===

    /**
     * GetLevel
     *
     * Preconditions:
     * - None (always valid after construction)
     *
     * Postconditions:
     * - Returns enum value [0-4]
     *
     * Returns:
     * @return Current difficulty level
     *
     * Performance:
     * - O(1) - direct member access
     */
    virtual BotDifficulty GetLevel() const = 0;

    /**
     * GetSkillString
     *
     * Preconditions:
     * - None
     *
     * Postconditions:
     * - Returns human-readable difficulty name
     *
     * Returns:
     * @return "Easy", "Normal", "Hard", "Expert", or "Impossible"
     *
     * Usage:
     * - Debugging output
     * - UI display (server browser, scoreboard)
     */
    virtual const char* GetSkillString() const = 0;

    // === Aim Accuracy Scaling ===

    /**
     * GetAimSpreadDegrees
     *
     * Preconditions:
     * - None
     *
     * Postconditions:
     * - Returns cone-of-fire angle in degrees
     * - Range: [0.25, 10.0] degrees (Impossible to Easy)
     *
     * Returns:
     * @return Aim spread angle (cone radius, not diameter)
     *
     * Specification (base values):
     * - Easy: 10° spread
     * - Normal: 6° spread
     * - Hard: 3° spread
     * - Expert: 1° spread
     * - Impossible: 0.25° spread
     *
     * Usage:
     *   float spread = difficulty->GetAimSpreadDegrees();
     *   float spread_with_class = spread * difficulty->GetClassAimModifier(TF_CLASS_SNIPER);
     *   // spread_with_class now 50% reduced for Sniper
     */
    virtual float GetAimSpreadDegrees() const = 0;

    /**
     * GetClassAimModifier
     *
     * Preconditions:
     * - classIndex MUST be valid TFClass enum (TF_CLASS_SCOUT to TF_CLASS_SPY)
     *
     * Postconditions:
     * - Returns multiplicative modifier [0.5, 1.5]
     * - Modifier < 1.0 = more accurate (Sniper, Scout)
     * - Modifier > 1.0 = less accurate (Heavy, Pyro)
     *
     * Parameters:
     * @param classIndex - TF2 class enum (TF_CLASS_SCOUT, TF_CLASS_SOLDIER, etc.)
     *
     * Returns:
     * @return Aim spread multiplier
     *
     * Specification:
     * - Sniper: 0.5x (50% reduced spread, +10% effective accuracy)
     * - Scout: 0.95x (-5% spread, high mobility reduces stability)
     * - Soldier/Demoman: 1.0x (no modifier)
     * - Heavy: 1.05x (+5% spread, minigun inherent inaccuracy)
     * - Pyro: 1.10x (+10% spread, flamethrower area weapon)
     * - Medic/Engineer/Spy: 1.0x (no modifier)
     *
     * Performance:
     * - O(1) - lookup table
     *
     * Usage:
     *   float final_spread = base_spread * GetClassAimModifier(bot->GetPlayerClass()->GetClassIndex());
     */
    virtual float GetClassAimModifier(int classIndex) const = 0;

    /**
     * ApplyAimSpread
     *
     * Preconditions:
     * - idealAim MUST be normalized direction vector
     * - bot MUST NOT be null
     *
     * Postconditions:
     * - Returns direction vector within cone-of-fire of idealAim
     * - Spread applied using class modifier
     *
     * Parameters:
     * @param idealAim - Perfect aim direction (from bot eye to target center)
     * @param bot - Bot entity (used for class modifier)
     *
     * Returns:
     * @return Actual aim direction with spread applied
     *
     * Algorithm:
     * 1. Get base spread: GetAimSpreadDegrees()
     * 2. Apply class modifier: spread *= GetClassAimModifier(bot->GetClass())
     * 3. Generate random pitch/yaw within cone: RandomFloat(-spread, +spread)
     * 4. Rotate idealAim by random angles
     * 5. Return modified direction
     *
     * Performance:
     * - O(1) - simple trigonometry
     * - Target: <0.01ms per call
     *
     * Usage:
     *   Vector ideal = (target->WorldSpaceCenter() - bot->EyePosition()).Normalized();
     *   Vector actual = difficulty->ApplyAimSpread(ideal, bot);
     *   bot->FireWeaponAt(actual);
     */
    virtual Vector ApplyAimSpread(const Vector& idealAim, CTFBot* bot) const = 0;

    // === Reaction Time Scaling ===

    /**
     * GetReactionTimeSeconds
     *
     * Preconditions:
     * - None
     *
     * Postconditions:
     * - Returns delay in seconds before bot responds to threats
     * - Range: [0.05, 0.8] seconds (Impossible to Easy)
     *
     * Returns:
     * @return Reaction delay in seconds
     *
     * Specification:
     * - Easy: 0.65s (delayed, predictable)
     * - Normal: 0.40s (human baseline)
     * - Hard: 0.22s (above-average player)
     * - Expert: 0.12s (competitive player)
     * - Impossible: 0.07s (robotic)
     *
     * Implementation Note:
     * - Delay applied when enemy added to threat database
     * - Bot sees enemy immediately (vision not delayed)
     * - Bot only REACTS (fires, retreats, etc.) after delay expires
     *
     * Usage:
     *   void CTFBot::OnEnemyDetected(CTFPlayer *enemy) {
     *       float delay = m_difficulty->GetReactionTimeSeconds();
     *       m_threatDB->AddThreat(enemy, gpGlobals->curtime + delay);
     *   }
     */
    virtual float GetReactionTimeSeconds() const = 0;

    /**
     * GetThreatActivationTime
     *
     * Preconditions:
     * - detectionTime MUST be valid game time (from gpGlobals->curtime)
     *
     * Postconditions:
     * - Returns future game time when bot will respond to threat
     *
     * Parameters:
     * @param detectionTime - Game time when enemy was detected
     *
     * Returns:
     * @return Game time when reaction delay expires
     *
     * Performance:
     * - O(1) - simple addition
     *
     * Usage:
     *   float activation_time = difficulty->GetThreatActivationTime(gpGlobals->curtime);
     *   m_threatDatabase->AddThreat(enemy, activation_time);
     */
    virtual float GetThreatActivationTime(float detectionTime) const = 0;

    // === Tactical Complexity Scaling ===

    /**
     * CanUseAdvancedMovement
     *
     * Preconditions:
     * - None
     *
     * Postconditions:
     * - Returns true if difficulty >= HARD
     *
     * Returns:
     * @return True if bot can rocket-jump, sticky-jump
     *
     * Specification:
     * - Easy/Normal: False (basic movement only)
     * - Hard/Expert/Impossible: True (explosive jumping enabled)
     *
     * Usage:
     *   if (difficulty->CanUseAdvancedMovement() && bot->GetClass() == TF_CLASS_SOLDIER) {
     *       // Evaluate rocket-jump to high ground
     *   }
     */
    virtual bool CanUseAdvancedMovement() const = 0;

    /**
     * GetCoverSeekingThreshold
     *
     * Preconditions:
     * - None
     *
     * Postconditions:
     * - Returns HP threshold for retreat behavior
     * - Range: [30, 100] HP
     *
     * Returns:
     * @return Health points below which bot seeks cover
     *
     * Specification:
     * - Easy: 100 HP (very cautious)
     * - Normal: 80 HP
     * - Hard: 60 HP
     * - Expert: 50 HP (class-dependent via GetClassCourageModifier)
     * - Impossible: 30 HP (aggressive)
     *
     * Class Modifiers (applied in bot logic, not this method):
     * - Medic: +70 HP if ÜberCharge >80% (preserve investment)
     * - Scout: -20 HP (hit-and-run playstyle)
     * - Heavy: +0 HP (tank role)
     *
     * Usage:
     *   if (bot->GetHealth() < difficulty->GetCoverSeekingThreshold()) {
     *       bot->SetBehaviorState(STATE_RETREATING);
     *   }
     */
    virtual float GetCoverSeekingThreshold() const = 0;

    /**
     * GetTargetLeadPrediction
     *
     * Preconditions:
     * - None
     *
     * Postconditions:
     * - Returns projectile lead accuracy [0.0, 1.0]
     * - 0.0 = no prediction (aim at current position)
     * - 1.0 = perfect prediction (aim at future position)
     *
     * Returns:
     * @return Target velocity compensation accuracy
     *
     * Specification:
     * - Easy: 0.0 (no lead, misses moving targets)
     * - Normal: 0.3 (partial lead)
     * - Hard: 0.6 (good lead)
     * - Expert: 0.9 (near-perfect lead)
     * - Impossible: 1.0 (perfect lead)
     *
     * Usage:
     *   Vector target_pos = target->GetAbsOrigin();
     *   Vector target_vel = target->GetAbsVelocity();
     *   float lead = difficulty->GetTargetLeadPrediction();
     *   float time_to_hit = CalculateProjectileTime(bot, target);
     *   Vector predicted_pos = target_pos + (target_vel * time_to_hit * lead);
     */
    virtual float GetTargetLeadPrediction() const = 0;

    /**
     * CanDeduceDisguises
     *
     * Preconditions:
     * - None
     *
     * Postconditions:
     * - Returns true if difficulty >= EXPERT
     *
     * Returns:
     * @return True if bot can detect disguised Spies via behavior analysis
     *
     * Specification:
     * - Easy/Normal/Hard: False (Spies effective)
     * - Expert/Impossible: True (checks for wrong-way movement, suspicious positioning)
     *
     * Implementation Note:
     * - Not implemented in difficulty class (used by vision system)
     * - Expert bots mark "friendly" players as suspicious if:
     *   - Moving toward friendly spawn (wrong direction)
     *   - Standing still near Engineer buildings
     *   - Following Medic/Heavy closely
     *
     * Usage:
     *   if (difficulty->CanDeduceDisguises()) {
     *       // Run Spy detection heuristics in vision system
     *   }
     */
    virtual bool CanDeduceDisguises() const = 0;

    /**
     * CanAirblastProjectiles
     *
     * Preconditions:
     * - None
     *
     * Postconditions:
     * - Returns true if difficulty >= EXPERT AND bot is Pyro
     *
     * Returns:
     * @return True if bot can reflect projectiles with airblast
     *
     * Specification:
     * - Easy/Normal/Hard: False (airblast used for pushing only)
     * - Expert/Impossible: True (reflects rockets, grenades, arrows)
     *
     * Implementation Note:
     * - Requires projectile prediction (similar to target lead)
     * - Expert: 50% reflect success rate
     * - Impossible: 90% reflect success rate
     *
     * Usage:
     *   if (difficulty->CanAirblastProjectiles() && IncomingProjectile(bot)) {
     *       bot->PressAltFire(); // Airblast
     *   }
     */
    virtual bool CanAirblastProjectiles() const = 0;

    // === Debugging ===

    /**
     * GetDebugString
     *
     * Preconditions:
     * - None
     *
     * Postconditions:
     * - Returns human-readable difficulty stats
     *
     * Returns:
     * @return String like "Hard: 3° spread, 0.22s reaction, advanced movement ON"
     *
     * Usage:
     * - Printed by tf_bot_debug_difficulty ConVar
     * - Displayed above bot in-game (developer mode)
     */
    virtual const char* GetDebugString() const = 0;
};

/**
 * Factory Function: CreateDifficultyProfile
 *
 * Purpose: Instantiates difficulty profile with specified skill level
 *
 * Preconditions:
 * - difficulty MUST be valid enum [0-4]
 *
 * Postconditions:
 * - Returns heap-allocated profile (caller responsible for deletion)
 * - Profile configured with spec-defined parameters
 *
 * Parameters:
 * @param difficulty - Skill level
 *
 * Returns:
 * @return Heap-allocated difficulty profile
 *
 * Usage:
 *   IDifficultyProfile *profile = CreateDifficultyProfile(BOT_DIFFICULTY_HARD);
 *   bot->SetDifficultyProfile(profile);
 */
extern IDifficultyProfile* CreateDifficultyProfile(BotDifficulty difficulty);

/**
 * ConVar Interface (console commands)
 *
 * tf_bot_difficulty <0-4>
 *   Global default difficulty for new bots
 *   0=Easy, 1=Normal, 2=Hard, 3=Expert, 4=Impossible
 *   Default: 1 (Normal)
 *
 * tf_bot_difficulty_override <player_name> <0-4>
 *   Set specific bot's difficulty
 *   Example: tf_bot_difficulty_override "Bot #1" 4
 *
 * tf_bot_debug_difficulty <0-1>
 *   Display difficulty stats above each bot
 *   Default: 0 (disabled)
 *
 * tf_bot_aim_debug <0-1>
 *   Visualize aim cone (red=ideal, green=actual aim)
 *   Default: 0 (disabled)
 */

/**
 * Testing Contract
 *
 * Unit Tests (contract_tests/difficulty_interface_test.cpp):
 * - TestAimSpreadRanges(): Verify each difficulty within ±5% of spec
 * - TestClassModifiers(): Verify Sniper 0.5x, Heavy 1.05x, etc.
 * - TestReactionTimes(): Verify delays match spec ±10ms
 * - TestTacticalFlags(): Verify advanced movement gates at HARD
 *
 * Integration Tests (integration_tests/difficulty_test.cpp):
 * - TestAccuracyMeasurement(): Spawn bot, spawn stationary target, measure 50 shots
 *   - Easy: 30-50% hit rate
 *   - Normal: 50-70% hit rate
 *   - Hard: 70-85% hit rate
 *   - Expert: 85-95% hit rate
 *   - Impossible: 95-100% hit rate
 * - TestReactionDelay(): Spawn enemy, measure time until bot fires
 *   - Easy: 0.5-0.8s
 *   - Normal: 0.3-0.5s
 *   - etc.
 *
 * Performance Tests (performance_tests/difficulty_perf_test.cpp):
 * - TestAimSpreadPerformance(): 10,000 ApplyAimSpread() calls <100ms
 * - TestReactionTimeOverhead(): Verify threat database lookups <0.01ms
 *
 * Mocking Requirements:
 * - Mock CTFBot for class index queries
 * - Mock weapon fire for accuracy measurement
 * - Use fixed RNG seed for reproducible aim spread tests
 */

#endif // TF_BOT_DIFFICULTY_INTERFACE_H
