// ============================================================================
//  EmuLauncher: エミュレータの機種を切り替える起動用プログラム(TTGO VGA32 / ESP32 + FabGL)
//  ・SD の /EMU/<ID>.BIN(各機種のスケッチを「コンパイル済みバイナリをエクスポート」したもの)を、
//    エミュレータの領域(app0)に書き込んで起動する。どの機種を起動するかは /EMU/NEXT.TXT(emu_switch.h)
//  ・各機種は起動時に NEXT.TXT を見て、自分でなければここ(launcher パーティション)へ切り替える
//  ・初めて USB で書き込むと app0 に入るので、自分を launcher パーティションへ写してから再起動する
//  ・パーティションは partitions.csv(全機種と同じ)。ボード: ESP32 Dev Module、PSRAM: どちらでもよい
// ============================================================================
#include <fabgl.h>
#include "emu_settings.h"
#include <SPI.h>
#include <SD.h>
#include <Update.h>
#include <esp_partition.h>
#include <esp_ota_ops.h>
#include "emu_switch.h"

// TTGO VGA32
#define SD_SCLK 14
#define SD_MISO 2
#define SD_MOSI 12
#define SD_CS   13

// ORANGE ESPer
// #define SD_SCLK 14
// #define SD_MISO 35
// #define SD_MOSI 12
// #define SD_CS   13

// Switch Science FabGL
// #define SD_SCLK 14
// #define SD_MISO 35
// #define SD_MOSI 2
// #define SD_CS   13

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
  char path[32];
  File f = SD.open(emuBinPath(i, path, sizeof(path)));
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
  if (count == 0) {
    screenLine(0, "NO .BIN FILES IN /EMU ON THE SD CARD", fabgl::Color::BrightRed);
    screenLine(2, "PUT <ID>.BIN THERE, E.G. /EMU/PC88.BIN");
    screenLine(3, "THEN PRESS ENTER");
    for (;;) if (readKey(1000) == KEY_ENTER) return chooseMachine(cur, msg);
  }
  if (cur < 0 || !have[cur]) for (cur = 0; !have[cur]; cur++) {}
  screenLine(0, "SELECT THE MACHINE:");
  if (msg) screenLine(EMU_COUNT + 6, msg, fabgl::Color::BrightRed);
  screenLine(EMU_COUNT + 3, "UP/DOWN: SELECT   ENTER: START", fabgl::Color::BrightCyan);
  for (;;) {
    for (int i = 0; i < EMU_COUNT; i++) {
      char s[48];
      snprintf(s, sizeof(s), "%-16s %s", EMU_NAME[i], have[i] ? "" : "(NO .BIN)");
      if (i == cur) screenLine(i + 2, s, fabgl::Color::Blue, fabgl::Color::BrightWhite);
      else screenLine(i + 2, s, have[i] ? fabgl::Color::BrightWhite : fabgl::Color::White);
    }
    int k;
    do { k = readKey(100000); } while (k != KEY_UP && k != KEY_DOWN && k != KEY_ENTER);
    if (k == KEY_ENTER) return cur;
    const int d = (k == KEY_UP) ? EMU_COUNT - 1 : 1;
    do { cur = (cur + d) % EMU_COUNT; } while (!have[cur]);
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

  emuSdLoad(SD_SCLK, SD_MISO, SD_MOSI, SD_CS);
  SPI.begin(emuSd.sclk, emuSd.miso, emuSd.mosi, emuSd.cs);
  if (!SD.begin(emuSd.cs, SPI)) emuSdFailCanvas(cv, PS2Controller.keyboard(), 320);

  int sel = emuReadNext();
  const char *msg = nullptr;
  if (sel >= 0 && emuBinExists(sel)) {
    char s[48];
    snprintf(s, sizeof(s), "STARTING %s", EMU_NAME[sel]);
    screenLine(0, s);
    screenLine(2, "ESC: SELECT ANOTHER MACHINE", fabgl::Color::BrightCyan);
    const uint32_t t0 = millis();
    while (millis() - t0 < 1500) if (readKey(50) == KEY_ESC) { sel = chooseMachine(sel, nullptr); break; }
  } else {
    sel = chooseMachine(sel, nullptr);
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
