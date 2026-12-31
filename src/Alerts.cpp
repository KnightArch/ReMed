// SPDX-FileCopyrightText: 2026 KnightArch
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Alerts.h"

bool Alerts::occurrence(const Med& m, int tzMin, uint32_t nowUtc, int dayOffset, uint32_t& out) {
  int64_t localNow = (int64_t)nowUtc + (int64_t)tzMin * 60;
  int64_t day = localNow / 86400 + dayOffset;
  int wd = (int)((day + 4) % 7);                 // epoch day 0 was a Thursday; 0 = Sunday
  if (!(m.days & (1 << wd))) return false;
  int64_t schedLocal = day * 86400 + m.hour * 3600 + m.minute * 60;
  out = (uint32_t)(schedLocal - (int64_t)tzMin * 60);
  return true;
}

void Alerts::update() {
  uint32_t ms = millis();
  if (ms - lastRun < 1000) return;
  lastRun = ms;
  evaluate();
}

void Alerts::evaluate() {
  Pending best;
  uint8_t cnt = 0;
  bool dirty = false;
  uint32_t now = clock->utc();
  const Settings& c = store->cfg;
  const uint32_t modS = (uint32_t)c.alertModerateMin * ALERT_UNIT_S;
  const uint32_t sevS = (uint32_t)c.alertSevereMin * ALERT_UNIT_S;
  const uint32_t missS = (uint32_t)c.alertMissedMin * ALERT_UNIT_S;

  if (clock->valid()) {
    for (uint8_t i = 0; i < store->count; i++) {
      Med& m = store->meds[i];
      if (!m.enabled || !m.days) continue;
      // Latest scheduled time that is already in the past (today or yesterday)
      uint32_t sched = 0;
      for (int off = 0; off >= -1; off--) {
        uint32_t s;
        if (occurrence(m, clock->tzMin, now, off, s) && s <= now && s > sched) sched = s;
      }
      if (!sched || sched <= m.handled || sched <= m.since) continue;
      uint32_t late = now - sched;
      if (late > missS) {           // too late: log as missed and stop nagging
        m.handled = sched;
        store->logEvent(now, 'M', m.name);
        dirty = true;
        continue;
      }
      Level lv = late >= sevS ? Level::SEVERE
               : late >= modS ? Level::MODERATE : Level::DUE;
      cnt++;
      if (best.med < 0 || late > best.late) { best.med = i; best.sched = sched; best.late = late; best.level = lv; }
    }
    if (dirty) store->saveMeds();
  }
  pendCount = cnt;
  top_ = best;
  lvl = best.level;
  soundLogic(now);
}

void Alerts::soundLogic(uint32_t now) {
  if (lvl == Level::NONE) { prevLvl = Level::NONE; prevSched = 0; return; }
  if (snoozeUntil > now) return;
  uint32_t interval = lvl == Level::DUE ? 300 : lvl == Level::MODERATE ? 60 : 5;
  bool fresh = (lvl != prevLvl) || (top_.sched != prevSched);
  if (fresh || now - lastSound >= interval) {
    if (lvl == Level::DUE) buzzer->beepDue();
    else if (lvl == Level::MODERATE) buzzer->beepModerate();
    else buzzer->beepSevere();
    lastSound = now;
  }
  prevLvl = lvl;
  prevSched = top_.sched;
}

void Alerts::confirmTop() {
  evaluate();  // make sure indexes are fresh
  if (top_.med < 0 || top_.med >= store->count) return;
  Med& m = store->meds[top_.med];
  uint32_t now = clock->utc();
  m.handled = top_.sched;
  m.lastTaken = now;
  store->logEvent(now, 'T', m.name);
  store->saveMeds();
  snoozeUntil = 0;
  buzzer->stop();
  buzzer->beepOk();
  evaluate();
}

void Alerts::snooze() {
  snoozeUntil = clock->utc() + (uint32_t)store->cfg.snoozeMin * ALERT_UNIT_S;
  buzzer->stop();
}

bool Alerts::nextDose(uint32_t& when, int& idx) const {
  if (!clock->valid()) return false;
  uint32_t now = clock->utc(), best = 0xFFFFFFFFUL;
  bool found = false;
  for (uint8_t i = 0; i < store->count; i++) {
    const Med& m = store->meds[i];
    if (!m.enabled || !m.days) continue;
    for (int off = 0; off <= 7; off++) {
      uint32_t s;
      if (occurrence(m, clock->tzMin, now, off, s) && s > now) {
        if (s < best) { best = s; idx = i; found = true; }
        break;
      }
    }
  }
  when = best;
  return found;
}
