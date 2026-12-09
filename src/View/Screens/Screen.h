#pragma once

#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/View.hpp>
#include <SFML/Window/Event.hpp>

#include "View/Screens/ScreenCommand.h"
#include "View/ViewConfig.h"

class Screen
{
public:
	virtual ~Screen() = default;

	virtual ScreenCommand HandleEvent(
		const sf::Event& event,
		const sf::RenderWindow& window,
		const sf::View& uiView
	) = 0;
	virtual ScreenCommand Update(float deltaTime) = 0;
	virtual void Render(sf::RenderWindow& window) const = 0;

	virtual void OnResize(const ViewConfig&)
	{
	}

	virtual void OnEnter()
	{
	}

	virtual void OnExit()
	{
	}

	virtual bool IsOverlay() const
	{
		return false;
	}
};
