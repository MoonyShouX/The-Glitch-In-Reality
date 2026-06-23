#include "Enemy.hpp"

Enemy::Enemy(const sf::Texture& texture) 
    : sprite(texture), moveTimer(0.f), shootTimer(0.f), hp(1), active(true) {}

EnemyProjectile::EnemyProjectile(const sf::Texture& texture) 
    : sprite(texture), speed(350.f), active(true) {}
