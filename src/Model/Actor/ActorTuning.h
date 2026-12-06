#pragma once

#include <SFML/System/Vector2.hpp>

struct ActorBodyTuning
{
	sf::Vector2f collisionSize = { 40.f, 80.f };
	int maxHealth = 100;
	float invulnerabilityDuration = 1.f;
};

struct ActorMovementTuning
{
	float maxSpeed = 300.f;
	float acceleration = 1800.f;
	float moveAnimationThreshold = 10.f;
};
