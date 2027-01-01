# The add-ons of Rewraithed Editor go into the launcher as one zip. port/launcher/editor.c
# unpacks it as the folder that Blender knows as BLENDER_SYSTEM_SCRIPTS.
set(EDITOR_PLUGIN_ROOT "${CMAKE_CURRENT_LIST_DIR}/..")

# puts the zip into a program: port/res/launcher.rc on Windows, else a resource of Qt
function(editor_plugin target)
    set(folder "${CMAKE_CURRENT_BINARY_DIR}/editor_plugin")
    set(zip "${folder}/rewraithed_editor.zip")

    if(NOT TARGET editor_plugin)
        set(template startup/bl_app_templates_system/rewraithed)
        set(to addons ${template} viewer leveldump)
        set(from blender/rewraithed_*.py blender/app_template/rewraithed/*.py viewer/*.py leveldump/*.py)
        set(splash "${EDITOR_PLUGIN_ROOT}/art/editor_splash.png")
        set(license "${EDITOR_PLUGIN_ROOT}/editor/LICENSE")
        set(check "${EDITOR_PLUGIN_ROOT}/port/launcher/check_editor.py")
        set(inputs "${splash}" "${license}" "${check}")
        foreach(part pattern IN ZIP_LISTS to from)
            file(GLOB sources CONFIGURE_DEPENDS "${EDITOR_PLUGIN_ROOT}/editor/${pattern}")
            list(APPEND inputs ${sources})
            list(APPEND copies COMMAND "${CMAKE_COMMAND}" -E make_directory "${folder}/files/${part}"
                COMMAND "${CMAKE_COMMAND}" -E copy ${sources} "${folder}/files/${part}")
        endforeach()
        add_custom_command(
            OUTPUT "${zip}"
            COMMAND "${CMAKE_COMMAND}" -E rm -rf "${folder}/files"
            ${copies}
            COMMAND "${CMAKE_COMMAND}" -E copy "${splash}" "${folder}/files/${template}/splash.png"
            # empty: with it, Blender keeps the theme and the keys of this template in a file of their own
            COMMAND "${CMAKE_COMMAND}" -E touch "${folder}/files/${template}/userpref.blend"
            COMMAND "${CMAKE_COMMAND}" -E copy "${license}" "${check}" "${folder}/files"
            COMMAND "${CMAKE_COMMAND}" -E chdir "${folder}/files"
                "${CMAKE_COMMAND}" -E tar cf "${zip}" --format=zip addons startup viewer leveldump LICENSE check_editor.py
            DEPENDS ${inputs}
            COMMENT "Packing the editor's add-ons"
            VERBATIM
        )
        add_custom_target(editor_plugin DEPENDS "${zip}")
    endif()

    add_dependencies(${target} editor_plugin)

    if(WIN32)
        set_property(SOURCE "${PORT_DIR}/res/launcher.rc" PROPERTY OBJECT_DEPENDS "${zip}")
        target_include_directories(${target} PRIVATE "${folder}")
    else()
        qt_add_resources(${target} rewraithed_editor PREFIX "/" BASE "${folder}" FILES "${zip}")
    endif()
endfunction()
