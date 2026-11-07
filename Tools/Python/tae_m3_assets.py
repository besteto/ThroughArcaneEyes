# Copyright (c) 2026 Helen Allien Poe. See LICENSE.
"""Creates the M3 input asset: IA_Interact, mapped in IMC_Default and assigned on BP_TaePlayerController.

Run headless:
  UnrealEditor-Cmd.exe <project>.uproject -run=pythonscript -script="<this file>" -unattended -nopause -nosplash

IA_Interact is a plain digital action. IMC_Default maps it to E and the gamepad's left face button
through UInputMappingContext.map_key (the deprecated Mappings array is never touched).
ATaePlayerController.InteractAction on the BP_TaePlayerController CDO points at it.

Idempotent: safe to run more than once. The asset, each key mapping and the controller slot are
checked first; anything already in place logs "skipping" and is left alone.
"""

import unreal

INPUT_PATH = "/Game/Character/Input"
IA_NAME = "IA_Interact"
IA_FULL = "{}/{}".format(INPUT_PATH, IA_NAME)
IMC_FULL = "{}/IMC_Default".format(INPUT_PATH)
PC_BP_FULL = "/Game/Character/BP_TaePlayerController"

INTERACT_KEYS = ["E", "Gamepad_FaceButton_Left"]

EAL = unreal.EditorAssetLibrary


def make_interact_action():
    if EAL.does_asset_exist(IA_FULL):
        unreal.log("exists, skipping: {}".format(IA_FULL))
        return EAL.load_asset(IA_FULL)

    tools = unreal.AssetToolsHelpers.get_asset_tools()
    action = tools.create_asset(IA_NAME, INPUT_PATH, unreal.InputAction, unreal.InputAction_Factory())
    if action is None:
        unreal.log_error("failed to create: {}".format(IA_FULL))
        return None
    action.set_editor_property("value_type", unreal.InputActionValueType.BOOLEAN)
    EAL.save_asset(IA_FULL, only_if_is_dirty=False)
    unreal.log("created: {}".format(IA_FULL))
    return action


def map_interact_keys(action):
    imc = EAL.load_asset(IMC_FULL)
    if imc is None:
        unreal.log_error("missing: {}".format(IMC_FULL))
        return

    mapped = set()
    for mapping in imc.get_editor_property("default_key_mappings").get_editor_property("mappings"):
        if mapping.get_editor_property("action") == action:
            mapped.add(str(mapping.get_editor_property("key").get_editor_property("key_name")))

    changed = False
    for key_name in INTERACT_KEYS:
        if key_name in mapped:
            unreal.log("IMC_Default already maps {} to {}, skipping".format(key_name, IA_NAME))
            continue
        key = unreal.Key()
        key.set_editor_property("key_name", key_name)
        imc.map_key(action, key)
        changed = True
        unreal.log("IMC_Default: mapped {} to {}".format(key_name, IA_NAME))

    if changed:
        EAL.save_asset(IMC_FULL, only_if_is_dirty=False)


def assign_on_controller(action):
    bp = EAL.load_asset(PC_BP_FULL)
    if bp is None:
        unreal.log_error("missing: {}".format(PC_BP_FULL))
        return

    cdo = unreal.get_default_object(bp.generated_class())
    if cdo.get_editor_property("interact_action") == action:
        unreal.log("BP_TaePlayerController.InteractAction already set, skipping")
        return

    cdo.set_editor_property("interact_action", action)
    EAL.save_asset(PC_BP_FULL, only_if_is_dirty=False)
    unreal.log("BP_TaePlayerController.InteractAction = {}".format(IA_NAME))


def main():
    action = make_interact_action()
    if action is None:
        return
    map_interact_keys(action)
    assign_on_controller(action)
    unreal.log("M3 assets done")


main()
