#include "MatrixRain.hpp"
#include <cstdlib>

MatrixRain::MatrixRain() {
    m_glitchWords = {
        "CODEX", "REALITY", "GLITCH", "ERROR", "WHO ARE YOU?", "SYSTEM", "FATAL", "REBOOT", "WHERE AM I?", "ARE WE SAFE?"
    };
}

void MatrixRain::init(const sf::Font& font) {
    m_columns.resize(cols);
    for (int i = 0; i < cols; i++) {
        m_columns[i].headY = (rand() % 1080) * -1.0f;
        m_columns[i].speed = 100.0f + (rand() % 150); 
        m_columns[i].length = 8 + (rand() % 12);
        m_columns[i].word = m_glitchWords[rand() % m_glitchWords.size()];
    }
    m_text = std::make_unique<sf::Text>(font, "", fontSize);
}

void MatrixRain::update(float deltaTime) {
    for (int i = 0; i < cols; i++) {
        m_columns[i].headY += m_columns[i].speed * deltaTime;
        if (m_columns[i].headY - (m_columns[i].length * fontSize) > 1080) {
            m_columns[i].headY = (rand() % 200) * -1.0f;
            m_columns[i].speed = 100.0f + (rand() % 150);
            m_columns[i].length = 8 + (rand() % 12);
            m_columns[i].word = m_glitchWords[rand() % m_glitchWords.size()]; 
        }
    }
}

void MatrixRain::draw(sf::RenderWindow& window) {
    if (!m_text) return;
    
    for (int i = 0; i < cols; i++) {
        float headRowPos = m_columns[i].headY / fontSize;
        for (int j = 0; j < rows; j++) {
            float diff = headRowPos - j;
            if (diff >= 0 && diff < m_columns[i].length) {
                int alpha = 255 - (int)((diff / m_columns[i].length) * 255);
                if (alpha < 0) alpha = 0;
                
                if (diff < 1.0f) {
                    m_text->setFillColor(sf::Color(200, 255, 200, static_cast<uint8_t>(alpha)));
                } else {
                    m_text->setFillColor(sf::Color(0, 255, 0, static_cast<uint8_t>(alpha)));
                }
                
                m_text->setString(std::string(1, m_columns[i].word[j % m_columns[i].word.length()]));
                m_text->setPosition({(float)(i * fontSize), (float)(j * fontSize)});
                window.draw(*m_text);
            }
        }
    }
}
