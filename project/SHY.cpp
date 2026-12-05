#include "SHY.h"

using namespace SHY;

std::unordered_map<std::string, Texture2D> SHY::GraphicManager::_textures = {};
std::unordered_map<std::string, GraphicObject> SHY::GraphicManager::_graphicObjects = {};
std::vector<SHY::UpdateableObject*> SHY::UpdateableObject::_objects = {};
std::vector<SHY::RenderableObject*> SHY::RenderableObject::_objects = {};

int GraphicManager::LoadGraphics()
{
    std::cout << "\n### SHY ------------------------\n";

    LoadAllTexturesInDirectory("data/resources/textures");
    if (LoadAllAnimationsInDirectory("data/resources/animations") != 0)
        return -1;

    std::cout << "--------------------------------\n";
    
    return 0;
}

void GraphicManager::LoadAllTexturesInDirectory(std::string path)
{
    for (auto& entry : std::filesystem::recursive_directory_iterator(path))
    {
        auto pathName = entry.path();

        if (!entry.is_regular_file())
            continue;

        if (pathName.string().find("#") != std::string::npos)
            continue;

        std::string filename = pathName.filename().string();

        if (_textures.emplace(std::pair<std::string, Texture2D>(StringUntilChar(filename, '.'), LoadTexture(pathName.string().c_str()))).second)
        {
            std::cout << "\tTexture " << filename << " (" << StringUntilChar(filename, '.') << ") loaded successfully.\n";
        }
    }
}

int SHY::GraphicManager::LoadAllAnimationsInDirectory(std::string path)
{
    for (auto& entry : std::filesystem::recursive_directory_iterator(path))
    {
        auto pathName = entry.path();

        if (!entry.is_regular_file())
            continue;

        if (pathName.string().find("#") != std::string::npos)
            continue;

        std::string filename = pathName.filename().string();
        std::string name = StringUntilChar(filename, '.');

        if (_graphicObjects.insert(std::pair<std::string, SHY::GraphicObject>(name, SHY::GraphicObject())).second)
        {
            if (LoadAnimationsFromFile(pathName.string().c_str(), &_graphicObjects[name]) != 0)
                return -1;

            _graphicObjects[name].setTexturePointer(GetTexture(name));

            if (_graphicObjects[name].texture == nullptr)
                std::cout << "# Texture of name \"" << name << "\" was not found for object of same name.\n";
        }
    }

    return 0;
}

int SHY::GraphicManager::LoadAnimationsFromFile(const char* filename, GraphicObject* object)
{
    FILE* file = nullptr;
    int fileHandling = fopen_s(&file, filename, "r");

    if (fileHandling != 0)
    {
        if (fileHandling == 2)
        {
            printf("\t# There are no animations under the directory \"%s\".\n", filename);
            return -1;
        }

        printf("Something went wrong reading the file. Error Code: %i", fileHandling);
        return -1;
    }

    int animAmount = 0;
    if (fscanf_s(file, "%i\n", &animAmount) != 1)
    {
        printf("Something went wrong reading the amount of animations.");
        closeFile(&file);
        return -1;
    }

    object->setAnimationCount(animAmount);
    printf("Number of animations at \"%s\" is %i.\n", filename, animAmount);

    for (int i = 0; i < animAmount; i++)
    {
        int frameAmount = 0;
        float fps = 2;
        int loopState = 0;
        int connectedAnimation = -1;
        if (fscanf_s(file, "#%i", &frameAmount) != 1)
        {
            printf("Something went wrong reading the amount of frames at the animation %i.", i);
            closeFile(&file);
            return -1;
        }

        if (fscanf_s(file, ",%f", &fps) != 1)
        {
            printf("Something went wrong reading the fps at the animation %i.", i);
            closeFile(&file);
            return -1;
        }

        if (fscanf_s(file, ",%i", &loopState) != 1)
        {
            printf("Something went wrong reading the loop state at the animation %i.", i);
            closeFile(&file);
            return -1;
        }

        if (fscanf_s(file, ",%i\n", &connectedAnimation) != 1)
        {
            printf("Something went wrong reading the loop state at the animation %i.", i);
            closeFile(&file);
            return -1;
        }

        object->animations[i].setFrameCount(frameAmount);
        object->animations[i].fps = fps;
        object->animations[i].loops = (loopState == 1);
        object->animations[i].connectedAnimation = connectedAnimation;

        for (int j = 0; j < frameAmount; j++)
        {
            int x;
            int y;
            int w;
            int h;

            if (fscanf_s(file, "%i,", &x) != 1)
            {
                printf("Something went wrong reading a frame's x position.");
                closeFile(&file);
                return -1;
            }
            if (fscanf_s(file, "%i,", &y) != 1)
            {
                printf("Something went wrong reading a frame's y position.");
                closeFile(&file);
                return -1;
            }
            if (fscanf_s(file, "%i,", &w) != 1)
            {
                printf("Something went wrong reading a frame's width.");
                closeFile(&file);
                return -1;
            }
            if (fscanf_s(file, "%i\n", &h) != 1)
            {
                printf("Something went wrong reading a frame's height.");
                closeFile(&file);
                return -1;
            }

            printf("-- %i, %i, %i, %i - at anim %i, frame %i\n", x, y, w, h, i, j);
            object->animations[i].frames[j].setRectData(x, y, w, h);
        }
    }

    closeFile(&file);
    printf("\tAnimation gathering under the directory \"%s\" successful.\n\n", filename);

    return 0;
}

Texture2D* SHY::GraphicManager::GetTexture(std::string name)
{
    if (_textures.contains(name))
        return &_textures[name];

    return nullptr;
}

GraphicObject* SHY::GraphicManager::GetGraphicObject(std::string name)
{
    if (_graphicObjects.contains(name))
        return &_graphicObjects[name];

    return nullptr;
}

UpdateableObject::UpdateableObject() { _objects.push_back(this); }

UpdateableObject::~UpdateableObject() 
{  
    for (int i = 0; i < _objects.size(); i++)
    {
        if (_objects[i] == this)
            _objects.erase(_objects.begin() + i);
    }
}

void SHY::UpdateableObject::setLoaded(bool l)
{
    if (_isLoaded == l)
        return;

    if (l)
        OnLoad();
    else
        OnUnload();

    _isLoaded = l;
}

bool SHY::UpdateableObject::getLoaded() const
{
    return _isLoaded;
}

void UpdateableObject::OnLoad() {}
void UpdateableObject::OnUnload() {}

void UpdateableObject::UpdateAll()
{
    for (UpdateableObject* o : _objects)
    {
        if (o->_isLoaded)
            o->Update();
    }
}

void UpdateableObject::Update() {}

RenderableObject::RenderableObject() : UpdateableObject() { _objects.push_back(this); std::cout << this << " " << _objects.size() << "\n"; }

RenderableObject::~RenderableObject()
{
    std::cout << this << " " << _objects.size() << " deleting\n";

    for (int i = 0; i < _objects.size(); i++)
    {
        if (_objects[i] == this)
            _objects.erase(_objects.begin() + i);
    }
}

void RenderableObject::RenderAll()
{
    for (RenderableObject* o : _objects)
    {
        if (o->_isLoaded)
            o->Render();
    }
}

void RenderableObject::Render() {}

#pragma region Frame
    void Frame::setRectData(int x, int y, int width, int height)
    {
        rect.x = (float)x;
        rect.y = (float)y;
        rect.width = (float)width;
        rect.height = (float)height;
    }
#pragma endregion

#pragma region Animation
    void Animation::checkFrameNext()
    {
        if (isDone || GetTime() < lastTimeMarker + (float)1 / (float)fps)
            return;

        currentFrameIndex++;
        lastTimeMarker = GetTime();
        if (currentFrameIndex >= frames.size())
        {
            if (loops)
            {
                currentFrameIndex = 0;
            }
            else
            {
                currentFrameIndex--;
                isDone = true;
            }
        }
    }

    void Animation::setFrameCount(int count)
    {
        if (!frames.empty())
            frames.clear();

        frames.reserve(count);

        for (int i = 0; i < count; i++)
            frames.push_back({0});
    }
#pragma endregion

#pragma region GraphicObject
    void GraphicObject::setTexturePointer(Texture2D* t)
    {
        texture = t;
    }

    void GraphicObject::changeAnimation(int index, bool restart)
    {
        if (index >= animations.size())
            return;

        if (!restart && index == currentAnimationIndex)
            return;

        animations[index].isDone = false;
        animations[index].currentFrameIndex = 0;
        animations[index].lastTimeMarker = GetTime();
        currentAnimationIndex = index;
    }

    void GraphicObject::setAnimationCount(int count)
    {
        if (!animations.empty())
        {
            for (Animation& a : animations)
                a.setFrameCount(0);

            animations.clear();
        }

        animations.reserve(count);
        for (int i = 0; i < count; i++)
            animations.push_back({ std::vector<Frame>() });
    }
#pragma endregion

#pragma region LinkedGraphicObject
    SHY::LinkedGraphicObject::LinkedGraphicObject(Rectangle p, GraphicObject* tar)
    {
        pos = p;
        target = tar;
    }

    void LinkedGraphicObject::resetAnimation()
    {
        isDone = false;
        currentFrameIndex = 0;
        lastTimeMarker = GetTime();
    }

    void LinkedGraphicObject::setTargetGraphic(GraphicObject* tar)
    {
        target = tar;
        resetAnimation();
    }

    void LinkedGraphicObject::changeAnimation(int index, bool restart = true)
    {
        if (target == nullptr || index >= target->animations.size())
            return;

        if (!restart && index == currentAnimationIndex)
            return;

        resetAnimation();
        currentAnimationIndex = index;
    }

    void LinkedGraphicObject::checkFrameNext()
    {
        if (target->animations.size() <= 0)
            return;

        if (target == nullptr || isDone || GetTime() < lastTimeMarker + ((float)1 / (float)target->animations[currentAnimationIndex].fps))
            return;

        currentFrameIndex++;
        lastTimeMarker = GetTime();

        if (currentFrameIndex >= target->animations[currentAnimationIndex].frames.size())
        {
            if (target->animations[currentAnimationIndex].loops)
            {
                currentFrameIndex = 0;
            }
            else
            {
                isDone = true;
                currentFrameIndex--;

                if (target->animations[currentAnimationIndex].connectedAnimation >= 0)
                {
                    currentFrameIndex = 0;
                    changeAnimation(target->animations[currentAnimationIndex].connectedAnimation);
                }
            }
        }
    }

    void LinkedGraphicObject::Render()
    {
        checkFrameNext();

        if (ownTexture != nullptr)
            DrawTexturePro(*ownTexture, target->animations[currentAnimationIndex].frames[currentFrameIndex].rect, pos, {0, 0}, 0, WHITE);
        else
            DrawTexturePro(*target->texture, target->animations[currentAnimationIndex].frames[currentFrameIndex].rect, pos, { 0, 0 }, 0, WHITE);
    }
#pragma endregion

    namespace SHY
    {
        float lerp(float s, float e, float p) { return s + (e - s) * p; }

        GraphicObject cloneGraphicObject(GraphicObject* base)
        {
            GraphicObject out;
            out.setAnimationCount(base->animations.size());
            for (int i = 0; i < out.animations.size(); i++)
            {
                out.animations[i].setFrameCount(base->animations[i].frames.size());
                for (int j = 0; j < out.animations[i].frames.size(); j++)
                {
                    Rectangle* rect = &base->animations[i].frames[j].rect;
                    out.animations[i].frames[j].setRectData((int)rect->x, (int)rect->y, (int)rect->width, (int)rect->height);
                }
            }

            return out;
        }

        bool inGraphicBounds(float x, float y, Rectangle* rect, float offsetX = 0, float offsetY = 0)
        {
            return x > (rect->x + offsetX) && x < rect->width + (rect->x + offsetX) && y >(rect->y + offsetY) && y < rect->height + (rect->y + offsetY);
        }

        void closeFile(FILE** file)
        {
            fclose(*file);
            *file = nullptr;
        }

        GraphicObject initializeGraphicObject(int x, int y, int w, int h, Texture2D * texture, char* filename = nullptr)
        {
            GraphicObject out;
            Rectangle pos = { x, y, w, h };
            out.pos = pos;
            out.texture = texture;

            if (filename != nullptr)
                GraphicManager::LoadAnimationsFromFile(filename, &out);

            return out;
        }

        LinkedGraphicObject initializeLinkedGraphicObject(GraphicObject* origin, int x, int y, int w, int h)
        {
            LinkedGraphicObject out;
            Rectangle pos = { x, y, w, h };
            out.pos = pos;
            out.target = origin;
            out.lastTimeMarker = GetTime();

            return out;
        }

        bool isStringNumeric(std::string s)
        {
            if (s.size() <= 0)
                return false;

            for (char ch : s) {
                if (!isdigit(ch) && ch != '.')
                {
                    return false;
                }
            }

            return true;
        }

        std::string StringUntilChar(std::string const& stringToSearch, char charToFind)
        {
            std::string::size_type pos = stringToSearch.find(charToFind);
            if (pos != std::string::npos)
            {
                return stringToSearch.substr(0, pos);
            }
            else
            {
                return stringToSearch;
            }
        }
}