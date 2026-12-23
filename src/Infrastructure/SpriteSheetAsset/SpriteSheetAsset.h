#pragma once

#include <filesystem>
#include <functional>
#include <initializer_list>
#include <map>
#include <string>
#include <string_view>

#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/System/Vector2.hpp>

struct SpriteSheetClip
{
	int firstFrame = 0;
	int frameCount = 1;
	float fps = 1.f;
	bool loop = true;
};

class SpriteSheetAsset
{
private:
	sf::Texture m_texture;
	sf::Vector2i m_frameSize;
	int m_columns;
	sf::Vector2f m_origin;
	float m_drawScale;
	std::map<std::string, SpriteSheetClip, std::less<>> m_clips;
	std::filesystem::path m_source;

public:
	using Clip = SpriteSheetClip;

	SpriteSheetAsset(
		sf::Texture texture,
		const sf::Vector2i& frameSize,
		int columns,
		const sf::Vector2f& origin,
		float drawScale,
		std::map<std::string, Clip, std::less<>> clips,
		std::filesystem::path source
	);

	SpriteSheetAsset(const SpriteSheetAsset&) = delete;
	SpriteSheetAsset& operator=(const SpriteSheetAsset&) = delete;

	const sf::Texture& GetTexture() const;
	sf::Vector2i GetFrameSize() const;
	sf::Vector2f GetOrigin() const;
	float GetDrawScale() const;

	sf::IntRect GetFrameRect(int frameIndex) const;
	sf::IntRect GetClipFrameRect(std::string_view clipName, int frameOffset = 0) const;
	const Clip* FindClip(std::string_view name) const;
	void RequireClips(std::initializer_list<std::string_view> names) const;
	const std::filesystem::path& GetSource() const;
};
