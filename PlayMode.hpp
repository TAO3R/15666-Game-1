#include "PPU466.hpp"
#include "Mode.hpp"

#include <glm/glm.hpp>

#include <vector>
#include <deque>
#include <list>
#include <random>

struct PlayMode : Mode {
	PlayMode();
	virtual ~PlayMode();

	//functions called by main loop:
	virtual bool handle_event(SDL_Event const &, glm::uvec2 const &window_size) override;
	virtual void update(float elapsed) override;
	virtual void draw(glm::uvec2 const &drawable_size) override;

	//----- game state -----

	// rng
	std::mt19937 rng;

	//input tracking:
	struct Button {
		uint8_t downs = 0;
		uint8_t pressed = 0;
	} left, right, down, up;

	//player position:
	glm::vec2 player_at = glm::vec2(0.0f);
	std::vector< glm::vec2 > snake_body = {};	// include body and tail
	enum direction{
		u = 0,
		d = 1,
		l = 2,
		r = 3
	} player_dir = direction::u, pending_dir;	// avoids multiple inputs within one pos update such that the snake turns 180
	float player_initial_speed = 0.5;	// unit is second per grid
	float player_max_speed = 0.05f;
	float player_current_speed;
	float player_move_cd;

	// food
	uint8_t max_food_count = 44;
	uint8_t current_food_count = 0;
	std::uniform_int_distribution< int > food_spawn_cd_distr{3, 6};
	float food_spawn_cd = 0.0f;
	std::uniform_int_distribution< int > food_spawn_pos_x_distr{0, 248};
	std::uniform_int_distribution< int > food_spawn_pos_y_distr{0, 232};
	std::list< glm::vec2 > foods = {};

	// enemy
	uint8_t max_enemy_count = 16;
	// uint8_t current_enemy_count	= 0;
	std::uniform_int_distribution< int > enemy_spawn_cd_distr{12, 16};
	float enemy_spawn_cd = 0.0f;
	std::uniform_int_distribution< int > enemy_spawn_pos_x_distr{32, 216};
	std::uniform_int_distribution< int > enemy_spawn_pos_y_distr{32, 200};
	std::list < glm::vec2 > enemies = {};

	// spawn helper
	std::list< glm::vec2 >::iterator overlapped_food(uint8_t x, uint8_t y);
	bool overlapped_enemy(uint8_t x, uint8_t y);
	bool overlapped_snake_body(uint8_t x, uint8_t y, bool exclude_tail = false);

	void get_spawn_pos(uint8_t &x, uint8_t &y, std::uniform_int_distribution< int > &x_distr, std::uniform_int_distribution< int > &y_distri);

	// level reset:
	bool level_active = true;	// level logic only updates while true
	float reset_cd = 0.0f;		// seconds remaining until the level state is reset
	void reset(float delay);	// pauses the level and resets it after 'delay' seconds

	//----- drawing handled by PPU466 -----

	PPU466 ppu;
};
