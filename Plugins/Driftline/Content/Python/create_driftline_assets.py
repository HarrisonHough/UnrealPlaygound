"""
Generates Driftline's starter data assets and greybox maps.

Run from the editor (Tools > Execute Python Script) or headless:
    UnrealEditor-Cmd.exe <project>.uproject -run=pythonscript -script="<path>/create_driftline_assets.py"

Safe to re-run: existing assets are updated in place, maps are rebuilt from scratch.
"""

import unreal

DATA = "/Driftline/Data"
MAPS = "/Driftline/Maps"

asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
eal = unreal.EditorAssetLibrary
tags = unreal.DriftCombatLibrary

# Commandlets don't scan the asset registry up front; without this, re-runs can't see existing assets.
unreal.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous(["/Driftline"], True)


def tag(name):
    return tags.make_tag(name)


def tag_container(*names):
    return tags.make_tag_container(list(names))


def data_asset(name, cls, **props):
    """Create (or load) a data asset and set its properties."""
    path = f"{DATA}/{name}"
    asset = eal.load_asset(path) if eal.does_asset_exist(path) else None
    if asset is None:
        asset = asset_tools.create_asset(name, DATA, cls, unreal.DataAssetFactory())
    for key, value in props.items():
        asset.set_editor_property(key, value)
    eal.save_loaded_asset(asset)
    return asset


# --------------------------------------------------------------------------------------------------------------------
# Weapons
# --------------------------------------------------------------------------------------------------------------------

pulse = data_asset(
    "DA_Weapon_PulsePistols", unreal.DriftWeaponData,
    display_name="Twin Pulse Pistols", fire_mode=unreal.DriftFireMode.FULL_AUTO, fire_rate=8.0, damage=7.0,
    spread_degrees=1.5, range=4500.0, hitscan=True, ammo_type=tag("Ammo.Pulse"), aim_assist_cone_degrees=6.0,
    tracer_color=unreal.LinearColor(1.0, 0.6, 0.2, 1.0))

rivet = data_asset(
    "DA_Weapon_RivetCannon", unreal.DriftWeaponData,
    display_name="Rivet Cannon", fire_mode=unreal.DriftFireMode.SEMI_AUTO, fire_rate=1.5, damage=9.0, pellet_count=6,
    spread_degrees=5.0, range=2500.0, hitscan=False, projectile_class=unreal.DriftProjectile, projectile_speed=3500.0,
    ammo_type=tag("Ammo.Rivet"), aim_assist_cone_degrees=8.0, tracer_color=unreal.LinearColor(0.7, 0.8, 1.0, 1.0))

arc = data_asset(
    "DA_Weapon_ArcBeam", unreal.DriftWeaponData,
    display_name="Arc Beam", fire_mode=unreal.DriftFireMode.FULL_AUTO, fire_rate=14.0, damage=3.5,
    spread_degrees=0.5, range=1600.0, hitscan=True, ammo_type=tag("Ammo.Arc"), aim_assist_cone_degrees=12.0,
    tracer_color=unreal.LinearColor(0.3, 1.0, 0.9, 1.0))


# --------------------------------------------------------------------------------------------------------------------
# Ability sets & heroes
# --------------------------------------------------------------------------------------------------------------------

def ability(cls):
    entry = unreal.DriftAbilitySet_Ability()
    entry.set_editor_property("ability", cls)
    return entry


as_kestrel = data_asset(
    "AS_Kestrel", unreal.DriftAbilitySet,
    abilities=[ability(unreal.DriftGA_Grapple), ability(unreal.DriftGA_AirDash)],
    max_health=100.0, max_shield=0.0, granted_tags=tag_container("Traversal.Grapple"))

as_bram = data_asset(
    "AS_Bram", unreal.DriftAbilitySet,
    abilities=[ability(unreal.DriftGA_GroundSlam)],
    max_health=150.0, max_shield=50.0, granted_tags=tag_container("Traversal.MagBoots", "Traversal.RadiationImmune"))

as_sol = data_asset(
    "AS_Sol", unreal.DriftAbilitySet,
    abilities=[ability(unreal.DriftGA_Hover), ability(unreal.DriftGA_Phase)],
    max_health=80.0, max_shield=0.0, granted_tags=tag_container("Traversal.Vent", "Traversal.Phase"))

kestrel = data_asset(
    "DA_Hero_Kestrel", unreal.DriftHeroData,
    hero_id="Kestrel", display_name="Kestrel Vane",
    description="Courier pilot. Grapple line (F / Y) and air dash (Ctrl / LB).",
    ability_sets=[as_kestrel], starting_weapons=[pulse],
    max_walk_speed=620.0, jump_z_velocity=720.0, body_scale=1.0, body_color=unreal.LinearColor(1.0, 0.45, 0.1, 1.0))

bram = data_asset(
    "DA_Hero_Bram", unreal.DriftHeroData,
    hero_id="Bram", display_name="Bram Okoro",
    description="Deep-salvage diver. Ground slam (F / Y), mag-boots on rails, radiation-proof suit.",
    ability_sets=[as_bram], starting_weapons=[rivet],
    max_walk_speed=470.0, jump_z_velocity=560.0, body_scale=1.15, body_color=unreal.LinearColor(0.3, 0.45, 0.7, 1.0))

sol = data_asset(
    "DA_Hero_Sol", unreal.DriftHeroData,
    hero_id="Sol", display_name="SOL-9",
    description="Survey drone. Hover (hold F / Y), phase through barriers (Ctrl / LB), fits through vents.",
    ability_sets=[as_sol], starting_weapons=[arc],
    max_walk_speed=560.0, jump_z_velocity=600.0, body_scale=0.55, body_color=unreal.LinearColor(0.1, 0.9, 0.8, 1.0))


# --------------------------------------------------------------------------------------------------------------------
# Enemies
# --------------------------------------------------------------------------------------------------------------------

def loot(pickup_type, amount, chance=1.0, ammo=None):
    entry = unreal.DriftLootEntry()
    entry.set_editor_property("type", pickup_type)
    entry.set_editor_property("amount", amount)
    entry.set_editor_property("chance", chance)
    if ammo:
        entry.set_editor_property("ammo_type", tag(ammo))
    return entry


drone = data_asset(
    "DA_Enemy_HollowDrone", unreal.DriftEnemyData,
    display_name="Hollow Drone", max_health=50.0, move_speed=420.0, sight_range=2200.0, preferred_range=900.0,
    aim_error=5.0, body_color=unreal.LinearColor(0.75, 0.1, 0.65, 1.0), body_scale=0.9,
    loot=[loot(unreal.DriftPickupType.SHARDS, 2), loot(unreal.DriftPickupType.AMMO, 20, 0.5, "Ammo.Pulse"),
          loot(unreal.DriftPickupType.HEALTH, 15, 0.25)])

brute = data_asset(
    "DA_Enemy_HollowBrute", unreal.DriftEnemyData,
    display_name="Hollow Brute", max_health=200.0, move_speed=300.0, sight_range=1800.0, preferred_range=500.0,
    burst_duration=1.5, burst_cooldown=2.0, aim_error=7.0, body_color=unreal.LinearColor(0.35, 0.05, 0.4, 1.0),
    body_scale=1.4,
    loot=[loot(unreal.DriftPickupType.SHARDS, 8), loot(unreal.DriftPickupType.AMMO, 6, 0.7, "Ammo.Rivet"),
          loot(unreal.DriftPickupType.HEALTH, 30, 0.6)])


# --------------------------------------------------------------------------------------------------------------------
# Planets & galaxy
# --------------------------------------------------------------------------------------------------------------------

planet_gym = data_asset(
    "DA_Planet_TestGym", unreal.DriftPlanetData,
    planet_id="TestGym", display_name="Proving Grounds",
    description="Greybox gym with one challenge per hero.",
    required_drive_parts=0, total_collectibles=6,
    map_color=unreal.LinearColor(0.9, 0.6, 0.2, 1.0))

planet_tessel = data_asset(
    "DA_Planet_Tessel", unreal.DriftPlanetData,
    planet_id="Tessel", display_name="Tessel",
    description="Tidally locked world, half scorched, half frozen. Needs 1 drive part.",
    required_drive_parts=1, total_collectibles=2,
    map_color=unreal.LinearColor(0.9, 0.3, 0.2, 1.0))

galaxy = data_asset(
    "DA_Galaxy", unreal.DriftGalaxyData,
    planets=[planet_gym, planet_tessel], heroes=[kestrel, bram, sol])


# --------------------------------------------------------------------------------------------------------------------
# Maps
# --------------------------------------------------------------------------------------------------------------------

level_subsystem = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actor_subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
editor_subsystem = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
cube_mesh = unreal.load_asset("/Engine/BasicShapes/Cube.Cube")


def spawn(cls, location, rotation=(0, 0, 0), **props):
    """rotation is (roll, pitch, yaw), matching unreal.Rotator."""
    actor = actor_subsystem.spawn_actor_from_class(cls, unreal.Vector(*location), unreal.Rotator(*rotation))
    for key, value in props.items():
        actor.set_editor_property(key, value)
    return actor


def block(location, size, label=None):
    """Static cube with its bottom at location.z. size is in world units."""
    x, y, z = location
    sx, sy, sz = size
    actor = spawn(unreal.StaticMeshActor, (x, y, z + sz / 2))
    actor.get_editor_property("static_mesh_component").set_static_mesh(cube_mesh)
    actor.set_actor_scale3d(unreal.Vector(sx / 100.0, sy / 100.0, sz / 100.0))
    if label:
        actor.set_actor_label(label)
    return actor


def new_map(name, game_mode, floor_size):
    path = f"{MAPS}/{name}"
    if eal.does_asset_exist(path):
        eal.delete_asset(path)
    level_subsystem.new_level(path)

    world = editor_subsystem.get_editor_world()
    world.get_world_settings().set_editor_property("default_game_mode", game_mode)

    block((0, 0, -50), (floor_size, floor_size, 50), "Floor")
    sun = spawn(unreal.DirectionalLight, (0, 0, 2000), (0, -50, 35))
    spawn(unreal.SkyAtmosphere, (0, 0, 0))
    sky = spawn(unreal.SkyLight, (0, 0, 500))
    spawn(unreal.ExponentialHeightFog, (0, 0, 0))
    try:
        sun.get_editor_property("light_component").set_editor_property("atmosphere_sun_light", True)
        sky.get_editor_property("light_component").set_editor_property("real_time_capture", True)
    except Exception as error:  # cosmetic only
        unreal.log_warning(f"Lighting tweak skipped: {error}")

    # AI falls back to straight-line movement if this volume ends up without a brush.
    try:
        nav = spawn(unreal.NavMeshBoundsVolume, (0, 0, 0))
        nav.set_actor_scale3d(unreal.Vector(floor_size / 200.0, floor_size / 200.0, 20.0))
    except Exception as error:
        unreal.log_warning(f"Nav bounds skipped: {error}")
    return world


def cubby(center, facing_x=1, label="Cubby"):
    """Three walls (300 high) around a 300x400 alcove. The open side faces +X (facing_x=1) or -X (-1)."""
    x, y, z = center
    back = x - facing_x * 220
    block((back, y, z), (40, 340, 300), f"{label}_Back")
    block((x, y - 170, z), (440, 40, 300), f"{label}_Left")
    block((x, y + 170, z), (440, 40, 300), f"{label}_Right")
    # Gate goes across the open side.
    return (x + facing_x * 200, y, z + 150)


def pickup(location, pickup_type, amount=1, collectible_id=None, **props):
    actor = spawn(unreal.DriftPickup, location, type=pickup_type, amount=amount, **props)
    if collectible_id:
        actor.set_editor_property("collectible_id", collectible_id)
    return actor


def gate(location, mode=unreal.DriftGateMode.OPEN_PERMANENTLY, color=(0.9, 0.2, 0.2), **props):
    return spawn(unreal.DriftGate, location, mode=mode, color=unreal.LinearColor(*color, 1.0), **props)


# --- Test planet: one challenge per hero ---------------------------------------------------------------------------

new_map("L_Drift_TestPlanet", unreal.DriftGameMode, 8000)
spawn(unreal.DriftLandingPad, (0, 0, 100), pad_id="Main", display_name="Main Pad")
spawn(unreal.DriftTravelBeacon, (-300, 300, 100))
spawn(unreal.DriftCheckpoint, (1200, 0, 120))

# Starter resources
for i in range(5):
    pickup((500 + i * 120, -300, 60), unreal.DriftPickupType.SHARDS, 1)
pickup((500, 300, 60), unreal.DriftPickupType.AMMO, 40, ammo_type=tag("Ammo.Pulse"))
pickup((650, 300, 60), unreal.DriftPickupType.AMMO, 10, ammo_type=tag("Ammo.Rivet"))
pickup((800, 300, 60), unreal.DriftPickupType.AMMO, 40, ammo_type=tag("Ammo.Arc"))

# Kestrel: grapple to the top of a tower
block((-2000, -2000, 0), (500, 500, 700), "GrappleTower")
spawn(unreal.DriftGrapplePoint, (-2000, -1850, 950))
pickup((-2000, -2000, 760), unreal.DriftPickupType.SHARDS, 10, "TestGym_TowerCache")

# Bram: mag-rail up a wall, ground slam through a cracked wall, walk through radiation
block((-2000, 2000, 0), (500, 500, 700), "MagTower")
spawn(unreal.DriftMagRail, (-2000, 1700, 5), end_point=unreal.Vector(0, 300, 800))
pickup((-2000, 2000, 760), unreal.DriftPickupType.DRIVE_PART, 1, "TestGym_DrivePart")

slam_gate = cubby((2000, 2000, 0), facing_x=-1, label="SlamCubby")
spawn(unreal.DriftBreakable, slam_gate, (0, 0, 0)).set_actor_scale3d(unreal.Vector(0.4, 3.0, 3.0))
spawn(unreal.DriftSurvivorPod, (2000, 2000, 10), survivor_id="TestGym_Survivor_A", survivor_name="Dr. Imari Hale")

spawn(unreal.DriftHazardVolume, (0, 2800, 150)).set_actor_scale3d(unreal.Vector(2.0, 1.0, 1.0))
spawn(unreal.DriftSurvivorPod, (0, 2950, 10), survivor_id="TestGym_Survivor_B", survivor_name="Tomas Reyes")

# Sol: vent (per-pawn passage) and energy barrier (phase)
vent_gate = cubby((2000, -2000, 0), facing_x=-1, label="VentCubby")
gate(vent_gate, unreal.DriftGateMode.PER_PAWN_PASSAGE, (0.2, 0.9, 0.8),
     required_tags=tag_container("Traversal.Vent"), locked_message="Vent: too small for most heroes (SOL-9)")
pickup((2000, -2000, 60), unreal.DriftPickupType.SHARDS, 15, "TestGym_VentCache")

phase_gate = cubby((0, -2800, 0), facing_x=1, label="PhaseCubby")
gate(phase_gate, unreal.DriftGateMode.PER_PAWN_PASSAGE, (0.5, 0.3, 1.0),
     required_tags=tag_container("State.Phasing"), locked_message="Energy barrier: phase through it (SOL-9)")
pickup((0, -2800, 60), unreal.DriftPickupType.WEAPON, 1, "TestGym_PulseCache", weapon=pulse)

# Key gate: key is guarded by the enemy arena, gate protects a health cache
pickup((3200, 0, 60), unreal.DriftPickupType.KEY, 1, key=tag("Key.Red"))
key_gate = cubby((1000, -1000, 0), facing_x=1, label="KeyCubby")
gate(key_gate, required_key=tag("Key.Red"))
pickup((1000, -1000, 60), unreal.DriftPickupType.HEALTH, 50)

# Survivor-count gate
survivor_gate = cubby((-1000, 1000, 0), facing_x=1, label="SurvivorCubby")
gate(survivor_gate, color=(1.0, 0.85, 0.6), required_survivors=2)
pickup((-1000, 1000, 60), unreal.DriftPickupType.SHARDS, 25)

# Enemy arena
for i, y in enumerate((-600, 0, 600)):
    spawn(unreal.DriftEnemyCharacter, (3000, y, 120), (0, 0, 180), enemy_data=drone)
spawn(unreal.DriftEnemyCharacter, (3600, 0, 150), (0, 0, 180), enemy_data=brute)
block((2500, -500, 0), (100, 400, 150), "Cover_A")
block((2500, 500, 0), (100, 400, 150), "Cover_B")

level_subsystem.save_current_level()


# --- Tessel stub ----------------------------------------------------------------------------------------------------

new_map("L_Drift_Planet_Tessel", unreal.DriftGameMode, 6000)
spawn(unreal.DriftLandingPad, (0, 0, 100), pad_id="Main", display_name="Terminator Line")
spawn(unreal.DriftTravelBeacon, (-300, 300, 100))
for y in (-500, 500):
    spawn(unreal.DriftEnemyCharacter, (1800, y, 120), (0, 0, 180), enemy_data=drone)
spawn(unreal.DriftSurvivorPod, (2200, 0, 10), survivor_id="Tessel_Survivor_A", survivor_name="Wren Adeyemi")
pickup((2400, 0, 60), unreal.DriftPickupType.DRIVE_PART, 1, "Tessel_DrivePart")
level_subsystem.save_current_level()


# --- Ship hub -------------------------------------------------------------------------------------------------------

new_map("L_Drift_Ship", unreal.DriftHubGameMode, 2000)
spawn(unreal.DriftLandingPad, (0, 0, 100), pad_id="Main", display_name="Hangar")
spawn(unreal.DriftTravelBeacon, (500, -250, 100), destination=planet_gym)
spawn(unreal.DriftTravelBeacon, (500, 250, 100), destination=planet_tessel)
level_subsystem.save_current_level()

# Planet -> map links can only be set once the map assets exist.
for planet, map_name in ((planet_gym, "L_Drift_TestPlanet"), (planet_tessel, "L_Drift_Planet_Tessel")):
    planet.set_editor_property("map", unreal.load_asset(f"{MAPS}/{map_name}"))
    eal.save_loaded_asset(planet)

unreal.log("Driftline assets and maps generated.")
