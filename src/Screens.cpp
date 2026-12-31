// SPDX-FileCopyrightText: 2026 KnightArch
// SPDX-License-Identifier: AGPL-3.0-or-later
// All concrete screens. Navigation tree (max depth 4):
//   Home(0) > Menu(1) > Medicamentos(2) > [Medicamento](3) > editing a field / name editor(4)
//                     > Configuracoes(2) > Hora e data / Fuso / Wi-Fi (3)
//                     > Historico(2) / Diagnostico(2)
#include "Screens.h"
#include "App.h"
#include "TimeZones.h"

#define HINT_NAV  "Verde=OK Verm=Voltar"
#define HINT_EDIT "Pretos=muda Verde=OK"

static const char* DAY3[7] = {"dom", "seg", "ter", "qua", "qui", "sex", "sab"};
static const char DAYL[] = "DSTQQSS";

struct Cursor {
  int sel = 0, top = 0;
  void clamp(int n, int vis) {
    if (n <= 0) { sel = top = 0; return; }
    if (sel >= n) sel = n - 1;
    if (sel < 0) sel = 0;
    if (sel < top) top = sel;
    if (sel >= top + vis) top = sel - vis + 1;
    if (top < 0) top = 0;
  }
  void move(int delta, int n, int vis) {
    if (n <= 0) return;
    sel = (sel + delta + n) % n;
    clamp(n, vis);
  }
};

static void fmtDate(char* b, size_t n, uint32_t localEpoch) {
  tm t;
  Clock::breakDown(localEpoch, t);
  snprintf(b, n, "%s %02d/%02d/%02d", DAY3[t.tm_wday], t.tm_mday, t.tm_mon + 1, t.tm_year % 100);
}

// ============================ Home ============================
class HomeScreen : public Screen {
  int lastMinute = -2;
  uint8_t lastPending = 255;
  bool lastProblem = false, lastNet = false, lastValid = false;

 public:
  void onButton(Btn b) override {
    if (b == Btn::ENTER || b == Btn::UP || b == Btn::DOWN) ui.push(makeMainMenu());
  }

  bool needsRedraw() override {
    bool valid = app.clock.valid();
    int minute = -1;
    if (valid) { tm t; Clock::breakDown(app.clock.local(), t); minute = t.tm_hour * 60 + t.tm_min; }
    uint8_t pend = app.alerts.pendingCount();
    bool prob = app.health.anyProblem(), net = app.net.connected();
    if (minute != lastMinute || pend != lastPending || prob != lastProblem || net != lastNet || valid != lastValid) {
      bool clearAll = (valid != lastValid);   // big clock <-> message: needs a clean slate
      lastMinute = minute; lastPending = pend; lastProblem = prob; lastNet = net; lastValid = valid;
      if (clearAll) ui.invalidate(true);      // otherwise just overwrite text in place (no flicker)
      return true;
    }
    return false;
  }

  void draw() override {
    IDisplay& d = *ui.d;
    bool valid = app.clock.valid();
    uint32_t loc = app.clock.local();
    char left[24] = "Hora?";
    if (valid) fmtDate(left, sizeof left, loc);
    char right[6];
    snprintf(right, sizeof right, "%s%s", app.net.connected() ? "W" : "", app.health.anyProblem() ? "!" : "");
    ui.rowLR(0, left, right, Style::ACCENT, true);

    int bs = max(1, (d.width() - 20) / 30);
    int y = ui.lineH * 2;
    if (valid) {
      tm t;
      Clock::breakDown(loc, t);
      char tb[8];
      snprintf(tb, sizeof tb, "%02d:%02d", t.tm_hour, t.tm_min);
      d.text((d.width() - 5 * 6 * bs) / 2, y, tb, bs, Style::NORMAL);
    } else {
      ui.row(2, "AJUSTE A HORA", Style::WARN);
    }

    int hintRow = ui.nRows - 1;
    int r = (y + 8 * bs + 4 + ui.lineH - 1) / ui.lineH;
    uint8_t pend = app.alerts.pendingCount();
    if (pend > 0 && r < hintRow) {
      char b[24];
      snprintf(b, sizeof b, "! %u dose(s) pendente", pend);
      ui.row(r++, b, Style::WARN);
    }
    uint32_t when; int idx = -1;
    if (valid && app.alerts.nextDose(when, idx)) {
      if (ui.nRows >= 10 && r < hintRow) ui.row(r++, "Proximo:", Style::DIM);
      if (r < hintRow) {
        const Med& m = app.store.meds[idx];
        uint32_t sl = when + (int32_t)app.clock.tzMin * 60;
        tm t;
        Clock::breakDown(sl, t);
        char line[48];
        if (sl / 86400 == loc / 86400) snprintf(line, sizeof line, "%02d:%02d %s", t.tm_hour, t.tm_min, m.name);
        else snprintf(line, sizeof line, "%s %02d:%02d %s", DAY3[t.tm_wday], t.tm_hour, t.tm_min, m.name);
        ui.row(r++, line, Style::GOOD);
      }
    } else if (r < hintRow) {
      ui.row(r++, app.store.count ? "Sem doses futuras" : "Sem medicamentos", Style::DIM);
    }
    ui.blank(r, hintRow);
    if (app.health.anyProblem()) ui.hint("! Menu>Diagnostico", Style::WARN);
    else ui.hint("Verde=Menu");
  }
};

// ============================ Generic tree menu ============================
struct MenuItem {
  const char* label;
  const char* (*dyn)();          // optional dynamic label (toggles)
  const MenuItem* kids;
  uint8_t nKids;
  void (*act)();
};

class MenuScreen : public Screen {
  const char* title;
  const MenuItem* items;
  uint8_t n;
  Cursor cur;

 public:
  MenuScreen(const char* t, const MenuItem* it, uint8_t cnt) : title(t), items(it), n(cnt) {}
  void onButton(Btn b) override {
    switch (b) {
      case Btn::UP: cur.move(-1, n, ui.vis()); break;
      case Btn::DOWN: cur.move(1, n, ui.vis()); break;
      case Btn::BACK: ui.pop(); break;
      case Btn::ENTER: {
        const MenuItem& it = items[cur.sel];
        if (it.kids) ui.push(new MenuScreen(it.label, it.kids, it.nKids));
        else if (it.act) it.act();
        break;
      }
      default: break;
    }
  }
  void draw() override {
    ui.header(title);
    for (int i = 0; i < ui.vis(); i++) {
      int k = cur.top + i;
      if (k < n) {
        const MenuItem& it = items[k];
        ui.rowLR(1 + i, it.dyn ? it.dyn() : it.label, it.kids ? ">" : "", Style::NORMAL, k == cur.sel);
      } else ui.row(1 + i, "");
    }
    ui.hint(HINT_NAV);
  }
};

// ============================ Text editor (letter picker) ============================
class TextEditScreen : public Screen {
  const char* title;
  char* buf;
  size_t cap;
  bool* accepted;
  int pos, ci = 1;
  static const char* CS() { return " ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-./"; }

 public:
  TextEditScreen(const char* t, char* b, size_t c, bool* ok) : title(t), buf(b), cap(c), accepted(ok) {
    pos = (int)strlen(buf);
    if (accepted) *accepted = false;
  }
  bool editing() const override { return true; }
  void onButton(Btn b) override {
    int n = (int)strlen(CS());
    switch (b) {
      case Btn::UP: ci = (ci + 1) % n; break;
      case Btn::DOWN: ci = (ci + n - 1) % n; break;
      case Btn::ENTER:
        if (pos < (int)cap - 1) { buf[pos] = CS()[ci]; buf[++pos] = 0; }
        break;
      case Btn::BACK: if (pos > 0) buf[--pos] = 0; break;
      case Btn::ENTER_LONG:
        if (pos > 0 && accepted) *accepted = true;
        ui.pop();
        break;
      case Btn::BACK_LONG: ui.pop(); break;
      default: break;
    }
  }
  void draw() override {
    ui.header(title);
    char line[48];
    const char* shown = buf + max(0, pos - (ui.nCols - 3));
    if (pos < (int)cap - 1) snprintf(line, sizeof line, "%s[%c]", shown, CS()[ci]);
    else snprintf(line, sizeof line, "%s", shown);
    ui.row(1, line, Style::ACCENT);
    ui.row(2, "Pretos: troca letra");
    ui.row(3, "Verde: poe a letra");
    ui.row(4, "Verde longo: salvar");
    ui.row(5, "Verm: apaga letra");
    ui.row(6, "Verm longo: cancela");
    ui.blank(7, ui.nRows - 1);
    ui.hint("");
  }
};

// ============================ Medicine editor ============================
class MedEditScreen : public Screen {
  enum Mode { BROWSE, E_TIME, E_QTY, E_DAYS, E_DELETE };
  uint8_t idx;
  Cursor cur;
  Mode mode = BROWSE;
  int step = 0;
  Med bak;
  char nameBuf[MED_NAME_LEN + 1];
  bool nameOk = false, waitName = false;

  Med& m() { return app.store.meds[idx]; }
  void commit() {
    m().since = app.clock.valid() ? app.clock.utc() : 0;   // ignore already-past times today
    mode = BROWSE;
    app.store.saveMeds();
    app.alerts.refresh();
  }
  void fieldText(int f, char* o, size_t n) {
    Med& md = m();
    switch (f) {
      case 0: snprintf(o, n, "Nome: %s", md.name[0] ? md.name : "(sem nome)"); break;
      case 1:
        if (mode == E_TIME && step == 0) snprintf(o, n, "Hora: [%02d]:%02d", md.hour, md.minute);
        else if (mode == E_TIME) snprintf(o, n, "Hora: %02d:[%02d]", md.hour, md.minute);
        else snprintf(o, n, "Hora: %02d:%02d", md.hour, md.minute);
        break;
      case 2:
        if (mode == E_QTY) snprintf(o, n, "Quantidade: [%u]", md.qty);
        else snprintf(o, n, "Quantidade: %u", md.qty);
        break;
      case 3: {
        char s[24];
        int k = 0;
        for (int i = 0; i < 7; i++) {
          bool cursor = (mode == E_DAYS && i == step);
          if (cursor) s[k++] = '[';
          s[k++] = (md.days & (1 << i)) ? DAYL[i] : '-';
          if (cursor) s[k++] = ']';
        }
        s[k] = 0;
        snprintf(o, n, "Dias: %s", s);
        break;
      }
      case 4: snprintf(o, n, "Ativo: %s", md.enabled ? "SIM" : "NAO"); break;
      default: snprintf(o, n, "%s", mode == E_DELETE ? "APAGAR? Verde=SIM" : "Apagar medicamento"); break;
    }
  }

 public:
  explicit MedEditScreen(uint8_t i) : idx(i) { memset(&bak, 0, sizeof bak); nameBuf[0] = 0; }
  bool editing() const override { return mode != BROWSE; }

  void resume() override {
    if (waitName) {
      waitName = false;
      if (nameOk) { strlcpy(m().name, nameBuf, sizeof m().name); app.store.saveMeds(); }
    }
  }

  void onButton(Btn b) override {
    Med& md = m();
    if (mode == BROWSE) {
      if (b == Btn::UP) cur.move(-1, 6, ui.vis());
      else if (b == Btn::DOWN) cur.move(1, 6, ui.vis());
      else if (b == Btn::BACK) ui.pop();
      else if (b == Btn::ENTER) {
        switch (cur.sel) {
          case 0:
            strlcpy(nameBuf, md.name, sizeof nameBuf);
            waitName = true; nameOk = false;
            ui.push(new TextEditScreen("Nome", nameBuf, sizeof nameBuf, &nameOk));
            break;
          case 1: bak = md; mode = E_TIME; step = 0; break;
          case 2: bak = md; mode = E_QTY; break;
          case 3: bak = md; mode = E_DAYS; step = 0; break;
          case 4: md.enabled = !md.enabled; commit(); break;
          case 5: mode = E_DELETE; break;
        }
      }
      return;
    }
    if (mode == E_DELETE) {
      if (b == Btn::ENTER) {
        app.store.removeMed(idx);
        app.store.saveMeds();
        app.alerts.refresh();
        ui.pop();
      } else if (b == Btn::BACK) mode = BROWSE;
      return;
    }
    if (b == Btn::BACK) { md = bak; mode = BROWSE; return; }   // cancel edit
    int dir = b == Btn::UP ? 1 : b == Btn::DOWN ? -1 : 0;
    switch (mode) {
      case E_TIME:
        if (dir) {
          if (step == 0) md.hour = (md.hour + 24 + dir) % 24;
          else md.minute = (md.minute + 60 + dir) % 60;
        } else if (b == Btn::ENTER) { if (step == 0) step = 1; else commit(); }
        break;
      case E_QTY:
        if (dir) { int q = md.qty + dir; md.qty = q < 1 ? 1 : q > 20 ? 20 : q; }
        else if (b == Btn::ENTER) commit();
        break;
      case E_DAYS:
        if (dir) md.days ^= (1 << step);
        else if (b == Btn::ENTER) {
          if (step < 6) step++;
          else { if (!md.days) md.days = 0x7F; commit(); }
        }
        break;
      default: break;
    }
  }

  void draw() override {
    Med& md = m();
    ui.header(md.name[0] ? md.name : "(sem nome)");
    for (int i = 0; i < ui.vis(); i++) {
      int f = cur.top + i;
      if (f >= 6) { ui.row(1 + i, ""); continue; }
      char line[40];
      fieldText(f, line, sizeof line);
      bool sel = (f == cur.sel);
      if (sel && mode != BROWSE) ui.row(1 + i, line, Style::WARN, false);
      else ui.row(1 + i, line, Style::NORMAL, sel);
    }
    ui.hint(mode == BROWSE ? HINT_NAV : mode == E_DELETE ? "Verde=SIM Verm=NAO" : HINT_EDIT);
  }
};

// ============================ Medicine list ============================
class MedListScreen : public Screen {
  Cursor cur;
  int total() { return app.store.count + (app.store.count < MAX_MEDS ? 1 : 0); }

 public:
  void resume() override {
    app.store.sortByTime();
    app.alerts.refresh();
    cur.clamp(total(), ui.vis());
  }
  void onButton(Btn b) override {
    if (b == Btn::UP) cur.move(-1, total(), ui.vis());
    else if (b == Btn::DOWN) cur.move(1, total(), ui.vis());
    else if (b == Btn::BACK) ui.pop();
    else if (b == Btn::ENTER) {
      if (cur.sel < app.store.count) ui.push(new MedEditScreen(cur.sel));
      else {
        int i = app.store.addMed(app.clock.valid() ? app.clock.utc() : 0);
        if (i >= 0) ui.push(new MedEditScreen(i));
      }
    }
  }
  void draw() override {
    char t[32];
    snprintf(t, sizeof t, "Medicamentos %u/%d", app.store.count, MAX_MEDS);
    ui.header(t);
    for (int i = 0; i < ui.vis(); i++) {
      int k = cur.top + i;
      if (k < app.store.count) {
        const Med& m = app.store.meds[k];
        char line[48];
        snprintf(line, sizeof line, "%02d:%02d %s", m.hour, m.minute, m.name);
        ui.row(1 + i, line, m.enabled ? Style::NORMAL : Style::DIM, k == cur.sel);
      } else if (k == app.store.count && app.store.count < MAX_MEDS) {
        ui.row(1 + i, "+ Novo medicamento", Style::ACCENT, k == cur.sel);
      } else ui.row(1 + i, "");
    }
    ui.hint(HINT_NAV);
  }
};

// ============================ History ============================
class LogScreen : public Screen {
  LogEntry e[16];
  int n;
  Cursor cur;
  int step() const { return ui.nRows >= 10 ? 2 : 1; }
  int perPage() const { return max(1, ui.vis() / step()); }

 public:
  LogScreen() { n = app.store.recentLog(e, 16); }
  void onButton(Btn b) override {
    if (b == Btn::UP) cur.move(-1, n, perPage());
    else if (b == Btn::DOWN) cur.move(1, n, perPage());
    else if (b == Btn::BACK) ui.pop();
  }
  void draw() override {
    ui.header("Historico");
    if (!n) ui.row(2, "Nenhum registro ainda", Style::DIM);
    int r = 1;
    for (int i = 0; i < perPage() && n; i++) {
      int k = cur.top + i;
      if (k >= n) break;
      tm t;
      Clock::breakDown(e[k].t + (int32_t)app.clock.tzMin * 60, t);
      bool taken = e[k].kind == 'T';
      Style st = taken ? Style::GOOD : Style::WARN;
      char a[48];
      if (step() == 2) {
        snprintf(a, sizeof a, "%02d/%02d %02d:%02d %s", t.tm_mday, t.tm_mon + 1, t.tm_hour, t.tm_min, taken ? "TOMOU" : "ESQUECEU");
        ui.row(r++, a, st);
        ui.row(r++, e[k].name, Style::NORMAL);
      } else {
        snprintf(a, sizeof a, "%02d %02d:%02d %c %s", t.tm_mday, t.tm_hour, t.tm_min, taken ? 'T' : 'M', e[k].name);
        ui.row(r++, a, st);
      }
    }
    ui.blank(r, ui.nRows - 1);
    ui.hint(HINT_NAV);
  }
};

// ============================ Date & time ============================
class DateTimeScreen : public Screen {
  bool first;
  int f[5];   // day, month, year, hour, minute
  int step = 0;
  static int dim(int y, int m) {
    static const int d[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) return 29;
    return d[m - 1];
  }
  static int wrapv(int v, int lo, int hi) { return v < lo ? hi : v > hi ? lo : v; }
  void seg(int col, int row, const char* s, bool sel) {
    ui.d->text(ui.cw * (2 + col), row * ui.lineH, s, ui.sc, Style::NORMAL, sel);
  }

 public:
  explicit DateTimeScreen(bool firstBoot) : first(firstBoot) {
    if (app.clock.valid()) {
      tm t;
      Clock::breakDown(app.clock.local(), t);
      f[0] = t.tm_mday; f[1] = t.tm_mon + 1; f[2] = t.tm_year + 1900; f[3] = t.tm_hour; f[4] = t.tm_min;
    } else {
      // Start from the firmware build date/time: close to right, so only small edits are needed.
      const char* months = "JanFebMarAprMayJunJulAugSepOctNovDec";
      char mon[4] = "Jan";
      int d = 1, y = 2026, hh = 12, mm = 0;
      sscanf(__DATE__, "%3s %d %d", mon, &d, &y);
      sscanf(__TIME__, "%d:%d", &hh, &mm);
      const char* p = strstr(months, mon);
      f[0] = d; f[1] = p ? (int)(p - months) / 3 + 1 : 1; f[2] = y; f[3] = hh; f[4] = mm;
    }
  }
  bool editing() const override { return true; }

  void onButton(Btn b) override {
    int dir = b == Btn::UP ? 1 : b == Btn::DOWN ? -1 : 0;
    if (dir) {
      switch (step) {
        case 0: f[0] = wrapv(f[0] + dir, 1, dim(f[2], f[1])); break;
        case 1: f[1] = wrapv(f[1] + dir, 1, 12); break;
        case 2: f[2] = wrapv(f[2] + dir, 2025, 2099); break;
        case 3: f[3] = wrapv(f[3] + dir, 0, 23); break;
        case 4: f[4] = wrapv(f[4] + dir, 0, 59); break;
      }
      if (f[0] > dim(f[2], f[1])) f[0] = dim(f[2], f[1]);
    } else if (b == Btn::ENTER) {
      if (step < 4) step++;
      else { app.clock.setLocal(f[2], f[1], f[0], f[3], f[4]); ui.pop(); }
    } else if (b == Btn::BACK) {
      if (step > 0) step--; else ui.pop();
    }
  }

  void draw() override {
    ui.header(first ? "Ajuste a hora" : "Data e hora");
    ui.row(2, "Data:", Style::DIM);
    ui.row(3, "");
    char s[8];
    snprintf(s, sizeof s, "%02d", f[0]); seg(0, 3, s, step == 0);
    seg(2, 3, "/", false);
    snprintf(s, sizeof s, "%02d", f[1]); seg(3, 3, s, step == 1);
    seg(5, 3, "/", false);
    snprintf(s, sizeof s, "%04d", f[2]); seg(6, 3, s, step == 2);
    ui.row(4, "Hora:", Style::DIM);
    ui.row(5, "");
    snprintf(s, sizeof s, "%02d", f[3]); seg(0, 5, s, step == 3);
    seg(2, 5, ":", false);
    snprintf(s, sizeof s, "%02d", f[4]); seg(3, 5, s, step == 4);
    ui.row(6, step == 4 ? "Verde = SALVAR" : "", Style::GOOD);
    ui.blank(7, ui.nRows - 1);
    ui.hint(HINT_EDIT);
  }
};

// ============================ Time zone ============================
// One flat list (keeps the menu tree within 4 levels):
//   row 0           "Regiao: <name>"  -> OK cycles through the regions
//   next rows       the zones of that region (add more in TimeZones.cpp)
//   last row        "Manual"           -> OK edits UTC offset in 30 minute steps
class TzScreen : public Screen {
  int region = 0;
  Cursor cur;
  bool manual = false;
  int mv;

  int zoneCount() const { return TZ_REGIONS[region].count; }
  int total() const { return zoneCount() + 2; }
  static void fmtOff(char* o, size_t n, int mins) {
    int a = mins < 0 ? -mins : mins;
    snprintf(o, n, "%c%02d:%02d", mins < 0 ? '-' : '+', a / 60, a % 60);
  }
  void apply(int off, const char* id) {
    app.clock.tzMin = off;
    app.store.cfg.tzMin = (int16_t)off;
    strlcpy(app.store.cfg.tzId, id, sizeof app.store.cfg.tzId);
    app.store.saveSettings();
    app.alerts.refresh();
  }

 public:
  TzScreen() : mv(app.clock.tzMin) {
    int r = 0;
    if (tzFindById(app.store.cfg.tzId, &r)) region = r;
  }
  bool editing() const override { return manual; }

  void onButton(Btn b) override {
    if (manual) {
      if (b == Btn::UP) mv = min(mv + 30, 840);
      else if (b == Btn::DOWN) mv = max(mv - 30, -720);
      else if (b == Btn::ENTER) { apply(mv, ""); manual = false; }
      else if (b == Btn::BACK) manual = false;
      return;
    }
    if (b == Btn::UP) cur.move(-1, total(), ui.vis());
    else if (b == Btn::DOWN) cur.move(1, total(), ui.vis());
    else if (b == Btn::BACK) ui.pop();
    else if (b == Btn::ENTER) {
      if (cur.sel == 0) {
        region = (region + 1) % TZ_REGION_COUNT;
        cur.top = 0;
      } else if (cur.sel <= zoneCount()) {
        const TzZone& z = TZ_REGIONS[region].zones[cur.sel - 1];
        apply(z.utcOffsetMin, z.id);
        ui.pop();
      } else {
        manual = true;
        mv = app.clock.tzMin;
      }
    }
  }

  void draw() override {
    ui.header("Fuso horario");
    for (int i = 0; i < ui.vis(); i++) {
      int k = cur.top + i;
      bool sel = (k == cur.sel);
      char l[40], r[12] = "";
      if (k >= total()) { ui.row(1 + i, ""); continue; }
      if (k == 0) {
        snprintf(l, sizeof l, "Regiao: %s", TZ_REGIONS[region].name);
        ui.rowLR(1 + i, l, ">", Style::NORMAL, sel);
      } else if (k <= zoneCount()) {
        const TzZone& z = TZ_REGIONS[region].zones[k - 1];
        bool current = strcmp(z.id, app.store.cfg.tzId) == 0;
        snprintf(l, sizeof l, "%s%s", current ? "*" : " ", z.name);
        fmtOff(r, sizeof r, z.utcOffsetMin);
        ui.rowLR(1 + i, l, r, Style::NORMAL, sel);
      } else if (manual) {
        fmtOff(r, sizeof r, mv);
        snprintf(l, sizeof l, "Manual: UTC%s", r);
        ui.row(1 + i, l, Style::WARN);
      } else {
        bool isManual = app.store.cfg.tzId[0] == 0;
        snprintf(l, sizeof l, "%sManual (UTC +/-)", isManual ? "*" : " ");
        ui.row(1 + i, l, Style::NORMAL, sel);
      }
    }
    ui.hint(manual ? HINT_EDIT : HINT_NAV);
  }
};

// ============================ Wi-Fi / OTA info ============================
static Style wifiStyle(WifiState w) {
  return w == WifiState::CONNECTED ? Style::GOOD
       : w == WifiState::DISCONNECTED ? Style::WARN
       : w == WifiState::ON ? Style::NORMAL : Style::DIM;
}

class WifiScreen : public Screen {
 public:
  bool needsRedraw() override {
    static uint32_t last = 0;
    if (millis() - last > 1000) { last = millis(); return true; }
    return false;
  }
  void onButton(Btn b) override {
    if (b == Btn::ENTER) app.net.setEnabled(!app.store.cfg.wifiOn);
    else if (b == Btn::BACK) ui.pop();
  }
  void draw() override {
    ui.header("Wi-Fi");
    char s[48];
    snprintf(s, sizeof s, "Estado: %s", app.net.stateText());
    ui.row(1, s, wifiStyle(app.net.state()));
    snprintf(s, sizeof s, "Rede: %s", app.store.cfg.ssid[0] ? app.store.cfg.ssid : "(nenhuma)");
    ui.row(2, s);
    snprintf(s, sizeof s, "IP: %s", app.net.ip().c_str());
    ui.row(3, s);
    char d[200];
    app.net.describe(d, sizeof d);
    ui.wrap(4, ui.nRows - 2, d, Style::DIM);
    ui.row(ui.nRows - 2, "OTA: " OTA_HOSTNAME ".local", Style::DIM);
    ui.hint(app.store.cfg.wifiOn ? "Verde=DESL. Verm=<" : "Verde=LIGAR Verm=<");
  }
};

// ============================ Diagnostics ============================
class DiagScreen : public Screen {
  int page = 0;

 public:
  bool needsRedraw() override {            // Wi-Fi page is live
    if (page != HW_WIFI) return false;
    static uint32_t last = 0;
    if (millis() - last > 1000) { last = millis(); return true; }
    return false;
  }
  void onButton(Btn b) override {
    if (b == Btn::UP) page = (page + HW_COUNT - 1) % HW_COUNT;
    else if (b == Btn::DOWN) page = (page + 1) % HW_COUNT;
    else if (b == Btn::BACK) ui.pop();
  }
  void draw() override {
    const HwItem& it = app.health.get((HwId)page);
    char t[32];
    snprintf(t, sizeof t, "Diagnostico %d/%d", page + 1, HW_COUNT);
    ui.header(t);
    ui.row(1, it.label, Style::ACCENT);
    const char* st = "NAO VERIFICADO"; Style sty = Style::DIM;
    switch (it.state) {
      case HwState::GOOD: st = "FUNCIONANDO"; sty = Style::GOOD; break;
      case HwState::WARN: st = "ATENCAO"; sty = Style::WARN; break;
      case HwState::FAIL: st = "FALHA"; sty = Style::ALERT; break;
      case HwState::OFF:  st = "DESLIGADO"; sty = Style::DIM; break;
      default: break;
    }
    char live[200];
    const char* msg = it.msg;
    if (page == HW_WIFI) {                  // same words and logic as the Wi-Fi screen
      st = app.net.stateText();
      sty = wifiStyle(app.net.state());
      app.net.describe(live, sizeof live);
      msg = live;
    }
    ui.row(2, st, sty);
    ui.wrap(3, ui.nRows - 1, msg);
    ui.hint("Pretos=pag Verm=sair");
  }
};

// ============================ Alert ============================
class AlertScreen : public Screen {
  Level lastLvl = Level::NONE;
  uint32_t lastMin = 0xFFFFFFFF;
  int lastMed = -2;
  uint8_t lastCnt = 255;
  bool needClear = true;

  static Style styleFor(Level l) {
    return l == Level::SEVERE ? Style::ALERT : l == Level::MODERATE ? Style::WARN : Style::GOOD;
  }

 public:
  bool isAlert() const override { return true; }
  void tick() override { if (app.alerts.level() == Level::NONE) ui.pop(); }

  bool needsRedraw() override {
    const Pending& p = app.alerts.top();
    uint32_t mins = p.late / 60;
    uint8_t cnt = app.alerts.pendingCount();
    bool structural = (p.level != lastLvl || p.med != lastMed || cnt != lastCnt);
    if (structural || mins != lastMin) {
      if (structural) needClear = true;      // colour/layout changed: repaint the background
      lastLvl = p.level; lastMin = mins; lastMed = p.med; lastCnt = cnt;
      return true;                           // minute tick only: rows are overwritten in place
    }
    return false;
  }

  void onButton(Btn b) override {
    if (b == Btn::ENTER) { app.alerts.confirmTop(); ui.pop(); }
    else if (b == Btn::BACK) { app.alerts.snooze(); ui.pop(); }
  }

  void draw() override {
    const Pending& p = app.alerts.top();
    Style st = styleFor(p.level);
    if (needClear) { ui.d->clear(st); needClear = false; }
    if (p.med < 0 || p.med >= app.store.count) return;
    const Med& m = app.store.meds[p.med];
    const char* title = p.level == Level::SEVERE ? "ATRASO GRAVE!"
                      : p.level == Level::MODERATE ? "REMEDIO ATRASADO" : "HORA DO REMEDIO";
    ui.row(0, title, st, true);
    int gap = ui.nRows >= 10 ? 1 : 0;
    int r = 1 + gap;
    ui.row(r++, m.name, st);
    r += gap;
    char b[40];
    snprintf(b, sizeof b, "Quantidade: %u", m.qty);
    ui.row(r++, b, st);
    snprintf(b, sizeof b, "Horario: %02d:%02d", m.hour, m.minute);
    ui.row(r++, b, st);
    uint32_t mins = p.late / 60;
    if (mins < 1) snprintf(b, sizeof b, "Tomar AGORA");
    else if (mins < 60) snprintf(b, sizeof b, "Atraso: %lu min", (unsigned long)mins);
    else snprintf(b, sizeof b, "Atraso: %luh%02lu", (unsigned long)(mins / 60), (unsigned long)(mins % 60));
    ui.row(r++, b, st);
    if (app.alerts.pendingCount() > 1 && r < ui.nRows - 2) {
      snprintf(b, sizeof b, "+%u outro(s) pendente", app.alerts.pendingCount() - 1);
      ui.row(r++, b, st);
    }
    ui.row(ui.nRows - 2, "Verde = TOMEI", st, true);
    ui.row(ui.nRows - 1, "Verm = adiar 5 min", st);
  }
};

// ============================ Rotation ============================
class RotationScreen : public Screen {
  uint8_t orig, cur;
  bool square;

 public:
  RotationScreen() {
    orig = cur = app.store.cfg.rotation;
    square = ui.d->width() == ui.d->height();   // 90/270 only make sense on a square panel
  }
  bool editing() const override { return true; }
  void onButton(Btn b) override {
    int dir = b == Btn::UP ? 1 : b == Btn::DOWN ? -1 : 0;
    if (dir) {
      if (square) cur = (uint8_t)((cur + 4 + dir) & 3);
      else cur = (cur == 0) ? 2 : 0;            // OLED 128x64: only 0 or 180
      ui.applyRotation(cur);                    // live preview
    } else if (b == Btn::ENTER) {
      app.store.cfg.rotation = cur;
      app.store.saveSettings();
      ui.pop();
    } else if (b == Btn::BACK) {
      ui.applyRotation(orig);                   // cancel: restore
      ui.pop();
    }
  }
  void draw() override {
    ui.header("Rotacao da tela");
    char s[24];
    snprintf(s, sizeof s, "%d graus", cur * 90);
    ui.row(2, s, Style::ACCENT);
    ui.row(3, "A tela gira ao vivo", Style::DIM);
    ui.row(4, "Verde = salvar", Style::DIM);
    ui.row(5, "Verm = cancelar", Style::DIM);
    ui.blank(6, ui.nRows - 1);
    ui.hint("Pretos=gira Verde=OK");
  }
};

// ============================ Generic choice list ============================
struct ChoiceOpt { const char* label; int value; };

// Pick one value from a list. Options outside (lo, hi) are hidden, which keeps the alert
// thresholds consistent (moderate < severe < missed).
class ChoiceScreen : public Screen {
  const char* title;
  ChoiceOpt opts[16];
  uint8_t n = 0;
  int curVal;
  void (*onPick)(int);
  Cursor cur;

 public:
  ChoiceScreen(const char* t, const ChoiceOpt* all, uint8_t cnt, int current, void (*pick)(int),
               int lo = -32768, int hi = 32767)
      : title(t), curVal(current), onPick(pick) {
    for (uint8_t i = 0; i < cnt && n < 16; i++)
      if (all[i].value > lo && all[i].value < hi) opts[n++] = all[i];
    for (uint8_t i = 0; i < n; i++)
      if (opts[i].value == current) cur.sel = i;
    cur.clamp(n, ui.vis());
  }
  void onButton(Btn b) override {
    if (b == Btn::UP) cur.move(-1, n, ui.vis());
    else if (b == Btn::DOWN) cur.move(1, n, ui.vis());
    else if (b == Btn::BACK) ui.pop();
    else if (b == Btn::ENTER && n) { onPick(opts[cur.sel].value); ui.pop(); }
  }
  void draw() override {
    ui.header(title);
    if (!n) {
      ui.row(2, "Nenhuma opcao valida", Style::DIM);
      ui.row(3, "Mude antes os outros", Style::DIM);
      ui.row(4, "tempos de alerta.", Style::DIM);
      ui.blank(5, ui.nRows - 1);
      ui.hint(HINT_NAV);
      return;
    }
    for (int i = 0; i < ui.vis(); i++) {
      int k = cur.top + i;
      if (k < n) ui.rowLR(1 + i, opts[k].label, opts[k].value == curVal ? "*" : "", Style::NORMAL, k == cur.sel);
      else ui.row(1 + i, "");
    }
    ui.hint(HINT_NAV);
  }
};

// ============================ Information text ============================
class InfoScreen : public Screen {
  const char* title;
  char text[260];

 public:
  InfoScreen(const char* t, const char* body) : title(t) { strlcpy(text, body, sizeof text); }
  void onButton(Btn b) override { if (b == Btn::BACK || b == Btn::ENTER) ui.pop(); }
  void draw() override {
    ui.header(title);
    ui.wrap(1, ui.nRows - 1, text);
    ui.hint("Verm=Voltar");
  }
};

// ============================ NTP test / sync ============================
static void fmtOffset(char* o, size_t n, int64_t ms) {
  char sg = ms < 0 ? '-' : '+';
  int64_t a = ms < 0 ? -ms : ms;
  if (a < 60000) snprintf(o, n, "%c%.1f s", sg, a / 1000.0);
  else if (a < 3600000LL) snprintf(o, n, "%c%.1f min", sg, a / 60000.0);
  else if (a < 86400000LL) snprintf(o, n, "%c%.1f h", sg, a / 3600000.0);
  else snprintf(o, n, "%c%.1f dias", sg, a / 86400000.0);
}

class NtpScreen : public Screen {
  bool apply;
  uint32_t lastDraw = 0;
  NtpStatus lastSt = NtpStatus::IDLE;

 public:
  explicit NtpScreen(bool applyNow) : apply(applyNow) { app.ntp.start(applyNow); }

  bool needsRedraw() override {
    NtpStatus st = app.ntp.status();
    if (st != lastSt) { lastSt = st; return true; }
    if (st == NtpStatus::RUNNING && millis() - lastDraw > 400) return true;
    return false;
  }
  void onButton(Btn b) override {
    if (b == Btn::BACK) ui.pop();
    else if (b == Btn::ENTER && app.ntp.status() != NtpStatus::RUNNING) app.ntp.start(apply);
  }
  void draw() override {
    lastDraw = millis();
    ui.header(apply ? "Sincronizar agora" : "Testar sincronia");
    char s[64];
    snprintf(s, sizeof s, "Wi-Fi: %s", app.net.stateText());
    ui.row(1, s, wifiStyle(app.net.state()));

    NtpStatus st = app.ntp.status();
    if (st == NtpStatus::RUNNING || st == NtpStatus::IDLE) {
      int dots = (millis() / 400) % 4;
      snprintf(s, sizeof s, "Consultando%.*s", dots, "...");
      ui.row(2, s, Style::ACCENT);
      snprintf(s, sizeof s, "Servidor %d/%d", app.ntp.serverIndex(), NtpCheck::serverCount());
      ui.row(3, s, Style::DIM);
      ui.blank(4, ui.nRows - 1);
      ui.hint("Verm=Voltar");
      return;
    }
    const NtpResult& r = app.ntp.result();
    if (!r.ok) {
      ui.row(2, "FALHA", Style::ALERT, true);
      ui.wrap(3, ui.nRows - 1, NtpCheck::errorText(r.err));
    } else {
      NtpGrade g = app.ntp.grade();
      const char* txt = r.applied ? "HORA AJUSTADA" : g == NtpGrade::GOOD ? "SINCRONIZADO"
                        : g == NtpGrade::WARN ? "DESVIO PEQUENO" : "HORA ERRADA";
      Style sty = g == NtpGrade::GOOD ? Style::GOOD : g == NtpGrade::WARN ? Style::WARN : Style::ALERT;
      ui.row(2, txt, sty, true);
      char off[24];
      fmtOffset(off, sizeof off, r.offsetMs);
      snprintf(s, sizeof s, "Desvio: %s", off);
      ui.row(3, s);
      snprintf(s, sizeof s, "Servidor: %s", r.server);
      ui.row(4, s, Style::DIM);
      snprintf(s, sizeof s, "Atraso rede: %d ms", (int)r.rttMs);
      ui.row(5, s, Style::DIM);
      ui.row(6, r.applied ? "Relogio e RTC ajustados" : g == NtpGrade::GOOD ? "Dentro da tolerancia"
                          : "Use: Sincronizar agora", Style::DIM);
      int row = 7;
      if (ui.nRows >= 11) {
        snprintf(s, sizeof s, "Fonte: %s", app.clock.sourceName());
        ui.row(row++, s, Style::DIM);
        uint32_t ls = app.clock.lastSync();
        if (ls) {
          tm t;
          Clock::breakDown(ls + (int32_t)app.clock.tzMin * 60, t);
          snprintf(s, sizeof s, "Ajuste: %02d/%02d %02d:%02d", t.tm_mday, t.tm_mon + 1, t.tm_hour, t.tm_min);
        } else snprintf(s, sizeof s, "Ajuste: nunca");
        ui.row(row++, s, Style::DIM);
      }
      ui.blank(row, ui.nRows - 1);
    }
    ui.hint(apply ? "Verde=de novo Verm=<" : "Verde=testar Verm=<");
  }
};

// ============================ Menu tables & actions ============================
static void fmtMinutes(char* o, size_t n, unsigned m) {
  if (m >= 60 && m % 60 == 0) snprintf(o, n, "%u h", m / 60);
  else snprintf(o, n, "%u min", m);
}

// ---- actions: simple screens ----
static void actMeds()      { ui.push(new MedListScreen()); }
static void actLog()       { ui.push(new LogScreen()); }
static void actDateTime()  { ui.push(new DateTimeScreen(false)); }
static void actTz()        { ui.push(new TzScreen()); }
static void actNtpTest()   { ui.push(new NtpScreen(false)); }
static void actNtpSync()   { ui.push(new NtpScreen(true)); }
static void actWifi()      { ui.push(new WifiScreen()); }
static void actDiag()      { ui.push(new DiagScreen()); }
static void actRotation()  { ui.push(new RotationScreen()); }
static void actTestSound() { app.buzzer.test(); }

// ---- sound ----
static void actSound() {
  app.store.cfg.sound = !app.store.cfg.sound;
  app.buzzer.setEnabled(app.store.cfg.sound);
  app.store.saveSettings();
  if (app.store.cfg.sound) app.buzzer.beepOk();
}
static const char* soundLabel() { return app.store.cfg.sound ? "Som: LIGADO" : "Som: DESLIGADO"; }

// ---- time zone label ----
static const char* tzLabel() {
  static char b[32];
  const TzZone* z = tzFindById(app.store.cfg.tzId);
  if (z) { snprintf(b, sizeof b, "Fuso: %s", z->name); return b; }
  int m = app.clock.tzMin, a = m < 0 ? -m : m;
  snprintf(b, sizeof b, "Fuso: UTC%c%02d:%02d", m < 0 ? '-' : '+', a / 60, a % 60);
  return b;
}

// ---- brightness ----
static const ChoiceOpt OPT_BRIGHT[] = {
  {"Automatico", 0}, {"10%", 10}, {"20%", 20}, {"30%", 30}, {"40%", 40}, {"50%", 50},
  {"60%", 60}, {"70%", 70}, {"80%", 80}, {"90%", 90}, {"100%", 100},
};
static void setBright(int v) {
  app.store.cfg.brightAuto = (v == 0);
  if (v) app.store.cfg.brightPct = (uint8_t)v;
  app.store.saveSettings();
}
static void actBright() {
  int cur = app.store.cfg.brightAuto ? 0 : app.store.cfg.brightPct;
  ui.push(new ChoiceScreen("Brilho", OPT_BRIGHT, sizeof(OPT_BRIGHT) / sizeof(OPT_BRIGHT[0]), cur, setBright));
}
static const char* brightLabel() {
  static char b[32];
  if (app.store.cfg.brightAuto) snprintf(b, sizeof b, "Brilho: Auto");
  else snprintf(b, sizeof b, "Brilho: %u%%", app.store.cfg.brightPct);
  return b;
}

// ---- alerts (times in minutes; see docs: README "Alerts and the missed-dose rule") ----
static const ChoiceOpt OPT_MODERATE[] = {{"5 min", 5}, {"10 min", 10}, {"15 min", 15}, {"20 min", 20}, {"30 min", 30}, {"45 min", 45}};
static const ChoiceOpt OPT_SEVERE[]   = {{"20 min", 20}, {"30 min", 30}, {"45 min", 45}, {"1 h", 60}, {"90 min", 90}, {"2 h", 120}, {"3 h", 180}};
static const ChoiceOpt OPT_MISSED[]   = {{"1 h", 60}, {"90 min", 90}, {"2 h", 120}, {"3 h", 180}, {"4 h", 240}, {"6 h", 360}, {"8 h", 480}, {"12 h", 720}};
static const ChoiceOpt OPT_SNOOZE[]   = {{"1 min", 1}, {"2 min", 2}, {"5 min", 5}, {"10 min", 10}, {"15 min", 15}};
#define NOPT(a) ((uint8_t)(sizeof(a) / sizeof(a[0])))

static void alertsChanged() { app.store.saveSettings(); app.alerts.refresh(); }
static void setModerate(int v) { app.store.cfg.alertModerateMin = (uint16_t)v; alertsChanged(); }
static void setSevere(int v)   { app.store.cfg.alertSevereMin = (uint16_t)v; alertsChanged(); }
static void setMissed(int v)   { app.store.cfg.alertMissedMin = (uint16_t)v; alertsChanged(); }
static void setSnooze(int v)   { app.store.cfg.snoozeMin = (uint16_t)v; alertsChanged(); }

static void actModerate() {
  const Settings& c = app.store.cfg;
  ui.push(new ChoiceScreen("Alerta moderado", OPT_MODERATE, NOPT(OPT_MODERATE), c.alertModerateMin, setModerate, 0, c.alertSevereMin));
}
static void actSevere() {
  const Settings& c = app.store.cfg;
  ui.push(new ChoiceScreen("Alerta grave", OPT_SEVERE, NOPT(OPT_SEVERE), c.alertSevereMin, setSevere, c.alertModerateMin, c.alertMissedMin));
}
static void actMissed() {
  const Settings& c = app.store.cfg;
  ui.push(new ChoiceScreen("Dose esquecida", OPT_MISSED, NOPT(OPT_MISSED), c.alertMissedMin, setMissed, c.alertSevereMin, 32767));
}
static void actSnooze() {
  ui.push(new ChoiceScreen("Soneca", OPT_SNOOZE, NOPT(OPT_SNOOZE), app.store.cfg.snoozeMin, setSnooze));
}
static void actMissedInfo() {
  char t[24], body[200];
  fmtMinutes(t, sizeof t, app.store.cfg.alertMissedMin);
  snprintf(body, sizeof body,
           "Sem confirmar apos %s, a dose vira ESQUECIDA: o alerta para e o Historico anota ESQUECEU.", t);
  ui.push(new InfoScreen("Regra da esquecida", body));
}
static const char* lblModerate() { static char b[32], t[16]; fmtMinutes(t, sizeof t, app.store.cfg.alertModerateMin); snprintf(b, sizeof b, "Moderado: %s", t); return b; }
static const char* lblSevere()   { static char b[32], t[16]; fmtMinutes(t, sizeof t, app.store.cfg.alertSevereMin);   snprintf(b, sizeof b, "Grave: %s", t); return b; }
static const char* lblMissed()   { static char b[32], t[16]; fmtMinutes(t, sizeof t, app.store.cfg.alertMissedMin);   snprintf(b, sizeof b, "Esquecida: %s", t); return b; }
static const char* lblSnooze()   { static char b[32], t[16]; fmtMinutes(t, sizeof t, app.store.cfg.snoozeMin);        snprintf(b, sizeof b, "Soneca: %s", t); return b; }

// ---- menu tree (max depth 4: Home > Menu > Configuracoes > submenu > screen) ----
static const MenuItem TIME_MENU[] = {
  {"Hora e data", nullptr, nullptr, 0, actDateTime},
  {nullptr, tzLabel, nullptr, 0, actTz},
  {"Testar sincronia", nullptr, nullptr, 0, actNtpTest},
  {"Sincronizar agora", nullptr, nullptr, 0, actNtpSync},
};
static const MenuItem ALERT_MENU[] = {
  {nullptr, lblModerate, nullptr, 0, actModerate},
  {nullptr, lblSevere, nullptr, 0, actSevere},
  {nullptr, lblMissed, nullptr, 0, actMissed},
  {nullptr, lblSnooze, nullptr, 0, actSnooze},
  {"Regra da esquecida", nullptr, nullptr, 0, actMissedInfo},
};
static const MenuItem SCREEN_MENU[] = {
  {"Rotacao", nullptr, nullptr, 0, actRotation},
  {nullptr, brightLabel, nullptr, 0, actBright},
};
static const MenuItem SOUND_MENU[] = {
  {nullptr, soundLabel, nullptr, 0, actSound},
  {"Testar som", nullptr, nullptr, 0, actTestSound},
};
static const MenuItem SETTINGS[] = {
  {"Hora", nullptr, TIME_MENU, NOPT(TIME_MENU), nullptr},
  {"Alertas", nullptr, ALERT_MENU, NOPT(ALERT_MENU), nullptr},
  {"Tela", nullptr, SCREEN_MENU, NOPT(SCREEN_MENU), nullptr},
  {"Som", nullptr, SOUND_MENU, NOPT(SOUND_MENU), nullptr},
  {"Wi-Fi e atualizacao", nullptr, nullptr, 0, actWifi},
};
static const MenuItem MAIN_MENU[] = {
  {"Medicamentos", nullptr, nullptr, 0, actMeds},
  {"Historico", nullptr, nullptr, 0, actLog},
  {"Configuracoes", nullptr, SETTINGS, NOPT(SETTINGS), nullptr},
  {"Diagnostico", nullptr, nullptr, 0, actDiag},
};

Screen* makeHome() { return new HomeScreen(); }
Screen* makeMainMenu() { return new MenuScreen("Menu", MAIN_MENU, NOPT(MAIN_MENU)); }
Screen* makeAlert() { return new AlertScreen(); }
Screen* makeDateTime(bool firstBoot) { return new DateTimeScreen(firstBoot); }
