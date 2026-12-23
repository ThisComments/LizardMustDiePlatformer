#pragma once

#include <filesystem>

class ProjectPaths
{
private:
	std::filesystem::path m_root;

public:
	explicit ProjectPaths(std::filesystem::path root);

	static ProjectPaths FromExecutable(const char* executablePath);

	std::filesystem::path Resolve(const std::filesystem::path& relativePath) const;
	std::filesystem::path Levels() const;
	std::filesystem::path Saves() const;
	std::filesystem::path AudioSettingsFile() const;
};
