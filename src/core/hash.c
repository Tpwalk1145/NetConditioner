#include "core/hash.h"

#include <string.h>

uint64_t nc_fnv1a_bytes(const void *data, size_t size) {
    const unsigned char *bytes = (const unsigned char *)data;
    uint64_t hash = 14695981039346656037ull;
    size_t index;
    for (index = 0; index < size; index++) {
        hash ^= bytes[index];
        hash *= 1099511628211ull;
    }
    return hash;
}

uint64_t nc_fnv1a_utf8(const char *text) {
    return text ? nc_fnv1a_bytes(text, strlen(text)) : 14695981039346656037ull;
}

uint64_t nc_fnv1a_wide(const wchar_t *text) {
    return text ? nc_fnv1a_bytes(text, wcslen(text) * sizeof(wchar_t)) : 14695981039346656037ull;
}
