#ifndef GAME_HPP
#define GAME_HPP

#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include <SFML/System.hpp>
#include <SFML/Audio.hpp>
#include <vector>
#include <string>
#include <memory>
#include <optional>

#include "TileMap.hpp"
#include "MatrixRain.hpp"
#include "Enemy.hpp"
#include "Player.hpp"

enum GameState { MENU, WARNING1, WARNING2, NARRATIVE, FADETOPLAY, PLAYING, CUTSCENE, SETTINGS, STAGE1_START, STAGE2_START, STAGE3_START, JUMPSCARE, VICTORY };
enum DisplayMode { FULLSCREEN, BORDERLESS, WINDOWED };

class Game {
public:
    Game();
    void run();

private:
    void processEvents();
    void update(float deltaTime);
    void render();

    void initUI();
    void applyDisplayMode(DisplayMode mode);
    void loadStage(int stageNum);
    void spawnEnemyAttempt();
    void resetGame();

    // Window & View
    sf::RenderWindow m_window;
    DisplayMode m_displayMode;
    sf::View m_gameView;
    sf::View m_uiView;

    // Assets (Textures, Font)
    sf::Texture m_idleTexture;
    sf::Texture m_walkTexture;
    sf::Texture m_attackTexture;
    sf::Texture m_effectTexture;
    sf::Texture m_enemyTexture;
    sf::Texture m_enemyParticleTexture;
    sf::Texture m_keyItemTexture;
    sf::Texture m_ghostTexture;
    sf::Texture m_bossTexture;
    sf::Font m_mainFont;

    // Entity Objects
    std::unique_ptr<Player> m_player;
    std::unique_ptr<sf::Sprite> m_droppedKey;
    std::unique_ptr<sf::Sprite> m_ghostSprite;
    std::unique_ptr<sf::Sprite> m_bossSprite;
    std::unique_ptr<sf::Sprite> m_jumpscareSprite;

    // Matrix Rain Effect
    MatrixRain m_matrixRain;

    // Map Data & TileMaps
    MapData lantaiData, ruanganData, pintuData, keyData, dekorasiData, tembokData, backData;
    MapData stage3FloorData, stage3WallsData, stage3Obj1Data, stage3Obj2Data, stage3BoxesData;

    TileMap mapLantai, mapRuangan, mapPintu, mapKey, mapDekorasi, mapTembok, mapBack;
    TileMap mapStage3Floor_wf, mapStage3Walls_wf;
    TileMap mapStage3Obj1, mapStage3Obj2, mapStage3Boxes;

    // Enemy Vectors
    std::vector<Enemy> enemies;
    std::vector<EnemyProjectile> enemyProjectiles;

    // Game State Variables
    GameState m_state;
    int m_volume;
    
    bool isStage1;
    bool isStage2;
    bool isStage3;

    bool keyDroppedByEnemy;
    int enemiesDefeated;
    bool pintuTerkunci;
    int hallwayLoopCount;
    const int requiredLoops;

    int totalEnemiesToSpawn;
    int currentEnemiesSpawned;
    int maxEnemiesOnScreen;
    float spawnTimer;

    int stage1Wave;
    int enemiesDefeatedThisWave;
    float enemyMoveSpeed;
    float enemyShootCooldown;
    float enemyChaseRange;
    bool stage1RageMode;

    float jumpscareTimer;
    int stage3Phase;
    float stage3RedAlpha;
    float ghostBaseSpeed;
    float ghostSpeedPerLoop;
    float ghostSpeed;
    float stage2VignetteAlpha;
    float stageCutsceneTimer;
    float stage3TextAlpha;
    bool stage3Phase1Done;

    // Narrative State
    std::vector<std::string> narrativeLines;
    int narrativeLineIndex;
    std::string narrativeDisplayed;
    float typewriterTimer;
    const float typewriterSpeed;
    bool narrativeLineFinished;

    // Screen Transitions / Overlays
    sf::RectangleShape fadeOverlay;
    float fadeAlpha;
    const float fadeSpeed;
    bool fadingOut;

    sf::RectangleShape cutsceneOverlay;

    // HUD / UI Texts
    std::unique_ptr<sf::Text> titleText;
    std::unique_ptr<sf::Text> playText;
    std::unique_ptr<sf::Text> settingsMenuText;
    std::unique_ptr<sf::Text> quitText;
    std::unique_ptr<sf::Text> volumeText;
    std::unique_ptr<sf::Text> displayModeText;
    std::unique_ptr<sf::Text> backText;
    
    std::unique_ptr<sf::Text> warning1Title;
    std::unique_ptr<sf::Text> warning1Body;
    std::unique_ptr<sf::Text> continueText1;
    
    std::unique_ptr<sf::Text> warning2Title;
    std::unique_ptr<sf::Text> warning2Body;
    std::unique_ptr<sf::Text> continueText2;
    std::unique_ptr<sf::Text> exitText2;

    std::unique_ptr<sf::Text> narrativeText;
    std::unique_ptr<sf::Text> clickToContinueText;
    
    std::unique_ptr<sf::Text> cutsceneText;
    std::unique_ptr<sf::Text> continueTextCutscene;

    std::unique_ptr<sf::Text> stage1StartText;
    std::unique_ptr<sf::Text> stage2StartText;
    std::unique_ptr<sf::Text> stage3TitleText;
    std::unique_ptr<sf::Text> stage3QuestionText;
    std::unique_ptr<sf::Text> runDramaticText;

    std::unique_ptr<sf::Text> hpText;
    std::unique_ptr<sf::Text> waveText;
    std::unique_ptr<sf::Text> rageModeText;
    std::unique_ptr<sf::Text> killCountText;
    std::unique_ptr<sf::Text> sprintHintText;
    std::unique_ptr<sf::Text> sprintActiveText;

    // Audio
    sf::Music m_lobbyMusic;
    sf::Music m_jumpscareMusic;
    sf::SoundBuffer m_ketikBuffer;
    std::optional<sf::Sound> m_ketikSound;
    
    // Boss variables
    int bossHP;
    int maxBossHP;
    float bossStunTimer;
    float bossShootTimer;
    std::unique_ptr<sf::Text> bossNameText;
    sf::RectangleShape bossHealthBarOutline;
    sf::RectangleShape bossHealthBarFill;
};

#endif // GAME_HPP