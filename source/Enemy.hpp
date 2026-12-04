#ifndef GAME_ENEMY_HPP
#define GAME_ENEMY_HPP

#include "BehaviorTree.hpp"
#include "Entity.hpp"
#include "Global.hpp"

#include <cstddef>
#include <vector>

class CollisionManager;
class PathFind;
class Player;
class TileMap;

/// What the renderer needs to know to pick the enemy's sprite this frame.
struct EnemyAnimState {
    Direction4 direction{Direction4::Down};
    int        frame{0};
    bool       moving{false};
};

/** Enemy actor controlled by a stateless behavior tree. */
class Enemy : public Entity {
public:
    Enemy();

    float speed;
    float hp;
    float damage; // NOVO: Dano individual do inimigo
    float visionRadius{DEFAULT_VISION_RADIUS}; // NOVO: Raio de visão individual

    // NOVO: Método para aplicar a fúria
    void applyRageBuff();
    [[nodiscard]] bool isBuffed() const noexcept { return m_isBuffed; }

    void takeDamage(float amount) noexcept override;

    /** Places enemies on random empty cells. Repeated positions are allowed. */
    static void spawnEnemies(Enemy* enemies, int count, const TileMap& map,
                             unsigned seed);

    void update(float dt, Player& player, const CollisionManager& collisions,
                const TileMap& map);

    [[nodiscard]] bool isAttacking() const noexcept { return m_attacking; }
    [[nodiscard]] EnemyAnimState animState() const noexcept;

    BehaviorTree enemyTree;

private:
    enum class PatrolWaypoint { XOffset, YOffset, Spawn };

    Vector2D m_spawnPosition{};
    Vector2D m_patrolTarget{};
    PatrolWaypoint m_patrolWaypoint{PatrolWaypoint::XOffset};
    float m_patrolWaypointTime{0.0f};
    float m_attackCooldown{0.0f};
    bool m_attacking{false};
         bool m_isBuffed{false}; // NOVO
    // --- animation state ---
    bool       m_moving{false};
    Direction4 m_moveDirection{Direction4::Down};
    int        m_walkFrame{0};
    float      m_walkTimer{0.0f};

    // --- pathfinding state ---
    std::vector<Vector2D> m_path;
    std::size_t           m_pathIndex{0};
    Vector2D              m_pathTarget{};
    bool                  m_hasPathTarget{false};
    bool                  m_returning{false};  ///< true => precisa voltar ao spawn

    void updateAnimation(float dt) noexcept;
    void setPatrolTarget(PatrolWaypoint waypoint) noexcept;
    void advancePatrolWaypoint() noexcept;

    // --- pathfinding helpers ---
    void clearPath() noexcept;
    bool ensurePathTo(const Vector2D& target, const PathFind& pf);
    void followPath();

    void patrol(float dt, const PathFind& pf);
    void chase(const Player& player, const PathFind& pf);
    void attack(Player& player, const CollisionManager& collisions);
};

#endif // GAME_ENEMY_HPP