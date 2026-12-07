#pragma once

#include <cstdint>

enum class ScreenCommand : std::uint8_t
{
	None = 0,
	StartGame,
	HowToPlay,
	Pause,
	Resume,
	Restart,
	NextLvl,
	ReturnToMenu,
	Exit,
	Victory,
	Defeat
};
