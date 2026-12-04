#ifndef RENDER_HPP
#define RENDER_HPP

#include <SFML/Graphics.hpp>
#include <cstdint>
#include <vector>
#include <string> // Necessário para std::string na struct
#include "TileMap.hpp"
#include "Player.hpp"
#include "Enemy.hpp"
#include "BuffItem.hpp" // Garanta que esteja incluso

/// Estrutura para o texto que sobe quando você pega um item
struct FloatingText {
    std::string text;
    Vector2D position;
    float lifetime{1.5f};
    sf::Color color{sf::Color::Yellow}; // NOVO: Cor do texto
};


/// What the game-over screen reports when the mouse is clicked.
enum class MenuAction { None, Play, Exit };

class Render{
public:
	Render(sf::RenderWindow& win);
	
	void setupMapView(float zoom);
	sf::RenderWindow& getWindow();
	bool loadResources();

	void beginFrame();
	void updateCamera(const Player& player, const TileMap& tileMap);
	void drawMap(TileMap& tileMap);
	/// Sorteia as variantes de parede e (se couber na GPU) gera a textura do mapa inteiro.
	/// Chamada automaticamente pelo drawMap(); chame de novo se o conteudo do TileMap mudar.
	void buildMap(const TileMap& tileMap);
	void drawEntity(Player& player);
	void drawEntity(Enemy& enemy);
	void drawProjectiles(const Player& player);
	void drawDarkness(const Vector2D& lightCenter, float lightRadius);
	void drawScore(int score, float hp, float speed, float damage);
	void drawItems(const BuffItem* items, int count);
    void drawFloatingTexts(const std::vector<FloatingText>& texts);
	/// Dark overlay + "GAME OVER" + Play/Exit buttons (HUD space). Call after the world was drawn.
	void drawGameOver();
	 void drawInstructions(); // NOVO
	 void drawWinScreen();
    [[nodiscard]] MenuAction gameOverButtonAt(const sf::Vector2i& mousePixel) const;
    [[nodiscard]] MenuAction instructionsButtonAt(const sf::Vector2i& mousePixel) const; // NOV
	[[nodiscard]] MenuAction winButtonAt(const sf::Vector2i& mousePixel) const; // NOVO
	void endFrame();

private:
	void drawWalls(sf::RenderTarget& target, const TileMap& tileMap);

	sf::RenderWindow& window;
	sf::View mapView;

	// Player: one texture per walk frame [direction][frame].
	sf::Texture playerWalkTextures[PLAYER_DIRECTION_COUNT][PLAYER_WALK_FRAMES];
	sf::Sprite playerSprite;

	// Projectile: arrow sprite, rotated to the flight direction.
	sf::Texture arrowTexture;
	sf::Sprite arrowSprite;

	// Enemy: one texture per walk frame [direction][frame].
	sf::Texture enemyWalkTextures[ENEMY_DIRECTION_COUNT][ENEMY_WALK_FRAMES];
	sf::Sprite enemySprite;

	// Walls: WALL_VARIANT_COUNT textures, one pre-scaled sprite each.
	sf::Texture wallTextures[WALL_VARIANT_COUNT];
	std::vector<sf::Sprite> wallSprites;
	std::vector<std::uint8_t> wallVariants;   // variant of each cell (row-major), drawn once

	// The whole map baked into one texture (see buildMap()).
	sf::RenderTexture mapTexture;
	sf::Sprite mapSprite;
	bool mapBuilt  = false;   // buildMap() already ran
	bool mapCached = false;   // mapTexture is valid; otherwise the walls are drawn tile by tile

	sf::Font scoreFont;
	sf::Text scoreText;
	sf::RenderTexture scoreTexture;
	sf::Sprite scoreSprite;
	sf::View hudView;

	// Game over screen.
	sf::Texture playButtonTexture;
	sf::Texture exitButtonTexture;
	sf::Sprite playButtonSprite;
	sf::Sprite exitButtonSprite;
	sf::Text gameOverText;

    sf::Text instructionsTitle;
    sf::Text instructionsBody;
    sf::Text winText; // NOVO


	
	sf::Texture darknessTex;

	sf::CircleShape itemCircle;
    sf::Text itemText;
    sf::Text floatingText; // Para o texto flutuante

    int lastScore = 0;
    float lastHp = 0.0f;
    float lastSpeed = 0.0f;   // NOVO
    float lastDamage = 0.0f;  // NOVO
    bool scoreNeedsRedraw = true;
};

#endif //RENDER_HPP