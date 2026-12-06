#pragma once

#include <deque>

#include "Infrastructure/Input/PlayerInputEvent.h"
#include "Model/Player/PlayerConfig.h"
#include "Model/Player/PlayerStateManager/PlayerState.h"

struct PlayerStateActions
{
	struct Movement
	{
		bool jumpStarted = false;
		bool airJumpStarted = false;
		bool dashStarted = false;
	} movement;

	struct Abilities
	{
		bool healStarted = false;
	} abilities;

	struct Combat
	{
		bool attackStarted = false;
	} combat;

	bool AnyStarted() const
	{
		return movement.jumpStarted || movement.dashStarted;
	}
};

class PlayerStateManager
{
private:
	PlayerTuning m_tuning;
	PlayerState m_state;
	std::deque<PlayerInputEvent> m_inputQueue;

	void HandleEvent(
		const PlayerInputEvent& event,
		bool allowsJump,
		bool allowsDash,
		bool canHeal,
		PlayerStateActions& actions
	);
	void UpdateFacing();
	void TryStartJump(bool allowsJump, PlayerStateActions& actions);
	void TryStartDash(bool allowsDash, PlayerStateActions& actions);
	void TryStartHeal(bool canHeal, PlayerStateActions& actions);

public:
	explicit PlayerStateManager(const PlayerTuning& playerTuning = PlayerConfig::DEFAULT_TUNING);

	void PushInput(const PlayerInputEvent& event);
	PlayerStateActions ProcessInputQueue(bool allowsJump, bool allowsDash, bool canHeal);
	void UpdateTimers(float dt, bool dashStartedThisFrame);
	void ApplyPhysicsResult(bool isGrounded, float verticalVelocity);
	void StopDash();

	const PlayerState& GetState() const;
};
