#include "Enemy.hpp"

#include "CollisionManager.hpp"
#include "PathFind.hpp"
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

// ------------------------- construtor / dano ------------------------------

Enemy::Enemy()
    : speed(DEFAULT_ENEMY_SPEED)
    , hp(DEFAULT_PLAYER_HP)
    , damage(ENEMY_ATTACK_DAMAGE)
    , enemyTree(
        Selector(
            Sequence(Condition(PLAYER_CLOSE),   Action("Attack")),
            Sequence(Condition(PLAYER_VISIBLE), Action("Chase")),
            Action("Patrol")))
{
    id = INITIAL_ENTITY_ID;
    collision.halfExtents = {TILE_SIZE * 0.35f, TILE_SIZE * 0.35f};
}

void Enemy::applyRageBuff()
{
    if (m_isBuffed) return; // Evita aplicar duas vezes

    m_isBuffed = true;
    speed = ENEMY_BUFFED_SPEED;
    damage = ENEMY_BUFFED_DAMAGE;
    visionRadius = ENEMY_BUFFED_VISION;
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

// ------------------------------ spawn -------------------------------------

void Enemy::spawnEnemies(Enemy* enemies, int count, const TileMap& map, unsigned seed)
{
    if (!enemies || count <= 0)
        return;

    std::mt19937 rng(seed);
    for (int i = 0; i < count; ++i) {
        int col = 0;
        int row = 0;
        map.randomEmptyCell(col, row, rng);

        enemies[i].active             = true;
        enemies[i].hp                 = DEFAULT_PLAYER_HP;
        enemies[i].speed              = DEFAULT_ENEMY_SPEED;  // NOVO
        enemies[i].damage             = ENEMY_ATTACK_DAMAGE;  // NOVO
        enemies[i].visionRadius       = DEFAULT_VISION_RADIUS; // NOVO
        enemies[i].m_isBuffed         = false;                // NOVO
        enemies[i].id                 = INITIAL_ENTITY_ID + i;
        enemies[i].body.position      = map.toWorld(col, row);
        enemies[i].body.velocity      = {0.0f, 0.0f};
        enemies[i].body.acceleration  = {0.0f, 0.0f};
        enemies[i].m_spawnPosition    = enemies[i].body.position;
        enemies[i].m_patrolWaypoint   = PatrolWaypoint::XOffset;
        enemies[i].m_patrolWaypointTime = 0.0f;
        enemies[i].m_attackCooldown   = 0.0f;
        enemies[i].m_attacking        = false;
        enemies[i].m_moving           = false;
        enemies[i].m_moveDirection    = Direction4::Down;
        enemies[i].m_walkFrame        = 0;
        enemies[i].m_walkTimer        = 0.0f;
        enemies[i].m_returning        = false;
        enemies[i].clearPath();
        enemies[i].setPatrolTarget(PatrolWaypoint::XOffset);
    }
}

// --------------------------- patrulha normal ------------------------------

void Enemy::setPatrolTarget(PatrolWaypoint waypoint) noexcept
{
    m_patrolWaypoint = waypoint;
    const float offset = ENEMY_PATROL_OFFSET_TILES * TILE_SIZE;

    switch (waypoint) {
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

// ------------------------- pathfinding helpers ----------------------------

void Enemy::clearPath() noexcept
{
    m_path.clear();
    m_pathIndex    = 0;
    m_hasPathTarget = false;
}

bool Enemy::ensurePathTo(const Vector2D& target, const PathFind& pf)
{
    const float tol = TILE_SIZE * 0.5f;
    const bool targetMoved =
        !m_hasPathTarget || !m_pathTarget.equals(target, tol);
    const bool pathExhausted =
        m_path.empty() || m_pathIndex >= m_path.size();

    if (!targetMoved && !pathExhausted)
        return true;

    m_path          = pf.findPath(body.position, target);
    m_pathIndex     = 0;
    m_pathTarget    = target;
    m_hasPathTarget = true;
    return !m_path.empty();
}

void Enemy::followPath()
{
    // Avança waypoints já atingidos (ou ultrapassados).
    while (m_pathIndex < m_path.size()) {
        const Vector2D toWp = m_path[m_pathIndex] - body.position;
        const float distSq  = toWp.length_squared();

        bool advance =
            distSq <= ENEMY_PATROL_TARGET_EPSILON * ENEMY_PATROL_TARGET_EPSILON;

        if (!advance && m_pathIndex + 1 < m_path.size()) {
            const Vector2D dir = m_path[m_pathIndex + 1] - m_path[m_pathIndex];
            if (toWp.dot(dir) <= 0.0f)
                advance = true; // já passou pelo waypoint
        }

        if (!advance) break;
        ++m_pathIndex;
    }

    if (m_pathIndex >= m_path.size()) {
        body.velocity = {0.0f, 0.0f};
        return;
    }

    const Vector2D toWp = m_path[m_pathIndex] - body.position;
    if (toWp.length_squared() > EPSILON * EPSILON)
        body.velocity = toWp.normalized() * speed;
    else
        body.velocity = {0.0f, 0.0f};
}

// ------------------------- comportamentos ---------------------------------

void Enemy::patrol(float dt, const PathFind& pf)
{
    // Fase 1: retornando ao spawn — usa A*.
    if (m_returning) {
        const float tol = TILE_SIZE * 0.5f;
        const Vector2D toSpawn = m_spawnPosition - body.position;

        if (toSpawn.length_squared() <= tol * tol) {
            m_returning = false;
            clearPath();
            setPatrolTarget(PatrolWaypoint::XOffset);
            m_patrolWaypointTime = 0.0f;
            body.velocity = {0.0f, 0.0f};
            return;
        }

        if (!ensurePathTo(m_spawnPosition, pf)) {
            body.velocity = {0.0f, 0.0f};
            return;
        }
        followPath();
        return;
    }

    // Fase 2: patrulha normal (movimento direto, como no original).
    m_patrolWaypointTime += dt;
    const Vector2D toTarget = m_patrolTarget - body.position;
    const float distance    = toTarget.length();

    if (distance <= ENEMY_PATROL_TARGET_EPSILON ||
        m_patrolWaypointTime >= ENEMY_PATROL_WAYPOINT_TIMEOUT) {
        advancePatrolWaypoint();
        body.velocity = {0.0f, 0.0f};
        return;
    }

    body.velocity = toTarget.normalized() * speed;
}

void Enemy::chase(const Player& player, const PathFind& pf)
{
    const Vector2D target  = player.body.position;
    const Vector2D toPlayer = target - body.position;
    const float distSq     = toPlayer.length_squared();

    // Já estamos colados (≤ 1 tile): movimento direto evita A* trivial.
    if (distSq <= TILE_SIZE * TILE_SIZE) {
        clearPath();
        if (distSq > EPSILON * EPSILON)
            body.velocity = toPlayer.normalized() * speed;
        else
            body.velocity = {0.0f, 0.0f};
        return;
    }

    if (!ensurePathTo(target, pf) || m_path.empty()) {
        // Sem caminho: cai para movimento direto (como antes).
        if (distSq > EPSILON * EPSILON)
            body.velocity = toPlayer.normalized() * speed;
        else
            body.velocity = {0.0f, 0.0f};
        return;
    }

    followPath();
}

void Enemy::attack(Player& player, const CollisionManager& collisions)
{
    body.velocity = {0.0f, 0.0f};
    if (m_attackCooldown > 0.0f || !player.active ||
        !collisions.checkCollision(*this, player)) {
        return;
    }

     player.takeDamage(damage); 
    m_attackCooldown = ENEMY_ATTACK_COOLDOWN;
    m_attacking = true;

    // TODO: quando a animação estiver pronta, trocar o retângulo do sprite.
}

// ------------------------------ animação ----------------------------------

void Enemy::updateAnimation(float dt) noexcept
{
    m_moving = body.velocity.length_squared() > EPSILON * EPSILON;

    if (m_moving) {
        m_moveDirection = directionFromVector(body.velocity.x, body.velocity.y);
        m_walkTimer += dt;
        while (m_walkTimer >= ENEMY_WALK_FRAME_TIME) {
            m_walkTimer -= ENEMY_WALK_FRAME_TIME;
            m_walkFrame = (m_walkFrame + 1) % ENEMY_WALK_FRAMES;
        }
    } else {
        m_walkTimer = 0.0f;
        m_walkFrame = 0;
    }
}

EnemyAnimState Enemy::animState() const noexcept
{
    EnemyAnimState s;
    s.direction = m_moveDirection;
    s.frame     = m_moving ? m_walkFrame : 0;
    s.moving    = m_moving;
    return s;
}

// ------------------------------ update ------------------------------------

void Enemy::update(float dt, Player& player, const CollisionManager& collisions, const TileMap& map)
{
    if (dt <= 0.0f || !active)
        return;

    m_attackCooldown = MAX(0.0f, m_attackCooldown - dt);
    m_attacking = false;

    // CORREÇÃO: Evita o crash do CollisionManager com raios de visão gigantes
    bool playerVisible = false;
    if (visionRadius > 500.0f) {
        // Se o raio for muito grande (buff de fúria), checa a distância direta.
        // Isso evita que o findInRadius calcule índices fora da grade de colisão.
        const Vector2D toPlayer = player.body.position - body.position;
        playerVisible = player.active && (toPlayer.length_squared() <= visionRadius * visionRadius);
    } else {
        // Comportamento normal (raio pequeno)
        std::vector<const Entity*> nearbyEntities;
        collisions.findInRadius(body.position, visionRadius, nearbyEntities, this);
        playerVisible = player.active && contains(nearbyEntities, &player);
    }

    const bool playerClose =
        playerVisible && collisions.checkCollision(*this, player);

    const BTContext context{
        {PLAYER_CLOSE,   playerClose   ? 1 : 0},
        {PLAYER_VISIBLE, playerVisible ? 1 : 0}
    };

    const std::string command = enemyTree.tick(context);

    if (command == "Attack") {
        m_returning = true;
        attack(player, collisions);
    } else {
        const PathFind pathFinder(map.data(), map.width(), map.height());

        if (command == "Chase") {
            m_returning = true;
            chase(player, pathFinder);
        } else {
            patrol(dt, pathFinder);
        }
    }

    updateAnimation(dt);
    collisions.moveAndSlide(*this, map, dt);
}