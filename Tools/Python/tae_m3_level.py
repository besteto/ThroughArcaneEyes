# Copyright (c) 2026 Helen Allien Poe. See LICENSE.
"""M3 editor steps 1, 2 and 4: BP_Sapling, a guaranteed sapling spawner in WorldNull, M_ArcaneSilhouette.

Run headless:
  UnrealEditor-Cmd.exe <project>.uproject -run=pythonscript -script="<this file>" -unattended -nopause -nosplash

BP_Sapling: thin subclass of ATaeSapling with a placeholder cone mesh.

WorldNull: one ATaeInteractableSpawner with one ATaeInteractableSpawnPoint whose GuaranteedClass is
BP_Sapling, so the single broken path always has a sapling. The point sits on the floor under
POINT_XY.

M_ArcaneSilhouette: post-process material. Where CustomStencil == TaeArcaneStencil::Target and the
custom depth is behind the scene depth, the scene is tinted with MPC_Arcane.SpectralEdge. It is added
to the level's only post-process volume, the one UTaeArcaneSubsystem fades with ArcaneBlendAlpha, so
it shows in Arcane Vision only.

Idempotent: anything already in place logs "skipping" and is left alone.
"""

import unreal

EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary

SAPLING_DIR = "/Game/World"
SAPLING_NAME = "BP_Sapling"
SAPLING_FULL = "{}/{}".format(SAPLING_DIR, SAPLING_NAME)
SAPLING_MESH = "/Engine/BasicShapes/Cone"
SAPLING_SCALE = unreal.Vector(0.3, 0.3, 0.5)

MATERIALS_DIR = "/Game/Locations/Materials"
SILHOUETTE_NAME = "M_ArcaneSilhouette"
SILHOUETTE_FULL = "{}/{}".format(MATERIALS_DIR, SILHOUETTE_NAME)
MPC_FULL = "{}/MPC_Arcane".format(MATERIALS_DIR)

# Must match TaeArcaneStencil::Target and TaeArcaneParams::SpectralEdge
STENCIL_TARGET = 1.0
SPECTRAL_EDGE = "SpectralEdge"
GLOW_INTENSITY = 4.0
GLOW_OPACITY = 0.6
# 1 / cm of depth gap over which the glow fades in, so surfaces touching the target don't flicker
DEPTH_FADE = 0.05

MAP = "/Game/Maps/WorldNull"
SPAWNER_LABEL = "SaplingSpawner"
POINT_LABEL = "SaplingPoint_1"
# On the starting island, behind the player start, so the first look in Arcane has to find it
POINT_XY = (-2500.0, -3300.0)
POINT_LIFT = 30.0


# ---------- BP_Sapling ----------

def make_sapling_blueprint():
    if EAL.does_asset_exist(SAPLING_FULL):
        unreal.log("exists, skipping: {}".format(SAPLING_FULL))
        return EAL.load_asset(SAPLING_FULL)

    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", unreal.TaeSapling)
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    bp = tools.create_asset(SAPLING_NAME, SAPLING_DIR, unreal.Blueprint, factory)
    if bp is None:
        unreal.log_error("failed to create: {}".format(SAPLING_FULL))
        return None

    cdo = unreal.get_default_object(bp.generated_class())
    mesh = cdo.get_editor_property("mesh")
    mesh.set_editor_property("static_mesh", EAL.load_asset(SAPLING_MESH))
    mesh.set_editor_property("relative_scale3d", SAPLING_SCALE)
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    EAL.save_asset(SAPLING_FULL, only_if_is_dirty=False)
    unreal.log("created: {}".format(SAPLING_FULL))
    return bp


# ---------- M_ArcaneSilhouette ----------

def scene_texture(material, texture_id, x, y):
    tex = MEL.create_material_expression(material, unreal.MaterialExpressionSceneTexture, x, y)
    tex.set_editor_property("scene_texture_id", texture_id)
    return tex


def mask(material, source, x, y, rgb):
    m = MEL.create_material_expression(material, unreal.MaterialExpressionComponentMask, x, y)
    for channel, on in (("r", True), ("g", rgb), ("b", rgb), ("a", False)):
        m.set_editor_property(channel, on)
    MEL.connect_material_expressions(source, "Color" if isinstance(source, unreal.MaterialExpressionSceneTexture) else "", m, "")
    return m


def node(material, cls, x, y, inputs, **props):
    n = MEL.create_material_expression(material, cls, x, y)
    for key, value in props.items():
        n.set_editor_property(key, value)
    for pin, source in inputs.items():
        MEL.connect_material_expressions(source, "", n, pin)
    return n


def make_silhouette_material():
    if EAL.does_asset_exist(SILHOUETTE_FULL):
        unreal.log("exists, skipping: {}".format(SILHOUETTE_FULL))
        return EAL.load_asset(SILHOUETTE_FULL)

    tools = unreal.AssetToolsHelpers.get_asset_tools()
    material = tools.create_asset(SILHOUETTE_NAME, MATERIALS_DIR, unreal.Material, unreal.MaterialFactoryNew())
    material.set_editor_property("material_domain", unreal.MaterialDomain.MD_POST_PROCESS)
    material.set_editor_property("blendable_location", unreal.BlendableLocation.BL_SCENE_COLOR_BEFORE_BLOOM)

    ids = unreal.SceneTextureId
    # Stencil gate: 1 where CustomStencil == Target, falling to 0 one step away
    stencil = mask(material, scene_texture(material, ids.PPI_CUSTOM_STENCIL, -1400, -300), -1200, -300, False)
    off_target = node(material, unreal.MaterialExpressionSubtract, -1000, -300, {"A": stencil}, const_b=STENCIL_TARGET)
    distance = node(material, unreal.MaterialExpressionAbs, -850, -300, {"": off_target})
    on_target = node(material, unreal.MaterialExpressionOneMinus, -700, -300, {"": distance})
    stencil_gate = node(material, unreal.MaterialExpressionSaturate, -550, -300, {"": on_target})

    # Occlusion gate: 1 where the target sits behind the visible surface
    custom_depth = mask(material, scene_texture(material, ids.PPI_CUSTOM_DEPTH, -1400, 0), -1200, 0, False)
    scene_depth = mask(material, scene_texture(material, ids.PPI_SCENE_DEPTH, -1400, 200), -1200, 200, False)
    gap = node(material, unreal.MaterialExpressionSubtract, -1000, 100, {"A": custom_depth, "B": scene_depth})
    scaled_gap = node(material, unreal.MaterialExpressionMultiply, -850, 100, {"A": gap}, const_b=DEPTH_FADE)
    occluded = node(material, unreal.MaterialExpressionSaturate, -700, 100, {"": scaled_gap})

    gate = node(material, unreal.MaterialExpressionMultiply, -400, -100, {"A": stencil_gate, "B": occluded})
    alpha = node(material, unreal.MaterialExpressionMultiply, -250, -100, {"A": gate}, const_b=GLOW_OPACITY)

    edge_param = MEL.create_material_expression(material, unreal.MaterialExpressionCollectionParameter, -1000, 400)
    edge_param.set_editor_property("collection", EAL.load_asset(MPC_FULL))
    edge_param.set_editor_property("parameter_name", SPECTRAL_EDGE)
    edge_rgb = mask(material, edge_param, -800, 400, True)
    glow = node(material, unreal.MaterialExpressionMultiply, -600, 400, {"A": edge_rgb}, const_b=GLOW_INTENSITY)

    scene = mask(material, scene_texture(material, ids.PPI_POST_PROCESS_INPUT0, -800, 600), -600, 600, True)
    result = node(material, unreal.MaterialExpressionLinearInterpolate, -100, 200, {"A": scene, "B": glow, "Alpha": alpha})
    MEL.connect_material_property(result, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    MEL.layout_material_expressions(material)
    MEL.recompile_material(material)
    EAL.save_asset(SILHOUETTE_FULL, only_if_is_dirty=False)
    unreal.log("created: {}".format(SILHOUETTE_FULL))
    return material


# ---------- WorldNull ----------

def find_actor(actors, label):
    for actor in actors:
        if actor.get_actor_label() == label:
            return actor
    return None


def ground_under(actors, x, y):
    """Top of the highest floor or grid cube under (x, y). Bounds, not a trace: a commandlet's editor
    world has no physics scene, so line traces never hit."""
    best = None
    for actor in actors:
        if not isinstance(actor, (unreal.StaticMeshActor, unreal.TaeGridCube)):
            continue
        origin, extent = actor.get_actor_bounds(True)
        if extent.x <= 0 or abs(x - origin.x) > extent.x or abs(y - origin.y) > extent.y:
            continue
        top = origin.z + extent.z
        if best is None or top > best[0]:
            best = (top, actor.get_actor_label())
    if best:
        unreal.log("ground at ({}, {}): z={:.0f} on {}".format(x, y, best[0], best[1]))
    return best[0] if best else None


def place_sapling_spawner(sapling_bp):
    actors_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    actors = actors_sub.get_all_level_actors()
    if find_actor(actors, SPAWNER_LABEL):
        unreal.log("{} exists, skipping".format(SPAWNER_LABEL))
        return False

    ground = ground_under(actors, *POINT_XY)
    if ground is None:
        unreal.log_error("no ground under {}, sapling point not placed".format(POINT_XY))
        return False

    location = unreal.Vector(POINT_XY[0], POINT_XY[1], ground + POINT_LIFT)
    point = actors_sub.spawn_actor_from_class(unreal.TaeInteractableSpawnPoint, location)
    point.set_actor_label(POINT_LABEL)
    point.set_editor_property("guaranteed_class", sapling_bp.generated_class())

    spawner = actors_sub.spawn_actor_from_class(unreal.TaeInteractableSpawner, location)
    spawner.set_actor_label(SPAWNER_LABEL)
    spawner.set_editor_property("spawn_points", [point])
    unreal.log("placed {} and {} at {}".format(SPAWNER_LABEL, POINT_LABEL, location))
    return True


def add_silhouette_blendable(material):
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
    volumes = [a for a in actors if isinstance(a, unreal.PostProcessVolume)]
    if len(volumes) != 1:
        unreal.log_error("expected one post-process volume in {}, found {}".format(MAP, len(volumes)))
        return False

    volume = volumes[0]
    settings = volume.get_editor_property("settings")
    blendables = settings.get_editor_property("weighted_blendables")
    entries = list(blendables.get_editor_property("array"))
    if any(e.get_editor_property("object") == material for e in entries):
        unreal.log("{} already a blendable, skipping".format(SILHOUETTE_NAME))
        return False

    entry = unreal.WeightedBlendable()
    entry.set_editor_property("weight", 1.0)
    entry.set_editor_property("object", material)
    entries.append(entry)
    blendables.set_editor_property("array", entries)
    settings.set_editor_property("weighted_blendables", blendables)
    volume.set_editor_property("settings", settings)
    unreal.log("added {} to {}".format(SILHOUETTE_NAME, volume.get_actor_label()))
    return True


def main():
    sapling_bp = make_sapling_blueprint()
    material = make_silhouette_material()
    if sapling_bp is None or material is None:
        return

    unreal.EditorLoadingAndSavingUtils.load_map(MAP)
    changed = place_sapling_spawner(sapling_bp)
    changed = add_silhouette_blendable(material) or changed
    if changed:
        unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()
        unreal.log("saved {}".format(MAP))
    unreal.log("M3 level steps done")


main()
