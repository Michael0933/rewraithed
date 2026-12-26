/* Force-included after prefix.h (cmake/MacOS-game.cmake). The game calls these functions without
 * a declaration, so C assumes an int result. They return none, and WebAssembly stops at the call. */
#ifndef PORT_NATIVE
void LoadAverageShort12();
void LoadAverageCol();
void ExitCriticalSection();
#endif
