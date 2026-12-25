# EmuLauncher（機種の切り替え）

TTGO VGA32 で、MSX・MSX2+・MARK III・PC-8801mkIISR・X1・X1turbo・MZ-2500・メガドライブ・PC エンジン・スーパーファミコンのエミュレータを切り替えて使うための起動用プログラムです。各機種の起動メニューで「次に起動する機種」を選び、電源を入れ直すかリセットすると、その機種に切り替わります（切り替えるときだけ 10〜20 秒かかります）。
画面の表示周波数は互換性を重視し、MZ-2500・X1turbo・PC-8801mkIISR は 56Hz、その他の機種は 60Hz です。
しくみは `TECHNICAL.md` にあります。

## 準備

ビルドしないときは、1〜3 の代わりに下の「リリースのファイルで書き込む」の手順で書き込みます。

1. **各機種のスケッチ**: 各機種のスケッチのフォルダに、`emu_switch.h` と `partitions.csv` をコピーします（全機種で同じファイル）。ボードの設定は今までどおりです（Partition Scheme の設定は使われません）。
2. **EmuLauncher を 1 回だけ USB で書き込む**: このフォルダを Arduino IDE で開いて書き込みます（ボード: ESP32 Dev Module。PSRAM はどちらでもよい）。最初の起動で「INSTALLING THE LAUNCHER...」と出て、約 10 秒で機種の選択になります。
3. **SD カードの `/EMU` に各機種の `.BIN` を置く**: Arduino IDE の「スケッチ」→「コンパイルしたバイナリを出力」で作った `<スケッチ名>.ino.bin` を、次の名前にします。**使わない機種の `.BIN` は入れず、使う機種の分だけを置きます**（「Next」には `.BIN` を置いた機種だけが出ます）。

| 機種 | ファイル名 | スケッチ |
|---|---|---|
| MSX | `/EMU/MSX.BIN` | MSX |
| MSX2+ | `/EMU/MSX2.BIN` | MSX2 |
| MARK III | `/EMU/MARKIII.BIN` | MarkIII |
| PC-8801mkIISR | `/EMU/PC88.BIN` | PC88 |
| X1 | `/EMU/X1.BIN` | X1 |
| X1turbo | `/EMU/X1TURBO.BIN` | X1turbo |
| MZ-2500 | `/EMU/MZ2500.BIN` | MZ2500_v2 |
| メガドライブ | `/EMU/MD.BIN` | MegaDrive |
| PC エンジン | `/EMU/PCE.BIN` | PCEngine |
| スーパーファミコン | `/EMU/SNES.BIN` | SNES |

SD カードのピンは、各機種の起動メニューの「SD」で選んだピン（MISO / MOSI）を EmuLauncher も使います（ESP32 の中に保存。全機種共通）。SD カードが読めないときはピンを選ぶ画面が出ます（キーボードの ←→、Enter = 保存して再起動）。

## リリースのファイルで書き込む（ビルドしないとき）

[リリース](https://github.com/KureIchiro/ESP32-FabGL-EmuLauncher/releases)の Assets にある次のファイルを使います。

- `EmuLauncher-full.bin`: ブートローダー・パーティション・EmuLauncher が入った 4MB の全体イメージです。esptool で ESP32 の 0x0 に書き込みます。
- `Emulators-PSRAM-enabled.zip` / `Emulators-PSRAM-disabled.zip`: 全機種分の `.BIN` です。使う PSRAM の設定に合わせてどちらかを選び、展開した `EMU` フォルダを SD カードの直下にコピーします。**使わない機種の `.BIN` は入れず、使う機種の分だけを置きます**（「Next」には `.BIN` を置いた機種だけが出ます）。

Windows では、Python を入れてから、`EmuLauncher-full.bin` があるフォルダで次のコマンドを実行します（コマンドプロンプトでも PowerShell でもよい。`COM3` は ESP32 をつないだポートに合わせます）。

```
python -m pip install esptool==4.8.1
python -m esptool --chip esp32 --port COM3 write_flash 0x0 EmuLauncher-full.bin
```

`python` が使えないときは、`py -m pip ...` と `py -m esptool ...` を使います。

最初の起動で「INSTALLING THE LAUNCHER...」と出て、約 10 秒で機種の選択になります。全体イメージを書き込むと、フラッシュの中のパーティション・プログラム・設定（SD のピンなど）は置き換わります。

## 使い方

- **機種を選ぶ**: 各機種の起動メニューの「Next」で ←→ を押すと `.BIN` がある機種が順に変わり、Enter で決めます（このときだけ `/EMU/NEXT.TXT` に書き、「(NEXT AFTER RESET)」と出ます。決める前は「(AFTER RESET)」）。決めたあとでも、そのまま Run で今の機種を使えます。
- **選び直す**: 切り替えのときに「STARTING ...」と出ている間（1.5 秒）に ESC を押すと、機種の一覧から選べます。
- 起動メニューに「(NO LAUNCHER)」と出るときは、EmuLauncher がまだ入っていません。

## 元に戻す

- **切り替えだけを止める**: SD カードの `/EMU/NEXT.TXT` を消します。USB で書き込んだ機種がそのまま起動します。
- **EmuLauncher を消す**: 「ツール」→「Erase All Flash Before Sketch Upload」を「Enabled」にして、`emu_switch.h` と `partitions.csv` の無いフォルダ（リリース版のまま）から使う機種を書き込みます。終わったら「Disabled」に戻します。SD カードの中身は消えません（ESP32 に保存した設定（SD のピンなど）は消えます）。

---

# English

A boot program for switching between the MSX, MSX2+, MARK III, PC-8801mkIISR, X1, X1turbo, MZ-2500, Mega Drive, PC Engine and Super Famicom (SNES) emulators on the TTGO VGA32. Choose the next machine in an emulator's boot menu, then power-cycle or reset the board to switch to it (only a switch takes 10-20 seconds).
For compatibility, the display refresh rate is 56 Hz on MZ-2500, X1turbo and PC-8801mkIISR, and 60 Hz on all other systems.
How it works: see `TECHNICAL.md`.

## Setup

Without building, use the steps in "Flash the release files" below instead of steps 1-3.

1. **Each emulator sketch**: copy `emu_switch.h` and `partitions.csv` into each emulator's sketch folder (the same files for all machines). Keep the usual board settings (the Partition Scheme setting is not used).
2. **Flash EmuLauncher once over USB**: open this folder in Arduino IDE and upload it (board: ESP32 Dev Module; PSRAM either way). On the first start, "INSTALLING THE LAUNCHER..." appears, and the machine selector opens after about 10 seconds.
3. **Put each machine's `.BIN` in `/EMU` on the SD card**: rename the `<sketch name>.ino.bin` made with Arduino IDE "Sketch" → "Export Compiled Binary" as follows. **Do not add the `.BIN` files of machines you do not use; put only the ones you need** (`Next` lists only the machines that have a `.BIN`).

| Machine | File name | Sketch |
|---|---|---|
| MSX | `/EMU/MSX.BIN` | MSX |
| MSX2+ | `/EMU/MSX2.BIN` | MSX2 |
| MARK III | `/EMU/MARKIII.BIN` | MarkIII |
| PC-8801mkIISR | `/EMU/PC88.BIN` | PC88 |
| X1 | `/EMU/X1.BIN` | X1 |
| X1turbo | `/EMU/X1TURBO.BIN` | X1turbo |
| MZ-2500 | `/EMU/MZ2500.BIN` | MZ2500_v2 |
| Mega Drive | `/EMU/MD.BIN` | MegaDrive |
| PC Engine | `/EMU/PCE.BIN` | PCEngine |
| Super Famicom / SNES | `/EMU/SNES.BIN` | SNES |

EmuLauncher uses the SD card pins (MISO / MOSI) chosen with the boot menu item `SD` of the emulators (kept in the ESP32, shared by all machines). If the SD card cannot be read, a pin selection screen appears (keyboard: Left/Right, Enter = save and restart).

## Flash the release files (without building)

Use these files from the Assets of the [Releases](https://github.com/KureIchiro/ESP32-FabGL-EmuLauncher/releases) page.

- `EmuLauncher-full.bin`: a complete 4 MB image with the bootloader, the partition table and EmuLauncher. Flash it to address 0x0 of the ESP32 with esptool.
- `Emulators-PSRAM-enabled.zip` / `Emulators-PSRAM-disabled.zip`: the `.BIN` files of all machines. Choose the one that matches the PSRAM setting you use, extract it, and copy its `EMU` folder to the root of the SD card. **Leave out the `.BIN` files of machines you do not use; copy only the ones you need** (`Next` lists only the machines that have a `.BIN`).

On Windows, install Python, then run these commands in the folder that holds `EmuLauncher-full.bin` (Command Prompt or PowerShell; change `COM3` to the port of your ESP32).

```
python -m pip install esptool==4.8.1
python -m esptool --chip esp32 --port COM3 write_flash 0x0 EmuLauncher-full.bin
```

If `python` is not found, use `py -m pip ...` and `py -m esptool ...` instead.

On the first start, "INSTALLING THE LAUNCHER..." appears, and the machine selector opens after about 10 seconds. Flashing the complete image replaces the partitions, programs and settings (such as the SD pins) in the flash.

## Use

- **Choose a machine**: in an emulator's boot menu, press Left/Right on `Next` to step through the machines that have a `.BIN`, and Enter to decide (only then is `/EMU/NEXT.TXT` written, and "(NEXT AFTER RESET)" is shown; before deciding, "(AFTER RESET)"). After deciding, you can still choose Run to keep using the current machine.
- **Choose again**: press ESC while "STARTING ..." is shown during a switch (1.5 seconds) to pick from the machine list.
- If a boot menu shows "(NO LAUNCHER)", EmuLauncher is not installed yet.

## Undo

- **Stop switching only**: delete `/EMU/NEXT.TXT` from the SD card. The machine flashed over USB then starts as it is.
- **Remove EmuLauncher**: set "Tools" → "Erase All Flash Before Sketch Upload" to "Enabled", and upload the machine you use from a folder without `emu_switch.h` and `partitions.csv` (as released). Set it back to "Disabled" afterwards. The SD card contents are not erased (the settings kept in the ESP32, such as the SD pins, are).
