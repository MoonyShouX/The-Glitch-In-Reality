#include "Player.hpp"
#include <cmath>
#include <algorithm>

Player::Player(const sf::Texture& idleTex, const sf::Texture& walkTex, const sf::Texture& attackTex, const sf::Texture& effectTex)
    : m_sprite(idleTex)
    , m_idleTexture(idleTex)
    , m_walkTexture(walkTex)
    , m_attackTexture(attackTex)
    , m_effectTexture(effectTex)
    , m_hp(7)
    , m_speed(250.0f)
    , m_iframeTimer(0.0f)
    , iframeDuration(0.8f)
    , m_screenShakeTimer(0.0f)
    , m_screenShakeIntensity(0.0f)
    , m_currentFrame(0)
    , m_animTimer(0.0f)
    , m_facingRight(true)
    , m_isMoving(false)
    , m_wasMoving(false)
    , m_isAttacking(false)
{
    m_sprite.setOrigin({static_cast<float>(frameWidth) / 2.0f, static_cast<float>(frameHeight) / 2.0f});
    
    effectFrameWidth = m_effectTexture.getSize().x / 4;
    effectFrameHeight = m_effectTexture.getSize().y;
}

void Player::reset(sf::Vector2f startPos) {
    m_sprite.setPosition(startPos);
    m_sprite.setTexture(m_idleTexture);
    m_hp = 7;
    m_iframeTimer = 0.0f;
    m_screenShakeTimer = 0.0f;
    m_screenShakeIntensity = 0.0f;
    m_currentFrame = 0;
    m_animTimer = 0.0f;
    m_facingRight = true;
    m_isMoving = false;
    m_wasMoving = false;
    m_isAttacking = false;
    m_activeEffects.clear();
}

void Player::handleAttack(sf::Vector2f mousePos) {
    if (m_isAttacking) return;

    m_isAttacking = true;
    m_currentFrame = 0;
    m_animTimer = 0.0f;
    m_sprite.setTexture(m_attackTexture);
    
    if (mousePos.x >= m_sprite.getPosition().x) {
        m_facingRight = true;
    } else {
        m_facingRight = false;
    }

    sf::Vector2f playerPos = m_sprite.getPosition();
    sf::Vector2f dir = mousePos - playerPos;
    
    float len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
    if (len != 0) { 
        dir.x /= len; 
        dir.y /= len; 
    }

    AttackEffect newEffect{
        sf::Sprite(m_effectTexture), dir, 500.0f, 0, 0.0f, true, 0.0f, 600.0f                     
    };
    
    newEffect.sprite.setTextureRect(sf::IntRect({0, 0}, {effectFrameWidth, effectFrameHeight}));
    newEffect.sprite.setOrigin({static_cast<float>(effectFrameWidth) / 2.0f, static_cast<float>(effectFrameHeight) / 2.0f});
    newEffect.sprite.setPosition(playerPos);
    
    float angle = std::atan2(dir.y, dir.x) * 180.0f / 3.14159f;
    newEffect.sprite.setRotation(sf::degrees(angle));

    m_activeEffects.push_back(newEffect);
}

void Player::takeDamage(int amount, float screenShakeDuration) {
    m_hp -= amount;
    m_iframeTimer = iframeDuration;
    m_screenShakeTimer = screenShakeDuration;
}

void Player::updateScreenShake(float deltaTime) {
    if (m_screenShakeTimer > 0.f) {
        m_screenShakeTimer -= deltaTime;
        m_screenShakeIntensity = (m_screenShakeTimer / 0.4f) * 10.0f;
    } else {
        m_screenShakeIntensity = 0.f;
    }
}

void Player::update(float deltaTime, sf::Vector2f mousePos, bool isStage2, bool isStage3, int stage3Phase, 
                    const MapData& ruanganData, const MapData& lantaiData, const MapData& pintuData, 
                    bool pintuTerkunci, const MapData* tembokPtr) 
{
    // Update iframe and screenshake
    if (m_iframeTimer > 0.f) {
        m_iframeTimer -= deltaTime;
        if (m_iframeTimer < 0.f) m_iframeTimer = 0.f;
    }
    updateScreenShake(deltaTime);

    sf::Vector2f velocity({0.0f, 0.0f});
    m_isMoving = false;

    if (!m_isAttacking) {
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W)) { velocity.y -= 1.0f; m_isMoving = true; }
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S)) { velocity.y += 1.0f; m_isMoving = true; }
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A)) { velocity.x -= 1.0f; m_isMoving = true; m_facingRight = false; }
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D)) { velocity.x += 1.0f; m_isMoving = true; m_facingRight = true; }
        
        if (velocity.x != 0 || velocity.y != 0) {
            float len = std::sqrt(velocity.x * velocity.x + velocity.y * velocity.y);
            velocity.x /= len; 
            velocity.y /= len;
        }

        float currentSpeed = m_speed;
        if ((isStage2 || isStage3) && m_isMoving &&
            (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LShift) ||
             sf::Keyboard::isKeyPressed(sf::Keyboard::Key::RShift))) {
            currentSpeed = m_speed * 1.85f;
        }
        if (isStage3 && stage3Phase == 1) {
            currentSpeed = m_speed * 0.45f;
        }

        float futureX = m_sprite.getPosition().x + (velocity.x * currentSpeed * deltaTime);
        float futureY = m_sprite.getPosition().y + (velocity.y * currentSpeed * deltaTime);

        bool doorCollisionFlag = pintuTerkunci;
        if (isStage2) doorCollisionFlag = false;

        if (!isColliding(futureX, futureY, ruanganData, lantaiData, pintuData, doorCollisionFlag, tembokPtr)) {
            m_sprite.move({velocity.x * currentSpeed * deltaTime, velocity.y * currentSpeed * deltaTime});
        }

        // Texture switching for walk/idle
        if (m_isMoving && !m_wasMoving) {
            m_sprite.setTexture(m_walkTexture);
            m_currentFrame = 0;
            m_animTimer = 0.0f;
        } else if (!m_isMoving && m_wasMoving) {
            m_sprite.setTexture(m_idleTexture);
            m_currentFrame = 0;
            m_animTimer = 0.0f;
        }
    }
    m_wasMoving = m_isMoving;

    // Sprite Animation
    m_animTimer += deltaTime;
    if (m_animTimer >= 0.1f) {
        m_animTimer = 0.0f;
        if (m_isAttacking) {
            m_currentFrame++; 
            if (m_currentFrame >= attackColumns) {
                m_isAttacking = false; 
                m_currentFrame = 0;    
                if (m_isMoving) {
                    m_sprite.setTexture(m_walkTexture);
                } else {
                    m_sprite.setTexture(m_idleTexture);
                }
            }
        } else {
            m_currentFrame = (m_currentFrame + 1) % idleWalkColumns; 
        }
    }
    m_sprite.setTextureRect(sf::IntRect({m_currentFrame * frameWidth, 0}, {frameWidth, frameHeight}));
    if (m_facingRight) {
        m_sprite.setScale({1.0f, 1.0f}); 
    } else {
        m_sprite.setScale({-1.0f, 1.0f});
    }

    // Update Projectiles (Attack Effects)
    for (auto& eff : m_activeEffects) {
        if (!eff.active) continue;

        float moveStepX = eff.direction.x * eff.speed * deltaTime;
        float moveStepY = eff.direction.y * eff.speed * deltaTime;
        float moveDist = std::sqrt(moveStepX * moveStepX + moveStepY * moveStepY);

        float futureEffX = eff.sprite.getPosition().x + moveStepX;
        float futureEffY = eff.sprite.getPosition().y + moveStepY;

        bool effCollision = pintuTerkunci;
        if (isStage2) effCollision = false;

        if (isColliding(futureEffX, futureEffY, ruanganData, lantaiData, pintuData, effCollision, tembokPtr)) {
            eff.active = false; 
        } else {
            eff.sprite.move({moveStepX, moveStepY});
            eff.distanceTraveled += moveDist;
        }
        
        eff.frameTimer += deltaTime;
        if (eff.frameTimer >= 0.15f) { 
            eff.frameTimer = 0.0f;
            if (eff.currentFrame < 3) {
                eff.currentFrame++;
                eff.sprite.setTextureRect(sf::IntRect({eff.currentFrame * effectFrameWidth, 0}, {effectFrameWidth, effectFrameHeight}));
            }
        }

        float maxScaleMult = 2.5f; 
        float currentScale = 1.0f + (eff.distanceTraveled / eff.maxDistance) * (maxScaleMult - 1.0f);
        eff.sprite.setScale({currentScale, currentScale});
        if (eff.distanceTraveled >= eff.maxDistance) { 
            eff.active = false; 
        }
    }

    // Clean up inactive effects
    m_activeEffects.erase(std::remove_if(m_activeEffects.begin(), m_activeEffects.end(), 
        [](const AttackEffect& e){ return !e.active; }), m_activeEffects.end());
}

void Player::draw(sf::RenderTarget& target) const {
    target.draw(m_sprite);
    for (const auto& eff : m_activeEffects) {
        if (eff.active) {
            target.draw(eff.sprite);
        }
    }
}
