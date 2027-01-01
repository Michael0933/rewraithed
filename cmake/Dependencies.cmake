# Third-party libraries fetched at configure time and linked statically.
include(FetchContent)

set(FETCHCONTENT_QUIET OFF)

# --- SDL2 -------------------------------------------------------------------
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON  CACHE BOOL "" FORCE)
set(SDL_TEST   OFF CACHE BOOL "" FORCE)
FetchContent_Declare(SDL2
    URL https://github.com/libsdl-org/SDL/releases/download/release-2.30.9/SDL2-2.30.9.tar.gz
    URL_HASH SHA256=24b574f71c87a763f50704bbb630cbe38298d544a1f890f099a4696b1d6beba4
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

# --- OpenAL Soft ------------------------------------------------------------
set(LIBTYPE STATIC CACHE STRING "" FORCE)
set(ALSOFT_UTILS        OFF CACHE BOOL "" FORCE)
set(ALSOFT_EXAMPLES     OFF CACHE BOOL "" FORCE)
set(ALSOFT_TESTS        OFF CACHE BOOL "" FORCE)
set(ALSOFT_INSTALL      OFF CACHE BOOL "" FORCE)
set(ALSOFT_INSTALL_CONFIG    OFF CACHE BOOL "" FORCE)
set(ALSOFT_INSTALL_HRTF_DATA OFF CACHE BOOL "" FORCE)
set(ALSOFT_INSTALL_AMBDEC_PRESETS OFF CACHE BOOL "" FORCE)
set(ALSOFT_INSTALL_EXAMPLES  OFF CACHE BOOL "" FORCE)
set(ALSOFT_INSTALL_UTILS     OFF CACHE BOOL "" FORCE)
FetchContent_Declare(openal
    URL https://github.com/kcat/openal-soft/archive/refs/tags/1.24.1.tar.gz
    URL_HASH SHA256=e1b6ec960e00bfed3d480330274b0f102dc10e4ae0dbb70fd9db80d6978165b1
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

# --- pl_mpeg (MIT): MPEG-1 video of the Dreamcast movies (port/src/dc_movies.c)
FetchContent_Declare(pl_mpeg
    URL https://github.com/phoboslab/pl_mpeg/archive/c871f2be022ece7ef4f64230b4fb8e1fb9eb6023.tar.gz
    URL_HASH SHA256=7caee5a96118afde256146556f3f207b41d85b8c4f55fa5fb6b4759b06470fd1
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

# --- stb_vorbis (public domain): the sound of the voices in another language (port/src/voices.c)
FetchContent_Declare(stb_vorbis
    URL https://raw.githubusercontent.com/nothings/stb/033efa1bcb750136ac98e997d53833b758e0089b/stb_vorbis.c
    URL_HASH SHA256=97a8febc738e6a29fafc8d8bc557c7f17ad3db7ba6544485f59395cc6008b764
    DOWNLOAD_NO_EXTRACT TRUE
)

FetchContent_MakeAvailable(SDL2 openal pl_mpeg stb_vorbis)

# OpenAL Soft in a 32-bit build: a 64-bit shift in a branch that is not
# compiled in (C4293), and a signed limit compared with an unsigned (C4018).
if(MSVC)
    target_compile_options(OpenAL PRIVATE /wd4293 /wd4018)
else()
    # GCC's list for the two libraries is long and changes with its version.
    set_property(TARGET SDL2-static OpenAL APPEND PROPERTY COMPILE_OPTIONS -w)
endif()
