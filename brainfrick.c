
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <stdint.h>

#include <sys/mman.h>

#include <unistd.h>
#include <fcntl.h>

#define USE_DEBUG 1

#if USE_DEBUG
# define DEBUG(x, ...) ((void)fprintf(stderr, " [DEBUG] " x "\r\n", ## __VA_ARGS__))
#else
# define DEBUG(x, ...) ((void)0)
#endif


#if defined(__GNUC__) && defined(__has_builtin)
# if __has_builtin (__builtin_expect)
#  define unlikely(x) (__builtin_expect ((x), 0))
# else
#  define unlikely(x) (x)
# endif
#else
# define unlikely(x) (x)
#endif

#include "src/lexer.c"
#include "src/insn_stream.c"
#include "src/parse_initial.c"
#include "src/interpreter.c"
#include "src/main.c"

