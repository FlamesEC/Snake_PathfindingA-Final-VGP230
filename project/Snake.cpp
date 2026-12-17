#include "Snake.h"

Piece* Snake::GetRandomEmptyTile()
{
	vector<Piece*> gPtrs;

	for (int i = 0; i < grid.size(); i++)
		for (int j = 0; j < grid[i].size(); j++)
			gPtrs.push_back(&grid[i][j]);

	for (LerpPiece& p : body)
		gPtrs.erase(
			std::remove(gPtrs.begin(), gPtrs.end(), p.p),
			gPtrs.end()
		);

	if (fruit != nullptr)
		gPtrs.erase(
			std::remove(gPtrs.begin(), gPtrs.end(), fruit),
			gPtrs.end()
		);

	if (aiFruit != nullptr)
		gPtrs.erase(
			std::remove(gPtrs.begin(), gPtrs.end(), aiFruit),
			gPtrs.end()
		);

	if (gPtrs.empty())
		return nullptr;

	return gPtrs[GetRandomValue(0, (int)gPtrs.size() - 1)];
}

Piece* Snake::GetTileFromIndex(Vector2 index)
{
	if (index.x < 0 || index.y < 0 || index.x >= gameScreenWidth / TILE_SIZE || index.y >= gameScreenHeight / TILE_SIZE)
		return nullptr;

	return &grid[index.x][index.y];
}

Vector2 Snake::GetIndexFromTile(Piece* piece)
{
	auto it = gridIndexes.find(piece);

	if (it != gridIndexes.end())
		return it->second;

	return Vector2{ -1, -1 };
}

void Snake::Main()
{
	SetTraceLogLevel(LOG_ALL);

	SetConfigFlags(FLAG_WINDOW_UNDECORATED | FLAG_WINDOW_TRANSPARENT);

	InitWindow(WINDOW_SIZE_X, WINDOW_SIZE_Y, "SNAKE");

	RenderTexture2D game = LoadRenderTexture(gameScreenWidth, gameScreenHeight);

	SetTargetFPS(60);

	if (SHY::GraphicManager::LoadGraphics() != 0)
	{
		std::cout << "# SHY -- GRAPHIC LOAD FAILED.\n";
		return;
	}


	if (SHY::AudioManager::LoadAudio() != 0)
	{
		std::cout << "# SHY -- AUDIO LOAD FAILED.\n";
		return;
	}

	Start();

	while (!WindowShouldClose())
	{
		BeginTextureMode(game);
			ClearBackground(BLANK);
			Update();
		EndTextureMode();

		BeginDrawing();

		ClearBackground(BLANK);

		DrawTexturePro(game.texture,
			Rectangle { 0, 0, (float)game.texture.width, (float)-game.texture.height },
			Rectangle { WINDOW_SIZE_X / 2.0f, WINDOW_SIZE_Y / 2.0f, (float)game.texture.width, (float)game.texture.height },
			Vector2 { game.texture.width / 2.0f, game.texture.height / 2.0f }, 0, WHITE);
		OuterUpdate();

		SHY::UpdateableObject::UpdateAll();
		SHY::RenderableObject::RenderAll();

		EndDrawing();

		SHY::AudioManager::UpdateAudio();
	}
}

void Snake::Start()
{
	grid.reserve(gameScreenWidth / TILE_SIZE);

	gridPieceAmount = (gameScreenWidth / TILE_SIZE) * (gameScreenHeight / TILE_SIZE);

	for (int i = 0; i < gameScreenWidth / TILE_SIZE; i++)
	{
		grid.push_back(std::vector<Piece>());
		grid[i].reserve(gameScreenHeight / TILE_SIZE);

		for (int j = 0; j < gameScreenHeight / TILE_SIZE; j++)
		{
			grid[i].push_back(Piece{ Vector2{min.x + i * TILE_SIZE, min.y + j * TILE_SIZE}, Vector2{TILE_SIZE, TILE_SIZE}, (i + j) % 2 == 0 ? GRAY : LIGHTGRAY });
			gridIndexes.emplace(std::pair<Piece*, Vector2>(&grid[i][j], {(float)i, (float)j}));
		}
	}

	aiController = SnakeAI(this);

	float timerX = WINDOW_SIZE_X / 2 + (gameScreenWidth / 2) - (TIMER_WIDTH / 2);
	float timerY = WINDOW_SIZE_Y / 2 + (gameScreenHeight / 2) - (TIMER_HEIGHT / 2);

	peepObject = new SHY::LinkedGraphicObject({ timerX + (TIMER_WIDTH / 2) + (TIMER_WIDTH / 9) - (PEEP_SIZE / 2), timerY - PEEP_SIZE, PEEP_SIZE, PEEP_SIZE}, SHY::GraphicManager::GetGraphicObject("peep_play"));
	
	SHY::AudioManager::PlayMusic("mus_mercury");

	RestartGame();
}

void Snake::Update()
{
	if (IsKeyPressed(KEY_SPACE))
		debugEnabled = !debugEnabled;
	if (IsKeyPressed(KEY_LEFT_SHIFT) && DEV_MODE)
	{
		if (secondsForAIRemaining <= 0)
		{
			peepObject->changeAnimation(1, true);
			SHY::AudioManager::PlaySFX("sfx_floor");
		}

		secondsForAIRemaining = SECONDS_FOR_AI;
	}

	Vector2 currentDirection = direction;
	if (secondsForAIRemaining <= 0)
	{
		if (IsKeyPressed(KEY_W)) direction = { 0, -1 };
		if (IsKeyPressed(KEY_S)) direction = { 0, 1 };
		if (IsKeyPressed(KEY_D)) direction = { 1, 0 };
		if (IsKeyPressed(KEY_A)) direction = { -1, 0 };

		if (currentDirection != direction && !ValidInputPlayer(direction)) direction = currentDirection;
	}
	else
	{
		if (aiController.tilesInPath.size() > 1)
			direction = Vector2Normalize(aiController.tilesInPath[aiController.tilesInPath.size() - 2]->piece->position - aiController.tilesInPath[aiController.tilesInPath.size() - 1]->piece->position);
	}

	if (secondsForAIRemaining > 0)
	{
		secondsForAIRemaining -= GetFrameTime();
		if (secondsForAIRemaining <= 0)
		{
			peepObject->changeAnimation(2, true);
			SHY::AudioManager::PlaySFX("sfx_floor");
		}
	}

	if (!(direction.x == 0 && direction.y == 0) && aiController.tilesInPath.size() > 0)
	{
		timeSinceLastMove += GetFrameTime();
		
		while (timeSinceLastMove >= 1.0f / TILES_PER_SECOND)
		{
			if (!MovePlayer())
			{
				SHY::AudioManager::PlaySFX("sfx_damage");
				RestartGame();
				break;
			}

			if (body.size() >= gridPieceAmount)
			{
				SHY::AudioManager::PlaySFX("sfx_floor");
				RestartGame();
				break;
			}

			timeSinceLastMove -= 1.0f / TILES_PER_SECOND;

			if (secondsForAIRemaining > 0 && aiController.tilesInPath.size() > 1)
				direction = Vector2Normalize(aiController.tilesInPath[aiController.tilesInPath.size() - 2]->piece->position - aiController.tilesInPath[aiController.tilesInPath.size() - 1]->piece->position);
		}

		for (LerpPiece& p : body)
			p.SetFactor(timeSinceLastMove / (1.0f / TILES_PER_SECOND));
	}

	for (vector<Piece>& v : grid)
		for (Piece& p : v)
			p.Draw();

	for (vector<Node>& v : aiController.grid)
	{
		for (Node& n : v)
		{
			rlSetBlendFactorsSeparate(
				RL_SRC_ALPHA, RL_ONE_MINUS_SRC_ALPHA,
				RL_ONE, RL_ONE_MINUS_SRC_ALPHA,
				RL_FUNC_ADD, RL_FUNC_ADD
			);

			BeginBlendMode(BLEND_CUSTOM_SEPARATE);

			n.DrawHotzone();

			EndBlendMode();
		}
	}

	Color oldFruitColor = fruit->color;
	fruit->color = GOLD;
	fruit->DrawOutline();
	fruit->Draw();
	fruit->color = oldFruitColor;

	if (!(direction.y == 0 && direction.x == 0))
	{
		if (secondsForNextAIFruit > 0)
			secondsForNextAIFruit -= GetFrameTime();
		else
		{
			if (aiFruit == nullptr)
			{
				aiFruit = GetRandomEmptyTile();
				SHY::AudioManager::PlaySFX("sfx_hp");
			}

			if (aiFruit != nullptr)
			{
				Color oldAIFruitColor = aiFruit->color;
				aiFruit->color = SKYBLUE;
				aiFruit->DrawOutline();
				aiFruit->Draw();
				aiFruit->color = oldAIFruitColor;
			}
		}
	}

	for (LerpPiece& l : body)
	{
		l.DrawOutline();

		if (&l != &body[0])
			l.p->DrawOutline();
	}

	for (int i = body.size() - 1; i >= 0; i--)
	{
		body[i].c = &body[i] == &body[0] ? (secondsForAIRemaining > 0 ? BOBBY_BLUE : GREEN) : (secondsForAIRemaining > 0 ? (Color{ 61, 64, 103, 255 }) : DARKGREEN);

		if (i > 0)
		{
			Piece* p = body[i].p;
			Color old = p->color;
			p->color = (secondsForAIRemaining > 0 ? (Color{ 61, 64, 103, 255 }) : DARKGREEN);
			p->Draw();
			p->color = old;
		}

		body[i].Draw();
	}

	if (!debugEnabled)
		return;

	for (vector<Node>& v : aiController.grid)
		for (Node& n : v)
			n.DrawDebugData();

	if (aiController.tilesInPath.size() > 0)
		for (int i = 0; i < aiController.tilesInPath.size() - 1; i++)
			DrawLineV(aiController.tilesInPath[i]->piece->position + Vector2{ TILE_SIZE / 2, TILE_SIZE / 2 }, aiController.tilesInPath[i + 1]->piece->position + Vector2{ TILE_SIZE / 2, TILE_SIZE / 2 }, ORANGE);
	else
		std::cout << "NOT DRAWING LINES, PATH DOES NOT EXIST.\n";;
}

void Snake::OuterUpdate()
{
	Color outlineColor = (secondsForAIRemaining <= 0 ? GREEN : BOBBY_BLUE);

	DrawRectangleLinesEx(
		Rectangle{
			WINDOW_SIZE_X / 2 - (gameScreenWidth / 2) - BORDER_SIZE + min.x - BORDER_SIZE * 4,
			WINDOW_SIZE_Y / 2 - (gameScreenHeight / 2) - BORDER_SIZE + min.y - BORDER_SIZE * 4,
			gameScreenWidth + (BORDER_SIZE * 2) - min.x * 2 + BORDER_SIZE * 8,
			gameScreenHeight + (BORDER_SIZE * 2) - min.y * 2 + BORDER_SIZE * 8 },
		BORDER_SIZE,
		outlineColor);

	DrawRectangleLinesEx(
		Rectangle{ 
			WINDOW_SIZE_X / 2 - (gameScreenWidth / 2) - BORDER_SIZE + min.x - BORDER_SIZE * 3,  
			WINDOW_SIZE_Y / 2 - (gameScreenHeight / 2) - BORDER_SIZE + min.y - BORDER_SIZE * 3, 
			gameScreenWidth + (BORDER_SIZE * 2) - min.x * 2 + BORDER_SIZE * 6, 
			gameScreenHeight + (BORDER_SIZE * 2) - min.y * 2 + BORDER_SIZE * 6}, 
		BORDER_SIZE, 
		BLACK);

	DrawRectangleLinesEx(
		Rectangle{
			WINDOW_SIZE_X / 2 - (gameScreenWidth / 2) - BORDER_SIZE + min.x - BORDER_SIZE * 2,
			WINDOW_SIZE_Y / 2 - (gameScreenHeight / 2) - BORDER_SIZE + min.y - BORDER_SIZE * 2,
			gameScreenWidth + (BORDER_SIZE * 2) - min.x * 2 + BORDER_SIZE * 4,
			gameScreenHeight + (BORDER_SIZE * 2) - min.y * 2 + BORDER_SIZE * 4},
		BORDER_SIZE,
		outlineColor);

	DrawRectangleLinesEx(
		Rectangle{
			WINDOW_SIZE_X / 2 - (gameScreenWidth / 2) - BORDER_SIZE + min.x - BORDER_SIZE,
			WINDOW_SIZE_Y / 2 - (gameScreenHeight / 2) - BORDER_SIZE + min.y - BORDER_SIZE,
			gameScreenWidth + (BORDER_SIZE * 2) - min.x * 2 + BORDER_SIZE * 2,
			gameScreenHeight + (BORDER_SIZE * 2) - min.y * 2 + BORDER_SIZE * 2},
		BORDER_SIZE,
		outlineColor);

	DrawRectangleLinesEx(
		Rectangle{
			WINDOW_SIZE_X / 2 - (gameScreenWidth / 2) - BORDER_SIZE + min.x,
			WINDOW_SIZE_Y / 2 - (gameScreenHeight / 2) - BORDER_SIZE + min.y,
			gameScreenWidth + (BORDER_SIZE * 2) - min.x * 2,
			gameScreenHeight + (BORDER_SIZE * 2) - min.y * 2 },
			BORDER_SIZE,
			BLACK);

	float x = WINDOW_SIZE_X / 2 - (gameScreenWidth / 2) - (SCORE_WIDTH / 2);
	float y = WINDOW_SIZE_Y / 2 + (gameScreenHeight / 2) - (SCORE_HEIGHT / 2);

	DrawRectangle(x, y, SCORE_WIDTH, SCORE_HEIGHT, BLACK);
	DrawRectangleLinesEx(Rectangle{ x, y, SCORE_WIDTH, SCORE_HEIGHT }, BORDER_SIZE * 3, outlineColor);
	DrawRectangleLinesEx(Rectangle{ x, y, SCORE_WIDTH, SCORE_HEIGHT }, BORDER_SIZE * 2, BLACK);
	DrawRectangleLinesEx(Rectangle{ x, y, SCORE_WIDTH, SCORE_HEIGHT }, BORDER_SIZE, outlineColor);

	string score = std::to_string(body.size() - 1);
	DrawText(score.c_str(), x + (SCORE_WIDTH / 2) - (MeasureText(score.c_str(), 48) / 2), y + (SCORE_HEIGHT / 2) - (24), 48, RED);

	if (secondsForAIRemaining > 0)
	{
		x = WINDOW_SIZE_X / 2 + (gameScreenWidth / 2) - (TIMER_WIDTH / 2);
		y = WINDOW_SIZE_Y / 2 + (gameScreenHeight / 2) - (TIMER_HEIGHT / 2);

		DrawRectangle(x, y, TIMER_WIDTH, TIMER_HEIGHT, BLACK);
		DrawRectangleLinesEx(Rectangle{ x, y, TIMER_WIDTH, TIMER_HEIGHT }, BORDER_SIZE * 3, BOBBY_BLUE);
		DrawRectangleLinesEx(Rectangle{ x, y, TIMER_WIDTH, TIMER_HEIGHT }, BORDER_SIZE * 2, BLACK);
		DrawRectangleLinesEx(Rectangle{ x, y, TIMER_WIDTH, TIMER_HEIGHT }, BORDER_SIZE, BOBBY_BLUE);

		string timer = std::to_string((int)floor(secondsForAIRemaining));
		DrawText(timer.c_str(), x + (TIMER_WIDTH / 2) - (MeasureText(timer.c_str(), 60) / 2), y + (TIMER_HEIGHT / 2) - (30), 60, RED);
	}
}

void Snake::RestartGame()
{
	body.clear();
	fruit = nullptr;

	Piece* head = GetRandomEmptyTile();
	body.push_back(LerpPiece(head));

	direction = { 0, 0 };
	timeSinceLastMove = 1.0f / TILES_PER_SECOND;

	fruit = GetRandomEmptyTile();
	
	aiController.DeleteNodes();
	aiController.CreateHotzones(HOTZONE_AMOUNT);
	aiController.CreatePath(fruit);

	if (secondsForAIRemaining > 0)
	{
		peepObject->changeAnimation(2, true);
		SHY::AudioManager::PlaySFX("sfx_floor");
	}

	secondsForAIRemaining = 0;

	ResetAIFruit();
}

void Snake::ResetAIFruit()
{
	secondsForNextAIFruit = ((float)(GetRandomValue(80, 200) / 10.0f));
	aiFruit = nullptr;
}

bool Snake::MovePlayer()
{
	Vector2 currentIndex = GetIndexFromTile(body[0].p);
	Vector2 newIndex = { currentIndex.x + direction.x, currentIndex.y + direction.y };

	Piece* newHead = GetTileFromIndex(newIndex);

	if (newHead == nullptr)
		return false;
	if (IsPieceFromBody(newHead) && newHead != body[body.size() - 1].p)
		return false;

	Piece* oldBody = body[body.size() - 1].p;

	for (int i = body.size() - 1; i >= 0; i--)
	{
		if (i == 0)
			body[i].UpdateTarget(newHead);
		else
			body[i].UpdateTarget(body[i - 1].p);
	}

	aiController.CreatePath(fruit);

	if (newHead == aiFruit)
	{
		secondsForAIRemaining = SECONDS_FOR_AI;
		peepObject->changeAnimation(1, true);
		ResetAIFruit();
		SHY::AudioManager::PlaySFX("sfx_floor");
	}

	if (newHead != fruit)
		return true;

	fruit = GetRandomEmptyTile();
	body.push_back(LerpPiece(oldBody));
	aiController.CreatePath(fruit);
	SHY::AudioManager::PlaySFX("sfx_tile");

	return true;
}

bool Snake::ValidInputPlayer(Vector2 newDirection)
{
	if (body.size() <= 1)
		return true;

	Vector2 oldDirection = GetIndexFromTile(body[0].p) - GetIndexFromTile(body[1].p);
	Vector2 factor = (newDirection - oldDirection);
	
	return abs(factor.x) != 2 && abs(factor.y) != 2;
}

bool Snake::IsPieceFromBody(Piece* piece)
{
	return std::find_if(body.begin(), body.end(), [&piece](LerpPiece& l) {return l.p == piece; }) != body.end();
}

Snake::Snake(): aiController(this) {}

Node* SnakeAI::GetNodeFromPiece(Piece* piece)
{
	auto it = PieceToNode.find(piece);

	if (it != PieceToNode.end())
		return it->second;

	return nullptr;
}

Piece* SnakeAI::GetPieceFromNode(Node* node)
{
	auto it = NodeToPiece.find(node);

	if (it != NodeToPiece.end())
		return it->second;

	return nullptr;
}

void SnakeAI::CreatePath(Piece* targetTile)
{
	DeletePath();

	if (game->body.size() <= 0)
		return;

	Node* currentNode = GetNodeFromPiece(game->body[0].p);
	currentNode->Visit(0, nullptr);

	Node* target = GetNodeFromPiece(targetTile);

	auto Compare = [](Node* a, Node* b)
		{
			return a->gCost > b->gCost;
		};
	priority_queue<Node*, vector<Node*>, decltype(Compare)> openNodes(Compare);
	openNodes.push(currentNode);

	while (currentNode != target)
	{
		openNodes.pop();

		Vector2 currIndex = game->GetIndexFromTile(GetPieceFromNode(currentNode));
		Node* nextNode = nullptr;

		for (int i = 0; i < 4; i++)
		{
			Vector2 destiny = currIndex + Vector2{ (float)(i % 2 * (i >= 2 ? 1 : -1)), (float)((i + 1) % 2 * (i >= 2 ? 1 : -1)) };
			Node* temp = GetNodeFromPiece(game->GetTileFromIndex(destiny));

			if (temp != target && (temp == nullptr || game->IsPieceFromBody(temp->piece) || temp->visited))
				continue;

			float hModifier = FARBODY_COST;
			if (hModifier != 0)
			{
				for (int j = 0; j < 4; j++)
				{
					Vector2 d = destiny + Vector2{ (float)(j % 2 * (j >= 2 ? 1 : -1)), (float)((j + 1) % 2 * (j >= 2 ? 1 : -1)) };
					Piece* p = game->GetTileFromIndex(d);

					if (game->IsPieceFromBody(temp->piece))
					{
						hModifier = 0;
						break;
					}
				}
			}

			float tempCost = currentNode->gCost + temp->fCost + ((Vector2Distance(destiny, game->GetIndexFromTile(target->piece)) / TILE_SIZE) * TARGET_DISTANCE_H_COST_MULTIPLIER) + hModifier;

			if (game->aiFruit != nullptr && game->aiFruit == GetPieceFromNode(temp))
				tempCost = currentNode->gCost + 1;

			if (temp == target)
				tempCost = 0;

			temp->Visit(tempCost, currentNode);
			openNodes.push(temp);
		}

		if (openNodes.empty())
		{
			CreateLongestPath(game->body[game->body.size() - 1].p);
			std::cout << "## ATTEMPTING TAIL FAILSAFE --- \n";
			return;
		}

		currentNode = openNodes.top();
	}

	while (currentNode != nullptr)
	{
		tilesInPath.push_back(currentNode);
		currentNode = currentNode->parent;
	}
}

void SnakeAI::CreateLongestPath(Piece* targetTile)
{
	DeletePath();

	if (game->body.size() <= 0)
		return;

	Node* currentNode = GetNodeFromPiece(game->body[0].p);
	currentNode->Visit(0, nullptr);

	Node* target = GetNodeFromPiece(targetTile);

	auto Compare = [](Node* a, Node* b)
		{
			return a->gCost < b->gCost;
		};
	priority_queue<Node*, vector<Node*>, decltype(Compare)> openNodes(Compare);
	openNodes.push(currentNode);

	while (currentNode != target)
	{
		openNodes.pop();

		Vector2 currIndex = game->GetIndexFromTile(GetPieceFromNode(currentNode));
		Node* nextNode = nullptr;
		float nextNodeCost = 0;

		for (int i = 0; i < 4; i++)
		{
			Vector2 destiny = currIndex + Vector2{ (float)(i % 2 * (i >= 2 ? 1 : -1)), (float)((i + 1) % 2 * (i >= 2 ? 1 : -1)) };
			Node* temp = GetNodeFromPiece(game->GetTileFromIndex(destiny));

			if (temp != target && (temp == nullptr || game->IsPieceFromBody(temp->piece) || temp->visited))
				continue;

			float hModifier = FARBODY_COST;
			if (hModifier != 0)
			{
				for (int j = 0; j < 4; j++)
				{
					Vector2 d = destiny + Vector2{ (float)(j % 2 * (j >= 2 ? 1 : -1)), (float)((j + 1) % 2 * (j >= 2 ? 1 : -1)) };
					Piece* p = game->GetTileFromIndex(d);

					if (game->IsPieceFromBody(temp->piece))
					{
						hModifier = 0;
						break;
					}
				}
			}

			float tempCost = currentNode->gCost - temp->fCost + ((Vector2Distance(destiny, game->GetIndexFromTile(target->piece)) / TILE_SIZE) * TARGET_DISTANCE_H_COST_MULTIPLIER) + hModifier;

			if (temp == target)
				tempCost = 0;

			temp->Visit(tempCost, currentNode);
			openNodes.push(temp);
		}

		if (openNodes.empty())
		{
			auto it = std::find_if(game->body.begin(), game->body.end(), [&targetTile](LerpPiece& l) {return l.p == targetTile; });
			int index = game->body.size() - 1;

			if (it != game->body.end())
				index = std::distance(game->body.begin(), it);

			if (index > 1)
			{
				CreateLongestPath(game->body[index - 1].p);
				std::cout << " - STEP " << index << "\n";
				return;
			}

			std::cout << "## LONGEST PATH FAILED --- \n";
			break;
		}

		currentNode = openNodes.top();
	}

	std::cout << "## LONGEST PATH SUCCEEDED. ---- \n";

	while (currentNode != nullptr)
	{
		tilesInPath.push_back(currentNode);
		currentNode = currentNode->parent;
	}
}

void SnakeAI::DeletePath()
{
	tilesInPath.clear();
	for (vector<Node>& v : grid)
		for (Node& n : v)
			n.UnVisit();
}

void SnakeAI::DeleteNodes()
{
	tilesInPath.clear();
	for (vector<Node>& v : grid)
		for (Node& n : v)
			n.Reset();
}

void SnakeAI::CreateHotzones(int count)
{
	for (int i = 0; i < count; i++)
	{
		int sideLength = HOTZONE_TILE_LENGTH;

		Piece* p = game->GetRandomEmptyTile();
		Vector2 coords = game->GetIndexFromTile(p);

		for (int i = coords.x - sideLength; i <= coords.x + sideLength; i++)
		{
			for (int j = coords.y - sideLength; j <= coords.y + sideLength; j++)
			{
				Piece* p = game->GetTileFromIndex({ (float)i, (float)j });
				if (p == nullptr)
					continue;

				Node* node = GetNodeFromPiece(p);

				int xDist = abs(i - coords.x);
				int yDist = abs(j - coords.y);

				int distance = max(xDist, yDist);

				float weight = (float)(sideLength - distance) * HOTZONE_COST_MULTIPLIER;

				node->fCost += weight;
			}
		}
	}
}

SnakeAI::SnakeAI(Snake* game)
{
	this->game = game;

	if (game->grid.size() <= 0)
		return;

	grid.reserve(game->grid.size());

	NodeToPiece.reserve(game->grid.size() * game->grid[0].size());
	PieceToNode.reserve(game->grid.size() * game->grid[0].size());

	for (int i = 0; i < game->grid.size(); i++)
	{
		grid.emplace_back();
		grid[i].reserve(game->grid[i].size());

		for (int j = 0; j < game->grid[i].size(); j++)
		{
			grid[i].emplace_back(Node(&game->grid[i][j]));
			NodeToPiece.emplace(std::pair<Node*, Piece*>(&grid[i][j], &game->grid[i][j]));
			PieceToNode.emplace(std::pair<Piece*, Node*>(&game->grid[i][j], &grid[i][j]));
		}
	}
}

Node::Node(Piece* piece)
{
	this->piece = piece;
	gCost = 0;
	fCost = 0;
	parent = nullptr;
}

void Node::Reset()
{
	gCost = 0;
	fCost = 0;
	visited = false;
	parent = nullptr;
}

void Node::UnVisit()
{
	gCost = 0;
	visited = false;
	parent = nullptr;
}

void Node::Visit(float gCost, Node* parent)
{
	this->gCost = gCost;
	visited = true;
	this->parent = parent;
}

void Node::DrawDebugData()
{
	if (visited)
	{
		Vector2 rectPos = piece->position;
		rectPos += {TILE_DEBUG_BLEED, TILE_DEBUG_BLEED};
		Vector2 rectSize = piece->size;
		rectSize -= {TILE_DEBUG_BLEED * 2, TILE_DEBUG_BLEED * 2};

		DrawRectangleLines(rectPos.x, rectPos.y, rectSize.x, rectSize.y, BLACK);
	}

	string text = "";

	if (gCost > 0)
		text = std::format("{:.1f}", gCost);
	else if (fCost > 0 && !visited)
		text = std::format("{:.2f}", fCost);

	if (!text.empty())
		DrawText(text.c_str(), piece->position.x + (TILE_SIZE / 2) - (MeasureText(text.c_str(), TILE_DEBUG_TEXT_SIZE) / 2), piece->position.y + (TILE_SIZE / 2) - (TILE_DEBUG_TEXT_SIZE / 2), TILE_DEBUG_TEXT_SIZE, BLACK);
}

void Node::DrawHotzone()
{
	if (fCost <= 0)
		return;

	DrawRectangle(piece->position.x, piece->position.y, TILE_SIZE, TILE_SIZE, { 255, 0, 0, (unsigned char)(Clamp(fCost / ((float)(HOTZONE_TILE_LENGTH * HOTZONE_COST_MULTIPLIER)), 0, 1) * 180) });
}
