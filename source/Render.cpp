#include "Render.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <random>
#include <string>

namespace {
    bool loadTexture(sf::Texture& texture, const char* path)
    {
        if (texture.loadFromFile(path))
            return true;
        std::cerr << "Failed to load texture: " << path << '\n';
        return false;
    }

    sf::Vector2f opaqueCenter(const sf::Texture& texture)
    {
        const sf::Image image = texture.copyToImage();
        const sf::Vector2u size = image.getSize();

        unsigned minX = size.x, minY = size.y, maxX = 0, maxY = 0;
        bool found = false;
        for (unsigned y = 0; y < size.y; ++y) {
            for (unsigned x = 0; x < size.x; ++x) {
                if (image.getPixel({x, y}).a == 0)
                    continue;
                found = true;
                minX = MIN(minX, x);  maxX = MAX(maxX, x);
                minY = MIN(minY, y);  maxY = MAX(maxY, y);
            }
        }
        if (!found)
            return { size.x * 0.5f, size.y * 0.5f };

        return { (minX + maxX + 1) * 0.5f, (minY + maxY + 1) * 0.5f };
    }

    const sf::Color MAP_FLOOR_COLOR{100, 100, 100};

    const sf::Color GAME_OVER_OVERLAY_COLOR{0, 0, 0, 170};
    const sf::Color GAME_OVER_TEXT_COLOR{200, 30, 30};
    const sf::Color BUTTON_IDLE_COLOR{190, 190, 190};
}

Render::Render(sf::RenderWindow& win)
    : window(win), playerSprite(playerWalkTextures[0][0]), arrowSprite(arrowTexture), enemySprite(enemyWalkTextures[0][0])
    , mapSprite(mapTexture.getTexture()), scoreText(scoreFont, "", 24), scoreSprite(scoreTexture.getTexture())
    , playButtonSprite(playButtonTexture), exitButtonSprite(exitButtonTexture)
    , gameOverText(scoreFont, GAME_OVER_TEXT, GAME_OVER_FONT_SIZE)
    , itemText(scoreFont, "loop", 14) // Configuração do texto do item
    , floatingText(scoreFont, "", 18) // Configuração do texto flutuante
    , instructionsTitle(scoreFont, "HOW TO PLAY", 72) // NOVO
    , instructionsBody(scoreFont, "", 40)       
    , winText(scoreFont, "YOU WIN!", GAME_OVER_FONT_SIZE) // NOVO
{
    hudView = window.getDefaultView();
    scoreText.setPosition({16.0f, 16.0f});
    scoreText.setFillColor(sf::Color::White);
    scoreText.setOutlineColor(sf::Color::Black);
    scoreText.setOutlineThickness(2.0f);

     itemCircle.setRadius(TILE_SIZE * 0.25f);
    itemCircle.setOrigin({TILE_SIZE * 0.25f, TILE_SIZE * 0.25f});
    itemCircle.setOutlineThickness(2.0f);
    itemCircle.setOutlineColor(sf::Color::Black);

     itemText.setFillColor(sf::Color::White);
    itemText.setOutlineColor(sf::Color::Black);
    itemText.setOutlineThickness(2.0f);
    
    // Texto flutuante (que sobe)
    floatingText.setFillColor(sf::Color::Yellow);
    floatingText.setOutlineColor(sf::Color::Black);
    floatingText.setOutlineThickness(2.0f);
}

void Render::setupMapView(float zoom)
{
    if(zoom == 0) return;

    const sf::Vector2u windowSize = window.getSize();
    mapView.setSize({ (float)windowSize.x / zoom, (float)windowSize.y / zoom });
    mapView.setCenter(mapView.getSize() * 0.5f);
    window.setView(mapView);
}

sf::RenderWindow& Render::getWindow() {  return window; }

bool Render::loadResources(){
    for (int d = 0; d < PLAYER_DIRECTION_COUNT; ++d)
        for (int f = 0; f < PLAYER_WALK_FRAMES; ++f)
            if (!loadTexture(playerWalkTextures[d][f], PLAYER_WALK_TEX[d][f]))
                return false;

    for (int d = 0; d < ENEMY_DIRECTION_COUNT; ++d)
        for (int f = 0; f < ENEMY_WALK_FRAMES; ++f)
            if (!loadTexture(enemyWalkTextures[d][f], ENEMY_WALK_TEX[d][f]))
                return false;

    if (!loadTexture(arrowTexture, ARROW_TEX) ||
        !loadTexture(playButtonTexture, PLAY_BTN_TEX) ||
        !loadTexture(exitButtonTexture, EXIT_BTN_TEX))
        return false;

    for (int i = 0; i < WALL_VARIANT_COUNT; ++i)
        if (!loadTexture(wallTextures[i], WALL_TEX[i]))
            return false;

    if (!scoreFont.openFromFile(MENU_FONT) || !scoreTexture.resize(window.getSize()))
        return false;

    scoreSprite.setTexture(scoreTexture.getTexture(), true);

    arrowSprite.setTexture(arrowTexture, true);
    arrowSprite.setOrigin(opaqueCenter(arrowTexture));

    wallSprites.clear();
    wallSprites.reserve(WALL_VARIANT_COUNT);
    for (int i = 0; i < WALL_VARIANT_COUNT; ++i) {
        const sf::Vector2u size = wallTextures[i].getSize();
        if (size.x == 0 || size.y == 0) {
            std::cerr << "Wall texture is empty: " << WALL_TEX[i] << '\n';
            return false;
        }
        wallSprites.emplace_back(wallTextures[i]);
        wallSprites.back().setScale({ TILE_SIZE / static_cast<float>(size.x),
                                      TILE_SIZE / static_cast<float>(size.y) });
    }

    const sf::Vector2f hud = hudView.getSize();

    gameOverText.setFillColor(GAME_OVER_TEXT_COLOR);
    gameOverText.setOutlineColor(sf::Color::Black);
    gameOverText.setOutlineThickness(6.0f);
    {
        const sf::FloatRect b = gameOverText.getLocalBounds();
        gameOverText.setOrigin({ b.position.x + b.size.x * 0.5f, b.position.y + b.size.y * 0.5f });
        gameOverText.setPosition({ hud.x * 0.5f, hud.y * 0.28f });
    }

    winText.setFillColor(sf::Color::Green); // Texto verde
    winText.setOutlineColor(sf::Color::Black);
    winText.setOutlineThickness(6.0f);
    {
        const sf::FloatRect b = winText.getLocalBounds();
        winText.setOrigin({ b.position.x + b.size.x * 0.5f, b.position.y + b.size.y * 0.5f });
        winText.setPosition({ hud.x * 0.5f, hud.y * 0.28f });
    }

    auto placeButton = [&](sf::Sprite& sprite, const sf::Texture& tex, float centerY) {
        const sf::Vector2u size = tex.getSize();
        sprite.setTexture(tex, true);
        sprite.setOrigin({ size.x * 0.5f, size.y * 0.5f });
        sprite.setScale({ GAME_OVER_BUTTON_SCALE, GAME_OVER_BUTTON_SCALE });
        sprite.setPosition({ hud.x * 0.5f, centerY });
    };
    const float playY = hud.y * 0.52f;
    const float exitY = playY + playButtonTexture.getSize().y * GAME_OVER_BUTTON_SCALE + GAME_OVER_BUTTON_GAP;
    placeButton(playButtonSprite, playButtonTexture, playY);
    placeButton(exitButtonSprite, exitButtonTexture, exitY);

    constexpr unsigned TEX_SIZE = 256;
    sf::Image darknessImg({ TEX_SIZE, TEX_SIZE }, sf::Color::Black);
    const float half = static_cast<float>(TEX_SIZE) * 0.5f;

    for(unsigned y = 0; y < TEX_SIZE; ++y) {
        for (unsigned x = 0; x < TEX_SIZE; ++x) {
            const float dx = (static_cast<float>(x) + 0.5f - half) / half;
            const float dy = (static_cast<float>(y) + 0.5f - half) / half;
            const float dist = CLAMP(std::sqrt(dx * dx + dy * dy), 0.0f, 1.0f);
            
            // 0.30f = O raio transparente em volta do player (aumentado para o circulo ficar bonito)
            const float t = CLAMP((dist - 0.30f) / 0.70f, 0.0f, 1.0f);
            const float alphaF = t * t * (3.0f - 2.0f * t);
            const auto alpha = static_cast<std::uint8_t>(alphaF * 255.0f + 0.5f);
            darknessImg.setPixel({ x, y }, sf::Color(0, 0, 0, alpha));
        }
    }

    if(!darknessTex.loadFromImage(darknessImg))
        return false;
    
    darknessTex.setSmooth(true);
    instructionsTitle.setFillColor(sf::Color::White);
    instructionsTitle.setOutlineColor(sf::Color::Black);
    instructionsTitle.setOutlineThickness(6.0f);
    
    // Texto multilinha com instruções
    instructionsBody.setString(
        "WASD or Arrows: Move\n"
        "Mouse Left Click: Shoot\n\n"
        "Collect the glowing items to gain buffs:\n"
        "Red: +1 HP\n"
        "Blue: +1 Speed\n"
        "Orange: +1 Damage\n\n"
        "Survive the enemies!"
    );
    instructionsBody.setFillColor(sf::Color::White);
    instructionsBody.setOutlineColor(sf::Color::Black);
    instructionsBody.setOutlineThickness(3.0f);
    return true;
}

void Render::beginFrame() { window.clear({100, 0, 0}); }

void Render::updateCamera(const Player& player, const TileMap& tileMap)
{
    float mapWidth  = (float)tileMap.width()  * TILE_SIZE;
    float mapHeight = (float)tileMap.height() * TILE_SIZE;

    sf::Vector2f viewSize = mapView.getSize();
    float halfW = viewSize.x * 0.5f;
    float halfH = viewSize.y * 0.5f;

    float camX = player.body.position.x;
    float camY = player.body.position.y;

    if(mapWidth > viewSize.x)
        camX = CLAMP(camX, halfW, mapWidth - halfW);
    else
        camX = mapWidth * 0.5f;

    if(mapHeight > viewSize.y)
        camY = CLAMP(camY, halfH, mapHeight - halfH);
    else
        camY = mapHeight * 0.5f;

    mapView.setCenter({ camX, camY });
    window.setView(mapView);
}

void Render::drawWalls(sf::RenderTarget& target, const TileMap& tileMap)
{
    const int cols = tileMap.width();
    const int rows = tileMap.height();

    for(int row = 0 ; row < rows ; row++){
        for(int col = 0 ; col < cols ; col++){
            if(!tileMap.isWall(col, row))
                continue;

            sf::Sprite& sprite = wallSprites[wallVariants[static_cast<size_t>(row) * cols + col]];
            sprite.setPosition({(float)col * TILE_SIZE, (float)row * TILE_SIZE});
            target.draw(sprite);
        }
    }
}

void Render::drawDarkness(const Vector2D& lightCenter, float lightRadius) {
    if (lightRadius <= 0.0f) return;

    const sf::Vector2f viewCenter = mapView.getCenter();
    const sf::Vector2f viewSize   = mapView.getSize();

    const float viewLeft   = viewCenter.x - viewSize.x * 0.5f;
    const float viewRight  = viewCenter.x + viewSize.x * 0.5f;
    const float viewTop    = viewCenter.y - viewSize.y * 0.5f;
    const float viewBottom = viewCenter.y + viewSize.y * 0.5f;

    const float boxLeft   = lightCenter.x - lightRadius;
    const float boxRight  = lightCenter.x + lightRadius;
    const float boxTop    = lightCenter.y - lightRadius;
    const float boxBottom = lightCenter.y + lightRadius;

    // 1. Círculo de luz
    sf::Sprite lightMask(darknessTex);
    const sf::Vector2u texSize = darknessTex.getSize();
    const float diameter = lightRadius * 2.0f;
    lightMask.setScale({
        diameter / static_cast<float>(texSize.x),
        diameter / static_cast<float>(texSize.y)
    });
    lightMask.setPosition({ boxLeft, boxTop });
    window.draw(lightMask);

    // 2. Retângulos pretos que cobrem o resto da tela
    auto drawBlackRect = [this](float left, float top, float right, float bottom) {
        if (right <= left || bottom <= top) return;
        sf::RectangleShape rect({ right - left, bottom - top });
        rect.setPosition({ left, top });
        rect.setFillColor(sf::Color::Black);
        window.draw(rect);
    };

    drawBlackRect(viewLeft, viewTop, viewRight, MIN(viewBottom, boxTop));
    drawBlackRect(viewLeft, MAX(viewTop, boxBottom), viewRight, viewBottom);

    const float midTop    = MAX(viewTop, boxTop);
    const float midBottom = MIN(viewBottom, boxBottom);
    drawBlackRect(viewLeft, midTop, MIN(viewRight, boxLeft), midBottom);
    drawBlackRect(MAX(viewLeft, boxRight), midTop, viewRight, midBottom);
}

void Render::buildMap(const TileMap& tileMap)
{
    const int cols = tileMap.width();
    const int rows = tileMap.height();

    mapBuilt  = true;    
    mapCached = false;
    wallVariants.clear();
    if(cols <= 0 || rows <= 0) return;

    std::mt19937 rng(static_cast<unsigned>(SEED));
    std::uniform_int_distribution<int> pick(0, WALL_VARIANT_COUNT - 1);
    wallVariants.resize(static_cast<size_t>(cols) * rows);
    for(std::uint8_t& v : wallVariants)
        v = static_cast<std::uint8_t>(pick(rng));

    const sf::Vector2u pixelSize{ static_cast<unsigned>(cols * TILE_SIZE),
                                  static_cast<unsigned>(rows * TILE_SIZE) };
    const unsigned maxSize = sf::Texture::getMaximumSize();
    if(pixelSize.x > maxSize || pixelSize.y > maxSize || !mapTexture.resize(pixelSize)){
        std::cerr << "Map texture " << pixelSize.x << "x" << pixelSize.y
                  << " not available (GPU max " << maxSize << "); drawing the map every frame.\n";
        return;
    }

    mapTexture.clear(MAP_FLOOR_COLOR);
    drawWalls(mapTexture, tileMap);
    mapTexture.display();

    mapSprite.setTexture(mapTexture.getTexture(), true);
    mapSprite.setPosition({0.0f, 0.0f});
    mapCached = true;
}

void Render::drawMap(TileMap& tileMap)
{
    const size_t cells = static_cast<size_t>(tileMap.width()) * tileMap.height();
    if(!mapBuilt || wallVariants.size() != cells)
        buildMap(tileMap);

    if(mapCached){
        window.draw(mapSprite);
        return;
    }

    if(wallVariants.empty())
        return;
    sf::RectangleShape floorRect({ (float)tileMap.width() * TILE_SIZE, (float)tileMap.height() * TILE_SIZE });
    floorRect.setFillColor(MAP_FLOOR_COLOR);
    window.draw(floorRect);
    drawWalls(window, tileMap);
}

void Render::drawEntity(Player& player)
{
    if(!player.active) return;

    const PlayerAnimState anim = player.animState();
    const sf::Texture& texture = playerWalkTextures[static_cast<int>(anim.direction)][anim.frame];

    const sf::Vector2u tex = texture.getSize();
    if(tex.x == 0 || tex.y == 0) return;

    playerSprite.setTexture(texture, true);
    playerSprite.setOrigin({ tex.x * 0.5f, tex.y * 0.5f });
    playerSprite.setScale({ 2.f * player.collision.halfExtents.x / (float)tex.x,
                            2.f * player.collision.halfExtents.y / (float)tex.y });
    playerSprite.setPosition({ player.body.position.x , player.body.position.y });
    window.draw(playerSprite);
}

void Render::drawEntity(Enemy& enemy){
    if(!enemy.active) return;
    
    const EnemyAnimState anim = enemy.animState();
    const sf::Texture& texture = enemyWalkTextures[static_cast<int>(anim.direction)][anim.frame];

    const sf::Vector2u tex = texture.getSize();
    if(tex.x == 0 || tex.y == 0) return;

    enemySprite.setTexture(texture, true);
    enemySprite.setOrigin({ tex.x * 0.5f, tex.y * 0.5f });
    enemySprite.setScale({ 2.f * enemy.collision.halfExtents.x / (float)tex.x,
                           2.f * enemy.collision.halfExtents.y / (float)tex.y });
    enemySprite.setPosition({ enemy.body.position.x , enemy.body.position.y });
    
    // NOVO: Fica vermelho se estiver buffado
    if (enemy.isBuffed()) {
        enemySprite.setColor(sf::Color(255, 150, 150)); // Vermelho claro
    } else {
        enemySprite.setColor(sf::Color::White); // Normal
    }

    window.draw(enemySprite);
}

void Render::drawProjectiles(const Player& player)
{
    const sf::Vector2u tex = arrowTexture.getSize();
    if (tex.x == 0 || tex.y == 0) return;

    const float scale = ARROW_SPRITE_SCALE * 2.f * player.collision.halfExtents.x / (float)tex.x;
    arrowSprite.setScale({ scale, scale });

    for (int i = 0; i < MAX_PLAYER_PROJECTILES ; ++i) {
        const Projectile& projectile = player.projectileAt(i);
        if (!projectile.active) continue;

        const Vector2D& v = projectile.body.velocity;
        arrowSprite.setRotation(sf::radians(std::atan2(v.y, v.x)) + sf::degrees(ARROW_ROTATION_OFFSET_DEG));
        arrowSprite.setPosition({
            projectile.body.position.x,
            projectile.body.position.y
        });
        window.draw(arrowSprite);
    }
}

void Render::drawScore(int score, float hp, float speed, float damage)
{
    // Verifica se qualquer um dos atributos mudou
    if (scoreNeedsRedraw || score != lastScore || hp != lastHp || speed != lastSpeed || damage != lastDamage) {
        scoreText.setString(
            "hp: " + std::to_string(static_cast<int>(hp)) +
            "   speed: " + std::to_string(static_cast<int>(speed)) +
            "   damage: " + std::to_string(static_cast<int>(damage)) +
            "   score: " + std::to_string(score)
        );

        scoreTexture.clear(sf::Color::Transparent);
        scoreTexture.draw(scoreText);
        scoreTexture.display();

        // Atualiza o cache
        lastScore = score;
        lastHp = hp;
        lastSpeed = speed;
        lastDamage = damage;
        scoreNeedsRedraw = false;
    }

    window.setView(hudView);
    scoreSprite.setPosition({0.0f, 0.0f});
    window.draw(scoreSprite);
    window.setView(mapView);
}

void Render::drawItems(const BuffItem* items, int count) {
    for (int i = 0; i < count; ++i) {
        const BuffItem& item = items[i];
        if (!item.active) continue;

        // Cores diferentes dependendo do tipo
        if (item.type == BuffType::HP) itemCircle.setFillColor(sf::Color::Red);
        else if (item.type == BuffType::Speed) itemCircle.setFillColor(sf::Color::Blue);
        else itemCircle.setFillColor(sf::Color(255, 165, 0)); // Laranja para Dano

        // Animação de flutuar pra cima e pra baixo
        float offsetY = std::sin(item.bobTimer) * 8.0f;
        itemCircle.setPosition({ item.body.position.x, item.body.position.y + offsetY });
        window.draw(itemCircle);

        // Desenha o texto "loop" embaixo
        itemText.setString("LOOT");
        sf::FloatRect bounds = itemText.getLocalBounds();
        itemText.setOrigin({ bounds.position.x + bounds.size.x * 0.5f, bounds.position.y + bounds.size.y * 0.5f });
        itemText.setPosition({ item.body.position.x, item.body.position.y + TILE_SIZE * 0.4f + offsetY });
        window.draw(itemText);
    }
}

void Render::drawFloatingTexts(const std::vector<FloatingText>& texts) {
    window.setView(mapView);

    for (const auto& ft : texts) {
        floatingText.setString(ft.text);
        
        float alpha = CLAMP(ft.lifetime / 1.5f, 0.0f, 1.0f);
        std::uint8_t a = static_cast<std::uint8_t>(alpha * 255);
        
        // NOVO: Usa a cor do texto, mas aplica o fade out (transparência)
        sf::Color finalColor = ft.color;
        finalColor.a = a;
        floatingText.setFillColor(finalColor);
        
        // A borda continua preta, mas também com fade out
        floatingText.setOutlineColor(sf::Color(0, 0, 0, a));

        sf::FloatRect bounds = floatingText.getLocalBounds();
        floatingText.setOrigin({ bounds.position.x + bounds.size.x * 0.5f, bounds.position.y + bounds.size.y * 0.5f });
        floatingText.setPosition({ ft.position.x, ft.position.y });
        
        window.draw(floatingText);
    }
}

void Render::drawGameOver()
{
    window.setView(hudView);

    sf::RectangleShape overlay(hudView.getSize());
    overlay.setFillColor(GAME_OVER_OVERLAY_COLOR);
    window.draw(overlay);

    const sf::Vector2f mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window), hudView);
    playButtonSprite.setColor(playButtonSprite.getGlobalBounds().contains(mouse) ? sf::Color::White : BUTTON_IDLE_COLOR);
    exitButtonSprite.setColor(exitButtonSprite.getGlobalBounds().contains(mouse) ? sf::Color::White : BUTTON_IDLE_COLOR);

    window.draw(gameOverText);
    window.draw(playButtonSprite);
    window.draw(exitButtonSprite);

    window.setView(mapView);
}

void Render::drawInstructions()
{
    window.setView(hudView);

    // Fundo escuro (mesmo overlay do game over)
    sf::RectangleShape overlay(hudView.getSize());
    overlay.setFillColor(GAME_OVER_OVERLAY_COLOR);
    window.draw(overlay);

    const sf::Vector2f hud = hudView.getSize();

    // Centraliza o Título
    sf::FloatRect titleBounds = instructionsTitle.getLocalBounds();
    instructionsTitle.setOrigin({ titleBounds.position.x + titleBounds.size.x * 0.5f, titleBounds.position.y + titleBounds.size.y * 0.5f });
    instructionsTitle.setPosition({ hud.x * 0.5f, hud.y * 0.15f });
    window.draw(instructionsTitle);

    // Centraliza o Corpo do texto
    sf::FloatRect bodyBounds = instructionsBody.getLocalBounds();
    instructionsBody.setOrigin({ bodyBounds.position.x + bodyBounds.size.x * 0.5f, bodyBounds.position.y + bodyBounds.size.y * 0.5f });
    instructionsBody.setPosition({ hud.x * 0.5f, hud.y * 0.50f });
    window.draw(instructionsBody);

    // Configura o botão de Play para ficar na parte de baixo da tela
    playButtonSprite.setTexture(playButtonTexture, true);
    playButtonSprite.setOrigin({ playButtonTexture.getSize().x * 0.5f, playButtonTexture.getSize().y * 0.5f });
    playButtonSprite.setScale({ GAME_OVER_BUTTON_SCALE, GAME_OVER_BUTTON_SCALE });
    playButtonSprite.setPosition({ hud.x * 0.5f, hud.y * 0.85f });

    // Efeito de hover
    const sf::Vector2f mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window), hudView);
    playButtonSprite.setColor(playButtonSprite.getGlobalBounds().contains(mouse) ? sf::Color::White : BUTTON_IDLE_COLOR);

    window.draw(playButtonSprite);

    window.setView(mapView);
}

void Render::drawWinScreen()
{
    window.setView(hudView);

    // Fundo escuro
    sf::RectangleShape overlay(hudView.getSize());
    overlay.setFillColor(GAME_OVER_OVERLAY_COLOR);
    window.draw(overlay);

    const sf::Vector2f hud = hudView.getSize();
    const sf::Vector2f mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window), hudView);

    // Posiciona os botões no centro para a tela de vitória
    playButtonSprite.setPosition({ hud.x * 0.5f, hud.y * 0.52f });
    const float exitY = hud.y * 0.52f + playButtonTexture.getSize().y * GAME_OVER_BUTTON_SCALE + GAME_OVER_BUTTON_GAP;
    exitButtonSprite.setPosition({ hud.x * 0.5f, exitY });

    // Hover dos botões
    playButtonSprite.setColor(playButtonSprite.getGlobalBounds().contains(mouse) ? sf::Color::White : BUTTON_IDLE_COLOR);
    exitButtonSprite.setColor(exitButtonSprite.getGlobalBounds().contains(mouse) ? sf::Color::White : BUTTON_IDLE_COLOR);

    window.draw(winText);
    window.draw(playButtonSprite);
    window.draw(exitButtonSprite);

    window.setView(mapView);
}

MenuAction Render::winButtonAt(const sf::Vector2i& mousePixel) const
{
    const sf::Vector2f p = window.mapPixelToCoords(mousePixel, hudView);
    if (playButtonSprite.getGlobalBounds().contains(p)) return MenuAction::Play;
    if (exitButtonSprite.getGlobalBounds().contains(p)) return MenuAction::Exit;
    return MenuAction::None;
}

MenuAction Render::gameOverButtonAt(const sf::Vector2i& mousePixel) const
{
    const sf::Vector2f p = window.mapPixelToCoords(mousePixel, hudView);
    if (playButtonSprite.getGlobalBounds().contains(p)) return MenuAction::Play;
    if (exitButtonSprite.getGlobalBounds().contains(p)) return MenuAction::Exit;
    return MenuAction::None;
}

MenuAction Render::instructionsButtonAt(const sf::Vector2i& mousePixel) const
{
    const sf::Vector2f p = window.mapPixelToCoords(mousePixel, hudView);
    if (playButtonSprite.getGlobalBounds().contains(p)) return MenuAction::Play;
    return MenuAction::None;
}

void Render::endFrame() { window.display(); }