// SPDX-FileCopyrightText: 2026 KnightArch
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
// Time zone presets. To add zones see docs/ADDING_TIME_ZONES.md: normally you only append lines
// to a zone array in TimeZones.cpp (and, for a new region, one line in TZ_REGIONS).
#include <Arduino.h>

// Rule for daylight saving time. Only TZ_DST_NONE is implemented today; the field exists so that
// zones with DST can be added later without changing the table layout.
enum TzDstRule : uint8_t { TZ_DST_NONE = 0 };

struct TzZone {
  const char* id;          // stable key, IANA name (saved in flash, also the key for translations)
  const char* name;        // text shown on screen (ASCII, <= 12 characters is best)
  int16_t utcOffsetMin;    // standard offset from UTC, in minutes
  uint8_t dstRule;         // TzDstRule
};

struct TzRegion {
  const char* name;        // text shown on screen
  const TzZone* zones;
  uint8_t count;
};

extern const TzRegion TZ_REGIONS[];
extern const uint8_t TZ_REGION_COUNT;

// Finds a zone by id. When found, *regionOut (optional) receives the region index.
const TzZone* tzFindById(const char* id, int* regionOut = nullptr);
