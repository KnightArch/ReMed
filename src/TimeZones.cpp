// SPDX-FileCopyrightText: 2026 KnightArch
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "TimeZones.h"
#include <string.h>

// One line per zone: TZ_ZONE(IANA id, name on screen, standard UTC offset in minutes)
#define TZ_ZONE(id, name, offMin) {id, name, offMin, TZ_DST_NONE}

// ---- Brasil (no daylight saving time since 2019) -----------------------------------
static const TzZone Z_BRASIL[] = {
  TZ_ZONE("America/Noronha",    "F. Noronha", -120),   // UTC-02:00
  TZ_ZONE("America/Sao_Paulo",  "Brasilia",   -180),   // UTC-03:00 (also covers the other UTC-3 states)
  TZ_ZONE("America/Manaus",     "Manaus",     -240),   // UTC-04:00
  TZ_ZONE("America/Rio_Branco", "Acre",       -300),   // UTC-05:00
};

// ---- Add new regions above this line, then list them below -------------------------------
#define TZ_REGION_ENTRY(label, arr) {label, arr, (uint8_t)(sizeof(arr) / sizeof(arr[0]))}

const TzRegion TZ_REGIONS[] = {
  TZ_REGION_ENTRY("Brasil", Z_BRASIL),
};
const uint8_t TZ_REGION_COUNT = sizeof(TZ_REGIONS) / sizeof(TZ_REGIONS[0]);

const TzZone* tzFindById(const char* id, int* regionOut) {
  if (!id || !id[0]) return nullptr;
  for (int r = 0; r < TZ_REGION_COUNT; r++)
    for (int z = 0; z < TZ_REGIONS[r].count; z++)
      if (strcmp(TZ_REGIONS[r].zones[z].id, id) == 0) {
        if (regionOut) *regionOut = r;
        return &TZ_REGIONS[r].zones[z];
      }
  return nullptr;
}
