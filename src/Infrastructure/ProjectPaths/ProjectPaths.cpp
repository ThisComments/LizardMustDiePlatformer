#include "Infrastructure/ProjectPaths/ProjectPaths.h"

#include <utility>

ProjectPaths::ProjectPaths(std::filesystem::path root)
	:	m_root(std::move(root))
{
}

ProjectPaths ProjectPaths::FromExecutable(const char* executablePath)
{
	if (executablePath == nullptr || *executablePath == '\0')
	{
		return ProjectPaths(std::filesystem::current_path());
	}

	return ProjectPaths(std::filesystem::absolute(executablePath).parent_path());
}

std::filesystem::path ProjectPaths::Resolve(const std::filesystem::path& relativePath) const
{
	return m_root / relativePath;
}

std::filesystem::path ProjectPaths::Levels() const
{
	return m_root / "levels";
}

std::filesystem::path ProjectPaths::Saves() const
{
	return m_root / "save";
}

std::filesystem::path ProjectPaths::AudioSettingsFile() const
{
	return m_root / "settings" / "audio.toml";
}
