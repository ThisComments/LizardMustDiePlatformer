#include "Domain/Model/Weapon/WeaponConfig.h"

namespace
{
	constexpr WeaponSpec AXE_SPEC = {
		.damage = {
			.amount = 35,
			.knockback = { 280.f, -180.f }
		},
		.geometry = {
			.range = 88.f,
			.hitboxSize = { 72.f, 64.f },
			.anchorOffset = { 16.f, -4.f }
		},
		.timing = {
			.cooldown = 1.f,
			.duration = 0.75f,
			.activeStart = 0.19f,
			.activeEnd = 0.56f
		},
		.projectile = {
			.spawnTime = -1.f,
			.speed = 0.f,
			.hitboxSize = { 0.f, 0.f },
			.lifetime = 0.f,
			.visualId = VisualId::None
		},
		.visuals = {
			.idle = VisualId::AxeIdle,
			.attack = VisualId::AxeAttack
		},
		.audio = {
			.soundEffect = "axe_hit"
		}
	};

	constexpr WeaponSpec SPEAR_SPEC = {
		.damage = {
			.amount = 20,
			.knockback = { 260.f, -160.f }
		},
		.geometry = {
			.range = 96.f,
			.hitboxSize = { 78.f, 28.f },
			.anchorOffset = { 14.f, 2.f }
		},
		.timing = {
			.cooldown = 1.35f,
			.duration = 0.5f,
			.activeStart = 0.14f,
			.activeEnd = 0.32f
		},
		.projectile = {
			.spawnTime = -1.f,
			.speed = 0.f,
			.hitboxSize = { 0.f, 0.f },
			.lifetime = 0.f,
			.visualId = VisualId::None
		},
		.visuals = {
			.idle = VisualId::SpearIdle,
			.attack = VisualId::SpearAttack
		},
		.audio = {
			.soundEffect = "spear_hit"
		}
	};

	constexpr WeaponSpec BLOWGUN_SPEC = {
		.damage = {
			.amount = 15,
			.knockback = { 170.f, -100.f }
		},
		.geometry = {
			.range = 560.f,
			.hitboxSize = { 0.f, 0.f },
			.anchorOffset = { 18.f, -10.f }
		},
		.timing = {
			.cooldown = 2.f,
			.duration = 0.5f,
			.activeStart = 0.f,
			.activeEnd = 0.f
		},
		.projectile = {
			.spawnTime = 0.26f,
			.speed = 420.f,
			.hitboxSize = { 22.f, 16.f },
			.lifetime = 4.f,
			.visualId = VisualId::AcidProjectile
		},
		.visuals = {
			.idle = VisualId::BlowgunIdle,
			.attack = VisualId::BlowgunAttack
		},
		.audio = {
			.soundEffect = "acid_spit"
		}
	};
}

namespace WeaponConfig
{
	Weapon CreateAxe()
	{
		return Weapon(AXE_SPEC);
	}

	Weapon CreateSpear()
	{
		return Weapon(SPEAR_SPEC);
	}

	Weapon CreateBlowgun()
	{
		return Weapon(BLOWGUN_SPEC);
	}
}
