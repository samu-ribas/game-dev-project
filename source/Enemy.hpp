#ifndef GAME_ENEMY_HPP
#define GAME_ENEMY_HPP

#include "BehaviorTree.hpp"
#include "Entity.hpp"

class CollisionManager;
class Player;
class TileMap;

/** Enemy actor controlled by a stateless behavior tree. */
class Enemy : public Entity {
public:
    Enemy();

    float speed;
    float hp;

    void takeDamage(float amount) noexcept override;

    /** Places enemies on random empty cells. Repeated positions are allowed. */
    static void spawnEnemies(Enemy* enemies, int count, const TileMap& map,
                             unsigned seed);

    /// Ticks the tree, performs the chosen action and moves safely.
    void update(float dt, Player& player, const CollisionManager& collisions,
                const TileMap& map);

    [[nodiscard]] bool isAttacking() const noexcept { return m_attacking; }

    BehaviorTree enemyTree;

private:
    enum class PatrolWaypoint { XOffset, YOffset, Spawn };

    Vector2D m_spawnPosition{};
    Vector2D m_patrolTarget{};
    PatrolWaypoint m_patrolWaypoint{PatrolWaypoint::XOffset};
    float m_patrolWaypointTime{0.0f};
    float m_attackCooldown{0.0f};
    bool m_attacking{false};

    void setPatrolTarget(PatrolWaypoint waypoint) noexcept;
    void advancePatrolWaypoint() noexcept;
    void patrol(float dt);
    void chase(const Player& player);
    void attack(Player& player, const CollisionManager& collisions);
};

#endif // GAME_ENEMY_HPP
