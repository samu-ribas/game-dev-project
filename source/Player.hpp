#ifndef PLAYER_HPP
#define PLAYER_HPP

#include "Entity.hpp"
//#include "Global.hpp"
#include "Projectile.hpp"
#include "Vector2D.hpp"

class Render;
class CollisionManager;
class TileMap;

namespace sf {
   class RenderWindow;
}

class Player : public Entity{
public:
    Player();

    float speed;
    float hp;

    void takeDamage(float amount) noexcept override;

    void input(const sf::RenderWindow& window);
    bool consumeShot(Vector2D& dir);
    void updateProjectiles(float dt, const CollisionManager& collisions, const TileMap& map);

    [[nodiscard]] const Projectile& projectileAt(int index) const;

private:
    void updateShotInput(const sf::RenderWindow& window);
    void createProjectile(const Vector2D& direction);
    bool mouseWasDown{false};
    bool shotRequested{false};
    Vector2D facing{0.f, 1.f};
    Projectile projectiles[MAX_PLAYER_PROJECTILES];
};
#endif //PLAYER_HPP
