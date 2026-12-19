#pragma once
// ---------------------------------------------------------------------------
// abyss/version.h — AbyssEngine versioning (yyyy.mm)
// ---------------------------------------------------------------------------

#define ABYSS_VERSION_YEAR   2026
#define ABYSS_VERSION_MONTH  12

#define ABYSS_VERSION_STRING  "2026.12"
#define ABYSS_VERSION_FULL    "AbyssEngine 2026.12"

// Compile-time check: year/month are sane.
static_assert(ABYSS_VERSION_YEAR >= 2020, "AbyssEngine version year out of range");
static_assert(ABYSS_VERSION_MONTH >= 1 && ABYSS_VERSION_MONTH <= 12, "AbyssEngine version month out of range");