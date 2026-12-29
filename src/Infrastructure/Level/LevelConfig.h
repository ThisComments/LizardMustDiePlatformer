#pragma once

#include <array>
#include <cstddef>
#include <optional>

#include <SFML/Graphics/Color.hpp>

#include "Domain/Level/LevelId.h"
#include "Infrastructure/ResourceManager/AssetPaths.h"

namespace LevelConfig
{
	inline constexpr std::size_t MAX_PARALLAX_LAYERS = 5;
	inline constexpr std::size_t MAX_LEVEL_PLAYLIST_TRACKS = 8;
}


struct ParallaxLayerConfig
{
	const char* texturePath = nullptr;
	float parallaxFactor = 0.f;
	bool isHorizontalRepeat = false;
};

struct LevelBackgroundConfig
{
	sf::Color skyColor = sf::Color(0, 0, 0);
	std::array<ParallaxLayerConfig, LevelConfig::MAX_PARALLAX_LAYERS> parallaxLayers{};
	std::size_t parallaxLayerCount = 0;
};

struct LevelAudioConfig
{
	bool playMusic = true;
	std::array<const char*, LevelConfig::MAX_LEVEL_PLAYLIST_TRACKS> playlistTracks{};
	std::size_t playlistTrackCount = 0;
	const char* loopedSfx = nullptr;
};

struct LevelSpec
{
	LevelId id = LevelId::Level1;
	const char* mapFile = "";
	const char* title = "";
	const char* objective = "";
	float gravity = 0.f;
	LevelAudioConfig audio;
	LevelBackgroundConfig background;
};

namespace LevelConfig
{
	constexpr LevelBackgroundConfig HYPERBOREA_BACKGROUND = {
		.skyColor = sf::Color(135, 206, 235),
		.parallaxLayers = { {
			{ AssetPaths::PARALLAX_HYPERBOREA_LAYER_1, 0.8f, true },
			{ AssetPaths::PARALLAX_HYPERBOREA_LAYER_2, 0.6f, true },
			{ AssetPaths::PARALLAX_HYPERBOREA_LAYER_3, 0.4f, true },
			{ AssetPaths::PARALLAX_HYPERBOREA_LAYER_4, 0.2f, true }
		} },
		.parallaxLayerCount = 4
	};

	constexpr LevelBackgroundConfig AIRSHIP_BACKGROUND = {
		.skyColor = sf::Color(135, 206, 235),
		.parallaxLayers = { {
			{ AssetPaths::PARALLAX_AIRSHIP_LAYER_1, 0.8f, true },
			{ AssetPaths::PARALLAX_AIRSHIP_LAYER_2, 0.6f, true },
			{ AssetPaths::PARALLAX_AIRSHIP_LAYER_3, 0.4f, true },
			{ AssetPaths::PARALLAX_AIRSHIP_LAYER_4, 0.2f, true }
		} },
		.parallaxLayerCount = 4
	};

	constexpr LevelSpec BOSS_LEVEL_SPEC = {
		.id = LevelId::Level1,
		.mapFile = "boss_level.txt",
		.title = "ГИПЕРБОРЕЯ",
		.objective = "ЦЕЛЬ: ДОЙТИ ДО ДИРИЖАБЛЯ",
		.gravity = 1800.f,
		.audio = {
			.playMusic = true,
			.playlistTracks = {},
			.playlistTrackCount = 0,
			.loopedSfx = nullptr
		},
		.background = HYPERBOREA_BACKGROUND
	};

	constexpr LevelSpec LEVEL_1_SPEC = {
		.id = LevelId::Level1,
		.mapFile = "level1_hyperborea.txt",
		.title = "ГИПЕРБОРЕЯ",
		.objective = "ЦЕЛЬ: ДОЙТИ ДО ДИРИЖАБЛЯ",
		.gravity = 1800.f,
		.audio = {
			.playMusic = true,
			.playlistTracks = {},
			.playlistTrackCount = 0,
			.loopedSfx = nullptr
		},
		.background = HYPERBOREA_BACKGROUND
	};

	constexpr LevelSpec LEVEL_2_SPEC = {
		.id = LevelId::Level2,
		.mapFile = "level2_airship.txt",
		.title = "ДИРИЖАБЛЬ ЯЩЕРОВ",
		.objective = "ЦЕЛЬ: ЗАХВАТИТЬ ДИРИЖАБЛЬ",
		.gravity = 1800.f,
		.audio = {
			.playMusic = true,
			.playlistTracks = {},
			.playlistTrackCount = 0,
			.loopedSfx = "wind"
		},
		.background = AIRSHIP_BACKGROUND
	};

	constexpr LevelSpec LEVEL_3_SPEC = {
		.id = LevelId::Level3,
		.mapFile = "level3_atlantis.txt",
		.title = "АТЛАНТИДА",
		.objective = "ЦЕЛЬ: ПРОЙТИ АТЛАНТИДУ",
		.gravity = 1800.f,
		.audio = {
			.playMusic = true,
			.playlistTracks = {},
			.playlistTrackCount = 0,
			.loopedSfx = nullptr
		},
		.background = HYPERBOREA_BACKGROUND
	};

	constexpr const LevelSpec& GetSpec(const LevelId levelId)
	{
		switch (levelId)
		{
			case LevelId::Level1:
				return LEVEL_1_SPEC;

			case LevelId::Level2:
				return LEVEL_2_SPEC;

			case LevelId::Level3:
				return LEVEL_3_SPEC;

			case LevelId::BossLevel:
				return BOSS_LEVEL_SPEC;
		}

		return LEVEL_1_SPEC;
	}

	constexpr int TOTAL_LEVELS = 3;

	constexpr int GetLevelNumber(const LevelId levelId)
	{
		return static_cast<int>(levelId) + 1;
	}

	constexpr std::optional<LevelId> TryGetLevelByNumber(const int levelNumber)
	{
		switch (levelNumber)
		{
			case 1:
				return LevelId::Level1;

			case 2:
				return LevelId::Level2;

			case 3:
				return LevelId::Level3;

			case 4:
				return LevelId::BossLevel;
		}

		return std::nullopt;
	}

	constexpr bool IsFinalLevel(const LevelId levelId)
	{
		return GetLevelNumber(levelId) >= TOTAL_LEVELS;
	}

	constexpr LevelId GetNextLevel(const LevelId levelId)
	{
		switch (levelId)
		{
			case LevelId::Level1:
				return LevelId::Level2;

			case LevelId::Level2:
				return LevelId::Level3;

			case LevelId::Level3:
				return LevelId::Level1;

			case LevelId::BossLevel:
				return LevelId::Level1;
		}

		return LevelId::Level1;
	}
}
