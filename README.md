# EmuLauncher / エミュレータ切り替えランチャー

[日本語](#日本語) | [English](#english)

## 日本語

TTGO VGA32 で、MSX・MSX2+・MARK III・PC-8801mkIISR・X1・X1turbo・MZ-2500・メガドライブ・PC エンジンのエミュレータを切り替えて使うための起動用プログラムです。各機種の起動メニューで「次に起動する機種」を選び、電源を入れ直すかリセットすると切り替わります（切り替え時のみ 10〜20 秒かかります）。

仕組みの詳細は [TECHNICAL.md](./TECHNICAL.md) を参照してください。

### 準備

1. **各機種のスケッチ**: 各機種のスケッチフォルダに `emu_switch.h` と `partitions.csv` をコピーします（全機種で同じファイル）。ボード設定は今までどおりです（Partition Scheme の設定は使われません）。
2. **EmuLauncher を一度だけ USB で書き込む**: このフォルダを Arduino IDE で開いて書き込みます（ボード: ESP32 Dev Module、PSRAM は有効・無効どちらでも可）。初回起動時に「INSTALLING THE LAUNCHER...」と表示され、約 10 秒後に機種選択画面になります。
3. **SD カードの `/EMU` に各機種の `.BIN` を置く**: Arduino IDE の「スケッチ」→「コンパイルしたバイナリを出力」で作成した `<スケッチ名>.ino.bin` を、次の名前にします。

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

SD カードのピン配置は機種選択画面の「SD PINS」で変更できます。左右キーで選び、設定は ESP32 に保存されます。SD カードを認識できない場合も同じ画面から選び直せます。

### GitHub から書き込む

[GitHub Releases](https://github.com/KureIchiro/ESP32-FabGL-EmuLauncher/releases/latest) から `EmuLauncher-full.bin` をダウンロードし、esptool で ESP32 の `0x0` へ書き込みます。これは bootloader・パーティション・EmuLauncher を含む 4MB の全体イメージです。同じ Release にある `Emulators-PSRAM-enabled.zip` または `Emulators-PSRAM-disabled.zip` のどちらかを使用する PSRAM 設定に合わせて選び、展開した `EMU` フォルダを SD カードのルートにコピーします。

Windows では、Python をインストールしたうえでコマンドプロンプトまたは PowerShell から次のコマンドを実行します。

```text
python -m pip install esptool==4.8.1
python -m esptool --chip esp32 --port COM3 write_flash 0x0 EmuLauncher-full.bin
```

`EmuLauncher-full.bin` があるフォルダで実行してください。`python` コマンドが使えない場合は、代わりに `py -m pip ...` と `py -m esptool ...` を使います。

初回起動時に EmuLauncher が自身を launcher パーティションへコピーします。全体イメージの書き込みでは、フラッシュ内の既存パーティション、ファームウェア、設定が置き換わります。GitHub Actions は `v` で始まるタグ（例: `v1.0.0`）を push するとランチャーの `.bin` と、PSRAM 有効・無効それぞれのエミュレータ ZIP をビルドして GitHub Release に公開します。

### 使い方

- **機種を選ぶ**: 各機種の起動メニューの「Next」で Enter を押すたびに、`.BIN` がある機種が順に変わります（MARK III・メガドライブ・PC エンジンは ROM 一覧で TAB またはコントローラのボタン 3）。選択後も、そのまま Run で現在の機種を使えます。
- **選び直す**: 切り替え時に「STARTING ...」と表示されている間（1.5 秒）に ESC を押すと、機種一覧を開けます。
- **SD ピンを選ぶ**: ESC で機種一覧を開き、上下キーで「SD PINS」を選んで左右キーで変更します。選択したピンは ESP32 に保存され、次回起動から使われます。
- 起動メニューに「(NO LAUNCHER)」と表示される場合、EmuLauncher はまだインストールされていません。

### 元に戻す

- **切り替えだけを止める**: SD カードの `/EMU/NEXT.TXT` を削除します。USB で書き込んだ機種がそのまま起動します。
- **EmuLauncher を削除する**: Arduino IDE の「ツール」→「Erase All Flash Before Sketch Upload」を「Enabled」にし、`emu_switch.h` と `partitions.csv` のないフォルダ（リリース版のまま）から使う機種を書き込みます。完了後は「Disabled」に戻します。SD カードの中身は消えません。

## English

EmuLauncher is a boot launcher for switching between the MSX, MSX2+, MARK III, PC-8801mkIISR, X1, X1turbo, MZ-2500, Mega Drive, and PC Engine emulators on the TTGO VGA32. Select the next machine from an emulator's startup menu, then reset or power-cycle the board to switch. Switching takes about 10–20 seconds; normal startup is unchanged.

See [TECHNICAL.md](./TECHNICAL.md) for details about how it works.

### Setup

1. **Prepare each emulator sketch**: Copy `emu_switch.h` and `partitions.csv` into each emulator sketch folder (use the same files for all machines). Keep the existing board settings; the IDE's Partition Scheme setting is not used.
2. **Flash EmuLauncher once over USB**: Open this folder in Arduino IDE and upload it (board: ESP32 Dev Module; PSRAM may be enabled or disabled). On first boot, the screen shows “INSTALLING THE LAUNCHER...” and opens the machine selector after about 10 seconds.
3. **Put each emulator `.BIN` on the SD card**: In Arduino IDE, use **Sketch → Export Compiled Binary**, then rename the resulting `<sketch-name>.ino.bin` files as follows and place them in `/EMU`.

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

Change the SD card pin configuration using **SD PINS** in the machine selector. Use the left/right keys to choose a pin set; the selection is saved on the ESP32. If the SD card is not detected, you can reopen this screen and try another pin set.

### Flash from GitHub

Download `EmuLauncher-full.bin` from [GitHub Releases](https://github.com/KureIchiro/ESP32-FabGL-EmuLauncher/releases/latest) and flash it to address `0x0` with esptool. This is a complete 4 MB image containing the bootloader, partition table, and EmuLauncher. The same release also includes `Emulators-PSRAM-enabled.zip` and `Emulators-PSRAM-disabled.zip`; choose the one matching your PSRAM setting, extract it, and copy its `EMU` folder to the root of your SD card.

On Windows, install Python and run these commands from Command Prompt or PowerShell:

```text
python -m pip install esptool==4.8.1
python -m esptool --chip esp32 --port COM3 write_flash 0x0 EmuLauncher-full.bin
```

Run the commands in the folder containing `EmuLauncher-full.bin`. If `python` is not recognized, use `py -m pip ...` and `py -m esptool ...` instead.

On first boot, EmuLauncher copies itself to the launcher partition. Flashing the full image replaces the existing flash partitions, firmware, and settings. GitHub Actions builds the launcher `.bin` and both PSRAM-enabled/disabled emulator ZIPs, then publishes them in a GitHub Release whenever a tag beginning with `v` (for example, `v1.0.0`) is pushed.

### Use

- **Select a machine**: In an emulator's startup menu, press Enter on **Next** to cycle through machines whose `.BIN` files are present. For MARK III, Mega Drive, and PC Engine, press TAB or controller button 3 in the ROM list. You can still choose **Run** to continue using the current machine.
- **Open the selector again**: During the 1.5-second “STARTING ...” message, press ESC to open the machine selector.
- **Choose SD pins**: Press ESC to open the selector, move to **SD PINS** with the up/down keys, and change the setting with the left/right keys. The ESP32 saves the selection for the next boot.
- If an emulator menu shows “(NO LAUNCHER)”, EmuLauncher is not installed.

### Restore the original behavior

- **Disable switching only**: Delete `/EMU/NEXT.TXT` from the SD card. The emulator flashed over USB will then boot normally.
- **Remove EmuLauncher**: In Arduino IDE, set **Tools → Erase All Flash Before Sketch Upload** to **Enabled**, then upload the desired emulator from a sketch folder that does not contain `emu_switch.h` or `partitions.csv` (the unmodified release version). Set the option back to **Disabled** afterward. The SD card contents are not erased.
