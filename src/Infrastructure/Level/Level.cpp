#include "Infrastructure/Level/Level.h"

#include <stdexcept>
#include <utility>

#include "Infrastructure/LevelRepository/LevelRepository.h"

Level::Level(const LevelId levelId, const ProjectPaths& paths)
	: 	m_spec(LevelConfig::GetSpec(levelId)),
		m_data(LevelRepository().Load(paths.Levels() / m_spec.mapFile))
{
}

const LevelSpec& Level::GetSpec() const
{
	return m_spec;
}

const LevelBackgroundConfig& Level::GetBackground() const
{
	return m_spec.background;
}

const LevelAudioConfig& Level::GetAudio() const
{
	return m_spec.audio;
}

std::string Level::GetTitle() const
{
	return m_spec.title != nullptr ? m_spec.title : "";
}

std::string Level::GetObjective() const
{
	return m_spec.objective != nullptr ? m_spec.objective : "";
}

float Level::GetGravity() const
{
	return m_spec.gravity;
}

LevelData Level::TakeData()
{
	if (!m_data)
	{
		throw std::logic_error("Level data has already been moved");
	}

	LevelData result = std::move(*m_data);
	m_data.reset();
	return result;
}
