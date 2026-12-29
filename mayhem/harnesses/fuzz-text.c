/* Case mapping, width tables and string editing: lower upper title fold reverse escape ncasecmp
 * insert remove width widthindex widthlimit. The input is a sequence of operations. */
#include "fuzzutil.h"

static lua_State *L;

static void call(const char *fn, int nargs) {
	lua_getglobal(L, "utf8x");
	lua_getfield(L, -1, fn);
	lua_remove(L, -2);
	lua_insert(L, -(nargs + 1));
	if (lua_pcall(L, nargs, LUA_MULTRET, 0) != LUA_OK) { /* bad arguments raise: legitimate */ }
}

static void push_str(rd_t *r) {
	const char *s; size_t n;
	rd_str(r, &s, &n);
	lua_pushlstring(L, s, n);
}

int LLVMFuzzerTestOneInput(const uint8_t *Data, size_t Size) {
	rd_t r = {Data, Size};
	int op;
	for (int iter = 0; iter < 16 && (op = rd_byte(&r)) >= 0; iter++) {
		lua_settop(L, 0);
		switch (op % 13) {
		case 0: push_str(&r); call("lower", 1); break;
		case 1: push_str(&r); call("upper", 1); break;
		case 2: push_str(&r); call("title", 1); break;
		case 3: push_str(&r); call("fold", 1); break;
		case 4: push_str(&r); call("reverse", 1); break;
		case 5: push_str(&r); call("escape", 1); break;
		case 6: push_str(&r); push_str(&r); call("ncasecmp", 2); break;
		case 7: push_str(&r); lua_pushinteger(L, rd_int(&r)); push_str(&r); call("insert", 3); break;
		case 8: push_str(&r); lua_pushinteger(L, rd_int(&r)); lua_pushinteger(L, rd_int(&r)); call("remove", 3); break;
		case 9: push_str(&r); lua_pushboolean(L, op & 0x40); call("width", 2); break;
		case 10: push_str(&r); lua_pushinteger(L, rd_int(&r)); lua_pushboolean(L, op & 0x40); call("widthindex", 3); break;
		case 11: push_str(&r); lua_pushinteger(L, rd_int(&r)); lua_pushboolean(L, op & 0x40); call("widthlimit", 3); break;
		case 12: push_str(&r); lua_pushinteger(L, rd_int(&r)); call("insert", 2); break;
		}
	}
	lua_settop(L, 0);
	return 0;
}

int LLVMFuzzerInitialize(int *argc, char ***argv) {
	L = new_state();
	return 0;
}
