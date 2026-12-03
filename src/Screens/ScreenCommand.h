#pragma once

#include <cstdint>

enum class ScreenCommand : std::uint8_t
{
	None,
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
