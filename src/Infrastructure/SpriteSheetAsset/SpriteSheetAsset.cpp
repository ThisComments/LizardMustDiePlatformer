#include "Infrastructure/SpriteSheetAsset/SpriteSheetAsset.h"

#include <stdexcept>
#include <utility>

SpriteSheetAsset::SpriteSheetAsset(
	sf::Texture texture,
	const sf::Vector2i& frameSize,
	const int columns,
	const sf::Vector2f& origin,
	const float drawScale,
	std::map<std::string, Clip, std::less<>> clips,
	std::filesystem::path source
)
	:	m_texture(std::move(texture)),
		m_frameSize(frameSize),
		m_columns(columns),
		m_origin(origin),
		m_drawScale(drawScale),
		m_clips(std::move(clips)),
		m_source(std::move(source))
{
}

const sf::Texture& SpriteSheetAsset::GetTexture() const
{
	return m_texture;
}

sf::Vector2i SpriteSheetAsset::GetFrameSize() const
{
	return m_frameSize;
}


sf::Vector2f SpriteSheetAsset::GetOrigin() const
{
	return m_origin;
}

float SpriteSheetAsset::GetDrawScale() const
{
	return m_drawScale;
}

sf::IntRect SpriteSheetAsset::GetFrameRect(const int frameIndex) const
{
	const int column = frameIndex % m_columns;
	const int row = frameIndex / m_columns;
	return sf::IntRect(
		{ column * m_frameSize.x, row * m_frameSize.y },
		{ m_frameSize.x, m_frameSize.y }
	);
}

const SpriteSheetAsset::Clip& SpriteSheetAsset::RequireClip(const std::string_view name) const
{
	const Clip* clip = FindClip(name);
	if (clip == nullptr)
	{
		throw std::runtime_error(
			"Sprite sheet " + m_source.string() +
			" has no animation '" + std::string(name) + "'"
		);
	}
	return *clip;
}

sf::IntRect SpriteSheetAsset::GetClipFrameRect(
	const std::string_view clipName,
	const int frameOffset
) const
{
	return GetFrameRect(RequireClip(clipName).firstFrame + frameOffset);
}

const SpriteSheetAsset::Clip* SpriteSheetAsset::FindClip(const std::string_view name) const
{
	const auto it = m_clips.find(name);
	return it == m_clips.end() ? nullptr : &it->second;
}

const std::filesystem::path& SpriteSheetAsset::GetSource() const
{
	return m_source;
}
