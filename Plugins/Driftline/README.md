# Driftline

Third-person, planet-hopping squad shooter skeleton. You play a crew of heroes, each with a traversal ability that opens areas the others can't reach. Combat runs on GAS. There are collectibles, rescues and drive parts to find, plus a ship hub you travel from. Everything is greybox: tinted engine primitives, a canvas debug HUD, and generated data assets.

## Play it

1. Build the `UnrealPlaygroundEditor` target and open the project.
2. Open `/Driftline/Maps/L_Drift_TestPlanet` (the gym) or `/Driftline/Maps/L_Drift_Ship` (the hub), then press Play.

To regenerate the data assets and maps (this overwrites the three maps):

```
UnrealEditor-Cmd.exe UnrealPlayground.uproject -run=pythonscript -script="<repo>/Plugins/Driftline/Content/Python/create_driftline_assets.py"
```

| Action | Keyboard / mouse | Gamepad |
|---|---|---|
| Move / look | WASD / mouse | Left / right stick |
| Jump (coyote time + buffer) | Space | A |
| Fire | LMB | RT |
| Aim over shoulder (hold) | RMB | LT |
| Dodge (i-frames) | Shift | B |
| Interact | E | X |
| Hero ability 1 / 2 | F / Ctrl | Y / LB |
| Lock-on / cycle target | MMB / Tab | R3 / D-pad L-R |
| Next / prev weapon | Wheel | RB |
| Weapon wheel (hold) | Q | D-pad up |
| Pause | Esc | Menu |

**The gym (`L_Drift_TestPlanet`)**
- Landing pad (E): swaps to the next hero.
- Beacon: returns to the ship.
- One challenge per hero:
  - Kestrel: grapple tower.
  - Bram: mag-rail tower, cracked wall, radiation zone.
  - SOL-9: vent, energy barrier.
- A red-key gate, a gate that needs 2 rescued survivors, and an enemy arena.

## Heroes

| Hero | Ability 1 | Ability 2 | Passive tags | Weapon |
|---|---|---|---|---|
| Kestrel Vane | Grapple | Air dash | `Traversal.Grapple` | Pulse pistols |
| Bram Okoro | Ground slam | — | `Traversal.MagBoots`, `Traversal.RadiationImmune` | Rivet cannon (projectile spread) |
| SOL-9 | Hover (hold) | Phase | `Traversal.Vent`, `Traversal.Phase` | Arc beam |

## Code map (`Source/Driftline`)

| Area | Classes | Notes |
|---|---|---|
| Core | `ADriftGameMode` / `ADriftHubGameMode`, `ADriftPlayerController`, `ADriftPlayerState` | The controller owns all input, so bindings survive hero swaps. Inventory lives on the PlayerState. |
| GAS | `UDriftAbilitySystemComponent`, `UDriftAttributeSet`, `UDriftGameplayAbility`, `UDriftAbilitySet`, `UDriftDamageEffect` | Input-tag routing (Lyra-style). Damage flows through the `IncomingDamage` meta attribute: shield first, then health. |
| Abilities | `DriftCommonAbilities` (fire, aim, dodge, interact), `DriftTraversalAbilities` (grapple, air dash, slam, hover, phase) | |
| Characters | `ADriftCharacterBase`, `ADriftHeroCharacter` + `UDriftHeroData`, `ADriftEnemyCharacter` + `UDriftEnemyData`, `ADriftAIController` | Heroes are fully data-driven. The AI is a small code brain; move it to StateTree when designers need control. |
| Camera / feel | `UDriftCameraModeComponent`, `UDriftTargetingComponent`, `UDriftCharacterMovementComponent` | Explore, Aim and LockOn camera modes. Auto-recenter, soft lock-on, aim-assist magnetism and slowdown. |
| Weapons | `UDriftWeaponData`, `UDriftWeaponComponent`, `ADriftProjectile`, `UDriftInventoryComponent` | Ammo is per player and shared across heroes. |
| World | `ADriftPickup`, `ADriftSurvivorPod`, `ADriftGate`, `ADriftLandingPad`, `ADriftTravelBeacon`, `ADriftCheckpoint`, `ADriftGrapplePoint`, `ADriftMagRail`, `ADriftBreakable`, `ADriftHazardVolume` | Gates either open permanently or let qualifying pawns pass (per-pawn passage). |
| Progression | `UDriftProgressionSubsystem`, `UDriftSaveGame`, `UDriftPlanetData` / `UDriftGalaxyData`, `UDriftDeveloperSettings` | Configure under Project Settings > Game > Driftline. |
| UI | `ADriftDebugHUD`, `DriftWidgets` (landing pad, galaxy map, weapon wheel, pause and menu button bases) | Assign WBP subclasses on a player controller Blueprint. Until then, the fallbacks are used. |
| Input | `UDriftInputConfig` | Builds a default KB/M + gamepad layout at runtime if no asset is assigned. |

## Adding content

- **New hero**
  1. Create a `UDriftAbilitySet` with the hero's abilities and traversal tags.
  2. Create a `UDriftHeroData`.
  3. Add the hero to `DA_Galaxy.Heroes`.
- **New ability**
  1. Subclass `UDriftGameplayAbility` and set `DefaultInputTag` and `ActivationPolicy`.
  2. Add it to an ability set.
- **New planet**
  1. Build the map with a landing pad whose `PadId` is `Main`, plus a travel beacon.
  2. Create a `UDriftPlanetData` and set `TotalCollectibles` to the number of unique pickups plus pods.
  3. Add the planet to `DA_Galaxy.Planets`.
- **Unique collectible**: give an `ADriftPickup` or `ADriftSurvivorPod` an id that is unique within its level.

## Co-op readiness

Nothing assumes player 0:
- Magnets, AI targeting and the targeting component iterate over heroes.
- Inventory, camera and targeting are per player.

Still to do when local co-op is added:
- Give each player a save profile (see the note in `UDriftInventoryComponent::Changed`).
- Make the weapon wheel pause per player instead of using global time dilation.
