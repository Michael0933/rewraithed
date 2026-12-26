# The game's hand-written MIPS (soul-re's HASM_1.s, HASM_2.s) has C versions in
# port/src/hasm. Their test (port/tests/native/hasm.c) compares them with the
# assembly itself, which tools/hasm2c.py recompiles to C at build time.

find_package(Python3 REQUIRED COMPONENTS Interpreter)

# C-callable routines, as asm_<name>: NAME:ARGS[:ret]
set(HASM_ENTRIES
    MATH3D_racos_S:1:ret
    RotMatrix:2:void
    RotMatrixZYX:2:void
    RotMatrixX:2:void
    RotMatrixY:2:void
    RotMatrixZ:2:void
    ScaleMatrix:2:ret
    rsin:1:ret
    rcos:1:ret
    G2Quat_ToMatrix_S:2:void
    G2Quat_FromMatrix_S:2:void
    G2Quat_FromEuler_S:2:void
    COLLIDE_IntersectLineAndPlane_S:5:ret
    COLLIDE_NearestPointOnLine_S:4:ret
    COLLIDE_NearestPointOnPlane_S:4:void
    BSP_MarkVisibleLeaves_S:3:void
    VM_ProcessVMObjectList_S:2:void
    VM_ProcessVMObjectSetColor_S:2:void
    DRAW_AnimatedModel_S:5:ret
    DRAW_DisplayPolytopeList_S:6:ret
    DRAW_SplitModel_S:6:ret
    PIPE3D_TransformAnimatedInstanceVertices_S:8:ret
)

# Routines only called from other hand-written routines
set(HASM_INTERNAL
    BSP_SphereIntersectsViewVolume_S
    func_80078458
    DRAW_DisplaySubdivPolytope_S
    DRAW_DisplayTFace_S
    DRAW_MFace3_S
)

set(_hasm1 "${SOULRE_DIR}/src/Game/HASM_1.s")
set(_hasm2 "${SOULRE_DIR}/src/Game/HASM_2.s")

set(HASM_REFERENCE "${CMAKE_CURRENT_BINARY_DIR}/generated/hasm_reference.c")
set(_reference_args --gte "${SOULRE_DIR}/include/gte_macros.s" --out "${HASM_REFERENCE}" --extern MATH3D_FastSqrt:1
    --extern DRAW_Zclip_subdiv:3)
foreach(_e IN LISTS HASM_ENTRIES)
    string(REGEX REPLACE ":.*" "" _name "${_e}")
    list(APPEND _reference_args --entry "${_e}:asm_${_name}")
endforeach()
foreach(_f IN LISTS HASM_INTERNAL)
    list(APPEND _reference_args --func ${_f})
endforeach()
add_custom_command(
    OUTPUT "${HASM_REFERENCE}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/generated"
    COMMAND Python3::Interpreter -I "${CMAKE_CURRENT_SOURCE_DIR}/tools/hasm2c.py" ${_reference_args} "${_hasm1}" "${_hasm2}"
    DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/tools/hasm2c.py" "${_hasm1}" "${_hasm2}" "${SOULRE_DIR}/include/gte_macros.s"
    COMMENT "Recompiling soul-re hand-written MIPS to C for its test"
    VERBATIM
)
set_source_files_properties("${HASM_REFERENCE}" PROPERTIES COMPILE_DEFINITIONS PORT_NATIVE GENERATED TRUE)
add_library(rewraithed_hasm_reference STATIC EXCLUDE_FROM_ALL "${HASM_REFERENCE}")
target_link_libraries(rewraithed_hasm_reference PUBLIC psycross)
