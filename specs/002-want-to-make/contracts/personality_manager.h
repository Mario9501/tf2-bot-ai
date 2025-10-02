// Contract: CTFBotPersonalityManager
// Purpose: Manages session-persistent personality assignments for all bots
// Responsibility: Assign unique personalities at session start, provide lookup service
// Dependencies: None (stateless personality archetype definitions)
// Performance: O(1) lookup, no allocations after initialization

#ifndef TF_BOT_PERSONALITY_MANAGER_H
#define TF_BOT_PERSONALITY_MANAGER_H

class CTFBot;

struct PersonalityArchetype {
    const char* name;                  // Archetype display name
    float aggression;                  // [0.0, 1.0] combat aggression
    float risk_tolerance;              // [0.0, 1.0] risk-taking tendency
    float social_chattiness;           // [0.0, 3.0] voice line frequency multiplier
    float taunt_probability;           // [0.0, 1.0] base taunt chance after kills
    float idle_frequency;              // [0.1, 5.0] idle behavior rate multiplier
    float stress_panic_threshold;      // [0.0, 1.0] HP% triggering stress
    int stress_response;               // StressResponse enum value
};

class CTFBotPersonalityManager {
public:
    // Initialize personality system (call once at server start)
    // PRE: None
    // POST: All personality assignments cleared, ready for session
    void Initialize();

    // Assign personalities to all bots at session/match start
    // PRE: At least one bot exists, Initialize() called
    // POST: Each bot has unique personality assigned (round-robin if > 8 bots)
    //       Bot personality persists through respawns until session ends
    void AssignPersonalitiesAtSessionStart();

    // Get personality archetype for a specific bot
    // PRE: bot != nullptr, bot is alive or recently dead
    // POST: Returns const pointer to bot's assigned archetype
    //       Returns nullptr if personality system disabled or bot not assigned
    // PERF: O(1) lookup via entity index
    const PersonalityArchetype* GetPersonality(CTFBot* bot) const;

    // Check if personality system is enabled
    // PRE: None
    // POST: Returns true if tf_bot_realism_enabled ConVar is true
    bool IsEnabled() const;

    // Get total number of available archetypes
    // PRE: None
    // POST: Returns count >= 8 (constitutional minimum)
    int GetNumArchetypes() const;

    // Get archetype by index (for debugging/UI)
    // PRE: index in [0, GetNumArchetypes())
    // POST: Returns const pointer to archetype definition
    const PersonalityArchetype* GetArchetypeByIndex(int index) const;

private:
    // Maps bot entity index [0, MAX_PLAYERS) → archetype index
    int m_BotPersonalityAssignments[MAX_PLAYERS];

    // Flags whether personalities have been assigned this session
    bool m_AssignedThisSession;
};

// Global singleton instance
extern CTFBotPersonalityManager g_TFBotPersonalityManager;

#endif // TF_BOT_PERSONALITY_MANAGER_H
