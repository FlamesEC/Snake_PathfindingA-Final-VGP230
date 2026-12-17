#pragma once

#include "SHY.h"
#include "AUDIO.h"
#include "rlgl.h"

#include <iostream>
#include <utility>
#include <vector>
#include <algorithm>
#include <string>
#include <format>
#include <queue>
#include <unordered_map>

#define DEV_MODE false

using namespace std;

#define TILE_SIZE 64
#define TILES_PER_SECOND 6.0f

#define TILE_DEBUG_BLEED 4
#define TILE_DEBUG_TEXT_SIZE (TILE_SIZE / 4)

#define BORDER_SIZE 4
#define PLAYER_BORDER_SIZE (0 * (TILE_SIZE / 64))

#define HOTZONE_TILE_LENGTH 5
#define HOTZONE_AMOUNT 2
#define HOTZONE_COST_MULTIPLIER 10

#define FARBODY_COST 40

#define TARGET_DISTANCE_H_COST_MULTIPLIER 64

#define WINDOW_SIZE_X 1920
#define WINDOW_SIZE_Y 1000

#define SCORE_WIDTH 100
#define SCORE_HEIGHT 100

#define TIMER_WIDTH 200
#define TIMER_HEIGHT 100
#define TIMER_BLEED (TIMER_HEIGHT / 2)

#define PLAYER_OUTLINE_COLOR BLACK
#define BOBBY_BLUE Color{ 102, 108, 189, 255 }
#define SECONDS_FOR_AI 10.99f

#define PEEP_SIZE (48 * 5)

struct Piece
{
	Vector2 position;
	Vector2 size = Vector2{ TILE_SIZE, TILE_SIZE };
	Color color;

	void Draw()
	{
		DrawRectangleV(position, size, color);
	}

	void DrawOutline()
	{
		if (PLAYER_BORDER_SIZE <= 0)
			return;

		DrawRectangleV(position - Vector2{ PLAYER_BORDER_SIZE, PLAYER_BORDER_SIZE }, size + Vector2{PLAYER_BORDER_SIZE * 2, PLAYER_BORDER_SIZE * 2}, PLAYER_OUTLINE_COLOR);
	}
};

struct Node
{
	Piece* piece;
	Node* parent;

	float fCost;
	float gCost;
	bool visited = false;

	Node(Piece* piece);

	void Reset();
	void UnVisit();
	void Visit(float gCost, Node* parent);

	void DrawDebugData();
	void DrawHotzone();
};

struct LerpPiece
{
	Vector2 start;
	Piece* p;
	Color c;

	float factor;

	LerpPiece(Piece* p)
	{
		this->p = p;
		start = p->position;

		c = p->color;

		factor = 0;
	}

	void UpdateTarget(Piece* p)
	{
		start = this->p->position;
		this->p = p;
		factor = 0;
	}

	void SetFactor(float f) { factor = f; }

	Rectangle GetCurrentRect()
	{
		Vector2 v = Vector2Lerp(start, p->position, factor);
		return Rectangle{ v.x, v.y, p->size.x, p->size.y };
	}

	void Draw()
	{
		DrawRectangleV(Vector2Lerp(start, p->position, factor), p->size, c);
	}

	void DrawOutline()
	{
		if (PLAYER_BORDER_SIZE <= 0)
			return;

		DrawRectangleV(Vector2Lerp(start, p->position, factor) - Vector2{ PLAYER_BORDER_SIZE, PLAYER_BORDER_SIZE }, p->size + Vector2{ PLAYER_BORDER_SIZE * 2, PLAYER_BORDER_SIZE * 2 }, PLAYER_OUTLINE_COLOR);
	}
};

class Snake;

class SnakeAI
{
	Snake* game;

public:

	vector<vector<Node>> grid;
	vector<Node*> tilesInPath;

	unordered_map<Piece*, Node*> PieceToNode;
	unordered_map<Node*, Piece*> NodeToPiece;

	Node* GetNodeFromPiece(Piece* piece);
	Piece* GetPieceFromNode(Node* node);

	void CreatePath(Piece* targetTile);
	void CreateLongestPath(Piece* targetTile);
	void DeletePath();

	void DeleteNodes();
	void CreateHotzones(int count);

	SnakeAI(Snake* game);
};

class Snake
{
public:

	static const int gameScreenWidth = 900;
	static const int gameScreenHeight = 600;

	Vector2 gridGap = Vector2{ gameScreenWidth % TILE_SIZE, gameScreenHeight % TILE_SIZE };
	Vector2 indexMax = Vector2{ gameScreenWidth / TILE_SIZE - 1, gameScreenHeight / TILE_SIZE - 1 };

	Vector2 min = Vector2{ gridGap.x / 2, gridGap.y / 2 };
	Vector2 max = Vector2{ gameScreenWidth - min.x, gameScreenHeight - min.y };

	vector<vector<Piece>> grid;
	unordered_map<Piece*, Vector2> gridIndexes;

	vector<LerpPiece> body;
	Piece* fruit;
	Piece* aiFruit;
	float secondsForNextAIFruit = 10;

	SHY::LinkedGraphicObject* peepObject;

	SnakeAI aiController;

	Piece* GetRandomEmptyTile();
	Piece* GetTileFromIndex(Vector2 index);
	Vector2 GetIndexFromTile(Piece* piece);

	float timeSinceLastMove = 0;
	Vector2 direction = { 0, 0 };
	float secondsForAIRemaining = 0;

	int gridPieceAmount = 0;
	bool debugEnabled = false;

	void Main();
	void Start();
	void Update();
	void OuterUpdate();

	void RestartGame();
	void ResetAIFruit();

	bool MovePlayer();
	bool ValidInputPlayer(Vector2 newDirection);
	bool IsPieceFromBody(Piece* piece);

	Snake();
};