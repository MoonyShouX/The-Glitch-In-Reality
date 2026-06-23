#ifndef PLAYER_HPP
#define PLAYER_HPP

#include <SFML/Graphics.hpp>
#include <vector>
#include "TileMap.hpp"
#include "Enemy.hpp"

struct AttackEffect {
    sf::Sprite sprite;
    sf::Vector2f direction;
    float speed;
    int currentFrame;
    float frameTimer;
    bool active;
    float distanceTraveled;
    float maxDistance;
};

class Player {
public:
    Player(const sf::Texture& idleTex, const sf::Texture& walkTex, const sf::Texture& attackTex, const sf::Texture& effectTex);

    void update(float deltaTime, sf::Vector2f mousePos, bool isStage2, bool isStage3, int stage3Phase, 
                const MapData& ruanganData, const MapData& lantaiData, const MapData& pintuData, 
                bool pintuTerkunci, const MapData* tembokPtr);
    
    void handleAttack(sf::Vector2f mousePos);
    void takeDamage(int amount, float screenShakeDuration = 0.4f);
    void reset(sf::Vector2f startPos);

    // Getters and Setters
    sf::Vector2f getPosition() const { return m_sprite.getPosition(); }
    void setPosition(sf::Vector2f pos) { m_sprite.setPosition(pos); }
    sf::FloatRect getGlobalBounds() const { return m_sprite.getGlobalBounds(); }
    
    int getHP() const { return m_hp; }
    void setHP(int hp) { m_hp = hp; }
    
    float getIframeTimer() const { return m_iframeTimer; }
    void decreaseIframeTimer(float amount) { m_iframeTimer -= amount; if (m_iframeTimer < 0.f) m_iframeTimer = 0.f; }
    void triggerIframe() { m_iframeTimer = iframeDuration; }

    float getScreenShakeTimer() const { return m_screenShakeTimer; }
    void setScreenShakeTimer(float val) { m_screenShakeTimer = val; }
    float getScreenShakeIntensity() const { return m_screenShakeIntensity; }
    void updateScreenShake(float deltaTime);

    bool isCurrentlyAttacking() const { return m_isAttacking; }
    bool isMoving() const { return m_isMoving; }
    
    std::vector<AttackEffect>& getActiveEffects() { return m_activeEffects; }
    
    const sf::Sprite& getSprite() const { return m_sprite; }
    sf::Sprite& getSpriteNonConst() { return m_sprite; }

    void draw(sf::RenderTarget& target) const;

private:
    sf::Sprite m_sprite;
    const sf::Texture& m_idleTexture;
    const sf::Texture& m_walkTexture;
    const sf::Texture& m_attackTexture;
    const sf::Texture& m_effectTexture;

    int m_hp;
    float m_speed;
    float m_iframeTimer;
    const float iframeDuration;

    float m_screenShakeTimer;
    float m_screenShakeIntensity;

    int m_currentFrame;
    float m_animTimer;
    
    bool m_facingRight;
    bool m_isMoving;
    bool m_wasMoving;
    bool m_isAttacking;

    std::vector<AttackEffect> m_activeEffects;

    static const int frameWidth = 96;
    static const int frameHeight = 84;
    static const int idleWalkColumns = 7;
    static const int attackColumns = 5;

    int effectFrameWidth;
    int effectFrameHeight;
};

#endif // PLAYER_HPP
