set(CMAKE_CXX_STANDARD 17)
find_package(Qt6 REQUIRED COMPONENTS Widgets Network)
find_package(PkgConfig REQUIRED)
pkg_check_modules(ARCHIVE REQUIRED IMPORTED_TARGET libarchive)
require_linux_abi(8 x86_64)

add_library(settings STATIC
    "${PORT_DIR}/shared/settings.c"
    "${PORT_DIR}/shared/dc_disc.c"
    "${PORT_DIR}/shared/proto_disc.c"
    "${PORT_DIR}/shared/proto_areas.c"
    "${PORT_DIR}/shared/proto_convert.c"
    "${PORT_DIR}/shared/pc_disc.c"
    "${PORT_DIR}/shared/mod_list.c"
    "${PORT_DIR}/shared/mod_folders.c"
    "${PORT_DIR}/shared/sr2_disc.c"
    "${PORT_DIR}/shared/lost_levels.c"
    "${PORT_DIR}/shared/settings_linux.c"
    "${PORT_DIR}/src/native/disc_folder_linux.c"
    "${PORT_DIR}/src/native/content_linux.c"
    "${PORT_DIR}/src/native/archive_linux.c"
)
target_compile_definitions(settings PRIVATE _FILE_OFFSET_BITS=64)
if(PORT_MPEG2_ROOT)
    target_compile_definitions(settings PRIVATE PORT_MPEG2)
endif()
target_include_directories(settings PUBLIC "${PORT_DIR}/shared" "${PORT_DIR}/launcher")
target_link_libraries(settings PUBLIC SDL2-static PRIVATE PkgConfig::ARCHIVE)
target_compile_options(settings PRIVATE -include "${PORT_DIR}/include/port/linux_crt.h")

# The Windows launcher's own sources, on the Win32 calls win32_qt.cpp provides.
# update.c installs Windows releases, so win32_qt.cpp stands in for it.
file(GLOB launcher_sources CONFIGURE_DEPENDS "${PORT_DIR}/launcher/*.c")
list(REMOVE_ITEM launcher_sources "${PORT_DIR}/launcher/update.c")
add_library(launcher_qt OBJECT ${launcher_sources} win32_qt.cpp)
set_property(TARGET launcher_qt PROPERTY C_STANDARD 11)
target_include_directories(launcher_qt PUBLIC win32 "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_definitions(launcher_qt PUBLIC UNICODE _UNICODE REWRAITHED_VERSION=L"${REWRAITHED_VERSION}")
target_link_libraries(launcher_qt PUBLIC settings Qt6::Widgets Qt6::Network)

add_executable(rewraithed-launcher main.cpp)
set_target_properties(rewraithed-launcher PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
target_link_libraries(rewraithed-launcher PRIVATE launcher_qt)
qt_add_resources(rewraithed-launcher launcher_art
    PREFIX "/"
    BASE "${PROJECT_SOURCE_DIR}/art"
    FILES "${PROJECT_SOURCE_DIR}/art/rewraithed-launcher.ico"
)
