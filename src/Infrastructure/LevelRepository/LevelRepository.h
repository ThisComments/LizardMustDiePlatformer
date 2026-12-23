#pragma once

#include <filesystem>

#include "Domain/Level/LevelData.h"

namespace LevelRepository
{
	LevelData Load(const std::filesystem::path& levelFile);
}
