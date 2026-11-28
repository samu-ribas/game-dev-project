#include "Enemy.hpp"

#include "CollisionManager.hpp"
#include "Player.hpp"
#include "TileMap.hpp"

#include <random>
#include <vector>

namespace {
    template <typename Container, typename T>
    inline bool contains(const Container& c, const T& value) {
        for (const auto& item : c) {
            if (item == value) return true;
        }
        return false;
    }
}

Enemy::Enemy()
    : speed(DEFAULT_ENEMY_SPEED)
    , hp(DEFAULT_PLAYER_HP)
    , enemyTree(
        Selector(
            Sequence(Condition(PLAYER_CLOSE), Action("Attack")),
            Sequence(Condition(PLAYER_VISIBLE), Action("Chase")),
            Action("Patrol")))
{
    id = INITIAL_ENTITY_ID;
    collision.halfExtents = {TILE_SIZE * 0.35f, TILE_SIZE * 0.35f};
}

void Enemy::takeDamage(float amount) noexcept
{
    if (!active || amount <= 0.0f) {
        return;
    }

    hp -= amount;
    if (hp <= 0.0f) {
        hp = 0.0f;
        active = false;
        body.velocity = {0.0f, 0.0f};
    }
}

void Enemy::spawnEnemies(Enemy* enemies, int count, const TileMap& map, unsigned seed)
{
    if (!enemies || count <= 0)
        return;

    std::mt19937 rng(seed);
    for(int i = 0; i < count; ++i){
        int col = 0;
        int row = 0;
        map.randomEmptyCell(col, row, rng);

        enemies[i].active = true;
        enemies[i].hp = DEFAULT_PLAYER_HP;
        enemies[i].id = INITIAL_ENTITY_ID + i;
        enemies[i].body.position = map.toWorld(col, row);
        enemies[i].body.velocity = {0.0f, 0.0f};
        enemies[i].body.acceleration = {0.0f, 0.0f};
        enemies[i].m_spawnPosition = enemies[i].body.position;
        enemies[i].m_patrolWaypoint = PatrolWaypoint::XOffset;
        enemies[i].m_patrolWaypointTime = 0.0f;
        enemies[i].m_attackCooldown = 0.0f;
        enemies[i].m_attacking = false;
        enemies[i].setPatrolTarget(PatrolWaypoint::XOffset);
    }
}

void Enemy::setPatrolTarget(PatrolWaypoint waypoint) noexcept
{
    m_patrolWaypoint = waypoint;
    const float offset = ENEMY_PATROL_OFFSET_TILES * TILE_SIZE;

    switch(waypoint){
        case PatrolWaypoint::XOffset:
            m_patrolTarget = {m_spawnPosition.x + offset, m_spawnPosition.y};
            break;
        case PatrolWaypoint::YOffset:
            m_patrolTarget = {m_spawnPosition.x, m_spawnPosition.y + offset};
            break;
        case PatrolWaypoint::Spawn:
            m_patrolTarget = m_spawnPosition;
            break;
    }
}

void Enemy::advancePatrolWaypoint() noexcept
{
    switch (m_patrolWaypoint) {
    case PatrolWaypoint::XOffset:
        setPatrolTarget(PatrolWaypoint::YOffset);
        break;
    case PatrolWaypoint::YOffset:
        setPatrolTarget(PatrolWaypoint::Spawn);
        break;
    case PatrolWaypoint::Spawn:
        setPatrolTarget(PatrolWaypoint::XOffset);
        break;
    }

    m_patrolWaypointTime = 0.0f;
}

void Enemy::patrol(float dt)
{
    m_patrolWaypointTime += dt;
    const Vector2D toTarget = m_patrolTarget - body.position;
    const float distance = toTarget.length();

    // A blocked waypoint must not leave the enemy stuck against a wall.
    if (distance <= ENEMY_PATROL_TARGET_EPSILON ||
        m_patrolWaypointTime >= ENEMY_PATROL_WAYPOINT_TIMEOUT) {
        advancePatrolWaypoint();
        body.velocity = {0.0f, 0.0f};
        return;
    }

    body.velocity = toTarget.normalized() * speed;
}

void Enemy::chase(const Player& player)
{
    const Vector2D toPlayer = player.body.position - body.position;
    if (toPlayer.length_squared() <= EPSILON * EPSILON) {
        body.velocity = {0.0f, 0.0f};
        return;
    }

    // Deliberately direct movement: pathfinding is not used yet.
    body.velocity = toPlayer.normalized() * speed;
}

void Enemy::attack(Player& player, const CollisionManager& collisions)
{
    body.velocity = {0.0f, 0.0f};
    if (m_attackCooldown > 0.0f || !player.active ||
        !collisions.checkCollision(*this, player)) {
        return;
    }

    player.takeDamage(ENEMY_ATTACK_DAMAGE);
    m_attackCooldown = ENEMY_ATTACK_COOLDOWN;
    m_attacking = true;

    // TODO: quando a animação estiver pronta, trocar o retângulo do sprite:
    // enemySprite.setTextureRect(attackFrame);
}

void Enemy::update(float dt, Player& player, const CollisionManager& collisions, const TileMap& map)
{
    if(dt <= 0.0f || !active)
        return;

    m_attackCooldown = MAX(0.0f, m_attackCooldown - dt);
    m_attacking = false;

    std::vector<const Entity*> nearbyEntities;
    collisions.findInRadius(body.position, DEFAULT_VISION_RADIUS, nearbyEntities, this);
    const bool playerVisible = player.active && contains(nearbyEntities, &player);
    const bool playerClose = playerVisible && collisions.checkCollision(*this, player);

    const BTContext context{
        {PLAYER_CLOSE, playerClose ? 1 : 0},
        {PLAYER_VISIBLE, playerVisible ? 1 : 0}
    };

    const std::string command = enemyTree.tick(context);
    if (command == "Attack") {
        attack(player, collisions);
    } else if (command == "Chase") {
        chase(player);
    } else {
        patrol(dt);
    }

    collisions.moveAndSlide(*this, map, dt);
}
