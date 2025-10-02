// Contract: CTFBotAimImperfection
// Purpose: Apply human-like aim imperfections to bot targeting
// Responsibility: Generate smooth aim drift and overcorrection based on difficulty/personality
// Dependencies: PersonalityArchetype, StressLevel
// Performance: <150μs per call, no allocations

#ifndef TF_BOT_AIM_IMPERFECTION_H
#define TF_BOT_AIM_IMPERFECTION_H

#include "mathlib/vector.h"

class CTFBot;
struct PersonalityArchetype;

enum StressLevel {
    STRESS_NONE = 0,
    STRESS_MODERATE = 1,
    STRESS_HIGH = 2
};

class CTFBotAimImperfection {
public:
    // Constructor: Initialize noise state for this bot
    // PRE: None
    // POST: Noise offsets randomized, overcorrection phase initialized
    CTFBotAimImperfection();

    // Apply aim imperfections to perfect aim angle
    // PRE: perfectAim is valid QAngle, difficulty in [0, 4], personality != nullptr
    // POST: Returns modified aim angle with:
    //       - Perlin noise drift (amplitude scales with difficulty)
    //       - Sinusoidal overcorrection (frequency scales with difficulty)
    //       - Stress multiplier applied if isStressed == true
    //       - Result stays within ±45° of perfect aim (safety clamp)
    // PERF: <150μs including noise generation and trig functions
    QAngle ApplyImperfections(
        const QAngle& perfectAim,
        int difficulty,                      // 0=Easy, 4=Impossible
        const PersonalityArchetype* personality,
        bool isStressed
    );

    // Reset aim state when bot acquires new target
    // PRE: None
    // POST: Reaction delay set based on difficulty, overcorrection phase reset
    void OnNewTargetAcquired(int difficulty);

    // Check if bot is currently in reaction delay
    // PRE: None
    // POST: Returns true if reaction delay > 0 frames
    // EFFECT: If in delay, aim is locked to previous target (no tracking)
    bool IsInReactionDelay() const;

    // Update per-frame (called from bot Think)
    // PRE: None
    // POST: Decrements reaction delay, advances noise offsets
    // PERF: <10μs
    void Update();

private:
    // Perlin noise state (evolves smoothly over time)
    float m_NoiseOffsetX;
    float m_NoiseOffsetY;

    // Overcorrection sinusoidal phase [0, 2π]
    float m_OvercorrectionPhase;

    // Reaction delay frames remaining (prevents instant target tracking)
    int m_ReactionDelayFrames;

    // Cached perfect aim from last frame (for reaction delay interpolation)
    QAngle m_LastPerfectAim;

    // Helper: Generate Perlin noise for given offset
    // PRE: offset is valid float
    // POST: Returns smooth noise value in [-1, 1]
    float GetPerlinNoise(float offset) const;

    // Helper: Get aim drift amplitude for difficulty level
    // PRE: difficulty in [0, 4]
    // POST: Returns drift in degrees (5.0° Easy → 0.3° Impossible)
    float GetDriftAmplitudeForDifficulty(int difficulty) const;

    // Helper: Get reaction time frames for difficulty level
    // PRE: difficulty in [0, 4]
    // POST: Returns frame count (15-30 Easy → 1-3 Impossible)
    int GetReactionTimeForDifficulty(int difficulty) const;
};

#endif // TF_BOT_AIM_IMPERFECTION_H
