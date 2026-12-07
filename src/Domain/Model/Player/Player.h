#pragma once

#include <SFML/System/Vector2.hpp>

#include "Domain/Model/Player/PlayerInputEvent.h"
#include "Domain/Model/Actor/Actor.h"
#include "Domain/Model/Player/PlayerConfig.h"
#include "Domain/Model/Player/PlayerModifiers.h"
#include "Domain/Model/Player/PlayerStateManager/PlayerStateManager.h"
#include "Domain/Model/Weapon/WeaponConfig.h"

class Player final : public Actor
{
private:
	PlayerStateActions UpdateVelocity(float dt);
	void UpdateSpeedBoost(float dt);
	void StopDash();
	void UpdateVisualState();

	PlayerTuning m_tuning;
	PlayerStateManager m_stateManager;
	PlayerModifiers m_modifiers;
	PlayerTemporaryEffects m_temporaryEffects;

protected:
	void OnHorizontalCollision(float surfaceNormalX) override;

public:
	explicit Player(
		sf::Vector2f startPosition,
		const PlayerTuning& playerTuning = PlayerConfig::DEFAULT_TUNING,
		Weapon initialWeapon = WeaponConfig::CreateAxe()
	);

	void PushInput(const PlayerInputEvent& event);

	void Update(float dt, EntityContext& context) override;
	bool IsPendingRemoval() const override;

	void ApplySpeedBoost(float multiplier, float duration);
	void SetModifiers(const PlayerModifiers& playerModifiers);
	const PlayerModifiers& GetModifiers() const;
	float GetHealCooldown() const;
	float GetDashCooldown() const;
};
