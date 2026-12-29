#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include "Infrastructure/ProjectPaths/ProjectPaths.h"

struct SaveData
{
	int nextLevel = 1;
	int score = 0;
	float elapsedTime = 0.f;
};

struct SaveEntry
{
	std::string name;
	std::filesystem::path path;
	SaveData data;
};

enum class SaveResult : std::uint8_t
{
	Saved = 0,
	InvalidName,
	IoError
};

namespace SaveSystem
{
	constexpr std::size_t MAX_SAVE_NAME_LENGTH = 32;
	constexpr const char* SAVE_EXTENSION = ".toml";
	constexpr const char* ALT_SAVE_EXTENSION = ".save";

	std::string SanitizeSaveName(const std::string& rawName);
	std::filesystem::path BuildSavePath(
		const ProjectPaths& paths,
		const std::string& sanitizedName
	);
	bool SaveExists(const ProjectPaths& paths, const std::string& rawName);
	SaveResult WriteSave(
		const ProjectPaths& paths,
		const std::string& rawName,
		const SaveData& data
	);
	bool ReadSave(const std::filesystem::path& filePath, SaveData& outData);
	std::vector<SaveEntry> ListSaves(const ProjectPaths& paths);
	bool IsForbiddenFilenameChar(char32_t ch);
}
