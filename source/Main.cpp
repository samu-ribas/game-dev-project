#include <SFML/Graphics.hpp>
#include <random>
#include <vector>
#include <iostream>
#include "Render.hpp"
#include "TileMap.hpp"
#include "Dungeon2D.hpp"
#include "CollisionManager.hpp"
#include "Enemy.hpp"
#include "BuffItem.hpp" // Necessário para os itens

enum class GameState { Instructions, Playing, GameOver, Win };

struct GameWorld {
    Render render;
    Dungeon2D dungeon;
    TileMap tileMap;
    Player player;
    Enemy enemies[MAX_ENEMIES];
	 bool enemiesBuffed = false; // NOVO
    
    // NOVOS: Itens e Textos
    BuffItem items[10];
    std::vector<FloatingText> floatingTexts;
	
    CollisionManager colManager;
    int score = 0;
    GameState state = GameState::Playing;
    
    GameWorld(sf::RenderWindow& win) 
        : render(win),
          dungeon(MAP_WIDTH, MAP_HEIGHT),
          colManager(MAP_WIDTH * TILE_SIZE, MAP_HEIGHT * TILE_SIZE, GRID_CELL_SIZE) 
    {}
};

bool init(GameWorld& world);
void update(GameWorld& world, float dt, const std::vector<const Entity*>& entities, std::vector<const Entity*>& visible);
void renderFrame(GameWorld& world);
void restart(GameWorld& world);
void spawnItems(GameWorld& world); // NOVO

int main ()
{
    sf::RenderWindow win(sf::VideoMode({RESOLUTION_WIDTH, RESOLUTION_HEIGHT}), "JOGUINHO");
    sf::Clock clock;
    GameWorld world(win);
    std::vector<const Entity*> entities;
    std::vector<const Entity*> visible;
	world.state = GameState::Instructions; 
    if(!init(world))    
        return -1;

    entities.reserve(1 + ARRAY_LEN(world.enemies));
    entities.push_back(&world.player);
    for(Enemy& enemy : world.enemies) 
        entities.push_back(&enemy);

   while(world.render.getWindow().isOpen())
    {
        while(const std::optional event = world.render.getWindow().pollEvent())
        {
            if(event->is<sf::Event::Closed>())
                world.render.getWindow().close();
            
            else if(world.state == GameState::Instructions) {
                const auto* click = event->getIf<sf::Event::MouseButtonPressed>();
                if(click && click->button == sf::Mouse::Button::Left){
                    if(world.render.instructionsButtonAt(click->position) == MenuAction::Play){
                        restart(world); 
                    }
                }
            }
            else if(world.state == GameState::GameOver) {
                const auto* click = event->getIf<sf::Event::MouseButtonPressed>();
                if(click && click->button == sf::Mouse::Button::Left){
                    switch(world.render.gameOverButtonAt(click->position)){
                        case MenuAction::Play:  restart(world); break;
                        case MenuAction::Exit:  world.render.getWindow().close(); break;
                        case MenuAction::None:  break;
                    }
                }
            }
            // NOVO: Trata cliques na tela de Vitória
            else if(world.state == GameState::Win) {
                const auto* click = event->getIf<sf::Event::MouseButtonPressed>();
                if(click && click->button == sf::Mouse::Button::Left){
                    switch(world.render.winButtonAt(click->position)){
                        case MenuAction::Play:  restart(world); break;
                        case MenuAction::Exit:  world.render.getWindow().close(); break;
                        case MenuAction::None:  break;
                    }
                }
            }
        }
        
        const float elapsed = clock.restart().asSeconds();
        float dt = (FIXED_DT < elapsed) ? FIXED_DT : elapsed;

        if(world.state == GameState::Playing){
            if(dt > 0)
                update(world, dt, entities, visible);
            
            // NOVO: Verifica condições de fim de jogo
            if(world.player.hp <= 0.0f) {
                world.state = GameState::GameOver;
            } else {
                // Se todos os inimigos estiverem inativos, o jogador vence!
                bool allDead = true;
                for(const Enemy& enemy : world.enemies) {
                    if(enemy.active) { 
                        allDead = false; 
                        break; 
                    }
                }
                if(allDead) world.state = GameState::Win;
            }
        }
        renderFrame(world);
    }
    return 0;
}

void spawnItems(GameWorld& world) {
    std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<int> typeDist(0, 2);

    for (int i = 0; i < 10; ++i) {
        int col = 0, row = 0;
        world.tileMap.randomEmptyCell(col, row, rng);
        world.items[i].init(static_cast<BuffType>(typeDist(rng)), world.tileMap.toWorld(col, row));
    }
}

bool init(GameWorld& world){
    world.render.getWindow().setFramerateLimit(FRAME_RATE);
    world.dungeon.generate(SEED);
    world.tileMap.loadFromDungeon(world.dungeon);

    if(!world.render.loadResources()) 
        return false;

    int startCol = 0, startRow = 0;
    world.tileMap.randomEmptyCell(startCol, startRow);
    world.player.body.position = world.tileMap.toWorld(startCol, startRow);

    const unsigned enemySeed = std::random_device{}();
    Enemy::spawnEnemies(world.enemies, ARRAY_LEN(world.enemies), world.tileMap, enemySeed);

    world.render.setupMapView(MAP_ZOOM);
    spawnItems(world); // NOVO: Spawna os itens
    return true;
}

void update(GameWorld& world, float dt, const std::vector<const Entity*>& entities, std::vector<const Entity*>& visible){
    if(world.render.getWindow().hasFocus()){
        world.player.input(world.render.getWindow());
        world.player.updateAnimation(dt);
    }
    world.colManager.moveAndSlide(world.player, world.tileMap, dt);
    world.colManager.rebuild(entities);

    for(Enemy& enemy : world.enemies)
        enemy.update(dt, world.player, world.colManager, world.tileMap);

	if (!world.enemiesBuffed) {
        int aliveCount = 0;
        for(const Enemy& enemy : world.enemies) {
            if (enemy.active) aliveCount++;
        }

        // Se a quantidade de vivos for menor ou igual a metade do MAX
        if (aliveCount <= MAX_ENEMIES-1) {
            world.enemiesBuffed = true;
            
            // Aplica o buff em todos os inimigos que ainda estão vivos
            for(Enemy& enemy : world.enemies) {
                if (enemy.active) {
                    enemy.applyRageBuff();
					world.player.visionRadius += 20.f;
                }
				// std::cout<<"innimigos buffados";
            }
            
            world.floatingTexts.push_back({
                "ENEMIES ENRAGED!",
                world.player.body.position,
                3.0f,
                sf::Color::Red
            });
        }
    }
    // NOVO: Atualiza itens e checa colisão
	for (BuffItem& item : world.items) {
        item.update(dt);
        if (item.active && world.colManager.checkCollision(world.player, item)) {
            item.applyBuff(world.player);
            item.active = false; 
            
            // Passa a cor amarela para os buffs
            world.floatingTexts.push_back({
                item.getBuffText(),
                {world.player.body.position.x, world.player.body.position.y - TILE_SIZE * 0.5f},
                1.5f,
                sf::Color::Yellow // <-- Cor adicionada
            });
        }
    }

    if (world.player.getPendingDamage() > 0.0f) {
        float dmg = world.player.consumePendingDamageText();
        world.floatingTexts.push_back({
            "-" + std::to_string(static_cast<int>(dmg)),
            {world.player.body.position.x, world.player.body.position.y - TILE_SIZE * 0.5f},
            1.2f, // Tempo de vida um pouco menor para dano
            sf::Color::Red // <-- Cor vermelha para dano
        });
    }

    // Atualiza textos flutuantes (subir e sumir)
    for (auto it = world.floatingTexts.begin(); it != world.floatingTexts.end(); ) {
        it->position.y -= 30.0f * dt;
        it->lifetime -= dt;
        if (it->lifetime <= 0.0f) {
            it = world.floatingTexts.erase(it);
        } else {
            ++it;
        }
    }

    world.colManager.rebuild(entities);
    world.player.updateProjectiles(dt, world.colManager, world.tileMap);
    world.colManager.findInRadius(world.player.body.position, DEFAULT_PLAYER_VISION, visible, &world.player);
}

void renderFrame(GameWorld& world){
    world.render.updateCamera(world.player, world.tileMap);
    world.render.beginFrame();
    
    world.render.drawMap(world.tileMap);
    
    // NOVO: Desenha os itens no chão
    world.render.drawItems(world.items, 10);

    world.render.drawEntity(world.player);
    for(Enemy& enemy : world.enemies)
        world.render.drawEntity(enemy);
        
    world.render.drawProjectiles(world.player);
    world.render.drawDarkness(world.player.body.position, world.player.visionRadius);
    
    // NOVO: Desenha os textos flutuantes
    world.render.drawFloatingTexts(world.floatingTexts);

    world.render.drawScore(world.score, world.player.hp, world.player.speed, world.player.damage);
    if(world.state == GameState::Instructions)
        world.render.drawInstructions();
    else if(world.state == GameState::GameOver)
        world.render.drawGameOver();
	if(world.state == GameState::Instructions)
        world.render.drawInstructions();
    else if(world.state == GameState::GameOver)
        world.render.drawGameOver();
    else if(world.state == GameState::Win) // NOVO
        world.render.drawWinScreen();
        
    world.render.endFrame();
}

void restart(GameWorld& world){
    std::mt19937 rng(std::random_device{}());

    int col = 0, row = 0;
    world.tileMap.randomEmptyCell(col, row, rng);
    world.player.reset(world.tileMap.toWorld(col, row));

    Enemy::spawnEnemies(world.enemies, ARRAY_LEN(world.enemies), world.tileMap, static_cast<unsigned>(rng()));

    world.score = 0;
    world.state = GameState::Playing;
	world.enemiesBuffed = false;
    
    // NOVO: Respawna itens e limpa textos
    spawnItems(world);
    world.floatingTexts.clear();
}