// ============================================================================
//  EmuLauncher: エミュレータの機種を切り替える起動用プログラム(TTGO VGA32 / ESP32 + FabGL)
//  ・SD の /EMU/<ID>.BIN(各機種のスケッチを「コンパイル済みバイナリをエクスポート」したもの)を、
//    エミュレータの領域(app0)に書き込んで起動する。どの機種を起動するかは /EMU/NEXT.TXT(emu_switch.h)
//  ・各機種は起動時に NEXT.TXT を見て、自分でなければここ(launcher パーティション)へ切り替える
//  ・初めて USB で書き込むと app0 に入るので、自分を launcher パーティションへ写してから再起動する
//  ・パーティションは partitions.csv(全機種と同じ)。ボード: ESP32 Dev Module、PSRAM: どちらでもよい
// ============================================================================
#include <fabgl.h>
#include <SPI.h>
#include <SD.h>
#include <Preferences.h>
#include <Update.h>
#include <esp_partition.h>
#include <esp_ota_ops.h>
#include "emu_switch.h"

// TTGO VGA32
// #define SD_SCLK 14
// #define SD_MISO 2
// #define SD_MOSI 12
// #define SD_CS   13

// ORANGE ESPer
// #define SD_SCLK 14
// #define SD_MISO 35
// #define SD_MOSI 12
// #define SD_CS   13

// Switch Science FabGL
#define SD_SCLK 14
#define SD_MISO 35
#define SD_MOSI 2
#define SD_CS   13

fabgl::VGA16Controller DisplayController;
fabgl::PS2Controller   PS2Controller;
static fabgl::Canvas  *cv = nullptr;

static void screenClear() {
  cv->setBrushColor(fabgl::Color::Blue);
  cv->clear();
  cv->setPenColor(fabgl::Color::BrightWhite);
  cv->drawText(8, 8, "EMULATOR LAUNCHER");
  cv->waitCompletion();
}
static void screenLine(int row, const char *s, fabgl::Color fg = fabgl::Color::BrightWhite, fabgl::Color bg = fabgl::Color::Blue) {
  const int y = 28 + row * 10;
  cv->setBrushColor(bg);
  cv->fillRectangle(0, y - 1, 319, y + 8);
  cv->setPenColor(fg);
  cv->drawText(8, y, s);
  cv->waitCompletion();
}
static void screenProgress(int row, size_t done, size_t total) {
  const int y = 28 + row * 10, w = 304;
  const int fill = total ? (int)((uint64_t)done * w / total) : 0;
  cv->setBrushColor(fabgl::Color::White);
  cv->fillRectangle(8, y, 8 + w - 1, y + 7);
  cv->setBrushColor(fabgl::Color::BrightGreen);
  if (fill > 0) cv->fillRectangle(8, y, 8 + fill - 1, y + 7);
  cv->waitCompletion();
}

static int readKey(uint32_t timeoutMs) {
  auto kb = PS2Controller.keyboard();
  bool isBreak = false, isE0 = false;
  const uint32_t t0 = millis();
  while (millis() - t0 < timeoutMs) {
    if (kb && kb->scancodeAvailable()) {
      const int sc = kb->getNextScancode(0);
      if (sc == 0xF0) { isBreak = true; continue; }
      if (sc == 0xE0) { isE0 = true; continue; }
      if (isBreak) { isBreak = isE0 = false; continue; }
      return isE0 ? sc + 0x100 : sc;
    }
    delay(5);
  }
  return -1;
}
static const int KEY_UP = 0x175, KEY_DOWN = 0x172, KEY_ENTER = 0x5A, KEY_ESC = 0x76;

struct LauncherSdPins { int8_t sclk, miso, mosi, cs; };
static const int LAUNCHER_SD_BOARDS = 3;
static const LauncherSdPins LAUNCHER_SD_BOARD[LAUNCHER_SD_BOARDS] = {
  { 14,  2, 12, 13 },
  { 14, 35, 12, 13 },
  { 14, 35,  2, 13 },
};
static int launcherSdNow = -1, launcherSdSel = -1;

static int launcherSdLoad() {
  Preferences p;
  if (!p.begin("emu", true)) {
    Serial.println("NVS: open failed");
    return 2;
  }
  const int saved = p.getUChar("sd", 0xFF);
  p.end();
  return saved >= 0 && saved < LAUNCHER_SD_BOARDS ? saved : 2;
}
static bool launcherSdSave(int index) {
  Preferences p;
  if (!p.begin("emu", false)) { Serial.println("NVS: open failed"); return false; }
  const bool ok = p.getUChar("sd", 0xFF) == index || p.putUChar("sd", (uint8_t)index) == 1;
  p.end();
  if (!ok) Serial.println("NVS: cannot write sd");
  return ok;
}
static bool beginSd(int index) {
  const LauncherSdPins &pins = LAUNCHER_SD_BOARD[index];
  SPI.begin(pins.sclk, pins.miso, pins.mosi, pins.cs);
  return SD.begin(pins.cs, SPI);
}
static void drawLauncherSdPins(bool selected) {
  const LauncherSdPins &pins = LAUNCHER_SD_BOARD[launcherSdSel];
  char text[48];
  snprintf(text, sizeof(text), "SD PINS: MISO %d MOSI %d%s", pins.miso, pins.mosi,
           launcherSdSel == launcherSdNow ? "" : " (AFTER RESET)");
  screenLine(EMU_COUNT + 2, text,
             selected ? fabgl::Color::Blue : fabgl::Color::BrightWhite,
             selected ? fabgl::Color::BrightWhite : fabgl::Color::Blue);
}
static bool launcherSdStep(int dir) {
  const int current = launcherSdSel < 0 ? 0 : launcherSdSel;
  const int next = (current + (dir < 0 ? LAUNCHER_SD_BOARDS - 1 : 1)) % LAUNCHER_SD_BOARDS;
  if (!launcherSdSave(next)) return false;
  launcherSdSel = next;
  return true;
}
static void chooseSdPins(int current) {
  int sel = current >= 0 && current < LAUNCHER_SD_BOARDS ? current : 2;
  bool isBreak = false, redraw = true, saveError = false;
  screenClear();
  for (;;) {
    if (redraw) {
      char text[48];
      const LauncherSdPins &pins = LAUNCHER_SD_BOARD[sel];
      screenLine(0, "SD CARD NOT FOUND", fabgl::Color::BrightRed);
      snprintf(text, sizeof(text), "SD PINS: MISO %d MOSI %d", pins.miso, pins.mosi);
      screenLine(2, text, fabgl::Color::BrightCyan);
      snprintf(text, sizeof(text), "(SCLK %d CS %d)", pins.sclk, pins.cs);
      screenLine(3, text);
      screenLine(5, "LEFT/RIGHT: SELECT");
      screenLine(6, "ENTER: SAVE + RESTART");
      if (saveError) screenLine(8, "NVS WRITE ERROR", fabgl::Color::BrightRed);
      redraw = false;
    }
    auto kb = PS2Controller.keyboard();
    if (kb && kb->scancodeAvailable()) {
      const int sc = kb->getNextScancode(0);
      if (sc == 0xF0) { isBreak = true; continue; }
      if (sc == 0xE0) continue;
      if (isBreak) { isBreak = false; continue; }
      if (sc == 0x6B) { sel = (sel + LAUNCHER_SD_BOARDS - 1) % LAUNCHER_SD_BOARDS; redraw = true; saveError = false; }
      else if (sc == 0x74) { sel = (sel + 1) % LAUNCHER_SD_BOARDS; redraw = true; saveError = false; }
      else if (sc == KEY_ENTER) {
        if (launcherSdSave(sel)) {
          SD.end();
          SPI.end();
          delay(50);
          esp_restart();
        }
        saveError = true;
        redraw = true;
      }
    }
    delay(10);
  }
}

static void installSelf(const esp_partition_t *running, const esp_partition_t *factory) {
  screenLine(0, "INSTALLING THE LAUNCHER...");
  const size_t len = ((size_t)ESP.getSketchSize() + 0xFFF) & ~(size_t)0xFFF;
  if (len == 0 || len > factory->size) { screenLine(1, "LAUNCHER TOO LARGE", fabgl::Color::BrightRed); for (;;) delay(1000); }
  static uint8_t buf[4096], chk[4096];
  if (esp_partition_erase_range(factory, 0, len) != ESP_OK) { screenLine(1, "ERASE FAILED", fabgl::Color::BrightRed); for (;;) delay(1000); }
  for (size_t o = 0; o < len; o += sizeof(buf)) {
    esp_partition_read(running, o, buf, sizeof(buf));
    esp_partition_write(factory, o, buf, sizeof(buf));
    esp_partition_read(factory, o, chk, sizeof(chk));
    if (memcmp(buf, chk, sizeof(buf)) != 0) { screenLine(1, "WRITE FAILED", fabgl::Color::BrightRed); for (;;) delay(1000); }
    if ((o & 0xFFFF) == 0) screenProgress(2, o, len);
  }
  screenProgress(2, len, len);
  screenLine(3, "DONE. RESTARTING...");
  Serial.printf("EmuLauncher: installed into '%s' (%u bytes)\n", factory->label, (unsigned)len);
  esp_ota_set_boot_partition(factory);
  delay(500);
  esp_restart();
}

static bool flashMachine(int i) {
  char s[48];
  screenClear();
  snprintf(s, sizeof(s), "WRITING %s ...", EMU_NAME[i]);
  screenLine(0, s);
  File f = SD.open(emuBinPath(i));
  if (!f) { screenLine(2, "CANNOT OPEN THE .BIN FILE", fabgl::Color::BrightRed); return false; }
  const size_t size = f.size();
  if (!Update.begin(size)) {
    snprintf(s, sizeof(s), "ERROR: %s", Update.errorString());
    screenLine(2, s, fabgl::Color::BrightRed);
    f.close();
    return false;
  }
  static uint8_t buf[4096];
  size_t done = 0;
  while (done < size) {
    const int n = f.read(buf, sizeof(buf));
    if (n <= 0 || Update.write(buf, n) != (size_t)n) break;
    done += n;
    if ((done & 0xFFFF) < sizeof(buf)) screenProgress(2, done, size);
  }
  f.close();
  screenProgress(2, done, size);
  if (done != size || !Update.end(true)) {
    snprintf(s, sizeof(s), "ERROR: %s", Update.errorString());
    screenLine(4, s, fabgl::Color::BrightRed);
    Update.abort();
    return false;
  }
  Serial.printf("EmuLauncher: %s written (%u bytes)\n", EMU_ID[i], (unsigned)size);
  return true;
}

static int chooseMachine(int cur, const char *msg) {
  bool have[EMU_COUNT];
  int count = 0;
  for (int i = 0; i < EMU_COUNT; i++) { have[i] = emuBinExists(i); if (have[i]) count++; }
  screenClear();
  if (cur < 0 || cur >= EMU_COUNT || !have[cur]) {
    cur = -1;
    for (int i = 0; i < EMU_COUNT; i++) if (have[i]) { cur = i; break; }
  }
  const int sdMenu = EMU_COUNT;
  int pos = cur >= 0 ? cur : sdMenu;
  screenLine(0, "SELECT THE MACHINE:");
  screenLine(EMU_COUNT + 3, "UP/DOWN: SELECT   ENTER: START", fabgl::Color::BrightCyan);
  screenLine(EMU_COUNT + 4, "SD PINS: LEFT/RIGHT (SAVED IN ESP32)", fabgl::Color::BrightCyan);
  const char *status = msg;
  for (;;) {
    for (int i = 0; i < EMU_COUNT; i++) {
      char s[48];
      snprintf(s, sizeof(s), "%-16s %s", EMU_NAME[i], have[i] ? "" : "(NO .BIN)");
      if (i == pos) screenLine(i + 2, s, fabgl::Color::Blue, fabgl::Color::BrightWhite);
      else screenLine(i + 2, s, have[i] ? fabgl::Color::BrightWhite : fabgl::Color::White);
    }
    drawLauncherSdPins(pos == sdMenu);
    if (count == 0) screenLine(EMU_COUNT + 6, "NO .BIN FILES IN /EMU ON THE SD CARD", fabgl::Color::BrightRed);
    else if (status) screenLine(EMU_COUNT + 6, status, fabgl::Color::BrightRed);
    else screenLine(EMU_COUNT + 6, "");
    int k;
    do { k = readKey(100000); } while (k != KEY_UP && k != KEY_DOWN && k != KEY_ENTER && k != 0x16B && k != 0x174);
    if (k == KEY_ENTER) {
      if (pos == sdMenu && cur >= 0) return cur;
      if (pos < EMU_COUNT && have[pos]) return pos;
      status = "NO .BIN FILES IN /EMU ON THE SD CARD";
      continue;
    }
    if (k == 0x16B || k == 0x174) {
      if (!launcherSdStep(k == 0x16B ? -1 : 1)) status = "SD PIN SAVE ERROR";
      else status = nullptr;
      continue;
    }
    const int d = k == KEY_UP ? EMU_COUNT : 1;
    do { pos = (pos + d) % (EMU_COUNT + 1); } while (pos != sdMenu && !have[pos]);
    if (pos < EMU_COUNT) cur = pos;
  }
}

void setup() {
  Serial.begin(115200);
  PS2Controller.begin(PS2Preset::KeyboardPort0, fabgl::KbdMode::NoVirtualKeys);
  PS2Controller.keyboard()->begin(GPIO_NUM_33, GPIO_NUM_32, false, false);
  DisplayController.begin();
  DisplayController.setResolution(QVGA_320x240_60Hz);
  cv = new fabgl::Canvas(&DisplayController);
  cv->selectFont(&fabgl::FONT_8x8);
  screenClear();

  const esp_partition_t *running = esp_ota_get_running_partition();
  const esp_partition_t *factory = esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_FACTORY, nullptr);
  if (!factory) {
    screenLine(0, "NO 'launcher' PARTITION", fabgl::Color::BrightRed);
    screenLine(1, "BUILD WITH partitions.csv IN THE SKETCH");
    for (;;) delay(1000);
  }
  if (running != factory) installSelf(running, factory);

  launcherSdNow = launcherSdSel = launcherSdLoad();
  if (!beginSd(launcherSdNow)) {
    SD.end();
    SPI.end();
    chooseSdPins(launcherSdNow);
  }

  int sel = emuReadNext();
  if (sel >= 0 && emuBinExists(sel)) {
    char s[48];
    snprintf(s, sizeof(s), "STARTING %s", EMU_NAME[sel]);
    screenLine(0, s);
    screenLine(2, "ESC: SELECT MACHINE / SD PINS", fabgl::Color::BrightCyan);
    const uint32_t t0 = millis();
    while (millis() - t0 < 1500) if (readKey(50) == KEY_ESC) { sel = chooseMachine(sel, nullptr); break; }
  } else {
    const char *reason = sel < 0
      ? (SD.exists(EMU_NEXT_FILE) ? "NEXT.TXT INVALID/UNREADABLE" : "NEXT.TXT NOT FOUND")
      : "NEXT MACHINE BIN NOT FOUND";
    sel = chooseMachine(sel, reason);
  }
  for (;;) {
    emuWriteNext(sel);
    if (flashMachine(sel)) break;
    delay(2000);
    sel = chooseMachine(sel, "WRITE FAILED - SELECT AGAIN");
  }
  screenLine(6, "DONE. STARTING...");
  SD.end();
  delay(300);
  esp_restart();
}

void loop() {}
