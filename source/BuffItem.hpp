#ifndef GAME_BUFFITEM_HPP
#define GAME_BUFFITEM_HPP

#include "Entity.hpp"
#include "Global.hpp"
#include "Vector2D.hpp"
#include <string>
#include "Player.hpp"

class Player;

enum class BuffType { HP, Speed, Damage };

class BuffItem : public Entity {
public:
    BuffType type{BuffType::HP};
    float bobTimer{0.0f}; // Para o item ficar "flutuando" um pouco

    BuffItem() {
        // Define o tamanho do item na colisão (menor que o player para ser mais justo)
        collision.halfExtents = {TILE_SIZE * 0.2f, TILE_SIZE * 0.2f};
    }

    void init(BuffType inType, Vector2D pos) {
        type = inType;
        body.position = pos;
        active = true;
    }

    void update(float dt) {
        if (!active) return;
        bobTimer += dt * 5.0f; // Velocidade da flutuação
    }

    [[nodiscard]] std::string getBuffText() const {
        switch (type) {
            case BuffType::HP:     return "+10 HP";
            case BuffType::Speed:  return "+10 Speed";
            case BuffType::Damage: return "+10 Damage";
        }
        return "";
    }

    void applyBuff(Player& player);
};

#endif // GAME_BUFFITEM_HPP