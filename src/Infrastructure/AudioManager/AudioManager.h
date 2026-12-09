#pragma once

#include <cstddef>
#include <filesystem>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <SFML/Audio/Music.hpp>
#include <SFML/Audio/Sound.hpp>
#include <SFML/Audio/SoundBuffer.hpp>

#include "Infrastructure/ProjectPaths/ProjectPaths.h"

namespace toml
{
	inline namespace v3
	{
		class table;
	}
}

class AudioManager
{
private:
	class SoundEffect
	{
	private:
		sf::SoundBuffer m_buffer;
		std::vector<sf::Sound> m_voices;
		std::size_t m_nextVoice = 0;
		float m_baseVolume = 100.f; // TODO: MAGIC_NUMBER

	public:
		SoundEffect(const std::filesystem::path& file, std::size_t voiceCount, float volume);

		SoundEffect(const SoundEffect&) = delete;
		SoundEffect& operator=(const SoundEffect&) = delete;
		SoundEffect(SoundEffect&&) = delete;
		SoundEffect& operator=(SoundEffect&&) = delete;

		void Play(float volumeScale);
		void Stop();
		void SetVolumeScale(float scale);

		const sf::SoundBuffer& GetBuffer() const;
		float GetBaseVolume() const;
	};

	struct MusicTrack
	{
		std::string id;
		std::filesystem::path file;
		std::string title;
		std::string artist;
	};

	std::map<std::string, SoundEffect, std::less<>> m_effects;
	std::optional<sf::Sound> m_loopedSfx;
	float m_loopedSfxBaseVolume = 100.f; // TODO: MAGIC_NUMBER
	sf::Music m_music;
	std::vector<MusicTrack> m_playlist;
	std::vector<std::size_t> m_activeTrackIndices;
	std::vector<std::size_t> m_playlistOrder;
	std::size_t m_playlistPosition = 0;

	float m_masterVolume = 100.f; // TODO: MAGIC_NUMBER
	float m_musicVolume = 100.f; // TODO: MAGIC_NUMBER
	float m_effectsVolume = 100.f; // TODO: MAGIC_NUMBER
	bool m_repeatPlaylist = true;
	bool m_shuffle = false;
	bool m_hasCurrentTrack = false;

	void LoadSettings(const ProjectPaths& paths);
	void LoadVolumeSettings(const toml::table& root);
	void LoadPlaylistSettings(const toml::table& root, const ProjectPaths& paths);
	void LoadSoundSettings(const toml::table& root, const ProjectPaths& paths);
	void ApplyVolumes();
	void ResetActiveTracks();
	void BuildPlaylistOrder();
	bool StartTrack(std::size_t position);
	void PlayNextTrack();

public:
	explicit AudioManager(const ProjectPaths& paths);

	AudioManager(const AudioManager&) = delete;
	AudioManager& operator=(const AudioManager&) = delete;

	void PlaySfx(const std::string& name);
	void StopAllSfx();

	void PlayLoopedSfx(const std::string& name);
	void PauseLoopedSfx();
	void ResumeLoopedSfx();
	void StopLoopedSfx();

	void PlayMusic();
	void PlayPlaylist(const std::vector<std::string_view>& trackIds);
	void PauseMusic();
	void ResumeMusic();
	void StopMusic();
	bool PlayTrack(const std::string& id);

	void SetMasterVolume(float volume);
	void SetMusicVolume(float volume);
	void SetEffectsVolume(float volume);

	const std::string& GetCurrentTrackTitle() const;
	const std::string& GetCurrentArtist() const;

	void Update();
};
