#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

#include <SFML/System/Vector2.hpp>

#include "Domain/Common/PhysicsTypes.h"
#include "Domain/Model/Map/TileType.h"

enum class TileCollisionType : std::uint8_t
{
	Background = 0,
	Solid,
	OneWay,
	Liquid,
};

struct TileCollisionProperties
{
	TileCollisionType type = TileCollisionType::Background;
	float friction = 0.f;
	float accelerationScale = 1.f;
};

struct TileLiquidProperties
{
	MovementModifiers movementModifiers = PhysicsConfig::DEFAULT_MOVEMENT_MODIFIERS;
	int overlapPriority = 0;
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
	TileContactEffect contactEffect;
	std::optional<TileFragileProperties> fragile;
};

namespace TileConfig
{
	inline constexpr float DEFAULT_SOLID_FRICTION = 1800.f;
	inline constexpr float SOFT_SOLID_FRICTION = 1200.f;
	inline constexpr float ICE_FRICTION = 110.f;

	inline constexpr float DEFAULT_ACCELERATION_SCALE = 1.f;
	inline constexpr float SNOW_ACCELERATION_SCALE = 0.75f;
	inline constexpr float ICE_ACCELERATION_SCALE = 0.18f;

	inline constexpr float FRAGILE_BREAK_DELAY = 0.6f;
	inline constexpr int HAZARD_CONTACT_DAMAGE = 25;

	inline constexpr MovementModifiers WATER_MOVEMENT_MODIFIERS = { 0.3f, 0.6f, true, false };
	inline constexpr MovementModifiers LAVA_MOVEMENT_MODIFIERS = { 2.f, 0.4f, true, false };
	inline constexpr sf::Vector2f ICE_SPIKE_KNOCKBACK = { 320.f, 450.f };

	constexpr std::size_t ToIndex(const TileType type)
	{
		return static_cast<std::size_t>(type);
	}

	constexpr std::array<TileProperties, MapConfig::TILE_TYPE_COUNT> BuildProperties()
	{
		std::array<TileProperties, MapConfig::TILE_TYPE_COUNT> props{};
		const TileProperties defaultSolid{ { TileCollisionType::Solid, DEFAULT_SOLID_FRICTION, DEFAULT_ACCELERATION_SCALE }, std::nullopt, {}, std::nullopt };

		props[ToIndex(TileType::Empty)] = { { TileCollisionType::Background, 0.f, DEFAULT_ACCELERATION_SCALE }, std::nullopt, {}, std::nullopt };
		props[ToIndex(TileType::Ground)] = defaultSolid;
		props[ToIndex(TileType::Stone)] = defaultSolid;
		props[ToIndex(TileType::WoodPlanks)] = defaultSolid;
		props[ToIndex(TileType::SnowBrick)] = defaultSolid;
		props[ToIndex(TileType::LizardTech)] = defaultSolid;
		props[ToIndex(TileType::AtlantisBrick)] = defaultSolid;
		props[ToIndex(TileType::AtlantisPlatform)] = { { TileCollisionType::OneWay, DEFAULT_SOLID_FRICTION, DEFAULT_ACCELERATION_SCALE }, std::nullopt, {}, std::nullopt };
		props[ToIndex(TileType::Water)] = { { TileCollisionType::Liquid, 0.f, DEFAULT_ACCELERATION_SCALE }, TileLiquidProperties{ WATER_MOVEMENT_MODIFIERS, 0 }, {}, std::nullopt };
		props[ToIndex(TileType::Ice)] = { { TileCollisionType::Solid, ICE_FRICTION, ICE_ACCELERATION_SCALE }, std::nullopt, {}, std::nullopt };
		props[ToIndex(TileType::Lava)] = { { TileCollisionType::Liquid, 0.f, DEFAULT_ACCELERATION_SCALE }, TileLiquidProperties{ LAVA_MOVEMENT_MODIFIERS, 1 }, { HAZARD_CONTACT_DAMAGE, {} }, std::nullopt };
		props[ToIndex(TileType::Snow)] = { { TileCollisionType::Solid, SOFT_SOLID_FRICTION, SNOW_ACCELERATION_SCALE }, std::nullopt, {}, std::nullopt };
		props[ToIndex(TileType::Barrier)] = { { TileCollisionType::Solid, 0.f, DEFAULT_ACCELERATION_SCALE }, std::nullopt, {}, std::nullopt };
		props[ToIndex(TileType::FloatingIceSpike)] = { { TileCollisionType::Solid, 0.f, DEFAULT_ACCELERATION_SCALE }, std::nullopt, { HAZARD_CONTACT_DAMAGE, ICE_SPIKE_KNOCKBACK }, std::nullopt };
		props[ToIndex(TileType::FragileTile)] = { { TileCollisionType::Solid, SOFT_SOLID_FRICTION, DEFAULT_ACCELERATION_SCALE }, std::nullopt, {}, TileFragileProperties{ FRAGILE_BREAK_DELAY } };
		return props;
	}

	inline constexpr auto PROPERTIES = BuildProperties();
}

inline const TileProperties& GetTileProperties(const TileType tileType)
{
	const std::size_t index = TileConfig::ToIndex(tileType);
	return index < TileConfig::PROPERTIES.size() ? TileConfig::PROPERTIES[index] : TileConfig::PROPERTIES[0];
}
