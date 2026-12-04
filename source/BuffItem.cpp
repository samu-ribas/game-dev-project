#include "BuffItem.hpp"

void BuffItem::applyBuff(Player& player) {
    switch (type) {
        case BuffType::HP:
            player.hp += 10.0f;
            break;
        case BuffType::Speed:
            player.speed += 10.0f;
            break;
        case BuffType::Damage:
            player.damage += 10.0f;
            break;
    }
}