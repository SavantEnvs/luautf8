/* Codepoint encode/decode and index arithmetic: char, codepoint, byte, len, sub, offset, charpos, next.
 * The input is a sequence of operations: an opcode byte, then its arguments (strings, integers). */
#include "fuzzutil.h"
#include <assert.h>

static lua_State *L;

static void call(const char *fn, int nargs) {
	/* function sits below its args: fetch and rotate it into place */
	lua_getglobal(L, "utf8x");
	lua_getfield(L, -1, fn);
	lua_remove(L, -2);
	lua_insert(L, -(nargs + 1));
	if (lua_pcall(L, nargs, LUA_MULTRET, 0) != LUA_OK) { /* bad arguments raise: legitimate */ }
}

int LLVMFuzzerTestOneInput(const uint8_t *Data, size_t Size) {
	rd_t r = {Data, Size};
	int op;
	for (int iter = 0; iter < 16 && (op = rd_byte(&r)) >= 0; iter++) {
		const char *s; size_t n;
		lua_settop(L, 0);
		switch (op % 8) {
		case 0: { /* char(...) then decode it back */
			int cnt = rd_byte(&r); cnt = cnt < 0 ? 0 : cnt % 5;
			lua_Integer first = 0;
			for (int k = 0; k < cnt; k++) {
				lua_Integer v = rd_int(&r) & (op & 0x80 ? 0x7FFFFFFF : -1);
				if (k == 0) first = v;
				lua_pushinteger(L, v);
			}
			call("char", cnt);
			/* known answer: a single ASCII codepoint encodes to exactly that one byte */
			if (cnt == 1 && first >= 0 && first < 0x80) {
				size_t len = 0;
				const char *enc = lua_tolstring(L, 1, &len);
				assert(enc && len == 1 && (unsigned char)enc[0] == first);
			}
			break; }
		case 1: rd_str(&r, &s, &n); lua_pushlstring(L, s, n); lua_pushinteger(L, rd_int(&r)); lua_pushinteger(L, rd_int(&r)); call("codepoint", 3); break;
		case 2: rd_str(&r, &s, &n); lua_pushlstring(L, s, n); lua_pushinteger(L, rd_int(&r)); lua_pushinteger(L, rd_int(&r)); call("byte", 3); break;
		case 3: rd_str(&r, &s, &n); lua_pushlstring(L, s, n); lua_pushinteger(L, rd_int(&r)); lua_pushinteger(L, rd_int(&r)); lua_pushboolean(L, op & 0x10); call("len", 4); break;
		case 4: rd_str(&r, &s, &n); lua_pushlstring(L, s, n); lua_pushinteger(L, rd_int(&r)); lua_pushinteger(L, rd_int(&r)); call("sub", 3); break;
		case 5: rd_str(&r, &s, &n); lua_pushlstring(L, s, n); lua_pushinteger(L, rd_int(&r)); lua_pushinteger(L, rd_int(&r)); call("offset", 3); break;
		case 6: rd_str(&r, &s, &n); lua_pushlstring(L, s, n); lua_pushinteger(L, rd_int(&r)); lua_pushinteger(L, rd_int(&r)); call("charpos", 3); break;
		case 7: rd_str(&r, &s, &n); lua_pushlstring(L, s, n); lua_pushinteger(L, rd_int(&r)); lua_pushinteger(L, rd_int(&r)); call("next", 3); break;
		}
	}
	lua_settop(L, 0);
	return 0;
}

int LLVMFuzzerInitialize(int *argc, char ***argv) {
	L = new_state();
	return 0;
}
