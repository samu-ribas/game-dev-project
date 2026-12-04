#ifndef PLAYER_HPP
#define PLAYER_HPP

#include "Entity.hpp"
#include "Global.hpp"
#include "Projectile.hpp"
#include "Vector2D.hpp"

class Render;
class CollisionManager;
class TileMap;

namespace sf {
   class RenderWindow;
}

/// What the renderer needs to know to pick the player's sprite this frame.
struct PlayerAnimState {
    Direction4 direction{Direction4::Down};  ///< Walk direction (last one used when standing).
    int        frame{0};                     ///< Walk frame, 0 .. PLAYER_WALK_FRAMES-1.
    bool       moving{false};
};

class Player : public Entity{
public:
    Player();

    float speed;
    float hp;
    float visionRadius{DEFAULT_VISION_PLAYER};
    float damage{PLAYER_PROJECTILE_DAMAGE};

    void takeDamage(float amount) noexcept override;

    void input(const sf::RenderWindow& window);
    bool consumeShot(Vector2D& dir);
    void updateProjectiles(float dt, const CollisionManager& collisions, const TileMap& map);

    /// Advances the walk cycle. Call once per update step.
    void updateAnimation(float dt) noexcept;
    [[nodiscard]] PlayerAnimState animState() const noexcept;

    /// Brings the player back to life at @p position (full hp, no projectiles in flight).
    void reset(const Vector2D& position);

    [[nodiscard]] const Projectile& projectileAt(int index) const;
    [[nodiscard]] float getPendingDamage() const noexcept { return m_pendingDamageText; }
    float consumePendingDamageText() noexcept;

private:
    void updateShotInput(const sf::RenderWindow& window);
    void createProjectile(const Vector2D& direction);

    bool mouseWasDown{false};
    bool shotRequested{false};
    Vector2D facing{0.f, 1.f};
    Projectile projectiles[MAX_PLAYER_PROJECTILES];

    // --- animation state ---------------------------------------------------
    bool       m_moving{false};
    Direction4 m_moveDirection{Direction4::Down};
    int        m_walkFrame{0};
    float      m_walkTimer{0.0f};

     float m_pendingDamageText{0.0f}; // NOVO
};
#endif //PLAYER_HPP
