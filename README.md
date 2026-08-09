# Cerrado Zero — AAA First-Person Zombie Survival (UE5 Foundation)

A modular, heavily-commented **Unreal Engine 5** C++ foundation for a
survival-horror FPS. The player spawns in a gritty post-apocalyptic world with
a pistol in hand, ready for immediate combat against NavMesh-driven zombies —
all lit by **Lumen** and rendered with **Nanite**.

This repository is the **code + architecture + editor setup**. Art assets
(meshes, animations, Niagara systems, sounds) are authored in the editor and
wired to the exposed `UPROPERTY` hooks — every gameplay number is designer-tunable.

---

## What's implemented

| System | Files | Highlights |
|---|---|---|
| **First-person player** | `Player/CZPlayerCharacter.*` | Walk/sprint/crouch with inertia, procedural camera bob, idle breathing, ADS FOV + depth-of-field zoom |
| **Modular weapon** | `Weapons/CZWeaponComponent.*` | Hitscan **or** projectile, procedural recoil + muzzle climb + camera shake, ammo/clip/reserve, tactical vs. empty reload, dynamic spread |
| **Projectile ballistics** | `Weapons/CZProjectile.*` | Travel-time bullet with gravity drop, CCD, surface-aware impact |
| **Bullet casing** | `Weapons/CZBulletCasing.*` | Physics-ejected shells with impact sound |
| **Health / damage** | `Combat/CZHealthComponent.*` | Reusable HP container with `OnHealthChanged` / `OnDeath` |
| **Impact FX** | `Combat/CZImpactEffectSet.*`, `CZImpactLibrary.*` | Data-driven blood / sparks / dust / decals keyed off physical materials |
| **Zombie pawn** | `Enemies/CZZombieCharacter.*` | Directional hit flinches (head/limb/body), melee lunge, **ragdoll with directional bullet impulse** |
| **Zombie brain** | `Enemies/CZZombieAIController.*` | AI Perception (**sight + hearing**), Behavior Tree + Blackboard state machine |
| **BT tasks** | `Enemies/BTTask_*` | C++ melee-attack and NavMesh wander tasks |
| **Game mode** | `Core/CZGameMode.*` | Playable entry point |
| **Shared types** | `Core/CZTypes.h` | Surface/zone/stance/fire-mode enums, `FCZDamageEvent` |

## The state machine (zombie AI)

```
        ┌─────────────┐   sees / hears player    ┌─────────────┐
        │ Idle/Wander │ ───────────────────────► │    Chase    │
        │ (NavMesh    │ ◄─────────────────────────│ (MoveTo the │
        │  shuffle)   │   target forgotten (6s)   │   player)   │
        └─────────────┘                           └──────┬──────┘
                                                          │ within AttackRange
                                                          ▼
                                                   ┌─────────────┐
                                                   │   Attack    │
                                                   │ (lunge +    │
                                                   │  melee dmg) │
                                                   └─────────────┘
   Gunshots emit an AI *hearing* noise event → idle zombies flip to Chase.
```

## Documentation

- **[Docs/Architecture.md](Docs/Architecture.md)** — system design, data flow, class relationships, extension points.
- **[Docs/EditorSetup.md](Docs/EditorSetup.md)** — **start here**. Step-by-step: generate project files, compile, Enhanced Input, animations, Behavior Tree/Blackboard, physical materials, impact FX data asset, post-process volume, Lumen + Nanite.

## Quick start

1. Install **UE 5.4** (or retarget `CerradoZero.uproject`'s `EngineAssociation`).
2. Right-click `CerradoZero.uproject` → **Generate Visual Studio project files**.
3. Open the `.sln`, build **Development Editor**, then launch the editor.
4. Follow **[Docs/EditorSetup.md](Docs/EditorSetup.md)** to create the Blueprints,
   input assets and Behavior Tree that bind to this C++.

> Everything a designer tweaks — pistol damage, fire rate, zombie health,
> movement speeds, recoil, spread, ADS FOV — is a Blueprint-exposed `UPROPERTY`.
