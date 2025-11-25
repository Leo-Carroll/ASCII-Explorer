#include <iostream>
#include <array>
#include <vector>
#include <thread>
#include <chrono>
#ifdef _WIN32
#include <conio.h>
#endif
#include <cstdlib>

#ifndef _WIN32
#include <unistd.h>
#include <termios.h>

char _getch(void)
{
	char buf = 0;
	struct termios old = { 0 };
	fflush(stdout);
	if (tcgetattr(0, &old) < 0)
		perror("tcsetattr()");
	old.c_lflag &= ~ICANON;
	old.c_lflag &= ~ECHO;
	old.c_cc[VMIN] = 1;
	old.c_cc[VTIME] = 0;
	if (tcsetattr(0, TCSANOW, &old) < 0)
		perror("tcsetattr ICANON");
	if (read(0, &buf, 1) < 0)
		perror("read()");
	old.c_lflag |= ICANON;
	old.c_lflag |= ECHO;
	if (tcsetattr(0, TCSADRAIN, &old) < 0)
		perror("tcsetattr ~ICANON");
	printf("%c\n", buf);
	return buf;
}
#endif

struct Vector2i {
	int x, y;

	Vector2i(int x = 0, int y = 0) 
		: x(x), y(y) {}
};
struct TileType {
	char character;
	bool traversable;

	TileType(char c, bool t)
		: character(c), traversable(t) {}
};

const size_t NUM_TILE_TYPES = 4;

std::array<TileType, NUM_TILE_TYPES> TILE_TYPES = {
	TileType('^', false),
	TileType('~', false),
	TileType('.', true),
	TileType('S', true),
};

struct Tile {
	TileType type;
	bool isPlayer;
	bool isDiscovered;

	Tile(TileType t = TILE_TYPES[2], bool player = false, bool discovered = false)
		: type(t), isPlayer(player), isDiscovered(discovered) {}
};

const size_t MAP_WIDTH = 30;
const size_t MAP_HEIGHT = 30;

const int VIEW_SIZE = 11;

// The smaller the bound, the more mountains there are.
const int MOUNTAIN_RANDOM_BOUND = 10;

struct Map {
	int playerX;
	int playerY;

	std::array<std::array<Tile, MAP_WIDTH>, MAP_HEIGHT> map;

	Map(int px, int py) 
		: playerX(px), playerY(py) {
		// Put player at player coordinates
		
		// Surround map with water
		for (int i = 0; i < MAP_WIDTH; ++i) {
			map[0][i].type = TILE_TYPES[1];
			map[MAP_HEIGHT - 1][i].type = TILE_TYPES[1];
		}
		for (int i = 1; i < MAP_HEIGHT - 1; ++i) {
			map[i][0].type = TILE_TYPES[1];
			map[i][MAP_WIDTH - 1].type = TILE_TYPES[1];
		}

		// Fill inside with plains
		for (int y = 1; y < MAP_HEIGHT - 1; ++y) {
			for (int x = 1; x < MAP_WIDTH - 1; ++x) {
				map[y][x].type = TILE_TYPES[2];
			}
		}

		for (int y = 1; y < MAP_HEIGHT - 1; ++y) {
			for (int x = 1; x < MAP_WIDTH - 1; ++x) {
				int random = rand() % MOUNTAIN_RANDOM_BOUND;
				if (random == 0 && x != px && y != py) {
					map[y][x].type = TILE_TYPES[0];
				}
			}
		}

		map[py][px].isPlayer = true;

		map[15][15].type = TILE_TYPES[3];

		DiscoverAroundPlayer();
	}

	void DiscoverAroundPlayer() {
		bool notTop = playerY - 1 >= 0;
		bool notBottom = playerY + 1 < MAP_HEIGHT;

		bool notLeft = playerX - 1 >= 0;
		bool notRight = playerX + 1 < MAP_WIDTH;

		if (notTop) {
			map[playerY - 1][playerX].isDiscovered = true;
		}
		if (notBottom) {
			map[playerY + 1][playerX].isDiscovered = true;
		}
		if (notLeft) {
			map[playerY][playerX - 1].isDiscovered = true;
			if (notTop)
				map[playerY - 1][playerX - 1].isDiscovered = true;
			if (notBottom)
				map[playerY + 1][playerX - 1].isDiscovered = true;
		}

		if (notRight) {
			map[playerY][playerX + 1].isDiscovered = true;
			if (notTop)
				map[playerY - 1][playerX + 1].isDiscovered = true;
			if (notBottom)
				map[playerY + 1][playerX + 1].isDiscovered = true;
		}
	}

	void DisplayMap() const {
		int halfView = VIEW_SIZE / 2;

		int startY = std::max(0, playerY - halfView);
		int endY = std::min(static_cast<int>(MAP_HEIGHT), playerY + halfView + 1);
		int startX = std::max(0, playerX - halfView);
		int endX = std::min(static_cast<int>(MAP_WIDTH), playerX + halfView + 1);

		if (endY > static_cast<int>(MAP_HEIGHT)) {
			endY = MAP_HEIGHT;
			startY = endY - VIEW_SIZE;
		}
		if (endX > static_cast<int>(MAP_WIDTH)) {
			endX = MAP_WIDTH;
			startX = endX - VIEW_SIZE;
		}

		for (int y = startY; y < endY; ++y) {
			for (int x = startX; x < endX; ++x) {
				if (map[y][x].isPlayer) {
					std::cout << "P ";
				}
				else if (!map[y][x].isDiscovered) {
					std::cout << "? ";
				}
				else {
					std::cout << map[y][x].type.character << ' ';
				}
			}
			std::cout << '\n';
		}
	}

	void HandleWASD(char c) {
		bool changed = false;
		int newX = playerX;
		int newY = playerY;

		if (c == 'w') {
			if (newY - 1 >= 0 && map[newY - 1][newX].type.traversable) {
				changed = true;
				newY--;
			}
		}
		else if (c == 's') {
			if (newY + 1 < MAP_HEIGHT && map[newY + 1][newX].type.traversable) {
				changed = true;
				newY++;
			}
		}
		else if (c == 'a') {
			if (newX - 1 >= 0 && map[newY][newX - 1].type.traversable) {
				changed = true;
				newX--;
			}
		}
		else if (c == 'd') {
			if (newX + 1 < MAP_WIDTH && map[newY][newX + 1].type.traversable) {
				changed = true;
				newX++;
			}
		}
		if (changed) {
			map[playerY][playerX].isPlayer = false;
			playerX = newX;
			playerY = newY;
			map[playerY][playerX].isPlayer = true;

			DiscoverAroundPlayer();
		}
	}
};

class Game {
private:
	void ClearScreen() const {
#ifdef _WIN32
		system("CLS");
#else
 		std::cout << "\033[2J\033[1;1H"; // Clears terminal
#endif

	}

	void GetInput() const {
		std::cout << "\nPress anything to continue...\n";
		char c = _getch();
	}

	int GetInt() const {
		int userInput = 0;
		while (!(std::cin >> userInput)) {
			std::cin.clear();
			std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
			std::cout << "Invalid input. Please enter a valid integer value.\n";
		}
		return userInput;
	}

private:
	bool m_ProgramRunning;
	Map m_Map;

public:
	Game()
		: m_Map(Map(5, 5)) {
		m_ProgramRunning = true;
	}

	void Run() {
		while (m_ProgramRunning) {
			ClearScreen();
			m_Map.DisplayMap();
			char c = _getch();

			if (c == 'q') m_ProgramRunning = false;

			m_Map.HandleWASD(c);
		}
	}
};
int main() {
	srand((unsigned)time(NULL));
	Game game;
	game.Run();
}