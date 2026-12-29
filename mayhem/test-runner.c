/* A minimal Lua interpreter with lutf8lib.c linked in and preloaded as "lua-utf8", so the project's own
 * Lua test suites (test.lua, test_compat.lua, test_pm.lua) run against exactly the code under test.
 * Usage: test-runner script.lua. Prints "PASS <script>" only after the whole script ran without error. */
#include <stdio.h>
#include "lua.h"
#include "lualib.h"
#include "lauxlib.h"

int luaopen_lua_utf8(lua_State *L);

int main(int argc, char **argv) {
	if (argc != 2) { fprintf(stderr, "usage: %s script.lua\n", argv[0]); return 2; }
	lua_State *L = luaL_newstate();
	luaL_openlibs(L);
	luaL_requiref(L, "lua-utf8", luaopen_lua_utf8, 0);
	lua_pop(L, 1);
	if (luaL_dofile(L, argv[1]) != 0) {
		fprintf(stderr, "FAIL %s: %s\n", argv[1], lua_tostring(L, -1));
		return 1;
	}
	printf("PASS %s\n", argv[1]);
	lua_close(L);
	return 0;
}
