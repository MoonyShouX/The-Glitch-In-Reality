#ifndef TILEMAP_HPP
#define TILEMAP_HPP

#include <SFML/Graphics.hpp>
#include <vector>
#include <string>
#include "json.hpp"

extern const float MAP_SCALE;

struct MapData {
    std::vector<int> tileArray;
    unsigned int width = 0;
    unsigned int height = 0;
    unsigned int tileWidth = 0;
    unsigned int tileHeight = 0;
};

class TileMap : public sf::Drawable, public sf::Transformable {
public:
    bool load(const std::string& tilesetPath, sf::Vector2u tileSize, const std::vector<int>& tiles, unsigned int width, unsigned int height);

private:
    void draw(sf::RenderTarget& target, sf::RenderStates states) const override;

    sf::VertexArray m_vertices;
    sf::Texture m_tileset;
};

// Map helper functions
MapData loadLayerFromJSON(const std::string& filename, const std::string& layerName);

bool isColliding(float futureX, float futureY, 
                 const MapData& ruangan, 
                 const MapData& lantai, 
                 const MapData& pintuLayer, 
                 bool pintuTerkunci, 
                 const MapData* tembok = nullptr);

bool checkKeyPickup(float playerX, float playerY, const MapData& keyLayer);

bool checkDoorEnter(float playerX, float playerY, const MapData& pintuLayer);

#endif // TILEMAP_HPP
