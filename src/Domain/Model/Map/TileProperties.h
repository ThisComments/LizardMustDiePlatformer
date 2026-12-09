#pragma once

#include <array>
#include <cstddef>
#include <optional>

#include <SFML/System/Vector2.hpp>

#include "Domain/Common/PhysicsTypes.h"
#include "Domain/Model/Map/TileType.h"

struct TileCollisionProperties
{
	bool isSolid = false;
	float friction = 0.f;
	float accelerationScale = 1.f;
};

struct TileLiquidProperties
{
	MovementModifiers movementModifiers = DEFAULT_MOVEMENT_MODIFIERS;
	int overlapPriority = 0;
};

struct TileVisualProperties
{
	bool isBackground = false;
};

struct TileContactEffect
{
	int damage = 0;
	sf::Vector2f knockback = { 0.f, 0.f };
};

struct TileFragileProperties
{
	float breakDelay = 0.f;
};

struct TileProperties
{
	TileCollisionProperties collision;
	std::optional<TileLiquidProperties> liquid;
	TileVisualProperties visual;
	TileContactEffect contactEffect;
	std::optional<TileFragileProperties> fragile;
};

constexpr float GROUND_FRICTION = 1800.f;
constexpr float STONE_FRICTION = 1800.f;
constexpr float SNOW_FRICTION = 1200.f;
constexpr float ICE_FRICTION = 110.f;
constexpr float WOOD_PLANKS_FRICTION = 1800.f;
constexpr float FRAGILE_TILE_FRICTION = 1200.f;

constexpr float DEFAULT_SURFACE_ACCELERATION_SCALE = 1.f;
constexpr float SNOW_ACCELERATION_SCALE = 0.75f;
constexpr float ICE_ACCELERATION_SCALE = 0.18f;

constexpr float FRAGILE_TILE_BREAK_DELAY = 0.6f;

constexpr int LAVA_CONTACT_DAMAGE = 25;
constexpr int ICE_SPIKE_CONTACT_DAMAGE = 25;

constexpr MovementModifiers WATER_MOVEMENT_MODIFIERS = { 0.3f, 0.6f, true, false };
constexpr MovementModifiers LAVA_MOVEMENT_MODIFIERS = { 1.f, 0.4f, false, false };
constexpr sf::Vector2f ICE_SPIKE_KNOCKBACK = { 0.f, -450.f };

const std::array<TileProperties, TILE_TYPE_COUNT> TILE_PROPERTIES = { {
	{ {}, std::nullopt, {}, {}, std::nullopt },
	{ { true, GROUND_FRICTION, DEFAULT_SURFACE_ACCELERATION_SCALE }, std::nullopt, { false }, {}, std::nullopt },
	{ { true, STONE_FRICTION, DEFAULT_SURFACE_ACCELERATION_SCALE }, std::nullopt, { false }, {}, std::nullopt },
	{ { true, WOOD_PLANKS_FRICTION, DEFAULT_SURFACE_ACCELERATION_SCALE }, std::nullopt, { false }, {}, std::nullopt },
	{ {}, TileLiquidProperties{ WATER_MOVEMENT_MODIFIERS, 0 }, { false }, {}, std::nullopt },
	{ { true, ICE_FRICTION, ICE_ACCELERATION_SCALE }, std::nullopt, { false }, {}, std::nullopt },
	{
		{},
		TileLiquidProperties{ LAVA_MOVEMENT_MODIFIERS, 1 },
		{ false },
		{ LAVA_CONTACT_DAMAGE, {} },
		std::nullopt
	},
	{ { true, SNOW_FRICTION, SNOW_ACCELERATION_SCALE }, std::nullopt, { false }, {}, std::nullopt },
	{ { true, STONE_FRICTION, DEFAULT_SURFACE_ACCELERATION_SCALE }, std::nullopt, { false }, {}, std::nullopt },
	{ { true, STONE_FRICTION, DEFAULT_SURFACE_ACCELERATION_SCALE }, std::nullopt, { false }, {}, std::nullopt },
	{ {}, std::nullopt, { true }, {}, std::nullopt },
	{ {}, std::nullopt, { true }, {}, std::nullopt },
	{ { true, 0.f, DEFAULT_SURFACE_ACCELERATION_SCALE }, std::nullopt, {}, {}, std::nullopt },
	{ {}, std::nullopt, { true }, {}, std::nullopt },
	{ {}, std::nullopt, { true }, {}, std::nullopt },
	{
		{ true, 0.f, DEFAULT_SURFACE_ACCELERATION_SCALE },
		std::nullopt,
		{ false },
		{ ICE_SPIKE_CONTACT_DAMAGE, ICE_SPIKE_KNOCKBACK },
		std::nullopt
	},
	{
		{ true, FRAGILE_TILE_FRICTION, DEFAULT_SURFACE_ACCELERATION_SCALE },
		std::nullopt,
		{ false },
		{},
		TileFragileProperties{ FRAGILE_TILE_BREAK_DELAY }
	},
} };

inline const TileProperties& GetTileProperties(const TileType tileType)
{
	const auto index = static_cast<std::size_t>(tileType);
	return index < TILE_PROPERTIES.size() ? TILE_PROPERTIES[index] : TILE_PROPERTIES[0];
}
