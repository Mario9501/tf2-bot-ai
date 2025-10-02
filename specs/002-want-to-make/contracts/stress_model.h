// Contract: CTFBotStressModel
// Purpose: Track and manage bot stress state based on combat conditions
// Responsibility: Detect stress triggers (low HP, outnumbered), apply personality-specific responses
// Dependencies: PersonalityArchetype, CTFBot (for HP/threat queries)
// Performance: <50μs per update, no allocations

#ifndef TF_BOT_STRESS_MODEL_H
#define TF_BOT_STRESS_MODEL_H

class CTFBot;
struct PersonalityArchetype;

enum StressLevel {
    STRESS_NONE = 0,
    STRESS_MODERATE = 1,
    STRESS_HIGH = 2
};

enum StressResponse {
    STRESS_PANIC_RETREAT,       // Flee, seek cover, call for help
    STRESS_PUSH_HARDER,         // Increase aggression despite danger
    STRESS_RISKY_PLAY,          // Ignore safety, attempt flanks
    STRESS_STRATEGIC_RETREAT,   // Tactical fallback, regroup
    STRESS_SEEK_TEAMMATES,      // Retreat to allies, provide support
    STRESS_UNCONVENTIONAL,      // Use class tricks (cloak, rocket-jump escape)
    STRESS_FLASHY_PLAYS,        // High-risk/high-reward attempts
    STRESS_MINIMAL_CHANGE       // Maintain composure, subtle changes only
};

class CTFBotStressModel {
public:
    // Constructor: Initialize stress state
    // PRE: None
    // POST: Stress level set to NONE, hysteresis timer cleared
    CTFBotStressModel();

    // Update stress state based on current combat conditions
    // PRE: bot != nullptr, bot is alive
    // POST: Stress level updated based on:
    //       - HP percentage vs personality stress_panic_threshold
    //       - Outnumber ratio (enemies nearby vs teammates)
    //       - Recent damage taken (rapid damage → stress)
    //       - Hysteresis applied to prevent flapping
    // PERF: <50μs including enemy/teammate queries
    void UpdateStress(CTFBot* bot, const PersonalityArchetype* personality);

    // Get current stress level
    // PRE: None
    // POST: Returns NONE, MODERATE, or HIGH
    StressLevel GetStressLevel() const;

    // Apply personality-specific stress response to bot behavior
    // PRE: bot != nullptr, personality != nullptr
    // POST: Modifies bot behavior flags based on personality->stress_response:
    //       - Sets movement goals (retreat, advance, seek teammates)
    //       - Adjusts aggression parameters
    //       - Triggers voice lines ("Help!", "Incoming!")
    // EFFECT: Bot AI behavior changes for current frame
    void ApplyStressResponse(CTFBot* bot, const PersonalityArchetype* personality);

    // Check if bot is currently stressed (MODERATE or HIGH)
    // PRE: None
    // POST: Returns true if stress level > NONE
    bool IsStressed() const;

    // Get stress intensity multiplier for aim/movement imperfections
    // PRE: None
    // POST: Returns 1.0 (NONE), 1.2 (MODERATE), or 1.5 (HIGH)
    // USAGE: Multiply aim drift amplitude by this value when stressed
    float GetStressIntensityMultiplier() const;

    // Reset stress state (called on bot death/respawn)
    // PRE: None
    // POST: Stress level set to NONE, hysteresis timer cleared
    void Reset();

private:
    // Current stress level
    StressLevel m_CurrentStress;

    // Hysteresis timer to prevent rapid state changes
    // State transitions require sustained conditions for this duration
    CountdownTimer m_StressHysteresisTimer;

    // Tracks recent damage taken (for rapid damage detection)
    float m_DamageTakenLastSecond;
    float m_LastDamageCheckTime;

    // Helper: Calculate outnumber ratio
    // PRE: bot != nullptr
    // POST: Returns enemies/teammates ratio (clamped to [0.5, 10.0])
    float GetOutnumberRatio(CTFBot* bot) const;

    // Helper: Check if conditions warrant stress level change
    // PRE: bot != nullptr, personality != nullptr
    // POST: Returns new stress level based on current conditions
    //       Uses 5% HP hysteresis buffer to prevent flapping
    StressLevel CalculateNewStressLevel(CTFBot* bot, const PersonalityArchetype* personality) const;
};

#endif // TF_BOT_STRESS_MODEL_H
