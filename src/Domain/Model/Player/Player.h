#pragma once

#include <deque>

#include <SFML/System/Vector2.hpp>

#include "Domain/Model/Actor/Actor.h"
#include "Domain/Model/Player/PlayerConfig.h"
#include "Domain/Model/Player/PlayerEffect.h"
#include "Domain/Model/Player/PlayerInputEvent.h"
#include "Domain/Model/Player/PlayerModifiers.h"
#include "Domain/Model/Player/PlayerState.h"
#include "Domain/Model/Weapon/WeaponConfig.h"

class Player final : public Actor
{
private:
	PlayerTuning m_tuning;
	PlayerState m_state;
	std::deque<PlayerInputEvent> m_inputQueue;
	PlayerModifiers m_modifiers;
	PlayerTemporaryEffects m_temporaryEffects;

	PlayerFrameActions ProcessInputQueue();
	void HandleInputEvent(const PlayerInputEvent& event, PlayerFrameActions& actions);
	void TryStartJump(PlayerFrameActions& actions);
	void TryStartDash(PlayerFrameActions& actions);
	void TryStartAbility(PlayerFrameActions& actions);
	PlayerFrameActions UpdateVelocity(float dt);
	void UpdateAbilityTimers(float dt, bool dashStartedThisFrame, bool abilityStartedThisFrame);
	void SyncVerticalState();
	void UpdateSpeedBoost(float dt);
	void StopDash();
	void UpdateVisualState();

protected:
	void OnHorizontalCollision(float surfaceNormalX) override;

public:
	explicit Player(
		const sf::Vector2f& startPosition,
		const PlayerTuning& playerTuning = PlayerConfig::DEFAULT_TUNING,
		Weapon initialWeapon = WeaponConfig::CreateAxe()
	);

	void PushInput(const PlayerInputEvent& event);

	void Update(float dt, EntityContext& context) override;
	bool IsPendingRemoval() const override;

	bool ApplyEffect(const PlayerEffect& effect);
	bool ApplySpeedBoost(float multiplier, float duration);
	void SetModifiers(const PlayerModifiers& playerModifiers);
	const PlayerModifiers& GetModifiers() const;
	const PlayerAbilitySpec& GetAbilitySpec() const;
	float GetAbilityCooldown() const;
	float GetDashCooldown() const;
};
