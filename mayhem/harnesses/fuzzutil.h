#ifndef MAYHEM_FUZZUTIL_H
#define MAYHEM_FUZZUTIL_H
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "lua.h"
#include "lualib.h"
#include "lauxlib.h"

/* lutf8lib.c is compiled with -Dluaopen_utf8=luaopen_lua_utf8 so it cannot clash with Lua 5.4's own */
int luaopen_lua_utf8(lua_State *L);

typedef struct { const uint8_t *p; size_t n; } rd_t;

static inline int rd_byte(rd_t *r) {
	if (r->n == 0) return -1;
	r->n--;
	return *r->p++;
}

/* A string argument: a length byte (mod remaining+1), then that many bytes. */
static inline void rd_str(rd_t *r, const char **s, size_t *len) {
	size_t want = 0;
	int b = rd_byte(r);
	if (b >= 0) want = (size_t)b % (r->n + 1);
	*s = (const char *)r->p;
	*len = want;
	r->p += want;
	r->n -= want;
}

/* An integer argument: small signed value (most common), or a full 64-bit one. */
static inline lua_Integer rd_int(rd_t *r) {
	int b = rd_byte(r);
	if (b < 0) return 0;
	if (b < 0xE0) return (lua_Integer)(int8_t)b;
	if (b < 0xF0) {
		int hi = rd_byte(r), lo = rd_byte(r);
		return (lua_Integer)(int16_t)(((hi < 0 ? 0 : hi) << 8) | (lo < 0 ? 0 : lo));
	}
	uint64_t v = 0;
	for (int k = 0; k < 8; k++) {
		int c = rd_byte(r);
		v |= (uint64_t)(c < 0 ? 0 : c) << (8 * k);
	}
	return (lua_Integer)v;
}

static inline lua_State *new_state(void) {
	lua_State *L = luaL_newstate();
	luaL_openlibs(L);
	luaL_requiref(L, "lua-utf8", luaopen_lua_utf8, 0);
	lua_setglobal(L, "utf8x");
	return L;
}

/* Calls utf8x.<name> with the n values already pushed above the function slot; errors are legitimate
 * (bad arguments raise), so a protected call is used and its result is discarded. */
#endif
