#pragma once

#include <deque>

#include <SFML/System/Vector2.hpp>

#include "Domain/Model/Actor/Actor.h"
#include "Domain/Model/Collectible/CollectibleType.h"
#include "Domain/Model/Inventory/Inventory.h"
#include "Domain/Model/Player/PlayerConfig.h"
#include "Domain/Model/Player/PlayerInputEvent.h"
#include "Domain/Model/Player/PlayerState.h"
#include "Domain/Model/Weapon/WeaponConfig.h"

class Player final : public Actor
{
private:
	PlayerTuning m_tuning;
	PlayerState m_state;
	std::deque<PlayerInputEvent> m_inputQueue;
	Inventory m_inventory;
	bool m_interactRequested = false;
	float m_dropThroughTimer = 0.f;
	float m_deathTimer = 0.f;
	bool m_deathStarted = false;

	PlayerFrameActions ProcessInputQueue();
	void HandleInputEvent(const PlayerInputEvent& event, PlayerFrameActions& actions);
	void TryStartJump(PlayerFrameActions& actions);
	void TryStartDash(PlayerFrameActions& actions);
	void TryStartAbility(PlayerFrameActions& actions);
	void TryUseHealPotion(PlayerFrameActions& actions);
	PlayerFrameActions UpdateVelocity(float dt, const EffectModifiers& effectModifiers);
	void UpdateAbilityTimers(float dt, bool dashStartedThisFrame, bool abilityStartedThisFrame);
	void SyncVerticalState();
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
	bool ConsumeInteractRequest();

	void Update(float dt, EntityContext& context) override;
	bool IsPendingRemoval() const override;
	bool IsDroppingThroughPlatforms() const override;
	bool IsDeathAnimationFinished() const;

	bool AddItem(CollectibleType itemType, const EffectSpec& effect);
	int GetItemCount(CollectibleType itemType) const;
	const Inventory& GetInventory() const;

	const PlayerAbilitySpec& GetAbilitySpec() const;
	float GetAbilityCooldown() const;
	float GetDashCooldown() const;
};
