#include "TileMap.hpp"
#include <iostream>
#include <fstream>
#include <climits>
#include <algorithm>
#include <cmath>

using json = nlohmann::json;

const float MAP_SCALE = 2.0f;

bool TileMap::load(const std::string& tilesetPath, sf::Vector2u tileSize, const std::vector<int>& tiles, unsigned int width, unsigned int height)
{
    if (!m_tileset.loadFromFile(tilesetPath))
        return false;

    m_vertices.clear();
    m_vertices.setPrimitiveType(sf::PrimitiveType::Triangles);
    m_vertices.resize(width * height * 6);

    for (unsigned int i = 0; i < width; ++i)
    {
        for (unsigned int j = 0; j < height; ++j)
        {
            int tileNumber = tiles[i + j * width];
            if (tileNumber < 0) continue;

            int tu = tileNumber % (m_tileset.getSize().x / tileSize.x);
            int tv = tileNumber / (m_tileset.getSize().x / tileSize.x);

            sf::Vertex* triangles = &m_vertices[(i + j * width) * 6];

            float x1 = i * tileSize.x * MAP_SCALE;
            float x2 = (i + 1) * tileSize.x * MAP_SCALE;
            float y1 = j * tileSize.y * MAP_SCALE;
            float y2 = (j + 1) * tileSize.y * MAP_SCALE;

            triangles[0].position = sf::Vector2f(x1, y1);
            triangles[1].position = sf::Vector2f(x2, y1);
            triangles[2].position = sf::Vector2f(x1, y2);
            triangles[3].position = sf::Vector2f(x2, y1);
            triangles[4].position = sf::Vector2f(x2, y2);
            triangles[5].position = sf::Vector2f(x1, y2);

            triangles[0].texCoords = sf::Vector2f(static_cast<float>(tu * tileSize.x), static_cast<float>(tv * tileSize.y));
            triangles[1].texCoords = sf::Vector2f(static_cast<float>((tu + 1) * tileSize.x), static_cast<float>(tv * tileSize.y));
            triangles[2].texCoords = sf::Vector2f(static_cast<float>(tu * tileSize.x), static_cast<float>((tv + 1) * tileSize.y));
            triangles[3].texCoords = sf::Vector2f(static_cast<float>((tu + 1) * tileSize.x), static_cast<float>(tv * tileSize.y));
            triangles[4].texCoords = sf::Vector2f(static_cast<float>((tu + 1) * tileSize.x), static_cast<float>((tv + 1) * tileSize.y));
            triangles[5].texCoords = sf::Vector2f(static_cast<float>(tu * tileSize.x), static_cast<float>((tv + 1) * tileSize.y));
        }
    }
    return true;
}

void TileMap::draw(sf::RenderTarget& target, sf::RenderStates states) const
{
    states.transform *= getTransform();
    states.texture = &m_tileset;
    target.draw(m_vertices, states);
}

MapData loadLayerFromJSON(const std::string& filename, const std::string& layerName) {
    MapData data;
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Gagal membuka file map: " << filename << std::endl;
        return data;
    }

    json root;
    file >> root;

    data.tileWidth  = root["tilewidth"];
    data.tileHeight = root["tileheight"];

    for (auto& layer : root["layers"]) {
        if (layer["name"] == layerName && layer["type"] == "tilelayer") {

            // --- Format biasa (non-infinite): ada field "data" langsung ---
            if (layer.contains("data")) {
                data.width  = layer["width"];
                data.height = layer["height"];
                for (int tileID : layer["data"]) {
                    data.tileArray.push_back(tileID - 1);
                }
            }
            // --- Format infinite: data ada di dalam "chunks" ---
            else if (layer.contains("chunks")) {
                // Hitung bounding box dari semua chunk
                int minX = INT_MAX, minY = INT_MAX, maxX = INT_MIN, maxY = INT_MIN;
                for (auto& chunk : layer["chunks"]) {
                    int cx = chunk["x"].get<int>();
                    int cy = chunk["y"].get<int>();
                    int cw = chunk["width"].get<int>();
                    int ch = chunk["height"].get<int>();
                    minX = std::min(minX, cx);
                    minY = std::min(minY, cy);
                    maxX = std::max(maxX, cx + cw);
                    maxY = std::max(maxY, cy + ch);
                }
                data.width  = (unsigned int)(maxX - minX);
                data.height = (unsigned int)(maxY - minY);
                // Isi semua dengan -1 (kosong)
                data.tileArray.assign(data.width * data.height, -1);

                // Masukkan data tiap chunk ke posisi yang benar
                for (auto& chunk : layer["chunks"]) {
                    int cx = chunk["x"].get<int>();
                    int cy = chunk["y"].get<int>();
                    int cw = chunk["width"].get<int>();
                    int localX = cx - minX;
                    int localY = cy - minY;
                    int i = 0;
                    for (int tileID : chunk["data"]) {
                        int lx = i % cw;
                        int ly = i / cw;
                        int gx = localX + lx;
                        int gy = localY + ly;
                        if (gx >= 0 && gx < (int)data.width && gy >= 0 && gy < (int)data.height) {
                            data.tileArray[gx + gy * data.width] = tileID - 1;
                        }
                        i++;
                    }
                }
            }
            break;
        }
    }
    return data;
}

bool isColliding(float futureX, float futureY, const MapData& ruangan, const MapData& lantai, const MapData& pintuLayer, bool pintuTerkunci, const MapData* tembok) {
    if (lantai.tileArray.empty()) return false;

    float scaledTileWidth = lantai.tileWidth * MAP_SCALE;
    float scaledTileHeight = lantai.tileHeight * MAP_SCALE;

    int gridX = static_cast<int>(futureX) / static_cast<int>(scaledTileWidth);
    int gridY = static_cast<int>(futureY) / static_cast<int>(scaledTileHeight);

    if (gridX < 0 || gridX >= static_cast<int>(lantai.width) || gridY < 0 || gridY >= static_cast<int>(lantai.height)) {
        return true; 
    }

    int tileIndex = gridX + gridY * lantai.width;

    int lantaiTileID = lantai.tileArray[tileIndex];
    if (lantaiTileID < 0) { 
        return true; 
    }

    if (tembok != nullptr && !tembok->tileArray.empty()) {
        int tembokTileID = tembok->tileArray[tileIndex];
        if (tembokTileID >= 0) {
            return true;
        }
    }

    if (!ruangan.tileArray.empty()) {
        int ruanganTileID = ruangan.tileArray[tileIndex];
        if (ruanganTileID >= 0 && ruanganTileID <= 5) return true; 
        if (ruanganTileID == 10 || ruanganTileID == 15 || ruanganTileID == 20 || 
            ruanganTileID == 25 || ruanganTileID == 30 || ruanganTileID == 35 || 
            ruanganTileID == 40 || ruanganTileID == 41 || ruanganTileID == 44 || ruanganTileID == 45) {
            return true; 
        }
    }

    if (!pintuLayer.tileArray.empty() && pintuTerkunci) {
        int pintuTileID = pintuLayer.tileArray[tileIndex];
        if (pintuTileID >= 0) { 
            return true;
        }
    }

    return false;
}

bool checkKeyPickup(float playerX, float playerY, const MapData& keyLayer) {
    if (keyLayer.tileArray.empty()) return false;

    float scaledTileWidth = keyLayer.tileWidth * MAP_SCALE;
    float scaledTileHeight = keyLayer.tileHeight * MAP_SCALE;

    int gridX = static_cast<int>(playerX) / scaledTileWidth;
    int gridY = static_cast<int>(playerY) / scaledTileHeight;

    if (gridX >= 0 && gridX < static_cast<int>(keyLayer.width) && gridY >= 0 && gridY < static_cast<int>(keyLayer.height)) {
        int tileIndex = gridX + gridY * keyLayer.width;
        if (keyLayer.tileArray[tileIndex] == 88) { 
            return true; 
        }
    }
    return false;
}

bool checkDoorEnter(float playerX, float playerY, const MapData& pintuLayer) {
    if (pintuLayer.tileArray.empty()) return false;

    float scaledTileWidth = pintuLayer.tileWidth * MAP_SCALE;
    float scaledTileHeight = pintuLayer.tileHeight * MAP_SCALE;

    float checkPoints[3] = { playerX, playerX + 40.0f, playerX - 40.0f };
    for (float cx : checkPoints) {
        int gridX = static_cast<int>(cx) / static_cast<int>(scaledTileWidth);
        int gridY = static_cast<int>(playerY) / static_cast<int>(scaledTileHeight);

        if (gridX >= 0 && gridX < static_cast<int>(pintuLayer.width) && gridY >= 0 && gridY < static_cast<int>(pintuLayer.height)) {
            int tileIndex = gridX + gridY * pintuLayer.width;
            if (pintuLayer.tileArray[tileIndex] >= 0) { 
                return true; 
            }
        }
    }
    return false;
}
