#include "Infrastructure/SaveSystem/SaveSystem.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <system_error>

namespace
{
	constexpr int SAVE_TIME_PRECISION = 3;
	constexpr int MIN_VALID_LEVEL = 1;
	constexpr unsigned char MIN_PRINTABLE_CHAR = 0x20;
	constexpr unsigned char DELETE_CHAR = 0x7F;

	bool IsForbiddenFilenameChar(const unsigned char ch)
	{
		if (ch < MIN_PRINTABLE_CHAR || ch == DELETE_CHAR)
		{
			return true;
		}

		switch (ch)
		{
			case '<':
			case '>':
			case ':':
			case '"':
			case '/':
			case '\\':
			case '|':
			case '?':
			case '*':
				return true;

			default:
				return false;
		}
	}

	std::string Trim(const std::string& value)
	{
		std::size_t start = 0;
		while (start < value.size() && std::isspace(static_cast<unsigned char>(value[start])) != 0)
		{
			++start;
		}

		std::size_t end = value.size();
		while (end > start && std::isspace(static_cast<unsigned char>(value[end - 1])) != 0)
		{
			--end;
		}

		return value.substr(start, end - start);
	}

	std::string TrimEdgeWhitespaceAndDots(const std::string& value)
	{
		std::size_t start = 0;
		while (start < value.size() &&
			(std::isspace(static_cast<unsigned char>(value[start])) != 0 || value[start] == '.'))
		{
			++start;
		}

		std::size_t end = value.size();
		while (end > start &&
			(std::isspace(static_cast<unsigned char>(value[end - 1])) != 0 || value[end - 1] == '.'))
		{
			--end;
		}

		return value.substr(start, end - start);
	}

	bool IsSupportedSaveExtension(const std::filesystem::path& filePath)
	{
		const std::string ext = filePath.extension().string();
		return ext == SaveSystem::SAVE_EXTENSION || ext == SaveSystem::ALT_SAVE_EXTENSION;
	}

	bool ParseIntValue(const std::string& text, int& outValue)
	{
		try
		{
			std::size_t parsedChars = 0;
			const int parsed = std::stoi(text, &parsedChars);
			if (parsedChars != text.size())
			{
				return false;
			}
			outValue = parsed;
			return true;
		}
		catch (const std::exception&)
		{
			return false;
		}
	}

	bool ParseFloatValue(const std::string& text, float& outValue)
	{
		try
		{
			std::size_t parsedChars = 0;
			const float parsed = std::stof(text, &parsedChars);
			if (parsedChars != text.size() || !std::isfinite(parsed))
			{
				return false;
			}
			outValue = parsed;
			return true;
		}
		catch (const std::exception&)
		{
			return false;
		}
	}
}

namespace SaveSystem
{
	std::string SanitizeSaveName(const std::string& rawName)
	{
		std::string cleaned;
		cleaned.reserve(rawName.size());

		for (const char rawChar : rawName)
		{
			const unsigned char ch = static_cast<unsigned char>(rawChar);
			if (IsForbiddenFilenameChar(ch))
			{
				continue;
			}
			cleaned.push_back(rawChar);
			if (cleaned.size() >= MAX_SAVE_NAME_LENGTH)
			{
				break;
			}
		}

		return TrimEdgeWhitespaceAndDots(cleaned);
	}

	std::filesystem::path BuildSavePath(
		const ProjectPaths& paths,
		const std::string& sanitizedName
	)
	{
		return paths.Saves() / (sanitizedName + SAVE_EXTENSION);
	}

	bool SaveExists(const ProjectPaths& paths, const std::string& rawName)
	{
		const std::string sanitized = SanitizeSaveName(rawName);
		if (sanitized.empty())
		{
			return false;
		}

		std::error_code ec;
		return std::filesystem::exists(BuildSavePath(paths, sanitized), ec) && !ec;
	}

	SaveResult WriteSave(
		const ProjectPaths& paths,
		const std::string& rawName,
		const SaveData& data
	)
	{
		const std::string sanitized = SanitizeSaveName(rawName);
		if (sanitized.empty())
		{
			return SaveResult::InvalidName;
		}

		std::error_code ec;
		const std::filesystem::path saveDir = paths.Saves();
		std::filesystem::create_directories(saveDir, ec);
		if (ec)
		{
			return SaveResult::IoError;
		}

		const std::filesystem::path filePath = BuildSavePath(paths, sanitized);
		std::ofstream output(filePath, std::ios::out | std::ios::trunc);
		if (!output.is_open())
		{
			return SaveResult::IoError;
		}

		output << "level = " << data.nextLevel << '\n';
		output << "score = " << std::max(0, data.score) << '\n';
		output << std::fixed << std::setprecision(SAVE_TIME_PRECISION);
		output << "time = " << std::max(0.f, data.elapsedTime) << '\n';
		output.flush();

		if (!output.good())
		{
			return SaveResult::IoError;
		}

		return SaveResult::Saved;
	}

	bool ReadSave(const std::filesystem::path& filePath, SaveData& outData)
	{
		std::ifstream input(filePath);
		if (!input.is_open())
		{
			return false;
		}

		SaveData parsedData;
		bool hasLevel = false;
		std::string line;

		while (std::getline(input, line))
		{
			const std::string trimmed = Trim(line);
			if (trimmed.empty() || trimmed[0] == '#')
			{
				continue;
			}

			const std::size_t eqPos = trimmed.find('=');
			if (eqPos == std::string::npos)
			{
				continue;
			}

			const std::string key = Trim(trimmed.substr(0, eqPos));
			const std::string value = Trim(trimmed.substr(eqPos + 1));

			if (key == "level")
			{
				int level = 0;
				if (!ParseIntValue(value, level) || level < MIN_VALID_LEVEL)
				{
					return false;
				}
				parsedData.nextLevel = level;
				hasLevel = true;
			}
			else if (key == "score")
			{
				int score = 0;
				if (!ParseIntValue(value, score))
				{
					return false;
				}
				parsedData.score = std::max(0, score);
			}
			else if (key == "time")
			{
				float elapsedTime = 0.f;
				if (!ParseFloatValue(value, elapsedTime))
				{
					return false;
				}
				parsedData.elapsedTime = std::max(0.f, elapsedTime);
			}
		}

		if (!hasLevel)
		{
			return false;
		}

		outData = parsedData;
		return true;
	}

	std::vector<SaveEntry> ListSaves(const ProjectPaths& paths)
	{
		std::vector<SaveEntry> entries;
		const std::filesystem::path saveDir = paths.Saves();

		std::error_code ec;
		if (!std::filesystem::exists(saveDir, ec) || ec || !std::filesystem::is_directory(saveDir, ec) || ec)
		{
			return entries;
		}

		for (const auto& dirEntry : std::filesystem::directory_iterator(saveDir, ec))
		{
			if (ec)
			{
				break;
			}

			if (!dirEntry.is_regular_file(ec) || ec)
			{
				continue;
			}

			const std::filesystem::path& filePath = dirEntry.path();
			if (!IsSupportedSaveExtension(filePath))
			{
				continue;
			}

			SaveData data;
			if (!ReadSave(filePath, data))
			{
				continue;
			}

			entries.push_back({
				filePath.stem().string(),
				filePath,
				data
			});
		}

		std::sort(
			entries.begin(),
			entries.end(),
			[](const SaveEntry& left, const SaveEntry& right)
			{
				return left.name < right.name;
			}
		);

		return entries;
	}
}
