#ifndef ENEMY_HPP
#define ENEMY_HPP

#include <SFML/Graphics.hpp>

class Enemy {
public:
    sf::Sprite sprite;
    sf::Vector2f direction;
    float moveTimer;
    float shootTimer;
    int hp;
    bool active;

    Enemy(const sf::Texture& texture);
};

class EnemyProjectile {
public:
    sf::Sprite sprite;
    sf::Vector2f direction;
    float speed;
    bool active;

    EnemyProjectile(const sf::Texture& texture);
};

#endif // ENEMY_HPP
