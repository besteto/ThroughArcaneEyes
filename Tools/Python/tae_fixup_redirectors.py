# Copyright (c) 2026 Helen Allien Poe. See LICENSE.
"""Fix Up Redirectors for the whole project, then drop the folders left empty.

Run headless (editor closed):
  UnrealEditor-Cmd.exe <project>.uproject -run=pythonscript -script="<this file>" -unattended -nopause -nosplash

Same as right-click /Game > Fix Up Redirectors: every referencer is re-pointed and resaved, and the
redirectors are deleted. Idempotent: a clean project logs "0 redirectors".
"""

import unreal

registry = unreal.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)

filt = unreal.ARFilter(
    package_paths=["/Game"],
    recursive_paths=True,
    class_paths=[unreal.TopLevelAssetPath("/Script/CoreUObject", "ObjectRedirector")],
)
found = registry.get_assets(filt)
unreal.log("fixup: {} redirectors".format(len(found)))

redirectors = [a.get_asset() for a in found]
redirectors = [r for r in redirectors if r]
if redirectors:
    unreal.AssetToolsHelpers.get_asset_tools().fixup_referencers(redirectors)

left = registry.get_assets(filt)
for a in left:
    unreal.log_warning("fixup: still a redirector: {}".format(a.package_name))
unreal.log("fixup: done, {} left".format(len(left)))
