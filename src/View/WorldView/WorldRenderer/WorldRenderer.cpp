#include "View/WorldView/WorldRenderer/WorldRenderer.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <unordered_set>
#include <utility>

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/View.hpp>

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
	constexpr float HALF_DIVISOR = 2.f;

	constexpr const char* IDLE_CLIP = "idle";
	constexpr const char* RUN_CLIP = "run";
	constexpr const char* WALK_CLIP = "walk";
	constexpr const char* JUMP_CLIP = "jump";
	constexpr const char* FALL_CLIP = "fall";
	constexpr const char* ATTACK_CLIP = "attack";
	constexpr const char* DEATH_CLIP = "death";
	constexpr const char* COLLECT_CLIP = "collect";

	struct VisualDescriptor
	{
		const char* spriteSheetPath;
		const char* clipName;
		const char* finishClipName;
		RenderLayer layer;
	};

	constexpr std::array<VisualDescriptor, static_cast<std::size_t>(VisualId::Count)> VISUAL_DESCRIPTORS = { {
		{ nullptr, nullptr, nullptr, RenderLayer::Background },
		{ AssetPaths::HERO_SHEET, IDLE_CLIP, nullptr, RenderLayer::Characters },
		{ AssetPaths::HERO_SHEET, RUN_CLIP, nullptr, RenderLayer::Characters },
		{ AssetPaths::HERO_SHEET, JUMP_CLIP, nullptr, RenderLayer::Characters },
		{ AssetPaths::HERO_SHEET, FALL_CLIP, nullptr, RenderLayer::Characters },
		{ AssetPaths::HERO_WEAPON_SHEET, IDLE_CLIP, nullptr, RenderLayer::Characters },
		{ AssetPaths::HERO_WEAPON_SHEET, ATTACK_CLIP, nullptr, RenderLayer::Characters },
		{ AssetPaths::SPEARMAN_SHEET, IDLE_CLIP, nullptr, RenderLayer::Characters },
		{ AssetPaths::SPEARMAN_SHEET, WALK_CLIP, nullptr, RenderLayer::Characters },
		{ AssetPaths::SPEARMAN_SHEET, DEATH_CLIP, nullptr, RenderLayer::Characters },
		{ AssetPaths::SPEAR_WEAPON_SHEET, IDLE_CLIP, nullptr, RenderLayer::Characters },
		{ AssetPaths::SPEAR_WEAPON_SHEET, ATTACK_CLIP, nullptr, RenderLayer::Characters },
		{ AssetPaths::SPITTER_SHEET, IDLE_CLIP, nullptr, RenderLayer::Characters },
		{ AssetPaths::SPITTER_SHEET, WALK_CLIP, nullptr, RenderLayer::Characters },
		{ AssetPaths::SPITTER_SHEET, DEATH_CLIP, nullptr, RenderLayer::Characters },
		{ AssetPaths::SPITTER_WEAPON_SHEET, IDLE_CLIP, nullptr, RenderLayer::Characters },
		{ AssetPaths::SPITTER_WEAPON_SHEET, ATTACK_CLIP, nullptr, RenderLayer::Characters },
		{ AssetPaths::ACID_PROJECTILE_SHEET, IDLE_CLIP, nullptr, RenderLayer::Foreground },
		{ AssetPaths::COIN_SHEET, IDLE_CLIP, COLLECT_CLIP, RenderLayer::Pickups },
		{ AssetPaths::GEM_SHEET, IDLE_CLIP, COLLECT_CLIP, RenderLayer::Pickups },
		{ AssetPaths::SPEED_POTION, IDLE_CLIP, nullptr, RenderLayer::Pickups },
		{ AssetPaths::TILE_EXPLOSION_SHEET, IDLE_CLIP, nullptr, RenderLayer::Foreground }
	} };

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
		const auto* actor = dynamic_cast<const Actor*>(&entity);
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

WorldRenderer::WorldRenderer(
	const World& world,
	const CameraController& camera,
	ResourceManager& resourceManager,
	const LevelBackgroundConfig& backgroundConfig
)
	:	m_world(world),
		m_camera(camera),
		m_resources(resourceManager),
		m_skyColor(backgroundConfig.skyColor),
		m_background(resourceManager, world.GetBounds().size, backgroundConfig),
		m_mapRenderer(resourceManager),
		m_nextPickupPhase(0.f)
{
	Update(0.f);
}

void WorldRenderer::Update(const float dt)
{
	TransitionRemovedEntities();

	for (const std::unique_ptr<Entity>& entityPtr : m_world.GetEntities())
	{
		SyncEntityVisual(*entityPtr, dt);
	}

	UpdateFinishingVisuals(dt);
}

void WorldRenderer::SpawnEffect(const VisualId visualId, const sf::Vector2f& position)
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
	sheet.RequireClips({ descriptor.clipName });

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

void WorldRenderer::Render(sf::RenderTarget& target) const
{
	const sf::View& cameraView = m_camera.GetView();
	target.setView(cameraView);

	sf::RectangleShape skyBackdrop(cameraView.getSize());
	skyBackdrop.setPosition(cameraView.getCenter() - cameraView.getSize() / HALF_DIVISOR);
	skyBackdrop.setFillColor(m_skyColor);
	target.draw(skyBackdrop);

	m_background.Draw(target, cameraView);
	m_mapRenderer.DrawBackground(target, m_world.GetMap(), cameraView);
	m_mapRenderer.DrawSolids(target, m_world.GetMap(), cameraView);

	const std::vector<const EntityVisualState*> ordered = SortVisualStates();
	RenderVisualStates(target, ordered);

	m_mapRenderer.DrawLiquids(target, m_world.GetMap(), cameraView);
}

void WorldRenderer::SyncEntityVisual(const Entity& entity, const float dt)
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
			sheet.RequireClips({ descriptor.clipName, descriptor.finishClipName });
		}
		else
		{
			sheet.RequireClips({ descriptor.clipName });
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

void WorldRenderer::UpdateWeaponVisual(
	const Entity& entity,
	EntityVisualState& state,
	const sf::Color entityColor,
	const float dt
)
{
	const auto* actor = dynamic_cast<const Actor*>(&entity);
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

	if (!state.weapon)
	{
		const SpriteSheetAsset& sheet = m_resources.GetSpriteSheet(descriptor.spriteSheetPath);
		sheet.RequireClips({ descriptor.clipName });
		state.weapon.emplace(
			WeaponVisualState{
				weaponVisualId,
				currentAttackId,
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

void WorldRenderer::TransitionRemovedEntities()
{
	const auto& worldEntities = m_world.GetEntities();
	std::unordered_set<const Entity*> aliveEntities;
	aliveEntities.reserve(worldEntities.size());
	for (const std::unique_ptr<Entity>& entity : worldEntities)
	{
		aliveEntities.insert(entity.get());
	}

	for (auto it = m_entityVisuals.begin(); it != m_entityVisuals.end();)
	{
		if (aliveEntities.find(it->first) == aliveEntities.end())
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

void WorldRenderer::UpdateFinishingVisuals(const float dt)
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

std::vector<const WorldRenderer::EntityVisualState*> WorldRenderer::SortVisualStates() const
{
	std::vector<const EntityVisualState*> ordered;
	ordered.reserve(m_entityVisuals.size() + m_finishingVisuals.size());

	for (const auto& [entity, state] : m_entityVisuals)
	{
		ordered.push_back(&state);
	}

	for (const EntityVisualState& state : m_finishingVisuals)
	{
		ordered.push_back(&state);
	}

	std::stable_sort(
		ordered.begin(),
		ordered.end(),
		[](const EntityVisualState* a, const EntityVisualState* b)
		{
			if (a->layer != b->layer)
			{
				return a->layer < b->layer;
			}
			return a->renderDepth < b->renderDepth;
		}
	);

	return ordered;
}

void WorldRenderer::RenderVisualStates(
	sf::RenderTarget& target,
	const std::vector<const EntityVisualState*>& ordered
) const
{
	for (const EntityVisualState* state : ordered)
	{
		state->animation.Draw(target);
		if (state->weapon)
		{
			state->weapon->animation.Draw(target);
		}
	}
}
