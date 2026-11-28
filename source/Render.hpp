#ifndef RENDER_HPP
#define RENDER_HPP

#include <SFML/Graphics.hpp>
#include "TileMap.hpp"
#include "Player.hpp"
#include "Enemy.hpp"

class Render{
public:
	Render(sf::RenderWindow& win);
	
	void setupMapView(float zoom);
	sf::RenderWindow& getWindow();
	bool loadResources();

	void beginFrame();
	void updateCamera(const Player& player, const TileMap& tileMap);
	void drawMap(TileMap& tileMap);
	void drawEntity(Player& player);
	void drawEntity(Enemy& enemy);
	void drawProjectiles(const Player& player);
	void drawScore(int score, float hp);
	void endFrame();

private:
	sf::RenderWindow& window;
	sf::View mapView;

	sf::Texture playerTexture;
	sf::Sprite playerSprite;
	sf::CircleShape projectileShape;

	sf::Texture enemyTexture;
	sf::Sprite enemySprite;

	sf::Font scoreFont;
	sf::Text scoreText;
	sf::RenderTexture scoreTexture;
	sf::Sprite scoreSprite;
	sf::View hudView;

	int lastScore = 0;
	float lastHp = 0.0f;
	bool scoreNeedsRedraw = true;
};

#endif //RENDER_HPP
