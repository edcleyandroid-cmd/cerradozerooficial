# Cerrado Zero — Editor Setup (Step by Step)

This is the hands-on guide that binds the C++ in `Source/` to real assets in
the Unreal Editor. Follow the sections in order. Estimated first-time setup:
~60–90 minutes (excluding art creation).

**Target engine:** UE 5.4. Conventions used below:
- Content path root: `/Game/CerradoZero/…` (create these folders as you go).
- Asset prefixes: `BP_` Blueprint, `IA_` Input Action, `IMC_` mapping context,
  `AM_` AnimMontage, `ABP_` AnimBlueprint, `BT_` Behavior Tree, `BB_` Blackboard,
  `DA_` Data Asset, `NS_` Niagara System, `PM_` Physical Material, `M_` Material.

---

## 1. Compile the C++ and link it to the editor

1. Install **UE 5.4** and a C++ toolchain (Visual Studio 2022 with the
   "Game development with C++" workload on Windows; Xcode on macOS).
2. Right-click **`CerradoZero.uproject` → Generate Visual Studio project files**.
   (If the option is missing: *Epic Games Launcher → Unreal Engine → drop-down →
   Options → verify associations*, or run
   `"<UE>/Engine/Build/BatchFiles/GenerateProjectFiles.bat" CerradoZero.uproject`.)
3. Open `CerradoZero.sln`, set configuration to **Development Editor**, platform
   **Win64**, and **Build** (Ctrl+Shift+B).
4. Launch the editor from the built binary (or double-click the `.uproject` and
   accept the "rebuild modules" prompt).
5. Confirm the classes exist: in the **Content Browser** enable
   *Settings → Show C++ Classes*; open the **C++ Classes/CerradoZero** filter.
   You should see `CZPlayerCharacter`, `CZWeaponComponent`, `CZZombieCharacter`,
   `CZZombieAIController`, `CZHealthComponent`, `CZGameMode`, the BT tasks, etc.

> From now on, "reparent/subclass a C++ class" means: right-click the C++ class
> → **Create Blueprint class based on this**, or Content Browser → *Add → Blueprint
> Class → (expand All Classes) → pick the CZ class*.

---

## 2. Project settings (rendering, physics, collision)

Most of these are pre-seeded in `Config/DefaultEngine.ini`; verify them in-editor.

### 2a. Lumen (Global Illumination) — *Project Settings → Rendering*
- **Dynamic Global Illumination Method** = **Lumen**
- **Reflection Method** = **Lumen**
- **Generate Mesh Distance Fields** = **On** *(required for software Lumen; restart editor)*
- **Shadow Map Method** = **Virtual Shadow Maps (Beta)**
- (RTX hardware, optional) **Support Hardware Ray Tracing** = On, then set
  Lumen's *Use Hardware Ray Tracing when available* = On for crisper GI/reflections.

### 2b. Nanite — *Project Settings → Rendering → Nanite*
- **Enable Nanite** = **On**.
- Per static mesh: right-click the mesh asset → **Nanite → Enable**, or open the
  mesh and tick **Nanite Settings → Enable Nanite Support**. Use Nanite on all
  heavy environment meshes (walls, rubble, props). *Do not* Nanite-enable
  skeletal meshes (characters) — keep those as normal skinned meshes.

### 2c. Anti-aliasing & exposure
- **Anti-Aliasing Method** = **TSR** (best for detailed dark scenes).
- **Default Feature: Auto Exposure** = **Off** (we control mood manually; a
  Post Process Volume sets a fixed exposure in §11).

### 2d. Physical Surfaces — *Project Settings → Physics → Physical Surface*
These **must** match `ECZSurfaceType` in `Core/CZTypes.h` and the entries in
`DefaultEngine.ini`. Confirm the slots read:

| Slot | Name |
|---|---|
| SurfaceType1 | Flesh |
| SurfaceType2 | Concrete |
| SurfaceType3 | Metal |
| SurfaceType4 | Wood |
| SurfaceType5 | Dirt |

### 2e. Enhanced Input as default — *Project Settings → Input*
- **Default Player Input Class** = `EnhancedPlayerInput`
- **Default Input Component Class** = `EnhancedInputComponent`
  (already set via `DefaultEngine.ini`; verify).

### 2f. Default GameMode — *Project Settings → Maps & Modes*
- Create `BP_CZGameMode` (subclass of `CZGameMode`) later in §5, then set it as
  the **Default GameMode** here (or per-map in World Settings).

---

## 3. Enhanced Input assets

Create these under `/Game/CerradoZero/Input/`.

1. **Input Actions** (*Add → Input → Input Action*):
   | Asset | Value Type | Notes |
   |---|---|---|
   | `IA_Move` | Axis2D (Vector2D) | WASD / left stick |
   | `IA_Look` | Axis2D (Vector2D) | mouse / right stick |
   | `IA_Jump` | Digital (bool) | |
   | `IA_Sprint` | Digital (bool) | hold |
   | `IA_Crouch` | Digital (bool) | press = toggle |
   | `IA_Fire` | Digital (bool) | hold to auto-fire |
   | `IA_Aim` | Digital (bool) | hold to ADS |
   | `IA_Reload` | Digital (bool) | |

2. **Mapping Context** `IMC_Default` (*Add → Input → Input Mapping Context*).
   Add each action with key bindings and modifiers:

   - `IA_Move` → **W/A/S/D**. Add modifiers to build the 2D vector:
     - W: no modifier (Y+). S: **Negate** (Y−). D: **Swizzle Input Axis Values
       (YXZ)** (X+). A: **Swizzle (YXZ)** + **Negate** (X−).
     - Add **Gamepad Left Thumbstick 2D-Axis** with no modifiers.
   - `IA_Look` → **Mouse XY 2D-Axis**. Add **Negate** on the Y component if you
     want non-inverted pitch (the C++ adds pitch directly). Add **Gamepad Right
     Thumbstick**.
   - `IA_Jump` → **Space Bar**, **Gamepad Face Button Bottom**.
   - `IA_Sprint` → **Left Shift**, **Gamepad Left Shoulder** (or L3).
   - `IA_Crouch` → **Left Ctrl / C**, **Gamepad Face Button Right**.
   - `IA_Fire` → **Left Mouse Button**, **Gamepad Right Trigger**.
   - `IA_Aim` → **Right Mouse Button**, **Gamepad Left Trigger**.
   - `IA_Reload` → **R**, **Gamepad Face Button Left**.

3. You'll assign `IMC_Default` and every `IA_*` to `BP_PlayerCharacter` in §5.

---

## 4. First-person art (arms, pistol, sockets)

You need two skeletal meshes and a few sockets. Use the UE5 First-Person
template arms + a pistol, or Marketplace/your own.

1. Import/obtain **first-person arms** skeletal mesh (with an anim skeleton).
2. Import/obtain a **pistol** skeletal mesh.
3. On the **pistol** skeletal mesh, add **sockets** (Skeleton editor → right-click
   a bone → Add Socket):
   - `Muzzle` — at the barrel tip, **+X pointing out the barrel** (muzzle flash,
     trace/tracer origin). Matches `MuzzleSocketName`.
   - `Ejection` — at the ejection port, **+X/+Y pointing to the side** (casings).
     Matches `EjectionSocketName`.
4. On the **arms** skeleton, add a socket `GripPoint` on the right-hand bone
   where the pistol should sit (position/rotate so the gun aligns to the hand).
   The weapon component attaches here (see `CZPlayerCharacter` constructor).

---

## 5. Player Blueprint (`BP_PlayerCharacter`)

1. Create `BP_PlayerCharacter` (subclass of **`CZPlayerCharacter`**) in
   `/Game/CerradoZero/Player/`.
2. In the Components panel:
   - **ArmsMesh** → set **Skeletal Mesh** = your arms; set **Anim Class** =
     `ABP_Arms` (created in §8).
   - **WeaponComponent** (this *is* the pistol mesh) → set **Skeletal Mesh** =
     your pistol. Confirm it's attached to `ArmsMesh` at socket `GripPoint`
     (adjust the socket transform if the gun floats).
   - **FirstPersonCamera** → tweak **Relative Location** Z to your eye height.
3. **Class Defaults / Details** — assign the Input assets from §3:
   - `Default Mapping Context` = `IMC_Default`
   - `Move/Look/Jump/Sprint/Crouch/Fire/Aim/Reload Action` = the matching `IA_*`.
4. Tune the **CZ|Movement** and **CZ|Camera Feel** and **CZ|ADS** groups to taste
   (`WalkSpeed`, `SprintSpeed`, `CrouchSpeed`, `DefaultFOV`, bob amounts, etc.).
5. Create `BP_CZGameMode` (subclass of **`CZGameMode`**) →
   **Default Pawn Class** = `BP_PlayerCharacter`. Set it as the map's GameMode
   (World Settings → GameMode Override) or the project default (§2f).

---

## 6. Configure the pistol (weapon component)

Select **WeaponComponent** on `BP_PlayerCharacter` and set the **CZ|Weapon** groups:

- **Ballistics:** `FireMode` = **Hitscan** (start here), `Damage` = 26,
  `HeadMultiplier` = 2.5, `LimbMultiplier` = 0.7, `RoundsPerMinute` = 360,
  `MaxRange` = 15000, `ImpactImpulse` = 35000. *(For projectile ballistics: set
  `FireMode` = Projectile and `ProjectileClass` = `BP_Projectile`, a subclass of
  `CZProjectile` with a tracer mesh.)*
- **Ammo:** `MagazineSize` = 15, `StartingReserveAmmo` = 90.
- **Recoil:** `RecoilPitchPerShot` = 1.4, `RecoilYawPerShot` = 0.5,
  `RecoilRecoverySpeed` = 8, `ADSRecoilScale` = 0.55, `FireCameraShake` =
  `BP_FireShake` (see below).
- **Spread:** defaults are good; raise `MovementSpreadDegrees` for more
  run-and-gun penalty.
- **ADS:** `ADSFieldOfView` = 55, `ADSTransitionTime` = 0.18.
- **FX:** `MuzzleFlash` = `NS_MuzzleFlash`, `TracerEffect` = `NS_Tracer`
  (a Niagara beam that reads a **vector user parameter named `BeamEnd`**),
  `CasingClass` = `BP_BulletCasing` (subclass of `CZBulletCasing` with a shell
  mesh), `ImpactEffectSet` = `DA_ImpactEffects` (§9), sockets already set in §4.
- **Audio:** `FireSound` = your gunshot cue, `DryFireSound` = click,
  `GunshotNoiseRange` = 3500 (how far zombies hear it).
- **Anim:** `TacticalReloadMontage`, `EmptyReloadMontage`, `FireMontage` (§8).

**Camera shake:** create `BP_FireShake` (subclass of **LegacyCameraShake** or
**CameraShakeBase**). Add a small, short oscillation on Pitch/Yaw (amplitude
~1–2, frequency ~15–25, duration ~0.15s, blend in/out ~0.05s). Assign to
`FireCameraShake`.

---

## 7. Animations

### 7a. Montages (create under `/Game/CerradoZero/Player/Anim/`)
From your arms animation sequences, create montages (right-click sequence →
**Create → Create AnimMontage**):
- `AM_Fire` → `FireMontage`
- `AM_ReloadTactical` → `TacticalReloadMontage`
- `AM_ReloadEmpty` → `EmptyReloadMontage`

> The weapon plays these on the **arms** mesh (`GetArmsAnimInstance`), so author
> them on the **arms** skeleton. The reload's real duration comes from the
> montage length (the C++ uses the returned play length to time the ammo swap).

### 7b. Arms AnimBlueprint (`ABP_Arms`)
1. Create `ABP_Arms` for the arms skeleton; assign it on `ArmsMesh` (§5).
2. Add a **Default Slot** node in the AnimGraph (so montages play) fed by your
   idle/locomotion pose.
3. (Optional) Add an **Additive** ADS pose blended by
   `GetWeapon()->GetADSAlpha()` for a weapon-raise, and a locomotion blendspace
   driven by speed. These are polish; the montage slot is the only requirement.

### 7c. Zombie AnimBlueprint (`ABP_Zombie`) — see §10.

---

## 8. Physical materials & impact FX

### 8a. Physical materials (`/Game/CerradoZero/Physics/`)
Create one `PM_*` per surface (*Add → Physics → Physical Material*) and set each
one's **Surface Type**:
- `PM_Flesh` → Flesh · `PM_Concrete` → Concrete · `PM_Metal` → Metal ·
  `PM_Wood` → Wood · `PM_Dirt` → Dirt.

Assign each physical material to the corresponding **Material** (open the
material → *Phys Material* slot) or to the mesh's material slots. **Give the
zombie's body material `PM_Flesh`** so shots produce blood.

### 8b. Impact FX data asset (`DA_ImpactEffects`)
1. *Add → Miscellaneous → Data Asset → **CZImpactEffectSet*** → `DA_ImpactEffects`.
2. In **SurfaceEffects**, add one entry per surface (key = the `SurfaceType*`):
   - **Flesh** → `NS_BloodSplatter`, `M_Decal_Blood`, wet-thud sound.
   - **Concrete** → `NS_ConcreteDust`, `M_Decal_BulletHole`, crack sound.
   - **Metal** → `NS_Sparks`, (optional decal), ricochet-ping sound.
   - **Wood** → `NS_Splinters`, `M_Decal_WoodChip`, wood-hit sound.
   - **Dirt** → `NS_DirtPuff`, (optional decal), soft-thud sound.
3. Fill **DefaultEffect** as a fallback (generic dust + hole).
4. Assign `DA_ImpactEffects` to the weapon's `ImpactEffectSet` (§6) and to any
   `BP_Projectile`.

> **Decals:** author each `M_Decal_*` as a **Deferred Decal** domain material.
> The library rolls a random size/rotation and fades them out automatically.

---

## 9. Zombie setup

### 9a. Zombie Blueprint (`BP_Zombie`)
1. Create `BP_Zombie` (subclass of **`CZZombieCharacter`**) in
   `/Game/CerradoZero/Enemies/`.
2. **Mesh** → your zombie skeletal mesh; **Anim Class** = `ABP_Zombie`.
3. Set **AI Controller Class** = `BP_ZombieAIController` (§9d).
4. Assign the **CZ|Zombie|Anim** montages: `AttackMontage`, `HeadHitMontage`,
   `LimbHitMontage`, `BodyHitFrontMontage`, `BodyHitBackMontage`.
5. Assign **CZ|Zombie|Audio**: `IdleGroanSound`, `AggroScreamSound`.
6. Tune **CZ|Zombie|Stats** (`ChaseSpeed`, `WanderSpeed`, `MeleeDamage`,
   `AttackRange`, `AttackConeHalfAngle`) and the HealthComponent's `MaxHealth`.

### 9b. Ragdoll (Physics Asset)
The death code simulates physics on the whole skeleton, so the zombie skeletal
mesh **needs a Physics Asset**:
1. Open the zombie skeletal mesh → it should reference a Physics Asset (UE
   auto-creates one on import; if not, right-click the mesh → **Create → Physics
   Asset**).
2. Verify bodies exist for all major bones and constraints look sane (limbs
   don't hyperextend). Set the mesh's **Collision Preset** interplay so it can
   become `PhysicsBody` on death (the C++ handles the runtime switch).

### 9c. Hit reactions
- The C++ picks the flinch montage by **zone** (head/limb/body) and, for body
  hits, by **direction** (front/back from the shot vector). Author distinct
  montages so a headshot snaps differently than a leg hit.
- **Per-bone hit detection** requires the mesh's collision to **Block the
  Visibility channel** (set in the C++ constructor) and *Per Poly / physics-asset
  bodies* so `Hit.BoneName` is populated — that name drives both the zone
  classification and the ragdoll impulse bone.

### 9d. AI Controller Blueprint (`BP_ZombieAIController`)
1. Create `BP_ZombieAIController` (subclass of **`CZZombieAIController`**).
2. Set **Behavior Tree Asset** = `BT_Zombie` (§9f).
3. Tune **CZ|AI|Sight** (`SightRadius`, `LoseSightRadius`, `SightFOV`) and
   `TargetForgetTime`. (Perception senses are created in C++; these properties
   feed them.)

### 9e. Blackboard (`BB_Zombie`)
Create `BB_Zombie` (*Add → Artificial Intelligence → Blackboard*) with keys —
**names must match exactly** (they're referenced by the C++ perception code):
| Key | Type |
|---|---|
| `TargetActor` | Object (Base = Actor) |
| `LastKnownLocation` | Vector |
| `State` | Enum → Base = **ECZZombieState** |
| `HomeLocation` | Vector |

### 9f. Behavior Tree (`BT_Zombie`)
Create `BT_Zombie` using `BB_Zombie`. Suggested layout:

```
Root
└─ Selector
   ├─ [Decorator: Blackboard "State" == Attack]  Sequence "Attack"
   │     ├─ Rotate to face BB.TargetActor            (Task: Rotate to face BB entry)
   │     └─ Zombie Melee Attack                       (Task: BTTask_ZombieAttack)
   │
   ├─ [Decorator: Blackboard "TargetActor" IsSet]   Sequence "Chase"
   │     ├─ MoveTo  → BB.TargetActor  (Acceptable Radius = AttackRange − 20)
   │     └─ Set State = Attack         (Task: BB set enum, or a tiny BP task)
   │
   └─ Sequence "Wander" (fallback)
         ├─ Find Wander Location   (Task: BTTask_FindWanderLocation;
         │                          DestinationKey=LastKnownLocation or a new
         │                          "WanderTarget" vector key, HomeKey=HomeLocation)
         ├─ MoveTo → that vector   (Acceptable Radius ~50)
         └─ Wait 1.5–3s (random)
```

Notes:
- Add a **Blackboard-Based Condition decorator** (or the built-in *Blackboard*
  decorator) on the Chase/Attack branches watching `State` / `TargetActor` with
  **Observer aborts = Both**, so a perceived player instantly interrupts wander.
- `BTTask_ZombieAttack` and `BTTask_FindWanderLocation` appear in the task
  drop-down automatically (they're C++ `UBTTaskNode`s). For the "set State =
  Attack" and "rotate to face" steps you can use the engine's built-in tasks or
  a 2-node Blueprint task.

### 9g. NavMesh
1. Drag a **NavMeshBoundsVolume** into the level; scale it to cover the
   playable area. Press **P** to visualize (green = walkable).
2. *Project Settings → Navigation Mesh* — defaults are fine; rebuild paths if
   the green doesn't appear (Build → Build Paths).
3. Place `BP_Zombie` actors in the level (on the NavMesh). They auto-possess
   `BP_ZombieAIController`, seed `HomeLocation`, and start wandering.

---

## 10. Zombie AnimBlueprint (`ABP_Zombie`)
1. Create `ABP_Zombie` for the zombie skeleton; assign on `BP_Zombie`.
2. Locomotion **Blendspace** driven by ground speed (idle shuffle → run).
3. Add a **Default Slot** so attack/flinch montages play over locomotion.
4. (Optional) Read `State` for pose variation (e.g., aggressive run vs. shuffle).
   You can cache `TryGetPawnOwner → CZZombieCharacter` and its movement speed in
   `BlueprintUpdateAnimation`.

---

## 11. Post-Processing — survival-horror look
Add a **Post Process Volume** (or set these on the camera). Enable **Infinite
Extent (Unbound)** for a global grade. Recommended starting values:

- **Exposure** (manual, since Auto Exposure is off): *Metering Mode* = Manual,
  *Exposure Compensation* ≈ **10–11** to match a manual EV; darken to taste.
- **Color Grading:**
  - *Global → Saturation* ≈ **0.82** (desaturated, grim).
  - *Global → Contrast* ≈ **1.08**; *Gain* slightly < 1 to crush blacks.
  - *Shadows → Tint* cool blue-green (e.g., RGB 0.9/0.98/1.05); *Highlights →
    Tint* faint warm amber for sodium-lamp grime.
  - *Temperature* ≈ **5800K** (slightly cool).
- **Bloom:** *Method* = Standard, *Intensity* ≈ **0.5** (restrained).
- **Vignette:** *Intensity* ≈ **0.5–0.6** (tunnel the focus inward).
- **Film Grain:** *Intensity* ≈ **0.3**, *Intensity Shadows* a touch higher for
  a gritty, noisy dark.
- **Chromatic Aberration:** *Intensity* ≈ **0.25–0.4**, *Start Offset* ≈ 0.3
  (subtle color fringing at the edges).
- **Lens Flares:** low/off (keep it grounded).
- **Ambient Occlusion:** *Intensity* ≈ 0.6, *Radius* ≈ 60 for grime in crevices.
- **Motion Blur:** *Amount* ≈ 0.3 (cinematic but readable).
- Add a **Lumen** exposure-friendly *Sky Light* + a low, warm *Directional
  Light* and volumetric **Exponential Height Fog** (with *Volumetric Fog* on)
  for god-rays and depth. Keep overall light levels low; let muzzle flashes and
  flashlights punch the darkness.

---

## 12. Crosshair HUD (dynamic expansion)
The weapon exposes `GetCurrentSpreadDegrees()`, which blooms with movement/fire
and tightens on ADS. Wire it to a reticle:

1. Create **WBP_HUD** (UMG Widget). Add 4 crosshair line images arranged around
   center (top/bottom/left/right) plus optional center dot.
2. In the widget graph, each tick: get the player pawn → `GetWeapon` →
   `GetCurrentSpreadDegrees`. Map that to a pixel gap
   (`Gap = BaseGap + Spread * PixelsPerDegree`) and set each line's padding/render
   translation so the reticle expands/contracts.
3. Also bind `OnAmmoChanged` (clip / reserve text) and `OnWeaponFired` (a quick
   punch/kick tween) from the weapon component.
4. Add the widget to the viewport from `BP_PlayerCharacter` **BeginPlay**
   (*Create Widget → Add to Viewport*).

---

## 13. Smoke test (does it all work?)
1. Open a test map with a NavMeshBoundsVolume, a floor with `PM_Concrete`, some
   Nanite props, and a `BP_Zombie`.
2. **Play**. Check:
   - WASD moves with slight inertia; camera bobs when walking, breathes when idle.
   - LMB fires: muzzle flash + casing + sound + recoil/muzzle climb + tracer;
     concrete shows dust + a bullet-hole decal; the crosshair blooms while moving.
   - RMB aims: FOV zooms in, background depth-of-field softens, spread collapses.
   - R reloads (empty vs. tactical timing differs); ammo counts update.
   - The zombie shuffles (wander) until it **sees you or hears a gunshot**, then
     screams and chases; in melee range it lunges and damages you.
   - Shooting the zombie shows **blood**, plays a **zone-specific flinch**, and
     the killing shot **ragdolls it away from the bullet's direction**, whipping
     the hit bone.

If any step misbehaves, the most common causes are: sockets missing/misnamed
(§4), physical materials not assigned (§8a), Blackboard key names not matching
(§9e), or no NavMeshBoundsVolume (§9g).
