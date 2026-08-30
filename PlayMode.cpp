#include "PlayMode.hpp"
#include "read_write_chunk.hpp"
#include "asset_pipeline.hpp"

//for the GL_ERRORS() macro:
#include "gl_errors.hpp"

//for glm::value_ptr() :
#include <glm/gtc/type_ptr.hpp>

#include <fstream>
#include <algorithm>
#include <iterator>

PlayMode::PlayMode() {
	// initialize rng
	std::random_device rd;
	rng.seed(rd());

	
	//TODO:
	// you *must* use an asset pipeline of some sort to generate tiles.
	// don't hardcode them like this!
	// or, at least, if you do hardcode them like this,
	//  make yourself a script that spits out the code that you paste in here
	//   and check that script into your repository.

	{	// Asset processing
		std::vector< glm::u8vec4 > pngAsset;

	  	// read binary out
		std::ifstream assetFile("dist/asset.txt", std::ios::binary);
		read_chunk(assetFile, "aset", &pngAsset);

	 	// extract and print tiles and palettes
		std::cout << "Reading data from dist..." << std::endl;
		// std::array< PPU466::Palette, 8 > pt = extract_palette_table(pngAsset, 8);
		ppu.palette_table = extract_palette_table(pngAsset, 8);
		// print_palette_table(ppu.palette_table);
		std::cout << std::endl;

		// std::array< PPU466::Tile, 16 * 16 > tt = extract_tile_table(pngAsset, 64, 8, pt);
		ppu.tile_table = extract_tile_table(pngAsset, 64, 8, ppu.palette_table);
		// print_tile_table(ppu.tile_table, 0, 7);
	}

	{	// initialize snake
		player_at.x = 120; player_at.y = 112;	// nearly center of the screen

		player_current_speed = player_initial_speed;
		player_move_cd = player_current_speed;
	}

	{	// initializa spawner cd
		food_spawn_cd = float(food_spawn_cd_distr(rng));
		enemy_spawn_cd = float(enemy_spawn_cd_distr(rng));
	}
}

PlayMode::~PlayMode() {
}

bool PlayMode::handle_event(SDL_Event const &evt, glm::uvec2 const &window_size) {

	if (evt.type == SDL_EVENT_KEY_DOWN) {
		if (evt.key.key == SDLK_LEFT) {
			left.downs += 1;
			left.pressed = true;
			return true;
		} else if (evt.key.key == SDLK_RIGHT) {
			right.downs += 1;
			right.pressed = true;
			return true;
		} else if (evt.key.key == SDLK_UP) {
			up.downs += 1;
			up.pressed = true;
			return true;
		} else if (evt.key.key == SDLK_DOWN) {
			down.downs += 1;
			down.pressed = true;
			return true;
		}
	} else if (evt.type == SDL_EVENT_KEY_UP) {
		if (evt.key.key == SDLK_LEFT) {
			left.pressed = false;
			return true;
		} else if (evt.key.key == SDLK_RIGHT) {
			right.pressed = false;
			return true;
		} else if (evt.key.key == SDLK_UP) {
			up.pressed = false;
			return true;
		} else if (evt.key.key == SDLK_DOWN) {
			down.pressed = false;
			return true;
		}
	}

	return false;
}

std::list< glm::vec2 >::iterator PlayMode::overlapped_food(uint8_t x, uint8_t y)
{
	// std::cout << "Running food overlap check for x = "  << int(x) << ", y = " << int(y) << std::endl;

	for (auto it = foods.begin(); it != foods.end(); it++)
	{
		if ((*it).x == x && (*it).y == y) { return it; }
	}

	return foods.end();
}

bool PlayMode::overlapped_enemy(uint8_t x, uint8_t y)
{
	// std::cout << "Running enemy overlap check for x = "  << int(x) << ", y = " << int(y) << std::endl;

	for (auto e : enemies)
	{
		if (e.x == x && e.y == y) { return true; }
	}

	return false;
}

bool PlayMode::overlapped_snake_body(uint8_t x, uint8_t y)
{
	// std::cout << "Running snake body overlap check for x = "  << int(x) << ", y = " << int(y) << std::endl;

	for (auto s : snake_body)
	{
		if (s.x == x && s.y == y) { return true; }
	}

	return false;
}

void PlayMode::get_spawn_pos(uint8_t &x, uint8_t &y, std::uniform_int_distribution< int > &x_distr, std::uniform_int_distribution< int > &y_distri)
{
	x = uint8_t(x_distr(rng));
	y =	uint8_t(y_distri(rng));

	// grid aligned
	x = (x >> 3) << 3;
	y = (y >> 3) << 3;
}

void PlayMode::update(float elapsed) {

	{	// player control
		// constexpr float PlayerSpeed = 30.0f;
		if (left.downs) player_dir = PlayMode::l;
		if (right.downs) player_dir = PlayMode::r;
		if (down.downs) player_dir = PlayMode::d;
		if (up.downs) player_dir = PlayMode::u;
	}

	{	// snake position update
		player_move_cd -= elapsed;
		
		if (player_move_cd < 0)
		{
			float pos_x = player_at.x, pos_y = player_at.y;

			// get new head position update
			switch (player_dir)
			{
				case PlayMode::direction::u:
					pos_y = (player_at.y + 8) > 232 ? 0 : player_at.y + 8;
					break;
				case PlayMode::direction::d:
					pos_y = player_at.y - 8 < 0 ? 232 : player_at.y - 8;
					break;
				case PlayMode::direction::l:
					pos_x = player_at.x - 8;
					break;
				case PlayMode::direction::r:
					pos_x = player_at.x + 8;
					break;
			}

			bool grown = false;

			// collision detection: food, enemy, snake
			if (auto it = overlapped_food(uint8_t(pos_x), uint8_t(pos_y)); it != foods.end())
			{
				std::cout << "Find food at x = " << int(pos_x) << ", y = " << int(pos_y) << std::endl;
				// eat food
				foods.erase(it);
				// std::cout << "food count after collision: " << foods.size() << std::endl;

				// grow
				grown = true;
				if (snake_body.size())	// has a body, pos equal to current tail
				{
					snake_body.emplace_back(*(snake_body.end() - 1));
				}
				else	// has no body yet, equal to current head
				{
					snake_body.emplace_back( player_at );
				}

				std::cout << "snake body length after grow = " << int(snake_body.size()) << std::endl;
			}
			else if (overlapped_enemy(uint8_t(player_at.x), uint8_t(player_at.y))
				  || overlapped_snake_body(uint8_t(player_at.x), uint8_t(player_at.y)))
			{
				// out!
				std::cout << "Find enemy/self at x = " << int(pos_x) << ", y = " << int(pos_y) << std::endl;
				std::cout << "mamba out!!!" << std::endl;
			}

			// snake (head body tail) position update
			for (int i = grown ? int(snake_body.size() - 2) : int(snake_body.size() - 1); i > 0; i--)
			{
				snake_body[i] = snake_body[i-1];
			}

			// update the first body node if its already there
			if (snake_body.size())
			{
				if (snake_body.size() != 1 || !grown)
				{
					snake_body[0] = player_at;
				}
			}
			
			player_at.x = pos_x;
			player_at.y = pos_y;

			// reset move cd
			player_move_cd = player_current_speed;
		}
	}
	
	{	// spawner update
		food_spawn_cd -= elapsed;
		if (food_spawn_cd < 0)
		{
			if (foods.size() < max_food_count)
			{
				// spawn food
				uint8_t pos_x, pos_y;
				get_spawn_pos(pos_x, pos_y, food_spawn_pos_x_distr, food_spawn_pos_y_distr);

				// overlap check
				while (overlapped_food(pos_x, pos_y) != foods.end()
					|| overlapped_enemy(pos_x, pos_y)
					|| overlapped_snake_body(pos_x, pos_y)
					|| pos_x == player_at.x && pos_y == player_at.y)
				{
					get_spawn_pos(pos_x, pos_y, food_spawn_pos_x_distr, food_spawn_pos_y_distr);
				}

				// std::cout << "New food: x = " << int(pos_x) << ", y = " << int(pos_y) << std::endl;
				foods.emplace_back(pos_x, pos_y);
			}
	
			// reset cd
			food_spawn_cd = float(food_spawn_cd_distr(rng));
		}

		enemy_spawn_cd -= elapsed;
		if (enemy_spawn_cd < 0)
		{
			if (enemies.size() < max_enemy_count)
			{
				// spawn enemy
				uint8_t pos_x,  pos_y;
				get_spawn_pos(pos_x, pos_y, enemy_spawn_pos_x_distr, enemy_spawn_pos_y_distr);

				// overlap check
				while (overlapped_food(pos_x, pos_y) != foods.end()
					|| overlapped_enemy(pos_x, pos_y)
					|| overlapped_snake_body(pos_x, pos_y)
					|| pos_x == player_at.x && pos_y == player_at.y)
				{
					get_spawn_pos(pos_x, pos_y, enemy_spawn_pos_x_distr, enemy_spawn_pos_y_distr);
				}

				// std::cout << "New enemy: x = " << int(pos_x) << ", y = " << int(pos_y) << std::endl;
				enemies.emplace_back(pos_x, pos_y);
			}

			// reset cd
			enemy_spawn_cd = float(food_spawn_cd_distr(rng));
		}

	}

	{	//reset button press counters:
		left.downs = 0;
		right.downs = 0;
		up.downs = 0;
		down.downs = 0;
	}
}

void PlayMode::draw(glm::uvec2 const &drawable_size) {
	//--- set ppu state based on game state ---

	// black background:
	ppu.background_color = glm::u8vec4( 0x00, 0x00, 0x00, 0xff );

	//tilemap gets recomputed every frame as some weird plasma thing:
	//NOTE: don't do this in your game! actually make a map or something :-)
	for (uint32_t y = 0; y < PPU466::BackgroundHeight; ++y) {
		for (uint32_t x = 0; x < PPU466::BackgroundWidth; ++x) {
			//TODO: make weird plasma thing
			ppu.background[x+PPU466::BackgroundWidth*y] = ((x+y)%16);
		}
	}

	for (uint32_t y = 0; y < PPU466::BackgroundHeight; y++)
	{
		for (uint32_t x = 0; x < PPU466::BackgroundWidth; x++)
		{
			ppu.background[PPU466::BackgroundWidth * y + x] = ((x + y) % 2) == 0 ? 0b0000010100000101 : 0b00011000000110;
		}
	}

	// sprite index
	uint8_t si = 0;

	{	// snake sprite:
		ppu.sprites[si].x = int8_t(player_at.x);
		ppu.sprites[si].y = int8_t(player_at.y);
		ppu.sprites[si].index = 0;	// first tile
		ppu.sprites[si].attributes = 0b00000000;	// in front of the background, first palette
		si++;

		if (snake_body.size())
		{
			for (int i = 0; i <= int(snake_body.size() - 2); i++, si++)
			{
				ppu.sprites[si].x = int8_t(snake_body[i].x);
				ppu.sprites[si].y = int8_t(snake_body[i].y);
				ppu.sprites[si].index = 1;	// second tile
				ppu.sprites[si].attributes = 0b00000001;	// in front of the background, second palette
			}

			ppu.sprites[si].x = int8_t(snake_body[snake_body.size() - 1].x);
			ppu.sprites[si].y = int8_t(snake_body[snake_body.size() - 1].y);
			ppu.sprites[si].index = 2;	// third tile
			ppu.sprites[si].attributes = 0b00000010;	// in front of the background, third palette
			si++;
		}
	}

	// print player position
	// std::cout << "Player at x = " << int(ppu.sprites[0].x) << ", y = " << int(ppu.sprites[0].y) << std::endl;

	//some other misc sprites:
	// for (uint32_t i = 1; i < 63; ++i) {
	// 	float amt = (i + 2.0f * background_fade) / 62.0f;
	// 	ppu.sprites[i].x = int8_t(0.5f * float(PPU466::ScreenWidth) + std::cos( 2.0f * M_PI * amt * 5.0f + 0.01f * player_at.x) * 0.4f * float(PPU466::ScreenWidth));
	// 	ppu.sprites[i].y = int8_t(0.5f * float(PPU466::ScreenHeight) + std::sin( 2.0f * M_PI * amt * 3.0f + 0.01f * player_at.y) * 0.4f * float(PPU466::ScreenWidth));

	// 	ppu.sprites[i].x = int8_t(0.5f * float(PPU466::ScreenWidth) + std::cos( 2.0f * M_PI * amt * 5.0f) * 0.4f * float(PPU466::ScreenWidth));
	// 	ppu.sprites[i].y = int8_t(0.5f * float(PPU466::ScreenHeight) + std::sin( 2.0f * M_PI * amt * 3.0f) * 0.4f * float(PPU466::ScreenWidth));

	// 	ppu.sprites[i].index = 32;
	// 	ppu.sprites[i].attributes = 6;
	// 	if (i % 2) ppu.sprites[i].attributes |= 0x80; //'behind' bit
	// }

	{	// foods & enemy sprite:
		for (auto f : foods)
		{
			ppu.sprites[si].x = int8_t(f.x);
			ppu.sprites[si].y = int8_t(f.y);
			ppu.sprites[si].index = 3;	// 4th tile
			ppu.sprites[si].attributes = 0b00000011;	// in from of the background, first palette
			assert(si < 64 && "Reaching sprite number limit.");
			si++;
		}

		for (auto e : enemies)
		{
			ppu.sprites[si].x = int8_t(e.x);
			ppu.sprites[si].y = int8_t(e.y);
			ppu.sprites[si].index = 4;	// 5th tile
			ppu.sprites[si].attributes = 0b00000100;	// in from of the background, first palette
			assert(si < 64 && "Reaching sprite number limit.");
			si++;
		}
	}
	
	
	//--- actually draw ---
	ppu.draw(drawable_size);
}
