#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <SFML/Window/Event.hpp>
#include <SFML/Window/Keyboard.hpp>

#include "Domain/Model/Player/PlayerInputEvent.h"

class KeyboardHandler
{
private:
	enum class Action : std::uint8_t
	{
		MoveLeft = 0,
		MoveRight,
		Jump,
		Dash,
		Ability,
		Interact,
		UseConsumable,
		DropThrough
	};

	struct Binding
	{
		sf::Keyboard::Key key;
		Action action;
	};

	static constexpr std::size_t BINDING_COUNT = 13;
	static constexpr std::size_t ACTION_COUNT = 8;
	static const std::array<Binding, BINDING_COUNT> BINDINGS;
	static const std::array<Action, ACTION_COUNT> ALL_ACTIONS;

	std::array<bool, BINDING_COUNT> m_keyDown;
	std::vector<PlayerInputEvent> m_events;

	bool IsActionHeld(Action action) const;
	void OnKeyPressed(sf::Keyboard::Key key);
	void OnKeyReleased(sf::Keyboard::Key key);
	void ReleaseAll();
	void EmitPressed(Action action);
	void EmitReleased(Action action);

public:
	KeyboardHandler();

	void HandleEvent(const sf::Event& event);
	std::vector<PlayerInputEvent> TakeEvents();
	void Reset();
};
