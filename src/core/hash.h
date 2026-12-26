#pragma once

#include <stddef.h>
#include <stdint.h>
#include <wchar.h>

/* Fast non-cryptographic FNV-1a 64-bit hashes. */
uint64_t nc_fnv1a_bytes(const void *data, size_t size);
uint64_t nc_fnv1a_utf8(const char *text);
uint64_t nc_fnv1a_wide(const wchar_t *text);
