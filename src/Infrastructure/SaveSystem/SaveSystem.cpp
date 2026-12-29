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
	constexpr char32_t MIN_PRINTABLE_CHAR = 0x20;
	constexpr char32_t DELETE_CHAR = 0x7F;
	constexpr unsigned char UTF8_ASCII_MAX = 0x80;
	constexpr unsigned char UTF8_CONT_MASK = 0xC0;
	constexpr unsigned char UTF8_CONT_VALUE = 0x80;
	constexpr unsigned char UTF8_TWO_BYTE_MASK = 0xE0;
	constexpr unsigned char UTF8_TWO_BYTE_VALUE = 0xC0;
	constexpr unsigned char UTF8_THREE_BYTE_MASK = 0xF0;
	constexpr unsigned char UTF8_THREE_BYTE_VALUE = 0xE0;
	constexpr unsigned char UTF8_FOUR_BYTE_MASK = 0xF8;
	constexpr unsigned char UTF8_FOUR_BYTE_VALUE = 0xF0;

	std::string Trim(const std::string& value, const bool trimDots = false)
	{
		const auto shouldTrim = [trimDots](const char ch)
		{
			return std::isspace(static_cast<unsigned char>(ch)) != 0 || (trimDots && ch == '.');
		};

		std::size_t start = 0;
		while (start < value.size() && shouldTrim(value[start]))
		{
			++start;
		}

		std::size_t end = value.size();
		while (end > start && shouldTrim(value[end - 1]))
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
	bool IsForbiddenFilenameChar(const char32_t ch)
	{
		if (ch < MIN_PRINTABLE_CHAR || ch == DELETE_CHAR)
		{
			return true;
		}

		switch (ch)
		{
			case U'<':
			case U'>':
			case U':':
			case U'"':
			case U'/':
			case U'\\':
			case U'|':
			case U'?':
			case U'*':
				return true;

			default:
				return false;
		}
	}

	std::string SanitizeSaveName(const std::string& rawName)
	{
		std::string cleaned;
		cleaned.reserve(rawName.size());
		std::size_t codePointCount = 0;

		std::size_t i = 0;
		while (i < rawName.size() && codePointCount < MAX_SAVE_NAME_LENGTH)
		{
			const unsigned char lead = static_cast<unsigned char>(rawName[i]);
			if (lead < UTF8_ASCII_MAX)
			{
				++i;
				if (IsForbiddenFilenameChar(static_cast<char32_t>(lead)))
				{
					continue;
				}
				cleaned.push_back(static_cast<char>(lead));
				++codePointCount;
				continue;
			}

			if ((lead & UTF8_CONT_MASK) == UTF8_CONT_VALUE)
			{
				++i;
				continue;
			}

			std::size_t seqLength = 1;
			if ((lead & UTF8_TWO_BYTE_MASK) == UTF8_TWO_BYTE_VALUE)
			{
				seqLength = 2;
			}
			else if ((lead & UTF8_THREE_BYTE_MASK) == UTF8_THREE_BYTE_VALUE)
			{
				seqLength = 3;
			}
			else if ((lead & UTF8_FOUR_BYTE_MASK) == UTF8_FOUR_BYTE_VALUE)
			{
				seqLength = 4;
			}

			if (i + seqLength > rawName.size())
			{
				break;
			}

			cleaned.append(rawName, i, seqLength);
			i += seqLength;
			++codePointCount;
		}

		return Trim(cleaned, true);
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
