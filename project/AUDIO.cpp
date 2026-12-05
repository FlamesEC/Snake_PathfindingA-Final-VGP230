#include "AUDIO.h"

using namespace SHY;

std::unordered_map<std::string, Sound> SHY::AudioManager::_sfxs = {};
std::unordered_map<std::string, MusicObject> SHY::AudioManager::_music = {};

int SHY::AudioManager::LoadAudio()
{
	std::cout << "\n--------------------------------\n";

	InitAudioDevice();

	if (LoadAllSoundsInDirectory("data/resources/audio") != 0)
		return -1;

	std::cout << "--------------------------------\n";

	return 0;
}

int AudioManager::LoadAllSoundsInDirectory(const char* path)
{
	for (auto& entry : std::filesystem::recursive_directory_iterator(path))
	{
		auto pathName = entry.path();

		if (!entry.is_regular_file())
			continue;

		if (pathName.string().find("#") != std::string::npos)
			continue;

		std::string filename = pathName.filename().string();

		if (pathName.filename().string().find("mus") != std::string::npos)
		{
			if (_music.emplace(std::pair<std::string, MusicObject>(SHY::StringUntilChar(pathName.filename().string(), '.'), MusicObject(LoadMusicStream(pathName.string().c_str())))).second)
				std::cout << "\Music File " << filename << " (" << StringUntilChar(filename, '.') << ") loaded successfully.\n";
		}
		else
		{
			if (_sfxs.emplace(std::pair<std::string, Sound>(SHY::StringUntilChar(pathName.filename().string(), '.'), LoadSound(pathName.string().c_str()))).second)
				std::cout << "\Sound File " << filename << " (" << StringUntilChar(filename, '.') << ") loaded successfully.\n";
		}
	}

	return 0;
}

void SHY::AudioManager::PlaySFX(std::string name)
{
	if (_sfxs.contains(name))
		PlaySound(_sfxs[name]);
	else
		std::cout << "# Sound of name " << name << " does not exist in the audio registry.\n";
}

void SHY::AudioManager::PlayMusic(std::string name, bool restart)
{
	if (_music.contains(name))
		_music[name].Play();
	else
		std::cout << "# Music of name " << name << " does not exist in the audio registry.\n";
}

void SHY::AudioManager::StopMusic(std::string name)
{
	if (_music.contains(name))
		_music[name].Stop();
	else
		std::cout << "# Music of name " << name << " does not exist in the audio registry.\n";
}

void SHY::AudioManager::UpdateAudio()
{
	for (auto& pair : _music)
		pair.second.Update();
}

void SHY::MusicObject::Play()
{
	PlayMusicStream(music);
	playing = true;
}

void SHY::MusicObject::Update()
{
	if (playing)
		UpdateMusicStream(music);
}

void SHY::MusicObject::Stop()
{
	StopMusicStream(music);
	playing = false;
}

SHY::MusicObject::MusicObject() {}

SHY::MusicObject::MusicObject(Music music) : playing(false) { this->music = music; }
