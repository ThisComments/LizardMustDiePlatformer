#pragma once

struct WorldStats
{
	int score = 0;
	int playerHealth = 100;
	int playerMaxHealth = 100;
	float healCooldown = 0.f;
	float dashCooldown = 0.f;
	int enemiesRemaining = 0;
	int enemiesTotal = 0;
	float elapsedTime = 0.f;
};
