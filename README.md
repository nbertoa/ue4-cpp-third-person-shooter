# Third-Person Shooter — Unreal Engine 4.27 C++

A third-person shooter built in **Unreal Engine 4.27** with C++ and Blueprint subclassing for asset configuration. The project covers a wide range of gameplay systems: a data-driven multi-weapon inventory, dynamic crosshair, aim zoom, melee enemy AI driven by Behavior Trees, a final boss, and pickup interpolation for weapons and ammo. Level geometry and characters use Marketplace assets; all gameplay logic is implemented in C++.

Built following the [Unreal Engine – The Ultimate Shooter Course](https://www.udemy.com/course/unreal-engine-the-ultimate-shooter-course/) as a structural foundation, with my own C++ implementation throughout.

📺 [Gameplay Demo on YouTube](https://www.youtube.com/watch?v=wdBb6u_ZJ1A)  
📝 [Full technical breakdown on my blog](https://nbertoa.com/2023/01/23/unreal-4-c-third-person-shooter/)

---

## Tech Stack

|  |  |
| --- | --- |
| **Engine** | Unreal Engine 4.27 |
| **Language** | C++ with Blueprint subclassing for asset configuration |
| **Modules** | `AIModule`, `NavigationSystem`, `PhysicsCore`, `UMG` |

---

## Architecture Overview

### Class Hierarchy

```
ACharacter
├── AShooterCharacter     — Player character: movement, combat, inventory, camera
└── AEnemy                — Enemy character: AI, melee attack, health, stun

AActor
├── AItem                 — Abstract base for all pickups (glow, interp curve, rarity)
│   ├── AWeapon           — Firearm with DataTable-driven stats, ammo, reload, slide
│   └── AAmmo             — Ammo pickup with auto-equip on empty clip
└── AExplosive            — IBulletHitInterface actor that explodes on bullet hit

APlayerController
└── AShooterPlayerController   — Creates and adds the HUD overlay widget

AAIController
└── AEnemyController           — Owns Blackboard + BehaviorTree components

UAnimInstance
├── UShooterAnimInstance  — Player anim: lean, turn-in-place, FABRIK, recoil weight
└── UGruxAnimInstance     — Enemy anim: speed-driven locomotion
```

### Weapon System — Data-Driven Design

All weapon stats (mesh, sounds, crosshair textures, damage, fire rate, magazine capacity, anim BP) live in a single `DT_Weapon` DataTable. `AWeapon::OnConstruction` loads the row matching its `EWeaponType` via `StaticLoadObject` and applies every property at construction time. Adding a new weapon type requires only a new DataTable row and a new enum value — no C++ changes.

```
EWeaponType  →  DT_Weapon row  →  AWeapon properties at runtime
SubmachineGun      ─────────────►  mesh, damage, crosshairs, fire rate …
AssaultRifle      ─────────────►  …
Pistol             ─────────────►  slide displacement curve, bone-hide …
```

### Item Pickup Interpolation

When the player picks up an item, it does not teleport. Instead, it follows a smooth camera-space arc defined by `UCurveFloat` (Z position) and `UCurveVector` (scale pulse) over a fixed duration. `AShooterCharacter` maintains seven `USceneComponent` anchors attached to the camera (one per weapon slot, six for ammo); `AItem` picks the anchor with the lowest active item count and interpolates toward it each Tick using `FInterpTo`.

### Enemy AI Architecture

```
AEnemy
├── AgroSphere      — OnBeginOverlap → sets Blackboard "Target"
├── CombatSphere    — OnBeginOverlap → sets "InAttackRange" = true
├── LeftWeaponBox   — Activated via AnimNotify → DoDamage on Pawn overlap
└── RightWeaponBox  — (same)

AEnemyController
└── UBehaviorTreeComponent + UBlackboardComponent
    └── Blackboard keys: Target, PatrolPoint1, PatrolPoint2,
                         InAttackRange, CanAttack, Stunned, Dead, CharacterDead
```

Enemies patrol between two editor-placed waypoints (`MakeEditWidget`), chase the player on aggro-sphere entry, transition to melee attack on combat-sphere entry, and can be stunned on bullet hit with a configurable probability. A final boss enemy shares the same architecture with tuned parameters.

---

## Key Systems

### AShooterCharacter

The player character is the central hub for all gameplay systems.

**Combat state machine** — `ECombatState` (`Unoccupied`, `FireTimerInProgress`, `Reloading`, `Equipping`, `Stunned`) gates all player actions. No action can begin unless the current state permits it, preventing animation and gameplay conflicts.

**Two-pass fire trace** — Firing performs two line traces: one from the screen crosshair to find the visual aim point, and a second from the barrel socket to that point (extended by 25%). This corrects the common parallax mismatch between crosshair and barrel in third-person cameras.

**Dynamic crosshair** — `CrosshairSpreadMultiplier` is computed each frame as the sum of four independent factors: movement speed (mapped range), in-air state (interpolated), aiming (interpolated), and shooting (timer-based). Blueprint reads the multiplier to scale the five crosshair textures (top, bottom, left, right, center) independently.

**Inventory** — Six-slot `TArray<AItem*>`. Hotkeys F / 1–5 call `ExchangeInventoryItems`, which plays the equip montage and broadcasts `FEquipItemDelegate` so the UI animates the icon transition. `FHighlightIconDelegate` drives slot highlight animations when a weapon is traced in the world.

**Ammo** — `TMap<EAmmoType, int32>` tracks carried rounds per type. Picking up an `AAmmo` actor automatically triggers a reload if the equipped weapon's clip is empty.

**Crouch** — Toggles `bCrouching`, adjusts `MaxWalkSpeed` and `GroundFriction`, and smoothly interpolates the capsule half-height each frame via `InterpCapsuleHalfHeight` to avoid mesh pop.

### UShooterAnimInstance

**Turn-in-place** — Tracks `RootYawOffset` accumulation while the character is stationary. When offset exceeds 90°, the "Turning" animation curve drives `RotationCurveValue`; the delta between frames is subtracted from the offset, rotating the root back under the upper body smoothly.

**Lean** — Computes the yaw delta between the current and previous frame's actor rotation, interpolates toward it with `FInterpTo`, and clamps to ±90°. Drives the lean blend space in the Animation Blueprint.

**Recoil weight** — Scales the recoil additive layer based on the combination of turning, crouching, aiming, reloading, and equipping states to keep the weapon stable when it matters.

**FABRIK** — `bShouldUseFABRIK` is true whenever the character is neither reloading nor equipping, allowing the IK system to keep the left hand on the magazine during normal locomotion and aiming.

**Offset state** — `EOffsetState` (`Hip`, `Aiming`, `Reloading`, `InAir`) drives which aim-offset blend space is active, preventing the arm from drifting to the wrong pose during transitions.

### AEnemy & AEnemyController

**Melee hit detection** — `UBoxComponent` weapons on the left and right weapon bones are activated only during the attack animation window via `ActivateLeftWeapon` / `ActivateRightWeapon` Blueprint-callable functions, which are called from AnimNotifies. This avoids continuous overlap queries outside attack frames.

**Stun system** — `TakeDamage` calls `TryToStun`, which rolls against `StunChance` (0–1). On success, `SetStunned(true)` writes the Blackboard key and plays the hit-react montage, interrupting the current attack sequence.

**Hit number widgets** — Floating damage numbers are spawned as `UUserWidget` instances, stored in a `TMap<UUserWidget*, FVector>` alongside their world-space hit location, and repositioned each Tick via `ProjectWorldToScreen`. A timer destroys each widget after `HitNumberWidgetDestroyTime`.

### AItem — Rarity & Glow System

`EItemRarity` maps to a `FItemRarityTable` DataTable row (glow color, light color, dark color, star count, custom depth stencil value). `AItem::OnConstruction` loads the matching row and applies it to a `UMaterialInstanceDynamic`, driving emissive glow and fresnel parameters. A looping `UCurveVector` (`PulseCurve`) animates `GlowAmount`, `FresnelExponent`, and `FresnelReflectFraction` over time while the item is on the ground.

### IBulletHitInterface

A Unreal interface (`UBulletHitInterface`) decouples the player's fire logic from specific actor types. Any actor in the world — `AEnemy`, `AExplosive`, or any Blueprint subclass — can implement `BulletHit_Implementation` and react to being shot without the `AShooterCharacter` needing to cast or know the concrete type.

---

## Project Structure

```
UE4Shooter/
├── Config/
│   ├── DefaultEngine.ini       # Physical surfaces, custom depth, NavMesh cell height
│   ├── DefaultInput.ini        # Legacy axis/action mappings
│   └── DefaultGame.ini
├── Source/
│   └── UE4Shooter/
│       ├── UE4Shooter.h/.cpp              # Module entry point + LogShooter category
│       ├── UE4Shooter_Build.cs            # Module dependencies
│       ├── AmmoType.h                     # EAmmoType enum (9mm, AR)
│       ├── WeaponType.h                   # EWeaponType enum (SMG, AR, Pistol)
│       ├── BulletHitInterface.h/.cpp      # Interface for bullet-hittable actors
│       ├── Item.h/.cpp                    # Abstract pickup base (rarity, glow, interp)
│       ├── Weapon.h/.cpp                  # Firearm with DataTable-driven stats
│       ├── Ammo.h/.cpp                    # Ammo pickup with auto-reload trigger
│       ├── Explosive.h/.cpp               # Exploding world object (IBulletHitInterface)
│       ├── ShooterCharacter.h/.cpp        # Player character (combat, inventory, camera)
│       ├── ShooterAnimInstance.h/.cpp     # Player animation (lean, TIP, FABRIK, recoil)
│       ├── ShooterPlayerController.h/.cpp # HUD overlay widget initialization
│       ├── Enemy.h/.cpp                   # Enemy character (AI, melee, health, stun)
│       ├── EnemyController.h/.cpp         # AI controller (Blackboard + BehaviorTree)
│       ├── GruxAnimInstance.h/.cpp        # Enemy animation (speed-driven locomotion)
│       └── UE4ShooterGameModeBase.h/.cpp  # Default game mode
└── UE4Shooter.uproject
```

---

## About

**Nicolás Bertoa** — Senior R&D Prototyping Engineer with 15+ years of professional experience, including R&D work for DreamWorks Animation and Sony Interactive Entertainment. Focused on Unreal Engine, C++, real-time systems, and technical prototyping.

🌐 [Portfolio](https://nbertoa.com/) | 🎬 [Demo Reels](https://nbertoa.com/demo-reels/)