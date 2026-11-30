#pragma once
#include <string>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <SDL_mixer.h>
#include "common.hpp" // audio_path

// loads one sound and sets its volume (prints an error and returns nullptr if the file is missing)
inline Mix_Chunk *load_sound(const std::string &file, float volume)
{
	Mix_Chunk *chunk = Mix_LoadWAV(audio_path(file).c_str());
	if (chunk == nullptr)
		fprintf(stderr, "Failed to load %s: %s\n", file.c_str(), Mix_GetError());
	else
		Mix_VolumeChunk(chunk, (int)(MIX_MAX_VOLUME * volume));
	return chunk;
}

// loads name_1.wav, name_2.wav ... name_count.wav
inline std::vector<Mix_Chunk *> load_sounds(const std::string &name, int count, float volume)
{
	std::vector<Mix_Chunk *> chunks;
	for (int i = 1; i <= count; i++)
		chunks.push_back(load_sound(name + "_" + std::to_string(i) + ".wav", volume));
	return chunks;
}

// plays a sound on any free channel, safe if it failed to load
inline void play_sound(Mix_Chunk *chunk)
{
	if (chunk != nullptr)
		Mix_PlayChannel(-1, chunk, 0);
}

// plays a random one from a list
inline void play_random(const std::vector<Mix_Chunk *> &chunks)
{
	if (!chunks.empty())
		play_sound(chunks[rand() % chunks.size()]);
}