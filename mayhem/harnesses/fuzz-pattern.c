/* The UTF-8 aware Lua pattern matcher: find, match, gmatch, gsub (string / table / function replacement). */
#include "fuzzutil.h"

static lua_State *L;

static void call(const char *fn, int nargs, int nres) {
	lua_getglobal(L, "utf8x");
	lua_getfield(L, -1, fn);
	lua_remove(L, -2);
	lua_insert(L, -(nargs + 1));
	if (lua_pcall(L, nargs, nres, 0) != LUA_OK) { /* malformed patterns raise: legitimate */ }
}

int LLVMFuzzerTestOneInput(const uint8_t *Data, size_t Size) {
	rd_t r = {Data, Size};
	const char *s, *p, *rep; size_t sn, pn, rn;
	int mode = rd_byte(&r);
	if (mode < 0) return -1;
	rd_str(&r, &s, &sn);
	rd_str(&r, &p, &pn);
	rd_str(&r, &rep, &rn);
	lua_Integer init = rd_int(&r);

	lua_settop(L, 0);
	lua_pushlstring(L, s, sn); lua_pushlstring(L, p, pn); lua_pushinteger(L, init); lua_pushboolean(L, mode & 1);
	call("find", 4, LUA_MULTRET);
	lua_settop(L, 0);
	lua_pushlstring(L, s, sn); lua_pushlstring(L, p, pn); lua_pushinteger(L, init);
	call("match", 3, LUA_MULTRET);
	lua_settop(L, 0);

	/* gsub: replacement kind from the mode byte */
	lua_pushlstring(L, s, sn); lua_pushlstring(L, p, pn);
	switch ((mode >> 1) & 3) {
	case 0: lua_pushlstring(L, rep, rn); break;
	case 1: lua_newtable(L); lua_pushlstring(L, rep, rn); lua_setfield(L, -2, "a"); break;
	case 2: lua_getglobal(L, "identity"); break;
	case 3: lua_getglobal(L, "dropall"); break;
	}
	lua_pushinteger(L, rd_int(&r));
	call("gsub", 4, LUA_MULTRET);
	lua_settop(L, 0);

	/* gmatch: drain the iterator */
	lua_pushlstring(L, s, sn); lua_pushlstring(L, p, pn);
	call("gmatch", 2, 1);
	if (lua_isfunction(L, 1)) {
		for (size_t k = 0; k < sn + 2; k++) {
			lua_pushvalue(L, 1);
			if (lua_pcall(L, 0, 1, 0) != LUA_OK) break;
			int done = lua_isnil(L, -1);
			lua_pop(L, 1);
			if (done) break;
		}
	}
	lua_settop(L, 0);
	return 0;
}

int LLVMFuzzerInitialize(int *argc, char ***argv) {
	L = new_state();
	luaL_dostring(L, "function identity(...) return (...) end function dropall(...) return nil end");
	return 0;
}
