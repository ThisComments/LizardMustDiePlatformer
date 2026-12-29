#include "View/WorldView/EntityRenderer/EntityRenderer.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <string_view>
#include <utility>

#include "Domain/Model/Actor/Actor.h"
#include "Infrastructure/ResourceManager/AssetPaths.h"

namespace
{
	constexpr sf::Color NORMAL_SPRITE_COLOR(255, 255, 255, 255);
	constexpr sf::Color DAMAGE_BLINK_COLOR(255, 95, 95, 110);
	constexpr sf::Color HEAL_FLASH_COLOR(90, 255, 130, 255);
	constexpr sf::Color HEAL_BLINK_COLOR(90, 255, 130, 130);

	constexpr float DAMAGE_BLINK_PERIOD = 0.1f;
	constexpr float COLLECTIBLE_PHASE_STEP = 0.173f;

	constexpr const char* IDLE_CLIP = "idle";
	constexpr const char* RUN_CLIP = "run";
	constexpr const char* WALK_CLIP = "walk";
	constexpr const char* JUMP_CLIP = "jump";
	constexpr const char* FALL_CLIP = "fall";
	constexpr const char* ATTACK_CLIP = "attack";
	constexpr const char* DEATH_CLIP = "death";
	constexpr const char* COLLECT_CLIP = "collect";
	constexpr const char* CLOSED_CLIP = "closed";
	constexpr const char* OPEN_CLIP = "open";
	constexpr const char* DASH_TELEGRAPH_CLIP = "dash_telegraph";
	constexpr const char* DASH_CLIP = "dash";
	constexpr const char* SPIT_TELEGRAPH_CLIP = "spit_telegraph";
	constexpr const char* SPIT_CLIP = "spit";
	constexpr const char* LAND_CLIP = "land";
	constexpr const char* ATTACK_TELEGRAPH_CLIP = "attack_telegraph";
	constexpr const char* RECOVER_CLIP = "recover";
	constexpr const char* PHASE_TRANSITION_CLIP = "phase_transition";

	struct VisualDescriptor
	{
		const char* spriteSheetPath;
		const char* clipName;
		const char* finishClipName;
		RenderLayer layer;
	};

	constexpr std::size_t ToVisualIndex(const VisualId id)
	{
		return static_cast<std::size_t>(id);
	}

	constexpr std::array<VisualDescriptor, ToVisualIndex(VisualId::Count)> BuildVisualDescriptors()
	{
		std::array<VisualDescriptor, ToVisualIndex(VisualId::Count)> list{};
		list[ToVisualIndex(VisualId::HeroIdle)] = { AssetPaths::HERO_SHEET, IDLE_CLIP, nullptr, RenderLayer::Characters };
		list[ToVisualIndex(VisualId::HeroRun)] = { AssetPaths::HERO_SHEET, RUN_CLIP, nullptr, RenderLayer::Characters };
		list[ToVisualIndex(VisualId::HeroJump)] = { AssetPaths::HERO_SHEET, JUMP_CLIP, nullptr, RenderLayer::Characters };
		list[ToVisualIndex(VisualId::HeroFall)] = { AssetPaths::HERO_SHEET, FALL_CLIP, nullptr, RenderLayer::Characters };
		list[ToVisualIndex(VisualId::HeroDeath)] = { AssetPaths::HERO_SHEET, DEATH_CLIP, nullptr, RenderLayer::Characters };
		list[ToVisualIndex(VisualId::AxeIdle)] = { AssetPaths::HERO_WEAPON_SHEET, IDLE_CLIP, nullptr, RenderLayer::Characters };
		list[ToVisualIndex(VisualId::AxeAttack)] = { AssetPaths::HERO_WEAPON_SHEET, ATTACK_CLIP, nullptr, RenderLayer::Characters };
		list[ToVisualIndex(VisualId::SpearmanIdle)] = { AssetPaths::SPEARMAN_SHEET, IDLE_CLIP, nullptr, RenderLayer::Characters };
		list[ToVisualIndex(VisualId::SpearmanWalk)] = { AssetPaths::SPEARMAN_SHEET, WALK_CLIP, nullptr, RenderLayer::Characters };
		list[ToVisualIndex(VisualId::SpearmanDeath)] = { AssetPaths::SPEARMAN_SHEET, DEATH_CLIP, nullptr, RenderLayer::Characters };
		list[ToVisualIndex(VisualId::SpearIdle)] = { AssetPaths::SPEAR_WEAPON_SHEET, IDLE_CLIP, nullptr, RenderLayer::Characters };
		list[ToVisualIndex(VisualId::SpearAttack)] = { AssetPaths::SPEAR_WEAPON_SHEET, ATTACK_CLIP, nullptr, RenderLayer::Characters };
		list[ToVisualIndex(VisualId::SpitterIdle)] = { AssetPaths::SPITTER_SHEET, IDLE_CLIP, nullptr, RenderLayer::Characters };
		list[ToVisualIndex(VisualId::SpitterWalk)] = { AssetPaths::SPITTER_SHEET, WALK_CLIP, nullptr, RenderLayer::Characters };
		list[ToVisualIndex(VisualId::SpitterDeath)] = { AssetPaths::SPITTER_SHEET, DEATH_CLIP, nullptr, RenderLayer::Characters };
		list[ToVisualIndex(VisualId::BlowgunIdle)] = { AssetPaths::SPITTER_WEAPON_SHEET, IDLE_CLIP, nullptr, RenderLayer::Characters };
		list[ToVisualIndex(VisualId::BlowgunAttack)] = { AssetPaths::SPITTER_WEAPON_SHEET, ATTACK_CLIP, nullptr, RenderLayer::Characters };
		list[ToVisualIndex(VisualId::AcidProjectile)] = { AssetPaths::ACID_PROJECTILE_SHEET, IDLE_CLIP, nullptr, RenderLayer::Foreground };
		list[ToVisualIndex(VisualId::Coin)] = { AssetPaths::COIN_SHEET, IDLE_CLIP, COLLECT_CLIP, RenderLayer::Pickups };
		list[ToVisualIndex(VisualId::SpeedPotion)] = { AssetPaths::SPEED_POTION, IDLE_CLIP, nullptr, RenderLayer::Pickups };
		list[ToVisualIndex(VisualId::TileExplosion)] = { AssetPaths::TILE_EXPLOSION_SHEET, IDLE_CLIP, nullptr, RenderLayer::Foreground };
		list[ToVisualIndex(VisualId::HealPotion)] = { AssetPaths::HEAL_POTION, IDLE_CLIP, nullptr, RenderLayer::Pickups };
		list[ToVisualIndex(VisualId::ChestClosed)] = { AssetPaths::CHEST_SHEET, CLOSED_CLIP, nullptr, RenderLayer::Background };
		list[ToVisualIndex(VisualId::ChestOpened)] = { AssetPaths::CHEST_SHEET, OPEN_CLIP, nullptr, RenderLayer::Background };
		list[ToVisualIndex(VisualId::BossIdle)] = { AssetPaths::BOSS_SHEET, IDLE_CLIP, nullptr, RenderLayer::Characters };
		list[ToVisualIndex(VisualId::BossWalk)] = { AssetPaths::BOSS_SHEET, WALK_CLIP, nullptr, RenderLayer::Characters };
		list[ToVisualIndex(VisualId::BossDashTelegraph)] = { AssetPaths::BOSS_SHEET, DASH_TELEGRAPH_CLIP, nullptr, RenderLayer::Characters };
		list[ToVisualIndex(VisualId::BossDash)] = { AssetPaths::BOSS_SHEET, DASH_CLIP, nullptr, RenderLayer::Characters };
		list[ToVisualIndex(VisualId::BossSpitTelegraph)] = { AssetPaths::BOSS_SHEET, SPIT_TELEGRAPH_CLIP, nullptr, RenderLayer::Characters };
		list[ToVisualIndex(VisualId::BossSpit)] = { AssetPaths::BOSS_SHEET, SPIT_CLIP, nullptr, RenderLayer::Characters };
		list[ToVisualIndex(VisualId::BossJump)] = { AssetPaths::BOSS_SHEET, JUMP_CLIP, nullptr, RenderLayer::Characters };
		list[ToVisualIndex(VisualId::BossFall)] = { AssetPaths::BOSS_SHEET, FALL_CLIP, nullptr, RenderLayer::Characters };
		list[ToVisualIndex(VisualId::BossLand)] = { AssetPaths::BOSS_SHEET, LAND_CLIP, nullptr, RenderLayer::Characters };
		list[ToVisualIndex(VisualId::BossAttackTelegraph)] = { AssetPaths::BOSS_SHEET, ATTACK_TELEGRAPH_CLIP, nullptr, RenderLayer::Characters };
		list[ToVisualIndex(VisualId::BossAttack)] = { AssetPaths::BOSS_SHEET, ATTACK_CLIP, nullptr, RenderLayer::Characters };
		list[ToVisualIndex(VisualId::BossRecover)] = { AssetPaths::BOSS_SHEET, RECOVER_CLIP, nullptr, RenderLayer::Characters };
		list[ToVisualIndex(VisualId::BossPhaseTransition)] = { AssetPaths::BOSS_SHEET, PHASE_TRANSITION_CLIP, nullptr, RenderLayer::Characters };
		list[ToVisualIndex(VisualId::BossDeath)] = { AssetPaths::BOSS_SHEET, DEATH_CLIP, nullptr, RenderLayer::Characters };
		return list;
	}

	inline constexpr auto VISUAL_DESCRIPTORS = BuildVisualDescriptors();

	VisualDescriptor ResolveVisualDescriptor(const VisualId visualId)
	{
		const std::size_t index = static_cast<std::size_t>(visualId);
		if (index >= VISUAL_DESCRIPTORS.size())
		{
			return VISUAL_DESCRIPTORS[static_cast<std::size_t>(VisualId::None)];
		}

		return VISUAL_DESCRIPTORS[index];
	}

	sf::Color ResolveEntityColor(const Entity& entity)
	{
		const Actor* actor = entity.AsActor();
		if (actor == nullptr)
		{
			return NORMAL_SPRITE_COLOR;
		}

		const float damageTimer = actor->GetDamageTimer();
		const float healTimer = actor->GetHealTimer();

		if (damageTimer > 0.f)
		{
			const int blinkStep = static_cast<int>(damageTimer / DAMAGE_BLINK_PERIOD);
			const bool isDimPhase = (blinkStep % 2 == 0);
			if (healTimer > 0.f)
			{
				return isDimPhase ? HEAL_BLINK_COLOR : HEAL_FLASH_COLOR;
			}
			return isDimPhase ? DAMAGE_BLINK_COLOR : NORMAL_SPRITE_COLOR;
		}

		if (healTimer > 0.f)
		{
			return HEAL_FLASH_COLOR;
		}

		return NORMAL_SPRITE_COLOR;
	}
}

EntityRenderer::EntityRenderer(ResourceManager& resourceManager)
	:	m_resources(resourceManager),
		m_nextPickupPhase(0.f)
{
}

void EntityRenderer::Update(
	const std::vector<std::unique_ptr<Entity>>& entities,
	const float dt
)
{
	TransitionRemovedEntities(entities);

	for (const std::unique_ptr<Entity>& entityPtr : entities)
	{
		SyncEntityVisual(*entityPtr, dt);
	}

	UpdateFinishingVisuals(dt);
}

void EntityRenderer::SpawnEffect(const VisualId visualId, const sf::Vector2f& position)
{
	if (visualId == VisualId::None)
	{
		return;
	}

	const VisualDescriptor descriptor = ResolveVisualDescriptor(visualId);
	if (descriptor.spriteSheetPath == nullptr || descriptor.clipName == nullptr)
	{
		return;
	}

	const SpriteSheetAsset& sheet = m_resources.GetSpriteSheet(descriptor.spriteSheetPath);

	AnimationComponent animation(sheet, descriptor.clipName);
	animation.SetPosition(position);

	m_finishingVisuals.push_back(
		EntityVisualState{
			visualId,
			descriptor.layer,
			position.y,
			std::move(animation),
			std::nullopt
		}
	);
}

void EntityRenderer::Render(sf::RenderTarget& target) const
{
	SortVisualStates();
	for (const EntityVisualState* state : m_orderedVisualsBuffer)
	{
		state->animation.Draw(target);
		if (state->weapon)
		{
			state->weapon->animation.Draw(target);
		}
	}
}

void EntityRenderer::SyncEntityVisual(const Entity& entity, const float dt)
{
	const VisualId currentVisualId = entity.GetVisualId();
	if (currentVisualId == VisualId::None)
	{
		return;
	}

	const VisualDescriptor descriptor = ResolveVisualDescriptor(currentVisualId);
	if (descriptor.spriteSheetPath == nullptr || descriptor.clipName == nullptr)
	{
		return;
	}

	auto it = m_entityVisuals.find(&entity);
	if (it == m_entityVisuals.end())
	{
		const SpriteSheetAsset& sheet = m_resources.GetSpriteSheet(descriptor.spriteSheetPath);
		if (descriptor.finishClipName != nullptr)
		{
			sheet.RequireClip(descriptor.finishClipName);
		}

		auto [insertedIt, inserted] = m_entityVisuals.emplace(
			&entity,
			EntityVisualState{
				currentVisualId,
				descriptor.layer,
				entity.GetRenderDepth(),
				AnimationComponent(sheet, descriptor.clipName),
				std::nullopt
			}
		);

		if (descriptor.layer == RenderLayer::Pickups)
		{
			insertedIt->second.animation.Update(
				m_nextPickupPhase * insertedIt->second.animation.GetClipDuration()
			);
			m_nextPickupPhase = std::fmod(m_nextPickupPhase + COLLECTIBLE_PHASE_STEP, 1.f);
		}

		it = insertedIt;
	}
	else if (it->second.visualId != currentVisualId)
	{
		it->second.visualId = currentVisualId;
		it->second.layer = descriptor.layer;
		it->second.animation.Play(descriptor.clipName);
	}

	const sf::Color entityColor = ResolveEntityColor(entity);
	it->second.renderDepth = entity.GetRenderDepth();
	it->second.animation.SetFacingRight(entity.IsFacingRight());
	it->second.animation.SetPosition(entity.GetVisualPosition());
	it->second.animation.SetColor(entityColor);
	it->second.animation.Update(dt);

	UpdateWeaponVisual(entity, it->second, entityColor, dt);
}

void EntityRenderer::UpdateWeaponVisual(
	const Entity& entity,
	EntityVisualState& state,
	const sf::Color entityColor,
	const float dt
)
{
	const Actor* actor = entity.AsActor();
	if (actor == nullptr)
	{
		state.weapon.reset();
		return;
	}

	const VisualId weaponVisualId = actor->GetWeaponVisualId();
	if (weaponVisualId == VisualId::None)
	{
		state.weapon.reset();
		return;
	}

	const VisualDescriptor descriptor = ResolveVisualDescriptor(weaponVisualId);
	if (descriptor.spriteSheetPath == nullptr || descriptor.clipName == nullptr)
	{
		state.weapon.reset();
		return;
	}

	const std::uint64_t currentAttackId = actor->GetWeaponAttackId();

	const bool needsNewSheet = !state.weapon || std::string_view(state.weapon->spriteSheetPath) != descriptor.spriteSheetPath;
	if (needsNewSheet)
	{
		const SpriteSheetAsset& sheet = m_resources.GetSpriteSheet(descriptor.spriteSheetPath);
		state.weapon.emplace(
			WeaponVisualState{
				weaponVisualId,
				currentAttackId,
				descriptor.spriteSheetPath,
				AnimationComponent(sheet, descriptor.clipName)
			}
		);
	}
	else if (state.weapon->visualId != weaponVisualId || state.weapon->attackId != currentAttackId)
	{
		const bool forceRestart = state.weapon->attackId != currentAttackId;
		state.weapon->visualId = weaponVisualId;
		state.weapon->attackId = currentAttackId;
		state.weapon->animation.Play(descriptor.clipName, forceRestart);
	}

	state.weapon->animation.SetFacingRight(actor->IsFacingRight());
	state.weapon->animation.SetPosition(actor->GetWeaponVisualPosition());
	state.weapon->animation.SetColor(entityColor);
	state.weapon->animation.Update(dt);
}

void EntityRenderer::TransitionRemovedEntities(
	const std::vector<std::unique_ptr<Entity>>& entities
)
{
	m_aliveEntitiesBuffer.clear();
	m_aliveEntitiesBuffer.reserve(entities.size());
	for (const std::unique_ptr<Entity>& entity : entities)
	{
		m_aliveEntitiesBuffer.insert(entity.get());
	}

	for (auto it = m_entityVisuals.begin(); it != m_entityVisuals.end();)
	{
		if (m_aliveEntitiesBuffer.find(it->first) == m_aliveEntitiesBuffer.end())
		{
			const VisualDescriptor descriptor = ResolveVisualDescriptor(it->second.visualId);
			if (descriptor.finishClipName != nullptr)
			{
				it->second.weapon.reset();
				it->second.animation.SetColor(NORMAL_SPRITE_COLOR);
				it->second.animation.Play(descriptor.finishClipName);
				m_finishingVisuals.push_back(std::move(it->second));
			}
			it = m_entityVisuals.erase(it);
		}
		else
		{
			++it;
		}
	}
}

void EntityRenderer::UpdateFinishingVisuals(const float dt)
{
	for (EntityVisualState& state : m_finishingVisuals)
	{
		state.animation.Update(dt);
	}

	m_finishingVisuals.erase(
		std::remove_if(
			m_finishingVisuals.begin(),
			m_finishingVisuals.end(),
			[](const EntityVisualState& state)
			{
				return state.animation.IsFinished();
			}
		),
		m_finishingVisuals.end()
	);
}

void EntityRenderer::SortVisualStates() const
{
	m_orderedVisualsBuffer.clear();
	m_orderedVisualsBuffer.reserve(m_entityVisuals.size() + m_finishingVisuals.size());

	for (const auto& [entity, state] : m_entityVisuals)
	{
		m_orderedVisualsBuffer.push_back(&state);
	}

	for (const EntityVisualState& state : m_finishingVisuals)
	{
		m_orderedVisualsBuffer.push_back(&state);
	}

	std::stable_sort(
		m_orderedVisualsBuffer.begin(),
		m_orderedVisualsBuffer.end(),
		[](const EntityVisualState* a, const EntityVisualState* b)
		{
			if (a->layer != b->layer)
			{
				return a->layer < b->layer;
			}
			return a->renderDepth < b->renderDepth;
		}
	);
}
