#pragma once

#ifndef AUDIO_H
#define AUDIO_H

#include "SHY.h"

// This project will have each sfx in their own stream, but having multiples streams as "channels" is totally viable.

#define AUDIO_COUNT 8

namespace SHY
{
	struct MusicObject
	{
		bool playing;
		Music music;

		void Play();
		void Update();
		void Stop();

		MusicObject();
		MusicObject(Music music);
	};

	class AudioManager
	{
		static std::unordered_map<std::string, Sound> _sfxs;
		static std::unordered_map<std::string, MusicObject> _music;

		static int LoadAllSoundsInDirectory(const char* path);

	public:
		static int LoadAudio();

		static void PlaySFX(std::string name);
		static void PlayMusic(std::string name, bool restart = false);
		static void StopMusic(std::string name);

		static void UpdateAudio();
	};
}

#endif