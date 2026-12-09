#pragma once

#include <string>

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Text.hpp>
#include <SFML/System/Vector2.hpp>

class LevelIntroBanner
{
private:
	sf::Vector2f m_viewSize;
	sf::Vector2f m_hudTargetCenter;
	sf::Text m_titleText;
	sf::Text m_objectiveText;
	bool m_hasTitle;
	bool m_hasObjective;
	float m_elapsed;
	bool m_finished;

	void RenderTitlePhase(sf::RenderTarget& target, const sf::Vector2f& centerPos) const;
	void RenderObjectivePhase(sf::RenderTarget& target, const sf::Vector2f& centerPos) const;
	void DrawBackdrop(sf::RenderTarget& target, float centerY, float alphaFactor) const;
	void DrawAnimatedText(
		sf::RenderTarget& target,
		const sf::Text& baseText,
		const sf::Vector2f& position,
		float scale,
		sf::Color color,
		float alphaFactor
	) const;

public:
	LevelIntroBanner(
		const sf::Font& font,
		const sf::Vector2f& viewSize,
		const std::string& levelTitle,
		const std::string& levelObjective,
		const sf::Vector2f& hudObjectiveCenter
	);

	void SetViewSize(const sf::Vector2f& viewSize);
	void Update(float dt);
	void Render(sf::RenderTarget& target) const;
	bool IsFinished() const;
};
