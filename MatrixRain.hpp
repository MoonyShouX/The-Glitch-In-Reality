#ifndef MATRIXRAIN_HPP
#define MATRIXRAIN_HPP

#include <SFML/Graphics.hpp>
#include <vector>
#include <string>
#include <memory>

struct MatrixColumn {
    float headY;      
    float speed;      
    int length;       
    std::string word; 
};

class MatrixRain {
public:
    MatrixRain();
    void init(const sf::Font& font);
    void update(float deltaTime);
    void draw(sf::RenderWindow& window);

private:
    static constexpr int fontSize = 20;
    static constexpr int cols = 1920 / fontSize + 1; 
    static constexpr int rows = 1080 / fontSize + 1; 

    std::vector<MatrixColumn> m_columns;
    std::vector<std::string> m_glitchWords;
    std::unique_ptr<sf::Text> m_text;
};

#endif // MATRIXRAIN_HPP
