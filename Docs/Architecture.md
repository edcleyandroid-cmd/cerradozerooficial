# Cerrado Zero — System Architecture & Design

This document explains *how the systems fit together* and *why* — the data
contracts, ownership model, and the extension points you build on top of.

---

## 1. Design principles

1. **Data-driven, designer-first.** Every tunable is a `UPROPERTY` with
   sensible clamps and a category. A new gun or a harder zombie is a Blueprint
   subclass with different numbers — no recompile.
2. **Components over inheritance.** Health, weapon, and impact FX are
   components/data-assets, so the *same* health component powers the player and
   the zombie, and the *same* weapon component can be any firearm.
3. **One damage contract.** Everything that hurts anything speaks
   `FCZDamageEvent` (`Core/CZTypes.h`). Ragdoll direction, hit reactions,
   headshot multipliers, and UI all read the same struct.
4. **Decision vs. body split (AI).** The AI *controller + Behavior Tree* decide
   *what* to do; the zombie *character* knows *how* to do it (attack, flinch,
   ragdoll). Neither reaches into the other's internals.

---

## 2. Module & folder layout

```
Source/CerradoZero/
├── CerradoZero.Build.cs        Module deps (EnhancedInput, AIModule, Niagara…)
├── Core/
│   ├── CZTypes.h               Shared enums + FCZDamageEvent (the damage contract)
│   └── CZGameMode.*            Playable entry point / default pawn
├── Player/
│   └── CZPlayerCharacter.*     FP camera, movement feel, ADS camera, input
├── Weapons/
│   ├── CZWeaponComponent.*     The modular firearm (fire pipeline)
│   ├── CZProjectile.*          Travel-time bullet (Projectile fire mode)
│   └── CZBulletCasing.*        Ejected shell
├── Combat/
│   ├── CZHealthComponent.*     Reusable HP + death delegates
│   ├── CZImpactEffectSet.*     Data asset: surface → VFX/decal/sound
│   └── CZImpactLibrary.*       Spawns impact FX + classifies hit zone
└── Enemies/
    ├── CZZombieCharacter.*     Enemy body: melee, flinch, ragdoll
    ├── CZZombieAIController.*   Perception (sight+hearing) → Blackboard
    ├── BTTask_ZombieAttack.*   BT leaf: melee swing
    └── BTTask_FindWanderLocation.* BT leaf: random NavMesh point
```

---

## 3. The firing pipeline (the most important flow)

`CZWeaponComponent` is a `USkeletalMeshComponent` — it **is** the gun mesh and
owns the whole shot. One trigger pull runs:

```
StartFire()
  └─ CanFire()  ── fire-rate gate + ammo + not reloading
        └─ FireOneShot()
             ├─ consume ammo ─────────────► OnAmmoChanged (HUD)
             ├─ GetCameraView()  (trace origin = player camera)
             ├─ ApplySpread()    (VRandCone by CurrentSpreadDegrees)
             ├─ HandleHitscan()  OR  HandleProjectile()
             │     ├─ resolve EPhysicalSurface from hit
             │     ├─ CZImpactLibrary::SpawnImpactEffects()  (blood/spark/dust)
             │     ├─ ResolveHitZoneFromBone() → Head/Limb/Body multiplier
             │     └─ build FCZDamageEvent → victim HealthComponent->ApplyDamage()
             ├─ PlayFireFeedback()  muzzle flash, casing, sound, montage, shake
             ├─ ApplyRecoil()       controller pitch/yaw kick (+ recovery debt)
             └─ ReportGunshotNoise() AI hearing event → zombies aggro
```

**Recoil model.** Each shot adds an immediate pitch/yaw kick to the controller
and records the pitch in `RecoilToRecover`. `TickComponent` bleeds that debt
back down at `RecoilRecoverySpeed`, so muzzle climb settles when you stop
firing. ADS scales the kick by `ADSRecoilScale`.

**Spread model.** `CurrentSpreadDegrees = Base + Movement·speedRatio +
FireAccumulator`, then multiplied by ADS. Firing adds to the accumulator (up to
a cap); it decays over time. The HUD reads `GetCurrentSpreadDegrees()` to size
the crosshair — so the reticle blooms when you move or spray and tightens when
you aim.

**Hitscan vs. Projectile.** Flip `FireMode`. Hitscan line-traces from the
camera (instant, arcade-precise). Projectile spawns `ACZProjectile` from the
muzzle but aimed down the camera vector, giving travel time + gravity drop for
"high-speed ballistics". Both converge on the same `FCZDamageEvent`.

---

## 4. The damage contract (`FCZDamageEvent`)

Every hit — bullet or zombie claw — fills this struct and hands it to a
`UCZHealthComponent`:

| Field | Set by | Consumed by |
|---|---|---|
| `Damage` (post-multiplier) | weapon/projectile | health subtraction |
| `HitZone` (Head/Limb/Body) | `ResolveHitZoneFromBone` | flinch selection, multiplier |
| `HitLocation` | trace/overlap | ragdoll impulse point, FX |
| `ShotDirection` | aim vector | ragdoll impulse dir, flinch front/back |
| `ImpulseStrength` | weapon `ImpactImpulse` | ragdoll launch force |
| `HitBoneName` | trace `BoneName` | per-bone ragdoll impulse |
| `Instigator` | shooter | scoring / aggro |

`UCZHealthComponent` is deliberately dumb: it clamps HP and fires
`OnHealthChanged` / `OnDeath`. The **owner** decides how to react:

- **Player** (`HandleDeath`): disables input, stops firing.
- **Zombie** (`HandleHealthChanged` → `PlayHitReaction`, `HandleDeath` →
  `StartRagdoll`): directional flinch on non-lethal hits; on death it unpossess-es
  the AI, disables the capsule, simulates physics on the whole skeleton, and
  applies `ShotDirection · ImpulseStrength` at `HitBoneName` — so a headshot
  snaps the skull back and a leg shot buckles the leg.

---

## 5. Zombie AI

**Perception → Blackboard (controller).** `CZZombieAIController` configures a
`UAIPerceptionComponent` with **Sight** and **Hearing**. `OnPerceptionUpdated`
writes three Blackboard values and nothing else:

| Blackboard key | Type | Meaning |
|---|---|---|
| `TargetActor` | Object | the player when sensed; cleared on forget |
| `LastKnownLocation` | Vector | last seen/heard position (investigate point) |
| `State` | Enum (`ECZZombieState`) | Idle / Chase / Attack / Dead |
| `HomeLocation` | Vector | wander anchor, seeded on possess |

Gunshots reach zombies because `CZWeaponComponent::ReportGunshotNoise` emits a
`UAISense_Hearing` noise event, and each zombie registers as an
`AIPerceptionStimuliSource` for both senses.

**Behavior Tree (body of decisions).** The tree branches on `State`:
Idle runs `BTTask_FindWanderLocation` + MoveTo; Chase runs MoveTo `TargetActor`;
Attack runs `BTTask_ZombieAttack` behind a distance decorator. The BT asset is
authored in-editor (see EditorSetup.md §7) and assigned on the controller.

---

## 6. Player camera feel

`CZPlayerCharacter` layers three procedural effects on the FP camera:

- **Locomotion bob** — a figure-8 (vertical at 2× the horizontal frequency),
  amplitude scaled by speed ratio, phase advanced by `BobFrequency`.
- **Idle breathing** — a slow low-amplitude vertical sine when nearly still.
- **ADS FOV + DOF** — reads the weapon's smoothed `GetADSAlpha()` to lerp the
  camera FOV toward the weapon's `ADSFieldOfView` and to blend depth-of-field
  from f/22 (no blur) down to `ADSAperture` focused at `ADSFocalDistance`.

Bob/breath are blended with `VInterpTo` so stance/speed changes never pop.
**Inertia** comes from the `CharacterMovement` tuning (higher `MaxAcceleration`,
lower `BrakingDeceleration`/friction) so starts and stops glide.

---

## 7. Impact FX (surface-driven)

`UCZImpactEffectSet` is one Data Asset mapping `EPhysicalSurface` →
`{Niagara, Decal, Sound}`. `CZImpactLibrary::SpawnImpactEffects` resolves the
surface from the hit's physical material and spawns the matching burst, a
randomly-rolled decal (with fade-out), and a spatialized sound. Because the map
lives in one asset referenced by every weapon, art direction is centralized:
retune the blood VFX once and every gun uses it. Zombie meshes use a **Flesh**
physical material (blood); concrete/metal/wood/dirt surfaces get their own.

---

## 8. Extension points (where to grow the game)

- **New weapons:** subclass `CZWeaponComponent` in BP; change numbers + assets.
  Rifles = higher RPM + auto (the fire timer already loops). Shotguns = loop
  `HandleHitscan` N times per shot with wider spread.
- **Wave spawning / scoring:** extend `CZGameMode`; subscribe to zombie
  `HealthComponent->OnDeath` for kill credit.
- **Special zombies:** subclass `CZZombieCharacter` (different speed/health/
  montages) and give them a different Behavior Tree.
- **Networking:** the code is single-player-shaped; the fire pipeline and
  health component are the two places to add server RPCs + replication.
- **Damage falloff / penetration:** extend `HandleHitscan` (scale `Damage` by
  distance; continue the trace through pawns).
