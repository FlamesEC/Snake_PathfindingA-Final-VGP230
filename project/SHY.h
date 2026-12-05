#pragma once

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include <raylib.h>
#include <raymath.h>

#include <iostream>
#include <array>
#include <vector>
#include <string>
#include <filesystem>
#include <stack>
#include <unordered_map>

namespace SHY
{
	class UpdateableObject
	{
	private:
		static std::vector<UpdateableObject*> _objects;

	protected:
		UpdateableObject();
		~UpdateableObject();
		bool _isLoaded = true;

	public:
		void setLoaded(bool l);
		bool getLoaded() const;
		static void UpdateAll();
		virtual void Update();
		virtual void OnLoad();
		virtual void OnUnload();
	};

	class RenderableObject : public UpdateableObject
	{
	private:
		static std::vector<RenderableObject*> _objects;

	protected:
		RenderableObject();
		~RenderableObject();

	public:
		static void RenderAll();
		virtual void Render();
	};

	// Holds UV from spritesheet for an individual frame. 
	// Should probably not be directly referenced.
	struct Frame
	{
		Rectangle rect = { 0, 0, 0, 0 };

		void setRectData(int x, int y, int width, int height);
	};

	// Holds an allocated array of frames, and handles animation progression logic whenever its functions are called. 
	// Should probably not be directly referenced.
	struct Animation
	{
		std::vector<Frame> frames;
		float fps = 2;
		int currentFrameIndex = 0;
		float lastTimeMarker = 0;
		int connectedAnimation = -1;
		bool loops = false;
		bool isDone = false;

		void checkFrameNext();
		void setFrameCount(int count);
	};

	// Holds all animations, which one is currently playing, and the position of the graphic in-screen.
	class GraphicObject
	{
	public:
		Rectangle pos = { 0, 0, 16, 16 };
		std::vector<Animation> animations;
		Texture2D* texture = nullptr;
		int currentAnimationIndex = 0;

		void setTexturePointer(Texture2D* t);
		void changeAnimation(int index, bool restart = true);
		void setAnimationCount(int count);
	};

	// Holds a pointer towards a graphic object, and its own data regarding current animations, position in-screen, and so on.
	class LinkedGraphicObject : public RenderableObject
	{
	public:
		Rectangle pos = { 0, 0, 16, 16 };
		GraphicObject* target = nullptr;
		Texture2D* ownTexture = nullptr;
		int currentAnimationIndex = 0;
		int currentFrameIndex = 0;
		float lastTimeMarker = 0;
		int isDone = false;

		LinkedGraphicObject() = default;
		LinkedGraphicObject(Rectangle p, GraphicObject* tar);
		void resetAnimation();
		void setTargetGraphic(GraphicObject* tar);
		void changeAnimation(int index, bool restart);
		void checkFrameNext();
		void Render() override;
	};

	class GraphicManager
	{
		static std::unordered_map<std::string, Texture2D> _textures;
		static std::unordered_map <std::string, GraphicObject> _graphicObjects;

	public:
		static int LoadGraphics();
		static void LoadAllTexturesInDirectory(std::string path);
		static int LoadAllAnimationsInDirectory(std::string path);
		static int LoadAnimationsFromFile(const char* filename, GraphicObject* object);
		static Texture2D* GetTexture(std::string name);
		static GraphicObject* GetGraphicObject(std::string name);
	};

	// Lerp function, I dont know if the math library has it but I have it so.
	float lerp(float s, float e, float p);

	// Consider using LinkedGraphicObjects instead.
	GraphicObject cloneGraphicObject(GraphicObject* base);

	// DEPRECATED - Use UI namespace.
	// You must pass the mouse coordinates relative to the actual scaling method used in the window.
	bool inGraphicBounds(float x, float y, Rectangle* rect, float offsetX, float offsetY);

	void closeFile(FILE** file);

	GraphicObject initializeGraphicObject(int x, int y, int w, int h, Texture2D* texture, char* filename);

	LinkedGraphicObject initializeLinkedGraphicObject(GraphicObject* origin, int x, int y, int w, int h);

	bool isStringNumeric(std::string s);

	std::string StringUntilChar(std::string const& stringToSearch, char charToFind); // https://stackoverflow.com/questions/15006269/c-get-substring-before-a-certain-char
}