#ifndef ASTERION_API_H
#define ASTERION_API_H
#include <stddef.h>
#if defined(_WIN32) && defined(ASTERION_EXPORTS)
#  define ASTERION_PUBLIC __declspec(dllexport)
#elif defined(__GNUC__)
#  define ASTERION_PUBLIC __attribute__((visibility("default")))
#else
#  define ASTERION_PUBLIC
#endif
#ifdef __cplusplus
extern "C" {
#endif

/* All string arguments must be null-terminated ASCII.
   Each reader is immutable. Release exactly once when done with all queries. */
typedef struct AstSystem AstSystem;
ASTERION_PUBLIC AstSystem *ast_open(const char *seed, const char *cell, const char *star);
ASTERION_PUBLIC void ast_close(AstSystem *sys);
ASTERION_PUBLIC int ast_count(const AstSystem *sys);
/* moon = -1 gives star-relative planet AU. Otherwise returns moon AU relative
   to its parent planet. xyz must point to at least three writable doubles.
   Returns 1 on success and 0 on invalid input. */
ASTERION_PUBLIC int ast_position(const AstSystem *sys, int planet, int moon,
                                 double days, double *xyz);
/* Returns biome index 0..8 or -1 on failure. Output is relative height,
   model kelvin and moisture, in that order. */
ASTERION_PUBLIC int ast_surface(const AstSystem *sys, int planet, double lat_deg,
                                double lon_deg, double *values);
/* Query required capacity with out=NULL and cap=0. Size includes trailing NUL.
   Returns 0 for invalid input. Never partially fills a short buffer. */
ASTERION_PUBLIC size_t ast_json(const AstSystem *sys, double days, char *out, size_t cap);
#ifdef __cplusplus
}
#endif
#endif
