#pragma once

#include <optional>
#include <string>

#include "Domain/Level/LevelData.h"
#include "Infrastructure/Level/LevelConfig.h"
#include "Infrastructure/ResourceManager/ProjectPaths.h"

class Level
{
private:
	LevelSpec m_spec;
	std::optional<LevelData> m_data;

public:
	Level(LevelId levelId, const ProjectPaths& paths);

	const LevelSpec& GetSpec() const;
	const LevelBackgroundConfig& GetBackground() const;
	const LevelAudioConfig& GetAudio() const;
	std::string GetTitle() const;
	std::string GetObjective() const;
	float GetGravity() const;

	LevelData TakeData();
};
