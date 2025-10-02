/**
 * Navigation System Contract
 *
 * Feature: 001-we-need-to (TF2 Bot AI Overhaul)
 * Purpose: Defines interface for bot navigation mesh queries and pathfinding
 *
 * Contract Rules:
 * - All nav area queries MUST validate area existence (not deleted)
 * - Pathfinding MUST fail gracefully if no path exists
 * - Navigation mesh MUST be loaded before bots spawn (checked in Spawn())
 * - Auto-generation MUST only occur if tf_bot_nav_auto_generate ConVar enabled
 *
 * Testing Contract:
 * - Unit tests MUST use simplified test nav mesh (3-5 areas)
 * - Integration tests MUST use real TF2 maps (cp_dustbowl, pl_badwater)
 * - Performance tests MUST verify pathfinding <0.2ms per bot per tick
 */

#ifndef TF_NAV_INTERFACE_H
#define TF_NAV_INTERFACE_H

#include "game/server/nav_mesh.h"
#include "game/server/tf/nav_mesh/tf_nav_area.h"

// Forward declarations
class CTFBot;
class Path;
class Vector;

/**
 * Interface: INavigationSystem
 *
 * Purpose: Provides navigation mesh queries and pathfinding services
 * Implementation: Singleton accessed via GetNavigationSystem()
 *
 * Lifecycle:
 * 1. OnMapStart() loads .nav file or triggers generation
 * 2. ValidateNavMesh() checks integrity (all areas connected)
 * 3. Bots query during gameplay (GetNearestArea, ComputePath, etc.)
 * 4. OnLevelShutdown() cleans up mesh data
 */
class INavigationSystem {
public:
    virtual ~INavigationSystem() {}

    // === Initialization & Validation ===

    /**
     * OnMapStart
     *
     * Preconditions:
     * - Map has loaded, entities spawned
     * - Called once per map load
     *
     * Postconditions:
     * - Navigation mesh loaded from maps/<mapname>.nav
     * - If missing and tf_bot_nav_auto_generate=1, generates mesh (3-5 min)
     * - If missing and auto-generate=0, returns false (bots disabled)
     *
     * Returns:
     * @return True if mesh loaded/generated successfully
     *
     * Side Effects:
     * - Prints warning to console if no nav mesh available
     * - Disables bot spawning if mesh unavailable
     */
    virtual bool OnMapStart() = 0;

    /**
     * ValidateNavMesh
     *
     * Preconditions:
     * - OnMapStart() has completed successfully
     *
     * Postconditions:
     * - All nav areas validated (no isolated areas without connections)
     * - TF2-specific attributes checked (control points, spawn rooms)
     *
     * Returns:
     * @return True if mesh passes validation
     *
     * Validation Checks:
     * - All areas have at least one connection
     * - All control point entities have nearby TF_NAV_CONTROL_POINT areas
     * - All spawn rooms have TF_NAV_SPAWN_ROOM_* attributes
     *
     * Side Effects:
     * - Logs validation errors to console
     * - Optionally auto-fixes simple issues (missing attributes)
     */
    virtual bool ValidateNavMesh() = 0;

    /**
     * IsNavMeshLoaded
     *
     * Preconditions:
     * - None
     *
     * Postconditions:
     * - Returns true if nav mesh available for queries
     *
     * Returns:
     * @return True if mesh loaded (safe to call query methods)
     *
     * Performance:
     * - O(1) - checks singleton state
     *
     * Usage:
     *   if (!GetNavigationSystem()->IsNavMeshLoaded()) {
     *       Warning("Cannot spawn bots - no nav mesh\n");
     *       return;
     *   }
     */
    virtual bool IsNavMeshLoaded() const = 0;

    // === Navigation Area Queries ===

    /**
     * GetNearestArea
     *
     * Preconditions:
     * - IsNavMeshLoaded() returns true
     * - worldPos MUST be valid world coordinate (not NaN/infinite)
     *
     * Postconditions:
     * - Returns null if no area within maxDistance
     * - Returns nearest walkable area if found
     *
     * Parameters:
     * @param worldPos - 3D world position to query from
     * @param maxDistance - Search radius in units (default 500)
     *
     * Returns:
     * @return Closest nav area, or null if none within range
     *
     * Performance:
     * - O(log n) - uses spatial hash grid for area lookup
     *
     * Usage:
     *   CTFNavArea *area = nav->GetNearestArea(bot->GetAbsOrigin());
     *   if (area) {
     *       bot->SetObjective(area);
     *   }
     */
    virtual CTFNavArea* GetNearestArea(const Vector& worldPos, float maxDistance = 500.0f) const = 0;

    /**
     * GetAreaByID
     *
     * Preconditions:
     * - IsNavMeshLoaded() returns true
     * - areaID MUST be valid (obtained from previous query, not random)
     *
     * Postconditions:
     * - Returns null if area deleted or invalid ID
     * - Returns area pointer if valid
     *
     * Parameters:
     * @param areaID - Unique area identifier (persistent across map loads)
     *
     * Returns:
     * @return Nav area with matching ID, or null
     *
     * Performance:
     * - O(1) - hash map lookup
     *
     * Usage:
     * - Used for objective persistence (save area ID, retrieve later)
     * - NOT recommended for frequent queries (use GetNearestArea instead)
     */
    virtual CTFNavArea* GetAreaByID(unsigned int areaID) const = 0;

    /**
     * GetAreasWithAttribute
     *
     * Preconditions:
     * - IsNavMeshLoaded() returns true
     * - attribute MUST be valid TFNavAttributeType enum
     * - outAreas MUST be empty vector (will be filled)
     *
     * Postconditions:
     * - outAreas contains all areas with specified attribute
     * - Areas sorted by distance from fromPos (if provided)
     *
     * Parameters:
     * @param attribute - TF2-specific attribute (CONTROL_POINT, SNIPER_SPOT, etc.)
     * @param outAreas - Output vector (filled with matching areas)
     * @param fromPos - Optional sort origin (null = unsorted)
     *
     * Performance:
     * - O(n) where n = total nav areas (typically 500-2000)
     * - O(n log n) if sorting by distance
     *
     * Usage:
     *   CUtlVector<CTFNavArea*> sniperSpots;
     *   nav->GetAreasWithAttribute(TF_NAV_SNIPER_SPOT, sniperSpots, bot->GetAbsOrigin());
     *   if (sniperSpots.Count() > 0) {
     *       bot->SetObjective(sniperSpots[0]); // Closest sniper spot
     *   }
     */
    virtual void GetAreasWithAttribute(TFNavAttributeType attribute,
                                       CUtlVector<CTFNavArea*>& outAreas,
                                       const Vector* fromPos = nullptr) const = 0;

    // === Pathfinding ===

    /**
     * ComputePath
     *
     * Preconditions:
     * - IsNavMeshLoaded() returns true
     * - bot MUST NOT be null
     * - goal MUST be valid nav area (not deleted)
     * - outPath MUST be valid Path object (will be filled)
     *
     * Postconditions:
     * - outPath contains waypoints from bot position to goal
     * - Returns false if no path exists (isolated areas, blocked)
     * - outPath unchanged if pathfinding fails
     *
     * Parameters:
     * @param bot - Bot entity (used for position, team, class constraints)
     * @param goal - Target nav area (objective, cover, health pack location)
     * @param outPath - Output path object (filled with waypoints)
     * @param maxPathLength - Max units to search (default 5000, prevents infinite loops)
     *
     * Returns:
     * @return True if valid path computed
     *
     * Performance:
     * - O(n log n) where n = areas in search space (A* algorithm)
     * - Target: <0.2ms for typical paths (20-30 areas)
     * - Worst case: 2.0ms for cross-map paths (100+ areas)
     *
     * Algorithm:
     * - A* search with heuristic = Euclidean distance
     * - Respects team-specific areas (spawn rooms, one-way doors)
     * - Avoids hazard areas unless no alternative
     *
     * Usage:
     *   Path path;
     *   if (nav->ComputePath(bot, objectiveArea, &path)) {
     *       bot->GetLocomotion()->FollowPath(&path);
     *   }
     */
    virtual bool ComputePath(CTFBot* bot,
                             CTFNavArea* goal,
                             Path* outPath,
                             float maxPathLength = 5000.0f) const = 0;

    /**
     * ComputePathToPosition
     *
     * Preconditions:
     * - Same as ComputePath()
     * - goalPos MUST be valid world coordinate
     *
     * Postconditions:
     * - Internally finds nearest area to goalPos, then calls ComputePath()
     * - Returns false if goalPos not on nav mesh (no nearby area)
     *
     * Parameters:
     * @param bot - Bot entity
     * @param goalPos - Target world position (pickup, entity, arbitrary point)
     * @param outPath - Output path
     * @param maxPathLength - Max search distance
     *
     * Returns:
     * @return True if valid path computed
     *
     * Performance:
     * - O(log n) + ComputePath() cost (extra area lookup)
     *
     * Usage:
     * - Convenience wrapper for non-nav-area goals
     * - Use ComputePath() if goal area already known (faster)
     */
    virtual bool ComputePathToPosition(CTFBot* bot,
                                       const Vector& goalPos,
                                       Path* outPath,
                                       float maxPathLength = 5000.0f) const = 0;

    // === Cover & Tactical Queries ===

    /**
     * FindCoverArea
     *
     * Preconditions:
     * - IsNavMeshLoaded() returns true
     * - fromPos MUST be valid world position (bot's current location)
     * - threatPos MUST be valid world position (enemy's location)
     *
     * Postconditions:
     * - Returns null if no cover within searchRadius
     * - Returns area with line-of-sight blocked from threat
     *
     * Parameters:
     * @param fromPos - Bot's current position
     * @param threatPos - Enemy position to hide from
     * @param searchRadius - Max distance to search for cover (default 1000)
     *
     * Returns:
     * @return Nav area providing cover from threat, or null
     *
     * Performance:
     * - O(n) where n = areas within searchRadius (typically 10-30)
     * - Raycast per candidate area (expensive - cache results in TacticalSenses)
     *
     * Algorithm:
     * 1. Find all areas within searchRadius of fromPos
     * 2. For each area, raycast from threat to area center
     * 3. If raycast blocked (hit world geometry), area is cover
     * 4. Return closest cover area
     *
     * Usage:
     *   CTFNavArea *cover = nav->FindCoverArea(bot->GetAbsOrigin(),
     *                                           threat->GetAbsOrigin());
     *   if (cover) {
     *       bot->SetObjective(cover);
     *       bot->SetBehaviorState(STATE_RETREATING);
     *   }
     */
    virtual CTFNavArea* FindCoverArea(const Vector& fromPos,
                                      const Vector& threatPos,
                                      float searchRadius = 1000.0f) const = 0;

    /**
     * GetNearestObjectiveArea
     *
     * Preconditions:
     * - IsNavMeshLoaded() returns true
     * - team MUST be valid (TF_TEAM_RED or TF_TEAM_BLUE)
     *
     * Postconditions:
     * - Returns null if no uncaptured objectives exist (game over state)
     * - Returns closest uncaptured control point / payload checkpoint
     *
     * Parameters:
     * @param fromPos - Bot's current position (for distance sorting)
     * @param team - Bot's team (determines attack vs defend objectives)
     *
     * Returns:
     * @return Nav area for priority objective, or null
     *
     * Performance:
     * - O(n) where n = number of objectives (typically 3-5 per map)
     *
     * Game Mode Logic:
     * - Control Points: Returns closest uncaptured enemy point
     * - Payload: Returns cart position (dynamic - updates as cart moves)
     * - CTF: Returns enemy intel location
     *
     * Usage:
     *   CTFNavArea *objective = nav->GetNearestObjectiveArea(bot->GetAbsOrigin(),
     *                                                         bot->GetTeamNumber());
     *   if (objective) {
     *       bot->SetObjective(objective);
     *       bot->SetBehaviorState(STATE_ATTACKING_OBJECTIVE);
     *   }
     */
    virtual CTFNavArea* GetNearestObjectiveArea(const Vector& fromPos, int team) const = 0;

    // === Automatic Generation ===

    /**
     * GenerateNavMesh
     *
     * Preconditions:
     * - Called during map load if .nav file missing
     * - tf_bot_nav_auto_generate ConVar MUST be 1
     * - MUST run on server (not client)
     *
     * Postconditions:
     * - Navigation mesh generated (3-5 minutes for medium map)
     * - Mesh saved to maps/<mapname>.nav
     * - ValidateNavMesh() passes
     *
     * Returns:
     * @return True if generation succeeds
     *
     * Performance:
     * - Phase 1 (Sampling): 2-3 minutes (CPU-intensive, single-threaded)
     * - Phase 2 (Connections): 30 seconds
     * - Phase 3 (TF2 Attributes): 30 seconds
     *
     * Algorithm:
     * 1. Spawn AI walkers at player spawn points
     * 2. Grid-walk algorithm drops nav seeds every 128 units
     * 3. Flood-fill walkable surfaces from seeds
     * 4. Connect adjacent areas (shared edges, jumpable gaps)
     * 5. Tag TF2 attributes (control points, sniper spots, etc.)
     *
     * Side Effects:
     * - Server unresponsive during generation (warn players)
     * - Console prints progress every 10 seconds
     * - Creates maps/<mapname>.nav file (persist to disk)
     *
     * Usage:
     * - Production: Pre-bake meshes, ship with map (instant load)
     * - Development: Enable auto-gen for rapid iteration
     *
     * ConVar:
     *   tf_bot_nav_auto_generate 0  // Disable (production)
     *   tf_bot_nav_auto_generate 1  // Enable (development)
     */
    virtual bool GenerateNavMesh() = 0;

    // === Debugging & Visualization ===

    /**
     * DebugDrawPath
     *
     * Preconditions:
     * - path MUST be valid (non-null, contains waypoints)
     * - tf_bot_debug_navigation ConVar MUST be 1
     *
     * Postconditions:
     * - Blue line rendered from bot to goal (visible in-game)
     * - Persists for 0.1 seconds (refreshed every tick)
     *
     * Parameters:
     * @param path - Path to visualize
     * @param duration - How long to show line (default 0.1s)
     *
     * Usage:
     * - Debugging pathfinding issues
     * - Visualizing bot objectives
     *
     * Performance:
     * - O(n) where n = path waypoints (typically 10-30)
     * - Only active if debug ConVar enabled (no cost in production)
     */
    virtual void DebugDrawPath(const Path* path, float duration = 0.1f) const = 0;

    /**
     * DebugDrawArea
     *
     * Preconditions:
     * - area MUST be valid (not null)
     * - tf_bot_debug_navigation ConVar MUST be 1
     *
     * Postconditions:
     * - Area outline rendered (green=walkable, red=blocked, yellow=hazard)
     *
     * Parameters:
     * @param area - Nav area to visualize
     * @param duration - How long to show outline (default 0.1s)
     *
     * Usage:
     * - Debugging area attributes
     * - Visualizing cover detection
     */
    virtual void DebugDrawArea(const CTFNavArea* area, float duration = 0.1f) const = 0;
};

/**
 * Singleton Accessor
 *
 * Usage:
 *   INavigationSystem *nav = GetNavigationSystem();
 *   if (nav->IsNavMeshLoaded()) {
 *       CTFNavArea *area = nav->GetNearestArea(bot->GetAbsOrigin());
 *   }
 */
extern INavigationSystem* GetNavigationSystem();

/**
 * ConVar Interface (console commands)
 *
 * tf_bot_nav_auto_generate <0-1>
 *   Enable automatic nav mesh generation on missing .nav file
 *   Default: 0 (disabled - require pre-baked meshes)
 *
 * tf_bot_debug_navigation <0-1>
 *   Visualize bot paths and nav areas in-game
 *   Default: 0 (disabled)
 *
 * nav_generate
 *   Manual command to generate nav mesh (server admin use)
 *   Usage: "nav_generate" in console
 *
 * nav_analyze
 *   Analyze existing nav mesh for errors (missing connections, isolated areas)
 *   Usage: "nav_analyze" in console
 */

/**
 * Testing Contract
 *
 * Unit Tests (contract_tests/navigation_interface_test.cpp):
 * - TestGetNearestArea(): Verify returns closest area within maxDistance
 * - TestComputePath(): Verify A* pathfinding returns valid waypoints
 * - TestFindCoverArea(): Verify raycast-based cover detection
 * - TestPathfindingPerformance(): Verify <0.2ms for typical paths
 *
 * Integration Tests (integration_tests/navigation_test.cpp):
 * - TestRealMapNavigation(): Load cp_dustbowl, verify bot paths to point A
 * - TestCrossMapPathfinding(): Verify bot paths from RED spawn to BLU spawn
 * - TestObjectiveUpdates(): Spawn bot, capture point, verify objective changes
 *
 * Performance Tests (performance_tests/navigation_perf_test.cpp):
 * - TestPathfindingLoad(): 20 bots pathfinding simultaneously (<4ms total)
 * - TestAreaQueryLoad(): 1000 GetNearestArea() calls (<10ms total)
 *
 * Mocking Requirements:
 * - Mock CNavMesh for unit tests (simplified 3-5 area grid)
 * - Use real TF2 maps for integration tests (ship test .nav files)
 * - VProf instrumentation for performance validation
 */

#endif // TF_NAV_INTERFACE_H
