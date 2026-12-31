// SPDX-FileCopyrightText: 2026 KnightArch
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Ui.h"
#include "App.h"
#include "Screens.h"

Ui ui;
enum : uint8_t { C_PUSH, C_POP, C_HOME };

void Ui::begin(IDisplay* disp) {
  d = disp;
  layout();
  stack[0] = makeHome();
  depth = 1;
  lastActivity = millis();
  if (!app.clock.valid()) push(makeDateTime(true));   // first boot: ask for the time
  applyDeferred();
}

void Ui::layout() {
  sc = d->width() >= 200 ? 2 : 1;
  cw = 6 * sc; chh = 8 * sc;
  lineH = chh + (sc == 2 ? 2 : 0);
  nCols = d->width() / cw;
  nRows = d->height() / lineH;
  if (nCols > 60) nCols = 60;
}

void Ui::applyRotation(uint8_t r) {
  d->setRotation(r);
  layout();
  invalidate(true);
}

void Ui::bootScreen() {
  d->clear(Style::NORMAL);
  char t[32];
  snprintf(t, sizeof t, "ReMed v%s", REMED_VERSION);
  header(t);
  for (int i = 0; i < HW_COUNT && 1 + i < nRows - 1; i++) {
    const HwItem& it = app.health.get((HwId)i);
    const char* ic = "??"; Style st = Style::DIM;
    switch (it.state) {
      case HwState::GOOD: ic = "OK"; st = Style::GOOD; break;
      case HwState::WARN: ic = "!!"; st = Style::WARN; break;
      case HwState::FAIL: ic = "XX"; st = Style::ALERT; break;
      case HwState::OFF:  ic = "--"; st = Style::DIM; break;
      default: break;
    }
    char b[40];
    snprintf(b, sizeof b, "%s %s", ic, it.label);
    row(1 + i, b, st);
  }
  d->present();
}

void Ui::enqueue(uint8_t type, Screen* s) {
  if (nq >= MAXQ) { delete s; return; }
  q[nq++] = {type, s};
}
void Ui::push(Screen* s) { enqueue(C_PUSH, s); }
void Ui::pop() { enqueue(C_POP, nullptr); }
void Ui::goHome() { enqueue(C_HOME, nullptr); }

void Ui::applyDeferred() {
  if (!nq) return;
  for (int i = 0; i < nq; i++) {
    switch (q[i].type) {
      case C_PUSH:
        if (depth < MAXD) stack[depth++] = q[i].s; else delete q[i].s;
        break;
      case C_POP:
        if (depth > 1) { delete stack[--depth]; stack[depth - 1]->resume(); }
        break;
      case C_HOME:
        while (depth > 1) delete stack[--depth];
        stack[0]->resume();
        break;
    }
  }
  nq = 0;
  dirty = fullClear = true;
}

void Ui::handle(Btn b) {
  lastActivity = millis();
  if (app.net.otaPercent() >= 0) return;
  app.buzzer.click();
  stack[depth - 1]->onButton(b);
  applyDeferred();
  dirty = true;
}

void Ui::loop() {
  uint32_t ms = millis();

  int ota = app.net.otaPercent();
  if (ota >= 0) {
    wasOta = true;
    if (ms - lastOta > 250) { lastOta = ms; drawOta(ota); }
    return;
  }
  if (wasOta) { wasOta = false; invalidate(true); }

  Screen* top = stack[depth - 1];
  if (!top->isAlert() && app.alerts.level() != Level::NONE && !app.alerts.snoozed())
    push(makeAlert());
  if (depth > 1 && !top->isAlert() && !top->editing() && ms - lastActivity > IDLE_HOME_MS)
    goHome();
  if (ms - lastTick >= 100) { lastTick = ms; top->tick(); }
  applyDeferred();

  top = stack[depth - 1];
  if (top->needsRedraw()) dirty = true;
  if (dirty) {
    if (fullClear) d->clear(Style::NORMAL);
    top->draw();
    d->present();
    dirty = fullClear = false;
  }
}

void Ui::drawOta(int pct) {
  d->clear(Style::NORMAL);
  row(1, "ATUALIZANDO...", Style::WARN);
  row(3, "Nao desligue!", Style::NORMAL);
  char b[16];
  snprintf(b, sizeof b, "%d%%", pct);
  row(5, b, Style::ACCENT);
  d->fillRect(4, 6 * lineH, ((d->width() - 8) * pct) / 100, lineH / 2 + 1, Style::ACCENT);
  d->present();
}

void Ui::row(int r, const char* s, Style st, bool sel) {
  if (r < 0 || r >= nRows) return;
  char buf[72];
  snprintf(buf, sizeof buf, "%-*.*s", nCols, nCols, s);
  d->text(0, r * lineH, buf, sc, st, sel);
}

void Ui::rowLR(int r, const char* l, const char* rr, Style st, bool sel) {
  if (r < 0 || r >= nRows) return;
  int rl = (int)strlen(rr);
  if (rl > nCols) rl = nCols;
  int ll = nCols - rl;
  char buf[72];
  snprintf(buf, sizeof buf, "%-*.*s%.*s", ll, ll, l, rl, rr);
  d->text(0, r * lineH, buf, sc, st, sel);
}

void Ui::blank(int r0, int r1, Style st) {
  for (int r = r0; r < r1; r++) row(r, "", st);
}

void Ui::wrap(int r, int rEnd, const char* s, Style st) {
  char tmp[72];
  while (r < rEnd) {
    while (*s == ' ') s++;
    if (!*s) break;
    int n = (int)strlen(s);
    int take = n < nCols ? n : nCols;
    if (n > nCols) {
      int k = take;
      while (k > 0 && s[k] != ' ') k--;
      if (k > 0) take = k;
    }
    memcpy(tmp, s, take);
    tmp[take] = 0;
    row(r++, tmp, st);
    s += take;
  }
  blank(r, rEnd, st);
}
