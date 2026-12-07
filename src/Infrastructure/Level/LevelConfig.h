#pragma once

#include <array>
#include <cstddef>

#include <SFML/Graphics/Color.hpp>

#include "Domain/Level/LevelId.h"
#include "Infrastructure/ResourceManager/AssetPaths.h"

struct ParallaxLayerConfig
{
	const char* texturePath = nullptr;
	float parallaxFactor = 0.f;
	bool isHorizontalRepeat = false;
};

constexpr std::size_t MAX_PARALLAX_LAYERS = 3;
constexpr std::size_t MAX_LEVEL_PLAYLIST_TRACKS = 8;

struct LevelBackgroundConfig
{
	sf::Color skyColor = sf::Color(135, 206, 235);
	std::array<ParallaxLayerConfig, MAX_PARALLAX_LAYERS> parallaxLayers{};
	std::size_t parallaxLayerCount = 0;
};

struct LevelAudioConfig
{
	bool playMusic = true;
	std::array<const char*, MAX_LEVEL_PLAYLIST_TRACKS> playlistTracks{};
	std::size_t playlistTrackCount = 0;
	const char* loopedSfx = nullptr;
};

struct LevelSpec
{
	LevelId id = LevelId::Level_1;
	const char* mapFile = "";
	const char* title = "";
	const char* objective = "";
	float gravity = 1800.f;
	LevelAudioConfig audio;
	LevelBackgroundConfig background;
};

namespace LevelConfig
{
	constexpr LevelBackgroundConfig HYPERBOREA_BACKGROUND = {
		.skyColor = sf::Color(135, 206, 235),
		.parallaxLayers = {{
			{ AssetPaths::ParallaxLayer1, 0.8f, true },
			{ AssetPaths::ParallaxLayer2, 0.5f, true },
			{ AssetPaths::ParallaxLayer3, 0.2f, false }
		}},
		.parallaxLayerCount = 3
	};

	constexpr LevelSpec LEVEL_1_SPEC = {
		.id = LevelId::Level_1,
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
		.id = LevelId::Level_2,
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
		.background = HYPERBOREA_BACKGROUND
	};

	constexpr LevelSpec LEVEL_3_SPEC = {
		.id = LevelId::Level_3,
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
			case LevelId::Level_1:
				return LEVEL_1_SPEC;

			case LevelId::Level_2:
				return LEVEL_2_SPEC;

			case LevelId::Level_3:
				return LEVEL_3_SPEC;
		}

		return LEVEL_1_SPEC;
	}

	constexpr bool IsFinalLevel(const LevelId levelId)
	{
		return levelId == LevelId::Level_3;
	}

	constexpr LevelId GetNextLevel(const LevelId levelId)
	{
		switch (levelId)
		{
			case LevelId::Level_1:
				return LevelId::Level_2;

			case LevelId::Level_2:
				return LevelId::Level_3;

			case LevelId::Level_3:
				return LevelId::Level_1;
		}

		return LevelId::Level_1;
	}
}
