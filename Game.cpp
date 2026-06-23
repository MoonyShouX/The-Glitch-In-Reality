#include "Game.hpp"
#include <iostream>
#include <climits>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <algorithm>

Game::Game()
    : m_displayMode(BORDERLESS)
    , m_gameView(sf::FloatRect({0.f, 0.f}, {1920.f, 1080.f}))
    , m_uiView(sf::FloatRect({0.f, 0.f}, {1920.f, 1080.f}))
    , m_state(MENU)
    , m_volume(100)
    , isStage1(false)
    , isStage2(false)
    , isStage3(false)
    , keyDroppedByEnemy(false)
    , enemiesDefeated(0)
    , pintuTerkunci(true)
    , hallwayLoopCount(0)
    , requiredLoops(6)           // SIKSAAN STAGE 2
    , totalEnemiesToSpawn(25)    // SIKSAAN STAGE 1
    , currentEnemiesSpawned(0)
    , maxEnemiesOnScreen(5)      // SIKSAAN STAGE 1
    , spawnTimer(0.0f)
    , stage1Wave(1)
    , enemiesDefeatedThisWave(0)
    , enemyMoveSpeed(120.0f)     // SIKSAAN STAGE 1
    , enemyShootCooldown(2.0f)   // SIKSAAN STAGE 1
    , enemyChaseRange(400.0f)    // SIKSAAN STAGE 1
    , stage1RageMode(false)
    , jumpscareTimer(0.0f)
    , stage3Phase(1)
    , stage3RedAlpha(0.0f)
    , ghostBaseSpeed(250.0f)     // SIKSAAN STAGE 2
    , ghostSpeedPerLoop(45.0f)   // SIKSAAN STAGE 2
    , ghostSpeed(250.0f)         // SIKSAAN STAGE 2
    , stage2VignetteAlpha(0.0f)
    , stageCutsceneTimer(0.0f)
    , stage3TextAlpha(0.0f)
    , stage3Phase1Done(false)
    , narrativeLineIndex(0)
    , typewriterTimer(0.0f)
    , typewriterSpeed(0.05f)
    , narrativeLineFinished(false)
    , fadeAlpha(0.0f)
    , fadeSpeed(255.0f)
    , fadingOut(true)
{
    // 1. Initialize Window
    sf::VideoMode desktopMode = sf::VideoMode::getDesktopMode();
    m_window.create(desktopMode, "The Glitch In Reality", sf::Style::None);
    m_window.setFramerateLimit(60);

    // 2. Load Assets
    if (!m_idleTexture.loadFromFile("assets/IDLE.png") || 
        !m_walkTexture.loadFromFile("assets/WALK.png") ||
        !m_attackTexture.loadFromFile("assets/attack.png") ||
        !m_effectTexture.loadFromFile("assets/effectattack.png") ||
        !m_enemyTexture.loadFromFile("assets/enemy.png") ||
        !m_enemyParticleTexture.loadFromFile("assets/enemypartical.png") ||
        !m_keyItemTexture.loadFromFile("assets/key.png") || 
        !m_ghostTexture.loadFromFile("assets/ghost.png") ||
        !m_bossTexture.loadFromFile("assets/bos.png") ||
        !m_mainFont.openFromFile("assets/font.ttf"))
    {
        std::cerr << "Error: Assets tidak lengkap!" << std::endl;
        std::exit(-1);
    }

    // Load Audio
    if (!m_lobbyMusic.openFromFile("assets/lobby.mp3")) {
        std::cerr << "Warning: Gagal load lobby.mp3" << std::endl;
    } else {
        m_lobbyMusic.setLooping(true);
        m_lobbyMusic.setVolume(static_cast<float>(m_volume));
        m_lobbyMusic.play();
    }

    if (!m_jumpscareMusic.openFromFile("assets/jumpscare.mp3")) {
        std::cerr << "Warning: Gagal load jumpscare.mp3" << std::endl;
    }

    if (!m_ketikBuffer.loadFromFile("assets/ketik.mp3")) {
        std::cerr << "Warning: Gagal load ketik.mp3" << std::endl;
    } else {
        m_ketikSound.emplace(m_ketikBuffer); 
        m_ketikSound->setVolume(static_cast<float>(m_volume)); 
    }

    m_idleTexture.setSmooth(false); 
    m_walkTexture.setSmooth(false); 
    m_attackTexture.setSmooth(false); 
    m_effectTexture.setSmooth(false);
    m_enemyTexture.setSmooth(false); 
    m_enemyParticleTexture.setSmooth(false);
    m_keyItemTexture.setSmooth(false); 
    m_ghostTexture.setSmooth(true);

    // 3. Setup Entities
    m_player = std::make_unique<Player>(m_idleTexture, m_walkTexture, m_attackTexture, m_effectTexture);
    
    m_droppedKey = std::make_unique<sf::Sprite>(m_keyItemTexture);
    m_droppedKey->setOrigin({static_cast<float>(m_keyItemTexture.getSize().x) / 2.0f, static_cast<float>(m_keyItemTexture.getSize().y) / 2.0f});

    m_ghostSprite = std::make_unique<sf::Sprite>(m_ghostTexture);
    m_ghostSprite->setOrigin({static_cast<float>(m_ghostTexture.getSize().x) / 2.0f, static_cast<float>(m_ghostTexture.getSize().y) / 2.0f});

    m_bossSprite = std::make_unique<sf::Sprite>(m_bossTexture);
    m_bossSprite->setOrigin({static_cast<float>(m_bossTexture.getSize().x) / 2.0f, static_cast<float>(m_bossTexture.getSize().y) / 2.0f});
    m_bossSprite->setScale({1.5f, 1.5f});

    m_jumpscareSprite = std::make_unique<sf::Sprite>(m_ghostTexture);
    m_jumpscareSprite->setOrigin({static_cast<float>(m_ghostTexture.getSize().x) / 2.0f, static_cast<float>(m_ghostTexture.getSize().y) / 2.0f});
    m_jumpscareSprite->setPosition({1920.0f / 2.0f, 1080.0f / 2.0f});
    float jsScale = std::max(1920.0f / m_ghostTexture.getSize().x, 1080.0f / m_ghostTexture.getSize().y);
    m_jumpscareSprite->setScale({jsScale, jsScale});

    // 4. Load initial Map Data
    lantaiData = loadLayerFromJSON("assets/stage0.tmj", "lantai");
    ruanganData = loadLayerFromJSON("assets/stage0.tmj", "ruangan");
    pintuData = loadLayerFromJSON("assets/stage0.tmj", "pintu");
    keyData = loadLayerFromJSON("assets/stage0.tmj", "key");

    if (!lantaiData.tileArray.empty()) mapLantai.load("assets/Dungeon_Tileset.png", sf::Vector2u(lantaiData.tileWidth, lantaiData.tileHeight), lantaiData.tileArray, lantaiData.width, lantaiData.height);
    if (!ruanganData.tileArray.empty()) mapRuangan.load("assets/Dungeon_Tileset.png", sf::Vector2u(ruanganData.tileWidth, ruanganData.tileHeight), ruanganData.tileArray, ruanganData.width, ruanganData.height);
    if (!pintuData.tileArray.empty()) mapPintu.load("assets/Dungeon_Tileset.png", sf::Vector2u(pintuData.tileWidth, pintuData.tileHeight), pintuData.tileArray, pintuData.width, pintuData.height);
    if (!keyData.tileArray.empty()) mapKey.load("assets/Dungeon_Tileset.png", sf::Vector2u(keyData.tileWidth, keyData.tileHeight), keyData.tileArray, keyData.width, keyData.height);

    // 5. Initialize Matrix Rain
    m_matrixRain.init(m_mainFont);

    // 6. Setup UI
    initUI();
}

void Game::initUI() {
    titleText = std::make_unique<sf::Text>(m_mainFont, "THE GLITCH IN REALITY", 75);
    titleText->setFillColor(sf::Color::White);
    titleText->setPosition({1920.0f / 2.0f - titleText->getGlobalBounds().size.x / 2.0f, 250.0f});

    playText = std::make_unique<sf::Text>(m_mainFont, "PLAY", 45);
    playText->setPosition({1920.0f / 2.0f - playText->getGlobalBounds().size.x / 2.0f, 480.0f});

    settingsMenuText = std::make_unique<sf::Text>(m_mainFont, "SETTINGS", 45);
    settingsMenuText->setPosition({1920.0f / 2.0f - settingsMenuText->getGlobalBounds().size.x / 2.0f, 580.0f});

    quitText = std::make_unique<sf::Text>(m_mainFont, "QUIT", 45);
    quitText->setPosition({1920.0f / 2.0f - quitText->getGlobalBounds().size.x / 2.0f, 680.0f});

    volumeText = std::make_unique<sf::Text>(m_mainFont, "VOLUME: 100%", 45);
    volumeText->setPosition({1920.0f / 2.0f - volumeText->getGlobalBounds().size.x / 2.0f, 400.0f});

    displayModeText = std::make_unique<sf::Text>(m_mainFont, "DISPLAY: BORDERLESS", 45);
    displayModeText->setPosition({1920.0f / 2.0f - displayModeText->getGlobalBounds().size.x / 2.0f, 500.0f});

    backText = std::make_unique<sf::Text>(m_mainFont, "BACK", 45);
    backText->setPosition({1920.0f / 2.0f - backText->getGlobalBounds().size.x / 2.0f, 700.0f});

    warning1Title = std::make_unique<sf::Text>(m_mainFont, "WARNING", 75);
    warning1Title->setFillColor(sf::Color::White);
    warning1Title->setPosition({1920.0f / 2.0f - warning1Title->getGlobalBounds().size.x / 2.0f, 250.0f});

    warning1Body = std::make_unique<sf::Text>(m_mainFont, "This game is currently under development\nand may contain a lot of bugs.", 32);
    warning1Body->setFillColor(sf::Color::White);
    warning1Body->setPosition({1920.0f / 2.0f - warning1Body->getGlobalBounds().size.x / 2.0f, 420.0f});

    continueText1 = std::make_unique<sf::Text>(m_mainFont, "CONTINUE", 45);
    continueText1->setPosition({1920.0f / 2.0f - continueText1->getGlobalBounds().size.x / 2.0f, 650.0f});

    warning2Title = std::make_unique<sf::Text>(m_mainFont, "WARNING", 75);
    warning2Title->setFillColor(sf::Color::White);
    warning2Title->setPosition({1920.0f / 2.0f - warning2Title->getGlobalBounds().size.x / 2.0f, 230.0f});

    warning2Body = std::make_unique<sf::Text>(m_mainFont, "This game contains horror elements\nthat may be disturbing to some players.\nPlayer discretion is advised.", 32);
    warning2Body->setFillColor(sf::Color::White);
    warning2Body->setPosition({1920.0f / 2.0f - warning2Body->getGlobalBounds().size.x / 2.0f, 400.0f});

    continueText2 = std::make_unique<sf::Text>(m_mainFont, "CONTINUE", 45);
    continueText2->setPosition({1920.0f / 2.0f - continueText2->getGlobalBounds().size.x / 2.0f, 650.0f});

    exitText2 = std::make_unique<sf::Text>(m_mainFont, "EXIT", 45);
    exitText2->setPosition({1920.0f / 2.0f - exitText2->getGlobalBounds().size.x / 2.0f, 750.0f});

    narrativeText = std::make_unique<sf::Text>(m_mainFont, "", 36);
    narrativeText->setFillColor(sf::Color::White);
    narrativeText->setPosition({150.0f, 850.0f});

    clickToContinueText = std::make_unique<sf::Text>(m_mainFont, "click to continue...", 24);
    clickToContinueText->setFillColor(sf::Color(180, 180, 180));
    clickToContinueText->setPosition({1920.0f - 350.0f, 980.0f});

    fadeOverlay.setSize(sf::Vector2f(1920.0f, 1080.0f));
    fadeOverlay.setFillColor(sf::Color(0, 0, 0, 0));

    cutsceneText = std::make_unique<sf::Text>(m_mainFont, "CodeX, Please save our world", 55);
    cutsceneText->setFillColor(sf::Color::Red);
    cutsceneText->setPosition({1920.0f / 2.0f - cutsceneText->getGlobalBounds().size.x / 2.0f, 1080.0f / 2.0f - cutsceneText->getGlobalBounds().size.y / 2.0f});

    continueTextCutscene = std::make_unique<sf::Text>(m_mainFont, "CONTINUE", 45);
    continueTextCutscene->setFillColor(sf::Color::White);
    continueTextCutscene->setPosition({1920.0f / 2.0f - continueTextCutscene->getGlobalBounds().size.x / 2.0f, 700.0f});

    cutsceneOverlay.setSize(sf::Vector2f(1920.0f, 1080.0f));
    cutsceneOverlay.setFillColor(sf::Color(0, 0, 0, 200)); 

    stage1StartText = std::make_unique<sf::Text>(m_mainFont, "STAGE 1 BEGINNING", 65);
    stage1StartText->setFillColor(sf::Color::Red);
    stage1StartText->setPosition({1920.0f / 2.0f - stage1StartText->getGlobalBounds().size.x / 2.0f, 1080.0f / 2.0f - stage1StartText->getGlobalBounds().size.y / 2.0f});

    stage2StartText = std::make_unique<sf::Text>(m_mainFont, "STAGE 2 BEGINNING", 65);
    stage2StartText->setFillColor(sf::Color(150, 150, 150));
    stage2StartText->setPosition({1920.0f / 2.0f - stage2StartText->getGlobalBounds().size.x / 2.0f, 1080.0f / 2.0f - stage2StartText->getGlobalBounds().size.y / 2.0f});

    stage3TitleText = std::make_unique<sf::Text>(m_mainFont, "STAGE 3", 90);
    stage3TitleText->setFillColor(sf::Color::White);
    stage3TitleText->setPosition({1920.0f / 2.0f - stage3TitleText->getGlobalBounds().size.x / 2.0f, 1080.0f / 2.0f - stage3TitleText->getGlobalBounds().size.y / 2.0f});

    stage3QuestionText = std::make_unique<sf::Text>(m_mainFont, "IS IT THE END?", 75);
    stage3QuestionText->setFillColor(sf::Color(200, 50, 50));
    stage3QuestionText->setPosition({1920.0f / 2.0f - stage3QuestionText->getGlobalBounds().size.x / 2.0f, 1080.0f / 2.0f - stage3QuestionText->getGlobalBounds().size.y / 2.0f});

    runDramaticText = std::make_unique<sf::Text>(m_mainFont, "RUN!!", 180);
    runDramaticText->setFillColor(sf::Color::Red);

    hpText = std::make_unique<sf::Text>(m_mainFont, "HP: 3", 35);
    hpText->setFillColor(sf::Color::Red);
    hpText->setPosition({40.0f, 40.0f});

    waveText = std::make_unique<sf::Text>(m_mainFont, "WAVE 1", 30);
    waveText->setFillColor(sf::Color(255, 200, 0));
    waveText->setPosition({40.0f, 90.0f});

    rageModeText = std::make_unique<sf::Text>(m_mainFont, "!! RAGE MODE !!", 32);
    rageModeText->setFillColor(sf::Color(255, 30, 30));
    rageModeText->setPosition({1920.0f / 2.0f - 160.0f, 40.0f});

    killCountText = std::make_unique<sf::Text>(m_mainFont, "KILLS: 0 / 25", 26);
    killCountText->setFillColor(sf::Color(200, 200, 200));
    killCountText->setPosition({40.0f, 130.0f});

    sprintHintText = std::make_unique<sf::Text>(m_mainFont, "[SHIFT] SPRINT", 22);
    sprintHintText->setFillColor(sf::Color(180, 180, 180, 200));
    sprintHintText->setPosition({40.0f, 90.0f});

    sprintActiveText = std::make_unique<sf::Text>(m_mainFont, ">> SPRINT <<", 26);
    sprintActiveText->setFillColor(sf::Color(255, 80, 80));
    sprintActiveText->setPosition({40.0f, 90.0f});

    // Initialize Boss UI elements
    bossHP = 20;
    maxBossHP = 20;
    bossStunTimer = 0.0f;
    bossShootTimer = 0.0f;

    bossNameText = std::make_unique<sf::Text>(m_mainFont, "GLITCH SYSTEM CORRUPTION", 28);
    bossNameText->setFillColor(sf::Color::Red);
    bossNameText->setPosition({1920.0f / 2.0f - bossNameText->getGlobalBounds().size.x / 2.0f, 15.0f});

    bossHealthBarOutline.setSize({600.0f, 24.0f});
    bossHealthBarOutline.setFillColor(sf::Color(50, 0, 0, 150));
    bossHealthBarOutline.setOutlineColor(sf::Color::White);
    bossHealthBarOutline.setOutlineThickness(2.0f);
    bossHealthBarOutline.setPosition({1920.0f / 2.0f - 300.0f, 60.0f});

    bossHealthBarFill.setSize({600.0f, 24.0f});
    bossHealthBarFill.setFillColor(sf::Color::Red);
    bossHealthBarFill.setPosition({1920.0f / 2.0f - 300.0f, 60.0f});

    resetGame();
}

void Game::resetGame() {
    isStage1 = false;
    isStage2 = false;
    isStage3 = false;
    keyDroppedByEnemy = false;
    enemiesDefeated = 0;
    pintuTerkunci = true;
    hallwayLoopCount = 0;
    currentEnemiesSpawned = 0;
    spawnTimer = 0.0f;
    stage1Wave = 1;
    enemiesDefeatedThisWave = 0;
    stage1RageMode = false;
    stage3Phase = 1;
    stage3RedAlpha = 0.0f;
    ghostSpeed = ghostBaseSpeed;
    stage2VignetteAlpha = 0.0f;
    stageCutsceneTimer = 0.0f;
    stage3TextAlpha = 0.0f;
    stage3Phase1Done = false;

    bossHP = 20;
    bossStunTimer = 0.0f;
    bossShootTimer = 0.0f;

    narrativeLines = {
        "CodeX: Ku kira perjalananku telah usai, dan aku kembali ke rumah.",
        "...",
        "CodeX: Tapi? Apa yang terjadi?"
    };
    narrativeLineIndex = 0;
    narrativeDisplayed = "";
    typewriterTimer = 0.0f;
    narrativeLineFinished = false;

    fadeAlpha = 0.0f;
    fadingOut = true;
    fadeOverlay.setFillColor(sf::Color(0, 0, 0, 0));

    enemies.clear();
    enemyProjectiles.clear();

    if (m_player) m_player->reset({150.0f, 150.0f});
    if (hpText) hpText->setString("HP: 3");
    if (waveText) waveText->setString("WAVE 1");
    if (killCountText) killCountText->setString("KILLS: 0 / " + std::to_string(totalEnemiesToSpawn));
}

void Game::applyDisplayMode(DisplayMode mode) {
    sf::VideoMode desktopMode = sf::VideoMode::getDesktopMode();
    if (mode == FULLSCREEN) {
        m_window.create(desktopMode, "The Glitch In Reality", sf::State::Fullscreen);
    } else if (mode == BORDERLESS) {
        m_window.create(desktopMode, "The Glitch In Reality", sf::Style::None);
    } else if (mode == WINDOWED) {
        m_window.create(sf::VideoMode({1920, 1080}), "The Glitch In Reality", sf::Style::Default);
    }
    m_window.setFramerateLimit(60);
}

void Game::processEvents() {
    sf::Vector2i mousePosInt = sf::Mouse::getPosition(m_window);
    sf::Vector2f mousePos = m_window.mapPixelToCoords(mousePosInt, (m_state == PLAYING || m_state == JUMPSCARE ? m_gameView : m_uiView));

    while (const auto event = m_window.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            m_window.close();
        }
        
        if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
            if (keyPressed->code == sf::Keyboard::Key::Escape) {
                m_window.close();
            }
        }

        if (const auto* mousePressed = event->getIf<sf::Event::MouseButtonPressed>()) {
            if (mousePressed->button == sf::Mouse::Button::Left) {
                if (m_state == MENU) {
                    if (playText && playText->getGlobalBounds().contains(mousePos)) m_state = WARNING1;
                    if (settingsMenuText && settingsMenuText->getGlobalBounds().contains(mousePos)) m_state = SETTINGS;
                    if (quitText && quitText->getGlobalBounds().contains(mousePos)) m_window.close();
                } 
                else if (m_state == WARNING1) {
                    if (continueText1 && continueText1->getGlobalBounds().contains(mousePos)) m_state = WARNING2;
                } 
                else if (m_state == WARNING2) {
                    if (continueText2 && continueText2->getGlobalBounds().contains(mousePos)) m_state = NARRATIVE;
                    if (exitText2 && exitText2->getGlobalBounds().contains(mousePos)) m_window.close();
                } 
                else if (m_state == NARRATIVE || m_state == VICTORY) {
                    if (narrativeLineFinished) {
                        narrativeLineIndex++;
                        narrativeDisplayed = "";
                        typewriterTimer = 0.0f;
                        narrativeLineFinished = false;
                        if (narrativeLineIndex >= (int)narrativeLines.size()) {
                            if (m_state == VICTORY) {
                                m_state = MENU;
                                resetGame();
                            } else if (isStage3) {
                                m_state = PLAYING;
                                stage3Phase = 3;
                            } else {
                                m_state = FADETOPLAY;
                                fadingOut = true;
                                fadeAlpha = 0.0f;
                            }
                        }
                    } else {
                        narrativeDisplayed = narrativeLines[narrativeLineIndex];
                        narrativeLineFinished = true;
                    }
                } 				
                else if (m_state == SETTINGS) {
                    if (volumeText && volumeText->getGlobalBounds().contains(mousePos)) {
                        m_volume -= 20; if (m_volume < 0) m_volume = 100;
                        volumeText->setString("VOLUME: " + std::to_string(m_volume) + "%");
                        volumeText->setPosition({1920.0f / 2.0f - volumeText->getGlobalBounds().size.x / 2.0f, 400.0f});
                        m_lobbyMusic.setVolume(static_cast<float>(m_volume));
                        if (m_ketikSound) m_ketikSound->setVolume(static_cast<float>(m_volume)); 
                    }
                    if (displayModeText && displayModeText->getGlobalBounds().contains(mousePos)) {
                        if (m_displayMode == BORDERLESS) {
                            m_displayMode = FULLSCREEN;
                            displayModeText->setString("DISPLAY: FULLSCREEN");
                        } else if (m_displayMode == FULLSCREEN) {
                            m_displayMode = WINDOWED;
                            displayModeText->setString("DISPLAY: WINDOWED");
                        } else {
                            m_displayMode = BORDERLESS;
                            displayModeText->setString("DISPLAY: BORDERLESS");
                        }
                        displayModeText->setPosition({1920.0f / 2.0f - displayModeText->getGlobalBounds().size.x / 2.0f, 500.0f});
                        applyDisplayMode(m_displayMode);
                    }
                    if (backText && backText->getGlobalBounds().contains(mousePos)) m_state = MENU;
                } 
                else if (m_state == PLAYING && !m_player->isCurrentlyAttacking()) {
                    if (!isStage3 || stage3Phase == 3) {
                        m_player->handleAttack(mousePos);
                    }
                } 
                else if (m_state == CUTSCENE) {
                    if (continueTextCutscene && continueTextCutscene->getGlobalBounds().contains(mousePos)) {
                        lantaiData = loadLayerFromJSON("assets/stage1.tmj", "lantai");
                        ruanganData = loadLayerFromJSON("assets/stage1.tmj", "ruangan");
                        pintuData = loadLayerFromJSON("assets/stage1.tmj", "pintu");
                        keyData = loadLayerFromJSON("assets/stage1.tmj", "key");

                        if (!lantaiData.tileArray.empty()) mapLantai.load("assets/Dungeon_Tileset.png", sf::Vector2u(lantaiData.tileWidth, lantaiData.tileHeight), lantaiData.tileArray, lantaiData.width, lantaiData.height);
                        if (!ruanganData.tileArray.empty()) mapRuangan.load("assets/Dungeon_Tileset.png", sf::Vector2u(ruanganData.tileWidth, ruanganData.tileHeight), ruanganData.tileArray, ruanganData.width, ruanganData.height);
                        if (!pintuData.tileArray.empty()) mapPintu.load("assets/Dungeon_Tileset.png", sf::Vector2u(pintuData.tileWidth, pintuData.tileHeight), pintuData.tileArray, pintuData.width, pintuData.height);
                        if (!keyData.tileArray.empty()) mapKey.load("assets/Dungeon_Tileset.png", sf::Vector2u(keyData.tileWidth, keyData.tileHeight), keyData.tileArray, keyData.width, keyData.height);

                        float scaledMapWidth = lantaiData.width * lantaiData.tileWidth * MAP_SCALE;
                        float scaledMapHeight = lantaiData.height * lantaiData.tileHeight * MAP_SCALE;
                        
                        m_player->reset({scaledMapWidth / 2.0f, scaledMapHeight / 2.0f});

                        enemyProjectiles.clear();
                        enemies.clear();

                        isStage1 = true;
                        isStage2 = false;
                        isStage3 = false;
                        
                        keyDroppedByEnemy = false;
                        enemiesDefeated = 0;
                        
                        pintuTerkunci = true;
                        currentEnemiesSpawned = 0;
                        spawnTimer = 0.0f;
                        if (hpText) hpText->setString("HP: " + std::to_string(m_player->getHP()));

                        stage1Wave = 1;
                        enemiesDefeatedThisWave = 0;
                        enemyMoveSpeed = 120.0f;
                        enemyShootCooldown = 2.0f;
                        enemyChaseRange = 400.0f;
                        maxEnemiesOnScreen = 5;
                        stage1RageMode = false;
                        if (waveText) waveText->setString("WAVE 1");
                        if (killCountText) killCountText->setString("KILLS: 0 / " + std::to_string(totalEnemiesToSpawn));

                        m_state = STAGE1_START;
                        stageCutsceneTimer = 0.0f;
                    }
                }
            }
        }
    }
}

void Game::update(float deltaTime) {
    sf::Vector2i mousePosInt = sf::Mouse::getPosition(m_window);
    sf::Vector2f mousePos = m_window.mapPixelToCoords(mousePosInt, (m_state == PLAYING || m_state == JUMPSCARE ? m_gameView : m_uiView));

    if (m_state == STAGE1_START) {
        stageCutsceneTimer += deltaTime;
        if (stageCutsceneTimer >= 3.0f) { 
            m_state = PLAYING;
        }
    }
    else if (m_state == STAGE2_START) {
        stageCutsceneTimer += deltaTime;
        if (stageCutsceneTimer >= 4.5f) { 
            float corridorY = 7 * lantaiData.tileHeight * MAP_SCALE + (lantaiData.tileHeight * MAP_SCALE / 2.0f);
            if (m_ghostSprite) m_ghostSprite->setPosition({-200.0f, corridorY});
            m_state = PLAYING;
        }
    }
    else if (m_state == STAGE3_START) {
        stageCutsceneTimer += deltaTime;

        if (!stage3Phase1Done) {
            if (stageCutsceneTimer < 0.8f) {
                stage3TextAlpha = (stageCutsceneTimer / 0.8f) * 255.0f;
            } else if (stageCutsceneTimer < 1.8f) {
                stage3TextAlpha = 255.0f;
            } else if (stageCutsceneTimer < 2.5f) {
                stage3TextAlpha = (1.0f - (stageCutsceneTimer - 1.8f) / 0.7f) * 255.0f;
            } else {
                stage3TextAlpha = 0.0f;
                stage3Phase1Done = true;
            }
            int a = static_cast<int>(std::max(0.0f, std::min(255.0f, stage3TextAlpha)));
            if (stage3TitleText) stage3TitleText->setFillColor(sf::Color(255, 255, 255, static_cast<uint8_t>(a)));
        }
        else {
            float t2 = stageCutsceneTimer - 2.5f;
            if (t2 < 0.8f) {
                stage3TextAlpha = (t2 / 0.8f) * 255.0f;
            } else if (t2 < 2.0f) {
                stage3TextAlpha = 255.0f;
            } else if (t2 < 2.7f) {
                stage3TextAlpha = (1.0f - (t2 - 2.0f) / 0.7f) * 255.0f;
            } else {
                stage3TextAlpha = 0.0f;
                m_state = PLAYING;
            }
            int a = static_cast<int>(std::max(0.0f, std::min(255.0f, stage3TextAlpha)));
            if (stage3QuestionText) stage3QuestionText->setFillColor(sf::Color(200, 50, 50, static_cast<uint8_t>(a)));
        }
    }
    else if (m_state == JUMPSCARE) {
        jumpscareTimer += deltaTime;
        if (jumpscareTimer >= 2.0f) { 
            if (isStage3) {
                m_window.close();
            } else {
                m_jumpscareMusic.stop();
                m_lobbyMusic.setVolume(static_cast<float>(m_volume));
                m_lobbyMusic.play();
                m_state = MENU;
                resetGame();
            }
        }
    }

    if (m_state == MENU || m_state == SETTINGS) {
        m_matrixRain.update(deltaTime);

        if (playText) {
            if (playText->getGlobalBounds().contains(mousePos)) playText->setFillColor(sf::Color::Red); 
            else playText->setFillColor(sf::Color::White);
        }
        if (settingsMenuText) {
            if (settingsMenuText->getGlobalBounds().contains(mousePos)) settingsMenuText->setFillColor(sf::Color::Red); 
            else settingsMenuText->setFillColor(sf::Color::White);
        }
        if (quitText) {
            if (quitText->getGlobalBounds().contains(mousePos)) quitText->setFillColor(sf::Color::Red); 
            else quitText->setFillColor(sf::Color::White);
        }
        if (volumeText) {
            if (volumeText->getGlobalBounds().contains(mousePos)) volumeText->setFillColor(sf::Color::Red); 
            else volumeText->setFillColor(sf::Color::White);
        }
        if (displayModeText) {
            if (displayModeText->getGlobalBounds().contains(mousePos)) displayModeText->setFillColor(sf::Color::Red); 
            else displayModeText->setFillColor(sf::Color::White);
        }
        if (backText) {
            if (backText->getGlobalBounds().contains(mousePos)) backText->setFillColor(sf::Color::Red); 
            else backText->setFillColor(sf::Color::White);
        }
    }
    else if (m_state == WARNING1) { 
        if (continueText1) {
            if (continueText1->getGlobalBounds().contains(mousePos)) continueText1->setFillColor(sf::Color::Red); 
            else continueText1->setFillColor(sf::Color::White); 
        }
    }
    else if (m_state == WARNING2) {
        if (continueText2) {
            if (continueText2->getGlobalBounds().contains(mousePos)) continueText2->setFillColor(sf::Color::Red); 
            else continueText2->setFillColor(sf::Color::White);
        }
        if (exitText2) {
            if (exitText2->getGlobalBounds().contains(mousePos)) exitText2->setFillColor(sf::Color::Red); 
            else exitText2->setFillColor(sf::Color::White);
        }
    }
    else if (m_state == NARRATIVE || m_state == VICTORY) {
        if (!narrativeLineFinished) {
            typewriterTimer += deltaTime;
            while (typewriterTimer >= typewriterSpeed && narrativeDisplayed.length() < narrativeLines[narrativeLineIndex].length()) {
                char c = narrativeLines[narrativeLineIndex][narrativeDisplayed.length()];
                narrativeDisplayed += c;
                typewriterTimer -= typewriterSpeed;
                
                // Play ketik sound for non-space characters
                if (c != ' ' && m_ketikSound && m_ketikSound->getStatus() != sf::Sound::Status::Playing) {
                    m_ketikSound->play();
                }
            }
            
            // Kalau teks udah selesai ngetik
            if (narrativeDisplayed.length() >= narrativeLines[narrativeLineIndex].length()) {
                narrativeLineFinished = true;
                if (m_ketikSound && m_ketikSound->getStatus() == sf::Sound::Status::Playing) {
                    m_ketikSound->stop();
                }
            }
        } else {
            // Jaga-jaga kalau statusnya udah selesai tapi suara masih nyangkut
            if (m_ketikSound && m_ketikSound->getStatus() == sf::Sound::Status::Playing) {
                m_ketikSound->stop();
            }
        }
        
        if (narrativeText) narrativeText->setString(narrativeDisplayed);
    }
    else if (m_state == FADETOPLAY) {
        if (fadingOut) {
            fadeAlpha += fadeSpeed * deltaTime;
            if (fadeAlpha >= 255.0f) { 
                fadeAlpha = 255.0f; 
                fadingOut = false;
                m_lobbyMusic.stop(); // Stop lobby music saat masuk game
            }
        } else {
            fadeAlpha -= fadeSpeed * deltaTime;
            if (fadeAlpha <= 0.0f) { fadeAlpha = 0.0f; m_state = PLAYING; }
        }
        int alphaInt = static_cast<int>(fadeAlpha);
        if (alphaInt < 0) alphaInt = 0; if (alphaInt > 255) alphaInt = 255;
        fadeOverlay.setFillColor(sf::Color(0, 0, 0, static_cast<uint8_t>(alphaInt)));
    }
    else if (m_state == PLAYING)
    {
        const MapData* tembokPtr = (isStage2 && !tembokData.tileArray.empty()) ? &tembokData : nullptr;

        m_player->update(deltaTime, mousePos, isStage2, isStage3, stage3Phase, ruanganData, lantaiData, pintuData, pintuTerkunci, tembokPtr);

        if (!m_player->isCurrentlyAttacking()) {
            if (!isStage1 && !isStage2 && !isStage3) {
                if (checkKeyPickup(m_player->getPosition().x, m_player->getPosition().y, keyData)) {
                    m_state = CUTSCENE; 
                }
            }
            else if (isStage1) {
                if (keyDroppedByEnemy && pintuTerkunci && m_droppedKey) {
                    if (m_player->getGlobalBounds().findIntersection(m_droppedKey->getGlobalBounds())) {
                        pintuTerkunci = false; 
                        keyDroppedByEnemy = false; 
                    }
                }
                if (!pintuTerkunci) {
                    if (checkDoorEnter(m_player->getPosition().x, m_player->getPosition().y, pintuData)) {
                        lantaiData = loadLayerFromJSON("assets/stage2.tmj", "lantai");
                        ruanganData = loadLayerFromJSON("assets/stage2.tmj", "ruangan");
                        pintuData = loadLayerFromJSON("assets/stage2.tmj", "pintu");
                        keyData = loadLayerFromJSON("assets/stage2.tmj", "key");
                        dekorasiData = loadLayerFromJSON("assets/stage2.tmj", "dekor");
                        tembokData   = loadLayerFromJSON("assets/stage2.tmj", "tembok");
                        backData     = loadLayerFromJSON("assets/stage2.tmj", "back");

                        if (!lantaiData.tileArray.empty()) mapLantai.load("assets/Dungeon_Tileset.png", sf::Vector2u(lantaiData.tileWidth, lantaiData.tileHeight), lantaiData.tileArray, lantaiData.width, lantaiData.height);
                        if (!ruanganData.tileArray.empty()) mapRuangan.load("assets/Dungeon_Tileset.png", sf::Vector2u(ruanganData.tileWidth, ruanganData.tileHeight), ruanganData.tileArray, ruanganData.width, ruanganData.height);
                        if (!pintuData.tileArray.empty()) mapPintu.load("assets/Dungeon_Tileset.png", sf::Vector2u(pintuData.tileWidth, pintuData.tileHeight), pintuData.tileArray, pintuData.width, pintuData.height);
                        if (!dekorasiData.tileArray.empty()) mapDekorasi.load("assets/Dungeon_Tileset.png", sf::Vector2u(dekorasiData.tileWidth, dekorasiData.tileHeight), dekorasiData.tileArray, dekorasiData.width, dekorasiData.height);
                        if (!tembokData.tileArray.empty()) mapTembok.load("assets/Dungeon_Tileset.png", sf::Vector2u(tembokData.tileWidth, tembokData.tileHeight), tembokData.tileArray, tembokData.width, tembokData.height);
                        if (!backData.tileArray.empty()) mapBack.load("assets/Dungeon_Tileset.png", sf::Vector2u(backData.tileWidth, backData.tileHeight), backData.tileArray, backData.width, backData.height);

                        float spawnX = 3 * lantaiData.tileWidth * MAP_SCALE + (lantaiData.tileWidth * MAP_SCALE / 2.0f);
                        float spawnY = 7 * lantaiData.tileHeight * MAP_SCALE + (lantaiData.tileHeight * MAP_SCALE / 2.0f);
                        
                        m_player->reset({spawnX, spawnY});

                        enemyProjectiles.clear(); enemies.clear();

                        isStage1 = false;
                        isStage2 = true;
                        isStage3 = false;
                        hallwayLoopCount = 0;
                        pintuTerkunci = true;
                        ghostSpeed = ghostBaseSpeed;
                        stage2VignetteAlpha = 0.0f;

                        m_state = STAGE2_START;
                        stageCutsceneTimer = 0.0f;
                    }
                }
            }
            else if (isStage2) {
                float mapRightEdge = lantaiData.width * lantaiData.tileWidth * MAP_SCALE;
                float teleportThreshold = mapRightEdge - 100.0f;

                if (hallwayLoopCount < requiredLoops) {
                    if (m_player->getPosition().x >= teleportThreshold) {
                        float wrapDistance = teleportThreshold - 150.0f;
                        m_player->setPosition({150.0f, m_player->getPosition().y});
                        if (m_ghostSprite) {
                            float evilOffset = hallwayLoopCount * 50.0f; 
                            m_ghostSprite->setPosition({m_ghostSprite->getPosition().x - wrapDistance + evilOffset, m_ghostSprite->getPosition().y});
                        }
                        hallwayLoopCount++;

                        ghostSpeed = ghostBaseSpeed + hallwayLoopCount * ghostSpeedPerLoop;
                        stage2VignetteAlpha = std::min(245.0f, hallwayLoopCount * 50.0f);
                    }
                } else {
                    if (checkDoorEnter(m_player->getPosition().x, m_player->getPosition().y, pintuData)) {
                        stage3FloorData  = loadLayerFromJSON("assets/stage3.tmj", "Floor");
                        stage3WallsData  = loadLayerFromJSON("assets/stage3.tmj", "Walls");
                        stage3Obj1Data   = loadLayerFromJSON("assets/stage3.tmj", "Objects1");
                        stage3Obj2Data   = loadLayerFromJSON("assets/stage3.tmj", "Objects2");
                        stage3BoxesData  = loadLayerFromJSON("assets/stage3.tmj", "Boxes");

                        if (!stage3FloorData.tileArray.empty())
                            mapStage3Floor_wf.load("assets/walls_floor.png",
                                sf::Vector2u(stage3FloorData.tileWidth, stage3FloorData.tileHeight),
                                stage3FloorData.tileArray, stage3FloorData.width, stage3FloorData.height);

                        if (!stage3WallsData.tileArray.empty())
                            mapStage3Walls_wf.load("assets/walls_floor.png",
                                sf::Vector2u(stage3WallsData.tileWidth, stage3WallsData.tileHeight),
                                stage3WallsData.tileArray, stage3WallsData.width, stage3WallsData.height);

                        auto offsetTiles = [](std::vector<int>& arr, int offset) {
                            for (auto& t : arr) { if (t >= 0) t -= offset; }
                        };

                        if (!stage3Obj1Data.tileArray.empty()) {
                            offsetTiles(stage3Obj1Data.tileArray, 176);
                            mapStage3Obj1.load("assets/Interior.png",
                                sf::Vector2u(stage3Obj1Data.tileWidth, stage3Obj1Data.tileHeight),
                                stage3Obj1Data.tileArray, stage3Obj1Data.width, stage3Obj1Data.height);
                        }
                        if (!stage3Obj2Data.tileArray.empty()) {
                            offsetTiles(stage3Obj2Data.tileArray, 176);
                            mapStage3Obj2.load("assets/Interior.png",
                                sf::Vector2u(stage3Obj2Data.tileWidth, stage3Obj2Data.tileHeight),
                                stage3Obj2Data.tileArray, stage3Obj2Data.width, stage3Obj2Data.height);
                        }
                        if (!stage3BoxesData.tileArray.empty()) {
                            offsetTiles(stage3BoxesData.tileArray, 176);
                            mapStage3Boxes.load("assets/Interior.png",
                                sf::Vector2u(stage3BoxesData.tileWidth, stage3BoxesData.tileHeight),
                                stage3BoxesData.tileArray, stage3BoxesData.width, stage3BoxesData.height);
                        }

                        lantaiData = stage3FloorData;
                        tembokData = stage3WallsData;

                        float scaledMapWidth  = lantaiData.width  * lantaiData.tileWidth  * MAP_SCALE;
                        float scaledMapHeight = lantaiData.height * lantaiData.tileHeight * MAP_SCALE;
                        
                        m_player->reset({scaledMapWidth / 4.0f, scaledMapHeight / 2.0f});

                        enemyProjectiles.clear(); enemies.clear();
                        isStage1 = false; isStage2 = false; isStage3 = true;
                        pintuTerkunci = false; 

                        stageCutsceneTimer = 0.0f; stage3TextAlpha = 0.0f; stage3Phase1Done = false;
                        if (stage3TitleText) stage3TitleText->setFillColor(sf::Color(255, 255, 255, 0));
                        if (stage3QuestionText) stage3QuestionText->setFillColor(sf::Color(200, 50, 50, 0));
                        
                        stage3Phase = 1;
                        stage3RedAlpha = 0.0f;

                        m_state = STAGE3_START;
                    }
                }

                // Ghost behavior in Stage 2
                if (m_ghostSprite) {
                    sf::Vector2f gPos = m_ghostSprite->getPosition();
                    sf::Vector2f pPos = m_player->getPosition();
                    sf::Vector2f gDir = pPos - gPos;
                    float gDist = std::sqrt(gDir.x * gDir.x + gDir.y * gDir.y);

                    if (gDist > 0) {
                        gDir.x /= gDist; gDir.y /= gDist;
                        m_ghostSprite->move({gDir.x * ghostSpeed * deltaTime, gDir.y * ghostSpeed * deltaTime});
                    }

                    if (gDist < 400.0f) {
                        m_player->setScreenShakeTimer(0.1f);
                    }

                    if (gDir.x < 0) m_ghostSprite->setScale({-1.0f, 1.0f});
                    else m_ghostSprite->setScale({1.0f, 1.0f});

                    if (m_ghostSprite->getGlobalBounds().findIntersection(m_player->getGlobalBounds())) {
                        m_state = JUMPSCARE;
                        jumpscareTimer = 0.0f;
                        m_lobbyMusic.stop();
                        if (m_jumpscareMusic.openFromFile("assets/jumpscare.mp3")) {
                            m_jumpscareMusic.setVolume(static_cast<float>(m_volume));
                            m_jumpscareMusic.play();
                        }
                        m_jumpscareSprite = std::make_unique<sf::Sprite>(m_ghostTexture);
                        m_jumpscareSprite->setOrigin({static_cast<float>(m_ghostTexture.getSize().x) / 2.0f, static_cast<float>(m_ghostTexture.getSize().y) / 2.0f});
                        float jsS = std::max(1920.0f / m_ghostTexture.getSize().x, 1080.0f / m_ghostTexture.getSize().y);
                        m_jumpscareSprite->setScale({jsS, jsS});
                        m_jumpscareSprite->setPosition({1920.0f / 2.0f, 1080.0f / 2.0f});
                    }
                }
            }
            else if (isStage3) {
                if (stage3Phase == 1 && m_player->getPosition().x > 450.0f) {
                    stage3Phase = 2;
                    if (m_bossSprite) m_bossSprite->setPosition({m_player->getPosition().x + 300.0f, m_player->getPosition().y});
                    
                    narrativeLineIndex = 0;
                    narrativeLines = {
                        "CodeX...",
                        "Terima kasih sudah mengantarkan tubuhmu...",
                        "SEKARANG GILIRANKU."
                    };
                    narrativeDisplayed = "";
                    typewriterTimer = 0.0f;
                    narrativeLineFinished = false;
                    m_state = NARRATIVE;
                }
                
                if (stage3Phase == 3 && m_bossSprite) {
    // RED TINT PROGRESSION
    float hpRatio = static_cast<float>(bossHP) / static_cast<float>(maxBossHP);
    stage3RedAlpha = (1.0f - hpRatio) * 210.0f;
    
    float glitchIntensity = 0.0f;
    if (bossHP <= 10) {
        glitchIntensity = (1.0f - (bossHP / 10.0f)) * 8.0f;
    }

    if (bossStunTimer > 0.0f) {
        bossStunTimer -= deltaTime;
        m_bossSprite->setColor(sf::Color(100, 100, 255, 200));
    } else {
        m_bossSprite->setColor(sf::Color::White);
    }

    float bossSpeed = 100.0f;
    float shootCooldown = 3.0f;
    int bulletCount = 1;
    bool shouldShoot = false;

    sf::Vector2f bPos = m_bossSprite->getPosition();
    sf::Vector2f pPos = m_player->getPosition();
    sf::Vector2f bDir = pPos - bPos;
    float bDist = std::sqrt(bDir.x * bDir.x + bDir.y * bDir.y);

    // PHASE 1: HP 15+ (Weak)
    if (bossHP > 15) {
        bossSpeed = 80.0f;
        shouldShoot = false;
    }
    // PHASE 2: HP 10-15 (Medium)
    else if (bossHP > 10 && bossHP <= 15) {
        bossSpeed = 180.0f;
        shootCooldown = 2.0f;
        bulletCount = 3;
        shouldShoot = true;
    }
    // PHASE 3: HP 0-10 (RAGE)
    else if (bossHP <= 10) {
        bossSpeed = 280.0f;
        shootCooldown = 1.2f;
        bulletCount = 3;
        shouldShoot = true;
        
        if (bossStunTimer <= 0.0f) {
            m_bossSprite->setColor(sf::Color(255, 100, 100, 230));
        }
    }

    if (bossStunTimer > 0.0f) {
        bossSpeed = 30.0f;
    }

    // MOVEMENT
    if (bDist > 0) {
        bDir.x /= bDist;
        bDir.y /= bDist;
        m_bossSprite->move({bDir.x * bossSpeed * deltaTime, bDir.y * bossSpeed * deltaTime});

        if (bDir.x < 0) {
            m_bossSprite->setScale({-1.5f, 1.5f});
        } else {
            m_bossSprite->setScale({1.5f, 1.5f});
        }
    }

    // SHOOTING
    if (shouldShoot && bossStunTimer <= 0.0f) {
        bossShootTimer -= deltaTime;
        if (bossShootTimer <= 0.0f) {
            bossShootTimer = shootCooldown;
            
            if (bDist > 0) {
                float spreadAngle = 15.0f * 3.14159f / 180.0f;
                
                for (int b = 0; b < bulletCount; b++) {
                    float offset = (bulletCount == 1) ? 0.f : (b - 1) * spreadAngle;
                    float ca = std::cos(offset), sa = std::sin(offset);
                    sf::Vector2f spreadDir = {
                        bDir.x * ca - bDir.y * sa,
                        bDir.x * sa + bDir.y * ca
                    };
                    
                    EnemyProjectile ep(m_enemyParticleTexture);
                    ep.sprite.setOrigin({static_cast<float>(m_enemyParticleTexture.getSize().x) / 2.0f,
                                         static_cast<float>(m_enemyParticleTexture.getSize().y) / 2.0f});
                    ep.sprite.setPosition(bPos);
                    ep.direction = spreadDir;
                    ep.speed = 320.0f + (bossHP <= 10 ? 80.0f : 0.0f);
                    enemyProjectiles.push_back(ep);
                }
            }
        }
    }

    // COLLISION
    if (m_bossSprite->getGlobalBounds().findIntersection(m_player->getGlobalBounds())) {
        m_state = JUMPSCARE;
        jumpscareTimer = 0.0f;
        m_lobbyMusic.stop();
        if (m_jumpscareMusic.openFromFile("assets/jumpscare.mp3")) {
            m_jumpscareMusic.setVolume(static_cast<float>(m_volume));
            m_jumpscareMusic.play();
        }
        m_jumpscareSprite = std::make_unique<sf::Sprite>(m_bossTexture);
        m_jumpscareSprite->setOrigin({static_cast<float>(m_bossTexture.getSize().x) / 2.0f,
                                       static_cast<float>(m_bossTexture.getSize().y) / 2.0f});
        float bsScale = std::max(1920.0f / m_bossTexture.getSize().x,
                                 1080.0f / m_bossTexture.getSize().y);
        m_jumpscareSprite->setScale({bsScale, bsScale});
        m_jumpscareSprite->setPosition({1920.0f / 2.0f, 1080.0f / 2.0f});
    }
}
            }
        } // end !isAttacking

        // Camera positioning & Shake
        float mapCenterX = (lantaiData.width * lantaiData.tileWidth * MAP_SCALE) / 2.0f;
        float mapCenterY = (lantaiData.height * lantaiData.tileHeight * MAP_SCALE) / 2.0f;
        float shakeOffX = 0.f, shakeOffY = 0.f;
        if (isStage1 && m_player->getScreenShakeIntensity() > 0.f) {
            shakeOffX = ((rand() % 200) - 100) / 100.0f * m_player->getScreenShakeIntensity();
            shakeOffY = ((rand() % 200) - 100) / 100.0f * m_player->getScreenShakeIntensity();
        }
        m_gameView.setCenter({mapCenterX + shakeOffX, mapCenterY + shakeOffY});

        // Update active effects collision against enemies (Stage 1)
        if (isStage1) {
            auto& effects = m_player->getActiveEffects();
            for (auto& eff : effects) {
                if (!eff.active) continue;
                for (auto& en : enemies) {
                    if (en.active && eff.sprite.getGlobalBounds().findIntersection(en.sprite.getGlobalBounds())) {
                        
                        // BUFF OP: eff.active = false; DIHAPUS DARI SINI!
                        // Serangan tembus area
                        
                        en.hp -= stage1Wave;
                        if (en.hp <= 0) {
                            en.active = false; 
                            enemiesDefeated++; 
                            enemiesDefeatedThisWave++;
                            if (enemiesDefeated >= totalEnemiesToSpawn && m_droppedKey) {
                                keyDroppedByEnemy = true;
                                m_droppedKey->setPosition(en.sprite.getPosition());
                            }
                        }
                    }
                }
            }
        }

        // Update active effects collision against Boss (Stage 3)
        if (isStage3 && stage3Phase == 3 && m_bossSprite) {
            auto& effects = m_player->getActiveEffects();
            for (auto& eff : effects) {
                if (!eff.active) continue;
                if (eff.sprite.getGlobalBounds().findIntersection(m_bossSprite->getGlobalBounds())) {
                    eff.active = false;
                    bossHP--;
                    bossStunTimer = 0.8f; // Stun boss!
                    m_player->setScreenShakeTimer(0.2f); // Screenshake hit impact!
                    
                    if (bossHP <= 0) {
                        m_state = VICTORY;
                        narrativeLineIndex = 0;
                        narrativeLines = {
                        "CodeX: Akhirnya... Glitch tersebut telah dihapus.",
                        "System: Realitas telah berhasil dipulihkan ke kondisi semula.",
                        "???: Terima kasih... sudah mengakhiri ini.",
                        "Hingga jumpa di dunia baru, CodeX."
                    };
                        narrativeDisplayed = "";
                        typewriterTimer = 0.0f;
                        narrativeLineFinished = false;
                    }
                }
            }
        }

        if (isStage1) {
            // Wave & Rage mode progression
            if (enemiesDefeatedThisWave >= 8 && stage1Wave < 3) {
                stage1Wave++;
                enemiesDefeatedThisWave = 0;
                enemyMoveSpeed    = 120.0f + (stage1Wave - 1) * 65.0f;
                enemyShootCooldown = 2.0f  - (stage1Wave - 1) * 0.7f;
                enemyChaseRange   = 400.0f + (stage1Wave - 1) * 250.0f;
                maxEnemiesOnScreen = 5 + (stage1Wave - 1) * 2;
                if (stage1Wave >= 3) stage1RageMode = true;
                if (waveText) waveText->setString("WAVE " + std::to_string(stage1Wave));
            }

            // Spawn Enemies
            int activeOnScreenCount = 0;
            for (const auto& en : enemies) { if (en.active) activeOnScreenCount++; }

            if (activeOnScreenCount < maxEnemiesOnScreen && currentEnemiesSpawned < totalEnemiesToSpawn) {
                spawnTimer += deltaTime;
                float spawnDelay = 1.0f - (stage1Wave - 1) * 0.3f; 
                if (spawnDelay < 0.4f) spawnDelay = 0.4f; 

                if (spawnTimer >= spawnDelay) {
                    spawnTimer = 0.0f;
                    float scaledTileWidth  = lantaiData.tileWidth  * MAP_SCALE;
                    float scaledTileHeight = lantaiData.tileHeight * MAP_SCALE;
                    sf::Vector2f playerPos = m_player->getPosition();

                    bool spawnSuccess = false;
                    int attempts = 0;
                    while (!spawnSuccess && attempts < 200) {
                        attempts++;
                        int rx = rand() % lantaiData.width;
                        int ry = rand() % lantaiData.height;
                        int tileIndex = rx + ry * lantaiData.width;

                        if (lantaiData.tileArray[tileIndex] >= 0 && lantaiData.tileArray[tileIndex] != 78) {
                            float sx = rx * scaledTileWidth + scaledTileWidth / 2.0f;
                            float sy = ry * scaledTileHeight + scaledTileHeight / 2.0f;

                            float dx = sx - playerPos.x, dy = sy - playerPos.y;
                            float dist = std::sqrt(dx*dx + dy*dy);
                            if (dist < 200.0f) continue;

                            if (!isColliding(sx, sy, ruanganData, lantaiData, pintuData, false)) {
                                Enemy en(m_enemyTexture);
                                en.sprite.setOrigin({static_cast<float>(m_enemyTexture.getSize().x) / 2.0f,
                                                     static_cast<float>(m_enemyTexture.getSize().y) / 2.0f});
                                en.sprite.setPosition({sx, sy});
                                en.hp = (stage1Wave >= 2) ? 2 : 1;
                                float angle = (rand() % 360) * 3.14159f / 180.0f;
                                en.direction = { std::cos(angle), std::sin(angle) };
                                enemies.push_back(en);
                                currentEnemiesSpawned++;
                                spawnSuccess = true;
                            }
                        }
                    }
                }
            }

            // Update Enemy AI
            for (auto& en : enemies) {
                if (!en.active) continue;
                sf::Vector2f enPos  = en.sprite.getPosition();
                sf::Vector2f pPos   = m_player->getPosition();
                sf::Vector2f toPlayer = pPos - enPos;
                float distToPlayer = std::sqrt(toPlayer.x*toPlayer.x + toPlayer.y*toPlayer.y);

                bool shouldChase = stage1RageMode || (distToPlayer < enemyChaseRange);

                if (shouldChase) {
                    if (distToPlayer > 0) {
                        en.direction = { toPlayer.x / distToPlayer, toPlayer.y / distToPlayer };
                    }
                } else {
                    en.moveTimer += deltaTime;
                    if (en.moveTimer >= 2.0f) {
                        en.moveTimer = 0.0f;
                        float angle = (rand() % 360) * 3.14159f / 180.0f;
                        en.direction = { std::cos(angle), std::sin(angle) };
                    }
                }

                float nextX = enPos.x + en.direction.x * enemyMoveSpeed * deltaTime;
                float nextY = enPos.y + en.direction.y * enemyMoveSpeed * deltaTime;

                if (!isColliding(nextX, nextY, ruanganData, lantaiData, pintuData, pintuTerkunci)) {
                    en.sprite.move({en.direction.x * enemyMoveSpeed * deltaTime,
                                    en.direction.y * enemyMoveSpeed * deltaTime});
                } else {
                    en.direction = -en.direction;
                }

                en.shootTimer += deltaTime;
                if (en.shootTimer >= enemyShootCooldown) {
                    en.shootTimer = 0.0f;
                    if (distToPlayer > 0) {
                        sf::Vector2f dir = toPlayer / distToPlayer;

                        int bulletCount = (stage1Wave == 1) ? 1 : ((stage1Wave == 2) ? 3 : 5);
                        float spreadAngle = 20.0f * 3.14159f / 180.0f; 
                        
                        for (int b = 0; b < bulletCount; b++) {
                            float offset = (bulletCount == 1) ? 0.f : (b - (bulletCount / 2.0f) + 0.5f) * spreadAngle;
                            float ca = std::cos(offset), sa = std::sin(offset);
                            sf::Vector2f spreadDir = {
                                dir.x * ca - dir.y * sa,
                                dir.x * sa + dir.y * ca
                            };
                            EnemyProjectile ep(m_enemyParticleTexture);
                            ep.sprite.setOrigin({static_cast<float>(m_enemyParticleTexture.getSize().x)/2.0f,
                                                 static_cast<float>(m_enemyParticleTexture.getSize().y)/2.0f});
                            ep.sprite.setPosition(enPos);
                            ep.direction = spreadDir;
                            ep.speed = 400.0f + (stage1Wave - 1) * 80.0f; 
                            enemyProjectiles.push_back(ep);
                        }
                    }
                }
            }
        }

        // Update Projectiles & Collisions (both Stage 1 and Stage 3)
        if (isStage1 || isStage3) {
            for (auto& ep : enemyProjectiles) {
                if (!ep.active) continue;
                ep.sprite.move({ep.direction.x * ep.speed * deltaTime,
                                ep.direction.y * ep.speed * deltaTime});

                if (isColliding(ep.sprite.getPosition().x, ep.sprite.getPosition().y,
                                ruanganData, lantaiData, pintuData, pintuTerkunci)) {
                    ep.active = false;
                } else if (m_player->getIframeTimer() <= 0.f &&
                           ep.sprite.getGlobalBounds().findIntersection(m_player->getGlobalBounds())) {
                    ep.active = false;
                    
                    // BUFF OP: 1.2 detik I-Frame
                    m_player->takeDamage(1, 1.2f);
                    
                    if (hpText) hpText->setString("HP: " + std::to_string(m_player->getHP()));
                    if (m_player->getHP() <= 0) { 
                        m_state = MENU; 
                        resetGame(); 
                    }
                }
            }
            enemyProjectiles.erase(std::remove_if(enemyProjectiles.begin(), enemyProjectiles.end(),
                [](const EnemyProjectile& p){ return !p.active; }), enemyProjectiles.end());

            if (isStage1 && killCountText) {
                killCountText->setString("KILLS: " + std::to_string(enemiesDefeated) + " / " + std::to_string(totalEnemiesToSpawn));
            }
        }
    }
}

void Game::render() {
    m_window.clear(sf::Color(5, 10, 5)); 

    if (m_state == MENU || m_state == SETTINGS || m_state == WARNING1 || m_state == WARNING2 || m_state == NARRATIVE || m_state == STAGE1_START || m_state == STAGE2_START || m_state == STAGE3_START || m_state == FADETOPLAY || m_state == VICTORY)
    {
        m_window.setView(m_uiView);

        if (m_state == MENU || m_state == SETTINGS) {
            m_matrixRain.draw(m_window);

            sf::RectangleShape shadowOverlay(sf::Vector2f(1920.0f, 1080.0f));
            shadowOverlay.setFillColor(sf::Color(0, 0, 0, 160)); 
            m_window.draw(shadowOverlay);

            if (titleText) m_window.draw(*titleText);
            if (m_state == MENU) { 
                if (playText) m_window.draw(*playText); 
                if (settingsMenuText) m_window.draw(*settingsMenuText); 
                if (quitText) m_window.draw(*quitText); 
            } else { 
                if (volumeText) m_window.draw(*volumeText); 
                if (displayModeText) m_window.draw(*displayModeText); 
                if (backText) m_window.draw(*backText); 
            }
        }
        else if (m_state == WARNING1) { 
            if (warning1Title) m_window.draw(*warning1Title); 
            if (warning1Body) m_window.draw(*warning1Body); 
            if (continueText1) m_window.draw(*continueText1); 
        }
        else if (m_state == WARNING2) { 
            if (warning2Title) m_window.draw(*warning2Title); 
            if (warning2Body) m_window.draw(*warning2Body); 
            if (continueText2) m_window.draw(*continueText2); 
            if (exitText2) m_window.draw(*exitText2); 
        }
        else if (m_state == NARRATIVE || m_state == VICTORY) { 
            if (narrativeText) m_window.draw(*narrativeText); 
            if (narrativeLineFinished && clickToContinueText) m_window.draw(*clickToContinueText); 
        }
        else if (m_state == STAGE1_START) { 
            if (stage1StartText) m_window.draw(*stage1StartText); 
        }
        else if (m_state == STAGE2_START) { 
            if (stageCutsceneTimer < 2.0f) {
                if (stage2StartText) m_window.draw(*stage2StartText); 
            } else if (stageCutsceneTimer < 4.5f) {
                sf::RectangleShape redTint(sf::Vector2f(1920.0f, 1080.0f));
                redTint.setFillColor(sf::Color(150, 0, 0, 60));
                m_window.draw(redTint);
                
                float shakeX = (rand() % 20) - 10.0f;
                float shakeY = (rand() % 20) - 10.0f;
                if (runDramaticText) {
                    runDramaticText->setPosition({
                        1920.0f / 2.0f - runDramaticText->getGlobalBounds().size.x / 2.0f + shakeX, 
                        1080.0f / 2.0f - runDramaticText->getGlobalBounds().size.y / 2.0f + shakeY
                    });
                    m_window.draw(*runDramaticText);
                }
            }
        }
        else if (m_state == STAGE3_START) {
            sf::RectangleShape blackBg(sf::Vector2f(1920.0f, 1080.0f));
            blackBg.setFillColor(sf::Color::Black);
            m_window.draw(blackBg);

            if (!stage3Phase1Done) {
                if (stage3TitleText) m_window.draw(*stage3TitleText);
            } else {
                if (stage3QuestionText) m_window.draw(*stage3QuestionText);
            }
        }
        else if (m_state == FADETOPLAY) { 
            m_window.draw(fadeOverlay); 
        }
    }
    else if (m_state == JUMPSCARE) 
    {
        m_window.setView(m_uiView);
        m_window.clear(sf::Color::Black);
        if (m_jumpscareSprite) m_window.draw(*m_jumpscareSprite);
        
        float jsShakeX = (rand() % 40) - 20.0f;
        float jsShakeY = (rand() % 40) - 20.0f;
        if (m_jumpscareSprite) m_jumpscareSprite->setPosition({(1920.0f / 2.0f) + jsShakeX, (1080.0f / 2.0f) + jsShakeY});
    }
    else 
    {
        m_window.setView(m_gameView);

        if (isStage3) {
            m_window.draw(mapStage3Floor_wf);
            m_window.draw(mapStage3Walls_wf);
            m_window.draw(mapStage3Obj1);
            m_window.draw(mapStage3Obj2);
            m_window.draw(mapStage3Boxes);
        } else {
            if (isStage2 && !backData.tileArray.empty()) m_window.draw(mapBack);
            if (!lantaiData.tileArray.empty()) m_window.draw(mapLantai);
            if (!ruanganData.tileArray.empty()) m_window.draw(mapRuangan);
            if (isStage2 && !tembokData.tileArray.empty()) m_window.draw(mapTembok);
            if (isStage2 && !dekorasiData.tileArray.empty()) m_window.draw(mapDekorasi);
            
            if (!pintuData.tileArray.empty()) {
                if (!isStage2) { 
                    m_window.draw(mapPintu); 
                } else { 
                    if (hallwayLoopCount >= requiredLoops) m_window.draw(mapPintu); 
                }
            }
            if (!keyData.tileArray.empty() && !isStage1 && !isStage2 && !isStage3) m_window.draw(mapKey);
            if (isStage1 && keyDroppedByEnemy && m_droppedKey) m_window.draw(*m_droppedKey); 
        }

        m_player->draw(m_window);
        
        if (isStage2 && m_ghostSprite) m_window.draw(*m_ghostSprite);
        if (isStage3 && stage3Phase >= 2 && m_bossSprite) m_window.draw(*m_bossSprite);

        // Stage 3 glitch effects
        if (isStage3 && stage3Phase == 3) {
        m_window.setView(m_uiView);
        
        if (stage3RedAlpha > 0.0f) {
            sf::RectangleShape redTint(sf::Vector2f(1920.0f, 1080.0f));
            redTint.setFillColor(sf::Color(150, 0, 0, static_cast<uint8_t>(stage3RedAlpha)));
            m_window.draw(redTint);
        }
        
        if (bossHP <= 10) {
            float glitchAmount = (1.0f - (bossHP / 10.0f));
            int numGlitchLines = static_cast<int>(glitchAmount * 8.0f);
            
            for (int i = 0; i < numGlitchLines; i++) {
                int randomY = rand() % 1080;
                int randomHeight = (rand() % 20) + 5;
                int randomOffsetX = (rand() % 40) - 20;
                
                sf::RectangleShape glitchLine(sf::Vector2f(1920.0f + abs(randomOffsetX) * 2, randomHeight));
                glitchLine.setPosition({static_cast<float>(randomOffsetX), static_cast<float>(randomY)});
                glitchLine.setFillColor(sf::Color(255, 0, 0, 80));
                m_window.draw(glitchLine);
            }
        }
    }

        if (isStage1 || isStage2) {
            for (const auto& en : enemies) { if (en.active) m_window.draw(en.sprite); }
            for (const auto& ep : enemyProjectiles) { if (ep.active) m_window.draw(ep.sprite); }
        }

        m_window.setView(m_uiView);

        if (isStage2 && stage2VignetteAlpha > 0.0f) {
            sf::RectangleShape vignette(sf::Vector2f(1920.0f, 1080.0f));
            vignette.setFillColor(sf::Color(0, 0, 0, static_cast<uint8_t>(stage2VignetteAlpha)));
            m_window.draw(vignette);
        }
        if (isStage3 && stage3RedAlpha > 0.0f) {
            sf::RectangleShape redTint(sf::Vector2f(1920.0f, 1080.0f));
            redTint.setFillColor(sf::Color(150, 0, 0, static_cast<uint8_t>(stage3RedAlpha)));
            m_window.draw(redTint);
        }
        
        if (m_state == PLAYING && (isStage1 || isStage2 || isStage3)) { 
            if (hpText) m_window.draw(*hpText); 
        }
        if (m_state == PLAYING && isStage1) {
            if (waveText) m_window.draw(*waveText);
            if (killCountText) m_window.draw(*killCountText);
            float iframe = m_player->getIframeTimer();
            if (iframe > 0.f && static_cast<int>(iframe * 10) % 2 == 0) {
                sf::RectangleShape hitFlash(sf::Vector2f(1920.0f, 1080.0f));
                hitFlash.setFillColor(sf::Color(180, 0, 0, 60));
                m_window.draw(hitFlash);
            }
            if (stage1RageMode) {
                sf::RectangleShape rageTint(sf::Vector2f(1920.0f, 1080.0f));
                rageTint.setFillColor(sf::Color(120, 0, 0, 30));
                m_window.draw(rageTint);
                if (static_cast<int>(stageCutsceneTimer * 3) % 2 == 0) {
                    if (rageModeText) m_window.draw(*rageModeText);
                }
            }
        }
        if (m_state == PLAYING && (isStage2 || isStage3)) {
            bool shiftHeld = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LShift) ||
                             sf::Keyboard::isKeyPressed(sf::Keyboard::Key::RShift);
            if (shiftHeld) {
                if (sprintActiveText) m_window.draw(*sprintActiveText);
            } else {
                if (sprintHintText) m_window.draw(*sprintHintText);
            }
        }
        if (m_state == PLAYING && isStage3 && stage3Phase == 3) {
            // Draw boss health bar
            float hpPercentage = static_cast<float>(bossHP) / static_cast<float>(maxBossHP);
            if (hpPercentage < 0.0f) hpPercentage = 0.0f;
            bossHealthBarFill.setSize({600.0f * hpPercentage, 24.0f});
            
            if (bossNameText) m_window.draw(*bossNameText);
            m_window.draw(bossHealthBarOutline);
            m_window.draw(bossHealthBarFill);
        }
        if (m_state == CUTSCENE) { 
            m_window.draw(cutsceneOverlay); 
            if (cutsceneText) m_window.draw(*cutsceneText); 
            if (continueTextCutscene) m_window.draw(*continueTextCutscene); 
        }
    }

    m_window.setView(m_uiView);
    if (m_state != JUMPSCARE) m_window.draw(fadeOverlay); 
    m_window.display();
}

void Game::run() {
    sf::Clock clock;
    while (m_window.isOpen()) {
        float deltaTime = clock.restart().asSeconds();
        processEvents();
        update(deltaTime);
        render();
    }   
}