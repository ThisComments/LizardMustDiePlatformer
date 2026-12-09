#pragma once

#include <SFML/System/Vector2.hpp>

struct ActorBodyTuning
{
	sf::Vector2f collisionSize = { 0.f, 0.f };
	int maxHealth = 0;
	float invulnerabilityDuration = 0.f;
};

struct ActorMovementTuning
{
	float maxSpeed = 0.f;
	float acceleration = 0.f;
	float moveAnimationThreshold = 0.f;
};
