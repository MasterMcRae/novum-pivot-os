# Embedded Lua 5.4 (MIT). Only the core + safe standard libraries are compiled;
# the host binary (lua.c) and the compiler (luac.c) are not part of the tree.
set(NP_LUA_DIR "${CMAKE_CURRENT_LIST_DIR}/../../../third_party/lua")

idf_component_register(
    SRCS "${NP_LUA_DIR}/lapi.c" "${NP_LUA_DIR}/lauxlib.c" "${NP_LUA_DIR}/lbaselib.c"
         "${NP_LUA_DIR}/lcode.c" "${NP_LUA_DIR}/lcorolib.c" "${NP_LUA_DIR}/lctype.c"
         "${NP_LUA_DIR}/ldblib.c" "${NP_LUA_DIR}/ldebug.c" "${NP_LUA_DIR}/ldo.c"
         "${NP_LUA_DIR}/ldump.c" "${NP_LUA_DIR}/lfunc.c" "${NP_LUA_DIR}/lgc.c"
         "${NP_LUA_DIR}/linit.c" "${NP_LUA_DIR}/liolib.c" "${NP_LUA_DIR}/llex.c"
         "${NP_LUA_DIR}/lmathlib.c" "${NP_LUA_DIR}/lmem.c" "${NP_LUA_DIR}/loadlib.c"
         "${NP_LUA_DIR}/lobject.c" "${NP_LUA_DIR}/lopcodes.c" "${NP_LUA_DIR}/loslib.c"
         "${NP_LUA_DIR}/lparser.c" "${NP_LUA_DIR}/lstate.c" "${NP_LUA_DIR}/lstring.c"
         "${NP_LUA_DIR}/lstrlib.c" "${NP_LUA_DIR}/ltable.c" "${NP_LUA_DIR}/ltablib.c"
         "${NP_LUA_DIR}/ltm.c" "${NP_LUA_DIR}/lundump.c" "${NP_LUA_DIR}/lutf8lib.c"
         "${NP_LUA_DIR}/lvm.c" "${NP_LUA_DIR}/lzio.c"
    INCLUDE_DIRS "${NP_LUA_DIR}"
    # no io/os at runtime: the sandbox removes them, and LUA_USE_POSIX is for
    # the printf/strtod variants the core relies on.
    REQUIRES vfs)
