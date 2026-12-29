/* utf8.codes(s, lax): drain the iterator, which decodes the string one character at a time. */
#include "fuzzutil.h"

static lua_State *L;

int LLVMFuzzerTestOneInput(const uint8_t *Data, size_t Size) {
	if (Size == 0) return -1;
	int lax = Data[0] & 1;
	lua_settop(L, 0);
	lua_getglobal(L, "utf8x");
	lua_getfield(L, -1, "codes");
	lua_remove(L, -2);
	lua_pushlstring(L, (const char *)Data + 1, Size - 1);
	lua_pushboolean(L, lax);
	/* codes() returns iterator, state, control (3 values on 5.3+/this lib) */
	if (lua_pcall(L, 2, 3, 0) != LUA_OK) { lua_settop(L, 0); return 0; }
	for (size_t k = 0; k < Size + 2; k++) {
		lua_pushvalue(L, 1); lua_pushvalue(L, 2); lua_pushvalue(L, 3);
		if (lua_pcall(L, 2, 2, 0) != LUA_OK) break; /* invalid UTF-8 raises */
		if (lua_isnil(L, -2)) break;
		lua_copy(L, -2, 3); /* control = position */
		lua_pop(L, 2);
	}
	lua_settop(L, 0);
	return 0;
}

int LLVMFuzzerInitialize(int *argc, char ***argv) {
	L = new_state();
	return 0;
}
