#include "View/UI/LevelIntroBanner/LevelIntroBanner.h"

#include <algorithm>
#include <cstdint>

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/RectangleShape.hpp>

#include "View/UI/TextUtils/TextUtils.h"
#include "View/UI/UiStyle.h"

namespace
{
	constexpr unsigned TITLE_FONT_SIZE = 46;
	constexpr unsigned OBJECTIVE_BANNER_FONT_SIZE = 30;

	constexpr float TITLE_FADE_IN = 0.35f;
	constexpr float TITLE_HOLD = 1.40f;
	constexpr float TITLE_FADE_OUT = 0.45f;
	constexpr float TITLE_TOTAL = TITLE_FADE_IN + TITLE_HOLD + TITLE_FADE_OUT;

	constexpr float OBJECTIVE_FADE_IN = 0.35f;
	constexpr float OBJECTIVE_HOLD = 1.35f;
	constexpr float OBJECTIVE_FLY_DURATION = 0.90f;
	constexpr float OBJECTIVE_TOTAL = OBJECTIVE_FADE_IN + OBJECTIVE_HOLD + OBJECTIVE_FLY_DURATION;

	constexpr float BACKDROP_HEIGHT = 112.f;
	constexpr float BACKDROP_LINE_THICKNESS = 3.f;
	constexpr std::uint8_t BACKDROP_MAX_ALPHA = 175;
	constexpr float BACKDROP_FLY_FADE_RATIO = 0.35f;
	constexpr float TEXT_LANDING_FADE_START = 0.75f;

	constexpr float TITLE_POP_START_SCALE = 0.88f;
	constexpr float OBJECTIVE_POP_START_SCALE = 0.90f;
	constexpr float BANNER_CENTER_Y_RATIO = 0.43f;
	constexpr float CENTER_DIVISOR = 2.f;
	constexpr float SMOOTH_STEP_BASE = 3.f;
	constexpr float SMOOTH_STEP_FACTOR = 2.f;
	constexpr sf::Vector2f BANNER_SHADOW_OFFSET = { 3.f, 3.f };

	float SmoothStep(const float value)
	{
		const float t = std::clamp(value, 0.f, 1.f);
		return t * t * (SMOOTH_STEP_BASE - SMOOTH_STEP_FACTOR * t);
	}

	float Lerp(const float from, const float to, const float t)
	{
		return from + (to - from) * t;
	}

	sf::Vector2f Lerp(const sf::Vector2f& from, const sf::Vector2f& to, const float t)
	{
		return { Lerp(from.x, to.x, t), Lerp(from.y, to.y, t) };
	}

	sf::Color WithAlpha(const sf::Color color, const float factor)
	{
		const float clamped = std::clamp(factor, 0.f, 1.f);
		const auto alpha = static_cast<std::uint8_t>(static_cast<float>(color.a) * clamped);
		return sf::Color(color.r, color.g, color.b, alpha);
	}
}

LevelIntroBanner::LevelIntroBanner(
	const sf::Font& font,
	const sf::Vector2f& viewSize,
	const std::string& levelTitle,
	const std::string& levelObjective,
	const sf::Vector2f& hudObjectiveCenter
)
	:	m_viewSize(viewSize),
		m_hudTargetCenter(hudObjectiveCenter),
		m_titleText(font, ToSfString(levelTitle), TITLE_FONT_SIZE),
		m_objectiveText(font, ToSfString(levelObjective), OBJECTIVE_BANNER_FONT_SIZE),
		m_hasTitle(!levelTitle.empty()),
		m_hasObjective(!levelObjective.empty()),
		m_elapsed(m_hasTitle ? 0.f : TITLE_TOTAL),
		m_finished(!m_hasTitle && !m_hasObjective)
{
	CenterTextAt(m_titleText, { 0.f, 0.f });
	CenterTextAt(m_objectiveText, { 0.f, 0.f });
}

void LevelIntroBanner::SetViewSize(const sf::Vector2f& viewSize)
{
	m_viewSize = viewSize;
}

void LevelIntroBanner::Update(const float dt)
{
	if (m_finished || dt <= 0.f)
	{
		return;
	}

	m_elapsed += dt;

	const float endTime = m_hasObjective ? (TITLE_TOTAL + OBJECTIVE_TOTAL) : TITLE_TOTAL;
	if (m_elapsed >= endTime)
	{
		m_finished = true;
	}
}

void LevelIntroBanner::Render(sf::RenderTarget& target) const
{
	if (m_finished)
	{
		return;
	}

	const sf::Vector2f centerPos = {
		m_viewSize.x / CENTER_DIVISOR,
		m_viewSize.y * BANNER_CENTER_Y_RATIO
	};

	if (m_hasTitle && m_elapsed < TITLE_TOTAL)
	{
		RenderTitlePhase(target, centerPos);
		return;
	}

	if (m_hasObjective)
	{
		RenderObjectivePhase(target, centerPos);
	}
}

bool LevelIntroBanner::IsFinished() const
{
	return m_finished;
}

void LevelIntroBanner::RenderTitlePhase(
	sf::RenderTarget& target,
	const sf::Vector2f& centerPos
) const
{
	float alpha = 1.f;
	float scale = 1.f;

	if (m_elapsed < TITLE_FADE_IN)
	{
		alpha = SmoothStep(m_elapsed / TITLE_FADE_IN);
		scale = Lerp(TITLE_POP_START_SCALE, 1.f, alpha);
	}
	else if (m_elapsed > TITLE_FADE_IN + TITLE_HOLD)
	{
		const float fadeTime = m_elapsed - (TITLE_FADE_IN + TITLE_HOLD);
		alpha = SmoothStep(1.f - fadeTime / TITLE_FADE_OUT);
	}

	DrawBackdrop(target, centerPos.y, alpha);
	DrawAnimatedText(target, m_titleText, centerPos, scale, UiStyle::GOLD_TEXT_COLOR, alpha);
}

void LevelIntroBanner::RenderObjectivePhase(
	sf::RenderTarget& target,
	const sf::Vector2f& centerPos
) const
{
	const float objectiveTime = m_elapsed - TITLE_TOTAL;
	const float flyStart = OBJECTIVE_FADE_IN + OBJECTIVE_HOLD;
	const float targetScale =
		static_cast<float>(UiStyle::SLOT_KEY_FONT_SIZE) /
		static_cast<float>(OBJECTIVE_BANNER_FONT_SIZE);

	if (objectiveTime < OBJECTIVE_FADE_IN)
	{
		const float alpha = SmoothStep(objectiveTime / OBJECTIVE_FADE_IN);
		const float scale = Lerp(OBJECTIVE_POP_START_SCALE, 1.f, alpha);
		DrawBackdrop(target, centerPos.y, alpha);
		DrawAnimatedText(target, m_objectiveText, centerPos, scale, UiStyle::TEXT_COLOR, alpha);
		return;
	}

	if (objectiveTime < flyStart)
	{
		DrawBackdrop(target, centerPos.y, 1.f);
		DrawAnimatedText(target, m_objectiveText, centerPos, 1.f, UiStyle::TEXT_COLOR, 1.f);
		return;
	}

	const float flyProgress = std::clamp((objectiveTime - flyStart) / OBJECTIVE_FLY_DURATION, 0.f, 1.f);
	const float eased = SmoothStep(flyProgress);
	const sf::Vector2f position = Lerp(centerPos, m_hudTargetCenter, eased);
	const float scale = Lerp(1.f, targetScale, eased);

	const float backdropAlpha = SmoothStep(1.f - flyProgress / BACKDROP_FLY_FADE_RATIO);
	if (backdropAlpha > 0.f)
	{
		DrawBackdrop(target, centerPos.y, backdropAlpha);
	}

	float textAlpha = 1.f;
	if (flyProgress > TEXT_LANDING_FADE_START)
	{
		const float fadeT = (flyProgress - TEXT_LANDING_FADE_START) / (1.f - TEXT_LANDING_FADE_START);
		textAlpha = SmoothStep(1.f - fadeT);
	}

	DrawAnimatedText(target, m_objectiveText, position, scale, UiStyle::TEXT_COLOR, textAlpha);
}

void LevelIntroBanner::DrawBackdrop(
	sf::RenderTarget& target,
	const float centerY,
	const float alphaFactor
) const
{
	const float clamped = std::clamp(alphaFactor, 0.f, 1.f);
	const float top = centerY - BACKDROP_HEIGHT / CENTER_DIVISOR;

	sf::RectangleShape strip({ m_viewSize.x, BACKDROP_HEIGHT });
	strip.setPosition({ 0.f, top });
	sf::Color fill = UiStyle::PANEL_FILL_COLOR;
	fill.a = BACKDROP_MAX_ALPHA;
	strip.setFillColor(WithAlpha(fill, clamped));
	target.draw(strip);

	const sf::Color borderColor = WithAlpha(UiStyle::CARD_OUTLINE_COLOR, clamped);

	sf::RectangleShape topLine({ m_viewSize.x, BACKDROP_LINE_THICKNESS });
	topLine.setPosition({ 0.f, top });
	topLine.setFillColor(borderColor);
	target.draw(topLine);

	sf::RectangleShape bottomLine({ m_viewSize.x, BACKDROP_LINE_THICKNESS });
	bottomLine.setPosition({ 0.f, top + BACKDROP_HEIGHT - BACKDROP_LINE_THICKNESS });
	bottomLine.setFillColor(borderColor);
	target.draw(bottomLine);
}

void LevelIntroBanner::DrawAnimatedText(
	sf::RenderTarget& target,
	const sf::Text& baseText,
	const sf::Vector2f& position,
	const float scale,
	const sf::Color color,
	const float alphaFactor
) const
{
	sf::Text text = baseText;
	text.setPosition(position);
	text.setScale({ scale, scale });
	text.setFillColor(WithAlpha(color, alphaFactor));

	DrawTextWithShadow(
		target,
		text,
		WithAlpha(UiStyle::TEXT_SHADOW_COLOR, alphaFactor),
		BANNER_SHADOW_OFFSET * scale
	);
}
