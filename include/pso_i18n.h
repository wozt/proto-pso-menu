#ifndef PSO_I18N_H
#define PSO_I18N_H
#include <stdbool.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
bool pso_i18n_utf8(const unsigned char *text);
/* Load key<TAB>value lines into caller-owned count*stride bytes.
 * Unknown/duplicate keys, malformed UTF-8 and oversized rows fail atomically.
 * Missing keys have empty values. Keys must be distinct, nonempty strings. */
bool pso_i18n_load(const char *path,const char *const *keys,size_t count,char *values,size_t stride);
/* Returned pointers borrow the input arrays or key. Keep them alive. */
const char *pso_i18n_lookup(const char *key,const char *const *keys,size_t count,const char *values,const char *fallback,size_t stride);
#ifdef __cplusplus
}
#endif
#endif
