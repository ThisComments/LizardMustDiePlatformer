#pragma once

#include <cstdint>

enum class ScreenCommand : std::uint8_t
{
	None = 0,
	StartGame,
	LoadSave,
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
