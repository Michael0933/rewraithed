# Source fixups for macOS, included by port/fixups.cmake: Linux's, then those for calls that
# work on x86 but stop WebAssembly.
include("${PORT_DIR}/linux/fixups.cmake")
# The calls pass an argument that the function does not have.
game_fixup(Game/LIGHT3D.c FIND "void LIGHT_Restore()" REPLACE "void LIGHT_Restore(LightInfo *lightInfo)")
game_fixup(Game/DEBUG.c FIND "RAZIEL_DebugHurtRaziel(cheat)" REPLACE "RAZIEL_DebugHurtRaziel()")
game_fixup(Game/DEBUG.c FIND "RAZIEL_DebugManaFillUp(cheat)" REPLACE "RAZIEL_DebugManaFillUp()")
# port/fixups.cmake declares an int result, but the function returns none.
game_fixup(Game/STREAM.c FIND "extern int port_daylight_vertex(" REPLACE "extern void port_daylight_vertex(")
# These have no return statement. On x86 the caller finds the inner call's result in EAX.
game_fixup(Game/MCARD/MEMCARD.c
    FIND "    memcard->table->main(memcard->mcmenu, index);"
    REPLACE "    return memcard->table->main(memcard->mcmenu, index);")
game_fixup(Game/MENU/MENUUTIL.c FIND "    FONT_GetStringWidth(text);" REPLACE "    return FONT_GetStringWidth(text);")
game_fixup(Game/PSX/PSX_G2/MAINVM.c FIND "    MainG2(&_appDataVM);" REPLACE "    return MainG2(&_appDataVM);")
