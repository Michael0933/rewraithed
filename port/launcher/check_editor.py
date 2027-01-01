"""Does Rewraithed Editor start in this Blender? The launcher (editor.c) runs this without a window.
The exit code is the version, as 53 for 5.3. It is 1 if an add-on is off, or does not find its library, its tools or the game's folder."""

import os
import sys
import traceback

import bpy

major, minor = bpy.app.version[:2]
code = major * 10 + int(str(minor)[0])      # 28 for 2.83
if major < 5:
    sys.exit(code)      # too old for the add-ons, and the launcher names the version

try:
    import addon_utils

    for name in ("rewraithed_editor", "rewraithed_viewer"):
        if addon_utils.check(name) != (True, True):
            raise RuntimeError(name + " is off")
        # The player can have other folders in the add-ons' settings. They say nothing about this Blender, and nothing saves this.
        chosen = bpy.context.preferences.addons[name].preferences
        for folder in ("game_dir", "tools_dir", "library_dir"):
            if hasattr(chosen, folder):
                setattr(chosen, folder, "")
    editor, viewer = sys.modules["rewraithed_editor"], sys.modules["rewraithed_viewer"]
    scene = viewer._library("scene")        # refuses a library of another version
    settings = editor._room_settings()
    scripts = os.path.join(os.path.abspath(os.environ["BLENDER_SYSTEM_SCRIPTS"]), "")
    for module in (editor, viewer, scene, settings):
        if not os.path.abspath(module.__file__).startswith(scripts):
            raise RuntimeError(module.__file__ + " is not the launcher's")
    game = os.path.dirname(os.path.dirname(os.path.dirname(scripts)))
    for folder in (editor._game_dir(), viewer._game_dir()):
        if os.path.abspath(folder) != game:
            raise RuntimeError(folder + " is not the game's folder")
    if not os.path.abspath(bpy.utils.user_resource("CONFIG")).startswith(os.path.join(game, "editor", "user", "")):
        raise RuntimeError("the settings are in " + bpy.utils.user_resource("CONFIG"))
    print("Rewraithed Editor starts, version %d.%d.%d" % viewer.bl_info["version"])
except Exception:
    traceback.print_exc()
    code = 1
sys.exit(code)
