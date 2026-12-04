#include "Player.hpp"
#include "Render.hpp"
#include "CollisionManager.hpp"
#include <SFML/Window.hpp>
#include <cassert>

Player::Player() : speed(DEFAULT_PLAYER_SPEED)
                 , hp(DEFAULT_PLAYER_HP){
    id = PLAYER_ID;
    collision.halfExtents = { TILE_SIZE * 0.35f, TILE_SIZE * 0.35f };
}

void Player::takeDamage(float amount) noexcept
{
    if (!active || amount <= 0.0f) return;

    hp -= amount;
    m_pendingDamageText += amount; // Acumula o dano para mostrar depois

    if (hp <= 0.0f) {
        hp = 0.0f;
        active = false;
    }
}

// NOVO: Retorna o dano acumulado e zera o contador
float Player::consumePendingDamageText() noexcept
{
    float val = m_pendingDamageText;
    m_pendingDamageText = 0.0f;
    return val;
}

void Player::input(const sf::RenderWindow& window)
{
    Vector2D dir{ 0.0f, 0.0f };

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A)) {
        dir.x -= 1.0f;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D)) {
        dir.x += 1.0f;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W)) {
        dir.y -= 1.0f;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S)) {
        dir.y += 1.0f;
    }

    m_moving = (dir.x != 0.0f || dir.y != 0.0f);
    if (m_moving) {
        dir.normalize();
        facing = dir;
        m_moveDirection = directionFromVector(dir.x, dir.y);
    }
    body.velocity = dir * speed;
    updateShotInput(window);
}

void Player::updateShotInput(const sf::RenderWindow& window)
{
    const bool mouseDown = sf::Mouse::isButtonPressed(sf::Mouse::Button::Left);
    if (mouseDown && !mouseWasDown) {
        const sf::Vector2i pixelPos = sf::Mouse::getPosition(window);
        const sf::Vector2f worldPos = window.mapPixelToCoords(pixelPos);
        const Vector2D toCursor{worldPos.x - body.position.x,
                                worldPos.y - body.position.y};

        if (toCursor.length_squared() > EPSILON * EPSILON) {
            facing = toCursor.normalized();
            shotRequested = true;
        }
    }
    mouseWasDown = mouseDown;
}

bool Player::consumeShot(Vector2D& dir)
{
    if(!shotRequested)
        return false;
    shotRequested = false;
    dir = facing;
    return true;
}

void Player::updateProjectiles(float dt, const CollisionManager& collisions, const TileMap& map)
{
    if(dt <= 0.0f)
        return;

    for(int i = 0; i < MAX_PLAYER_PROJECTILES; ++i)
        collisions.updateProjectile(projectiles[i], map, dt, this);

    Vector2D shotDirection;
    if (consumeShot(shotDirection))
        createProjectile(shotDirection);
}

const Projectile& Player::projectileAt(int index) const
{
    assert(index >= 0 && index < MAX_PLAYER_PROJECTILES);
    return projectiles[index];
}

void Player::createProjectile(const Vector2D& direction)
{
    const Vector2D spawnPosition = body.position + direction * (collision.halfExtents.x + BULLET_RADIUS + EPSILON);

    for (int i = 0; i < MAX_PLAYER_PROJECTILES; ++i) {
        if (!projectiles[i].active) {
            projectiles[i].launch(spawnPosition, direction);
            return;
        }
    }
}

// --- Animation ---------------------------------------------------------------

void Player::updateAnimation(float dt) noexcept
{
    if (dt <= 0.0f)
        return;

    if (m_moving) {
        m_walkTimer += dt;
        while (m_walkTimer >= PLAYER_WALK_FRAME_TIME) {
            m_walkTimer -= PLAYER_WALK_FRAME_TIME;
            m_walkFrame = (m_walkFrame + 1) % PLAYER_WALK_FRAMES;
        }
    } else {
        // Standing: first walk frame of the last direction.
        m_walkTimer = 0.0f;
        m_walkFrame = 0;
    }
}

PlayerAnimState Player::animState() const noexcept
{
    PlayerAnimState s;
    s.direction = m_moveDirection;
    s.frame     = m_moving ? m_walkFrame : 0;
    s.moving    = m_moving;
    return s;
}

void Player::reset(const Vector2D& position)
{
    hp     = DEFAULT_PLAYER_HP;
    active = true;
    body.position     = position;
    body.velocity     = {0.0f, 0.0f};
    body.acceleration = {0.0f, 0.0f};

    for (int i = 0; i < MAX_PLAYER_PROJECTILES; ++i)
        projectiles[i].deactivate();

    // The click that pressed "Play" may still be held: treat it as already
    // consumed so it does not fire a shot on the first frame.
    mouseWasDown  = true;
    shotRequested = false;
    facing        = {0.0f, 1.0f};

    m_moving        = false;
    m_moveDirection = Direction4::Down;
    m_walkFrame     = 0;
    m_walkTimer     = 0.0f;
}
