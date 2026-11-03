# Copyright (c) 2026 Helen Allien Poe. See LICENSE.
"""Points the arcane materials at MPC_Arcane, so DA_ArcanePalette is the only place their colours live.

Run headless:
  UnrealEditor-Cmd.exe <project>.uproject -run=pythonscript -script="<this file>" -unattended -nopause -nosplash

M_SpectralEdge: its local VectorParameter (AcraneColor, orange) is swapped for a Collection Parameter
reading MPC_Arcane.SpectralEdge (cyan). The edge colour follows the palette from now on.

M_GridCube_Arcane: was an empty translucent material. It gets a minimal graph: MPC_Arcane.CubeTint
into Base Color and Emissive, constant Opacity.

Idempotent: safe to run more than once. A material already reading the collection is skipped.
"""

import unreal

MATERIALS_PATH = "/Game/Locations/Materials"
MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary

# Must match TaeArcaneParams in Public/Core/TaeArcanePalette.h
SPECTRAL_EDGE = "SpectralEdge"
CUBE_TINT = "CubeTint"
LOCAL_EDGE_PARAM = "AcraneColor"
CUBE_OPACITY = 0.35

OUTPUTS = [
    unreal.MaterialProperty.MP_BASE_COLOR,
    unreal.MaterialProperty.MP_EMISSIVE_COLOR,
    unreal.MaterialProperty.MP_OPACITY,
    unreal.MaterialProperty.MP_OPACITY_MASK,
    unreal.MaterialProperty.MP_METALLIC,
    unreal.MaterialProperty.MP_ROUGHNESS,
    unreal.MaterialProperty.MP_SPECULAR,
    unreal.MaterialProperty.MP_NORMAL,
    unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET,
]


def collect_expressions(material):
    """Every expression reachable from the material outputs - the library has no flat list."""
    found = {}

    def walk(expr):
        if not expr or expr.get_name() in found:
            return
        found[expr.get_name()] = expr
        for child in MEL.get_inputs_for_material_expression(material, expr):
            walk(child)

    # Explicit list: iterating the whole enum hits MP_MAX and crashes the material editor module
    for prop in OUTPUTS:
        walk(MEL.get_material_property_input_node(material, prop))
    return list(found.values())


def make_collection_rgb(material, collection, name, x, y):
    """Collection Parameter masked to RGB, so it drops into float3 inputs like a VectorParameter."""
    param = MEL.create_material_expression(material, unreal.MaterialExpressionCollectionParameter, x, y)
    param.set_editor_property("collection", collection)
    param.set_editor_property("parameter_name", name)
    mask = MEL.create_material_expression(material, unreal.MaterialExpressionComponentMask, x + 200, y)
    for channel, on in (("r", True), ("g", True), ("b", True), ("a", False)):
        mask.set_editor_property(channel, on)
    MEL.connect_material_expressions(param, "", mask, "")
    return mask


def reads_collection(expressions):
    return any(isinstance(e, unreal.MaterialExpressionCollectionParameter) for e in expressions)


def finish(material, path):
    MEL.layout_material_expressions(material)
    MEL.recompile_material(material)
    EAL.save_asset(path, only_if_is_dirty=False)
    unreal.log("re-pointed: {}".format(path))


def repoint_spectral_edge(collection):
    path = "{}/M_SpectralEdge".format(MATERIALS_PATH)
    material = EAL.load_asset(path)
    expressions = collect_expressions(material)
    if reads_collection(expressions):
        unreal.log("already reads MPC_Arcane, skipping: {}".format(path))
        return

    local = [e for e in expressions if isinstance(e, unreal.MaterialExpressionVectorParameter)
             and str(e.get_editor_property("parameter_name")) == LOCAL_EDGE_PARAM]
    if not local:
        unreal.log_error("{} has no {} parameter to replace".format(path, LOCAL_EDGE_PARAM))
        return
    local = local[0]

    replacement = make_collection_rgb(material, collection, SPECTRAL_EDGE, -800, 0)
    rewired = 0
    for consumer in expressions:
        inputs = MEL.get_inputs_for_material_expression(material, consumer)
        names = MEL.get_material_expression_input_names(consumer)
        for index, source in enumerate(inputs):
            if source and source.get_name() == local.get_name():
                MEL.connect_material_expressions(replacement, "", consumer, str(names[index]))
                rewired += 1
    if rewired == 0:
        unreal.log_error("{}: {} feeds nothing, left untouched".format(path, LOCAL_EDGE_PARAM))
        MEL.delete_material_expression(material, replacement)
        return

    MEL.delete_material_expression(material, local)
    finish(material, path)


def build_grid_cube_arcane(collection):
    path = "{}/M_GridCube_Arcane".format(MATERIALS_PATH)
    material = EAL.load_asset(path)
    if reads_collection(collect_expressions(material)):
        unreal.log("already reads MPC_Arcane, skipping: {}".format(path))
        return

    tint = make_collection_rgb(material, collection, CUBE_TINT, -600, 0)
    MEL.connect_material_property(tint, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(tint, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    opacity = MEL.create_material_expression(material, unreal.MaterialExpressionConstant, -400, 200)
    opacity.set_editor_property("r", CUBE_OPACITY)
    MEL.connect_material_property(opacity, "", unreal.MaterialProperty.MP_OPACITY)
    finish(material, path)


collection = EAL.load_asset("{}/MPC_Arcane".format(MATERIALS_PATH))
repoint_spectral_edge(collection)
build_grid_cube_arcane(collection)
