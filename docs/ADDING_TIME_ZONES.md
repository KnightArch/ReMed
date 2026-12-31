<!-- SPDX-FileCopyrightText: 2026 KnightArch -->
<!-- SPDX-License-Identifier: AGPL-3.0-or-later -->

# Adding time zones

Time zone presets live in one table, `src/TimeZones.cpp`, so adding zones (even the whole world) never touches the menu code. The *Fuso horario* screen shows one **region** at a time (OK on the first row switches region) and lists its zones.

## Add a zone to an existing region

Append one line to the region's array:

```cpp
static const TzZone Z_BRASIL[] = {
  TZ_ZONE("America/Noronha",   "F. Noronha", -120),
  TZ_ZONE("America/Sao_Paulo", "Brasilia",   -180),
  // new line:
  TZ_ZONE("America/Fortaleza", "Fortaleza",  -180),
};
```

- **id:** the IANA name from the tz database (for example `America/Sao_Paulo`). It is what is saved in flash and the stable key for future translations, so never rename it.
- **name:** the text on screen. ASCII only (no accents until the font update) and about 12 characters, so that it fits next to the offset.
- **offset:** the **standard** UTC offset **in minutes**, negative west of Greenwich (UTC-3 = `-180`, UTC+5:30 = `330`). The firmware accepts offsets from -720 to +840.

## Add a new region

1. Create a new array above the `TZ_REGION_ENTRY` line:
   ```cpp
   static const TzZone Z_PORTUGAL[] = {
     TZ_ZONE("Europe/Lisbon", "Lisboa", 0),
     TZ_ZONE("Atlantic/Azores", "Acores", -60),
   };
   ```
2. Add one line to `TZ_REGIONS[]`:
   ```cpp
   TZ_REGION_ENTRY("Portugal", Z_PORTUGAL),
   ```

`TZ_REGION_COUNT` and the zone counts are computed automatically.

## Daylight saving time (DST)

Not supported yet. Every zone currently uses a fixed offset, which is correct for Brazil (DST was abolished in 2019). `TzZone` already has a `dstRule` field (only `TZ_DST_NONE` exists) so DST rules can be added later without changing existing entries. **Do not add a zone with DST using only its standard offset** unless you accept that the clock will be an hour off for part of the year. Mark such zones with a comment until DST is implemented.

## Tips for a large list

- Keep one region to a few dozen zones, grouped the way users think (country or continent). The list scrolls.
- Group zones that share an offset only if the names matter to the user; otherwise one entry per offset is enough.
- When the language support arrives, `name` and the region label will move to the string tables, keyed by `id`.
- The source of truth is the IANA time zone database: https://www.iana.org/time-zones

## Check your change

1. Build and upload.
2. *Menu > Configuracoes > Hora > Fuso*: change region with OK on the first row, select the zone, and confirm that the home screen clock changes by the expected amount.
3. Confirm the choice survives a power cycle.

A planned GPS module will only **warn** when its position suggests a different zone; it will never change the setting by itself.
