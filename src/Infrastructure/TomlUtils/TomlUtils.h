#pragma once

#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <string>

#include <toml++/toml.hpp>

namespace TomlUtils
{
	inline const toml::node& RequireNode(
		const toml::table& table,
		const std::string& key,
		const std::string& where
	)
	{
		const toml::node* node = table.get(key);
		if (node == nullptr)
		{
			throw std::runtime_error(where + ": missing '" + key + "'");
		}
		return *node;
	}

	inline bool RequireBool(
		const toml::table& table,
		const std::string& key,
		const std::string& where
	)
	{
		const auto value = RequireNode(table, key, where).value<bool>();
		if (!value)
		{
			throw std::runtime_error(where + "." + key + " must be true or false");
		}
		return *value;
	}

	inline bool ReadBool(
		const toml::table& table,
		const std::string& key,
		const bool fallback,
		const std::string& where
	)
	{
		if (!table.contains(key))
		{
			return fallback;
		}
		return RequireBool(table, key, where);
	}

	inline const toml::table& RequireTable(
		const toml::table& parent,
		const std::string& key,
		const std::string& where
	)
	{
		const toml::table* table = RequireNode(parent, key, where).as_table();
		if (table == nullptr)
		{
			throw std::runtime_error(where + "." + key + " must be a table");
		}
		return *table;
	}

	inline std::string RequireString(
		const toml::table& table,
		const std::string& key,
		const std::string& where
	)
	{
		const auto value = RequireNode(table, key, where).value<std::string>();
		if (!value || value->empty())
		{
			throw std::runtime_error(where + "." + key + " must be a non-empty string");
		}
		return *value;
	}

	inline float ReadNumber(const toml::node& node, const std::string& where)
	{
		double value = 0.0;
		if (const auto floating = node.value<double>())
		{
			value = *floating;
		}
		else if (const auto integer = node.value<std::int64_t>())
		{
			value = static_cast<double>(*integer);
		}
		else
		{
			throw std::runtime_error(where + " must be a number");
		}

		if (!std::isfinite(value))
		{
			throw std::runtime_error(where + " must be finite");
		}

		const float result = static_cast<float>(value);
		if (!std::isfinite(result))
		{
			throw std::runtime_error(where + " is outside the supported float range");
		}
		return result;
	}
}
