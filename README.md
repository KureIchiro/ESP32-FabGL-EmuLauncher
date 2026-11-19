# EmuLauncher（機種の切り替え）

TTGO VGA32 で、MSX・MSX2+・MARK III・PC-8801mkIISR・X1・X1turbo・MZ-2500・メガドライブ・PC エンジンのエミュレータを切り替えて使うための起動用プログラムです。

- 各機種のプログラムは今までどおり別々に作り、SD カードの `/EMU` に置きます。
- 各機種の起動メニューで「次に起動する機種」を選ぶと、SD の `/EMU/NEXT.TXT` に保存されます。電源を入れ直すか、リセットすると、その機種に切り替わります。
- 切り替えるときだけ、EmuLauncher が SD のプログラムを書き込みます（10〜20 秒）。同じ機種のままなら、今までと同じ速さで起動します。

## しくみ

フラッシュ（4MB）を次のように分けます（`partitions.csv`。全機種と EmuLauncher で同じファイル）。

| 名前 | 大きさ | 中身 |
|---|---|---|
| app0 | 2.75MB | エミュレータ（USB で書き込むとここに入る） |
| launcher | 1.125MB | EmuLauncher |

1. 電源を入れると app0 のエミュレータが起動し、SD の `/EMU/NEXT.TXT` を読みます。
2. 書いてある機種が自分なら、そのまま動きます。ほかの機種で、その `.BIN` が `/EMU` にあれば、EmuLauncher に切り替えて再起動します。
3. EmuLauncher はその機種の `.BIN` を app0 に書き込み、再起動します。

## 準備

1. **各機種のスケッチ**: 各機種のスケッチのフォルダに、`emu_switch.h` と `partitions.csv` をコピーします（全機種で同じファイル）。
   - 各機種の `.ino` は、この 2 つのファイルがあるときだけ切り替えの処理と起動メニューの「Next」が入ります。無ければ今までどおり単体で動きます。

   Arduino IDE はスケッチのフォルダの `partitions.csv` を自動で使うので、ボードの設定は今までどおりです（ESP32 Dev Module。PSRAM は各機種の README のとおり。Partition Scheme の設定は使われません）。
2. **EmuLauncher を 1 回だけ USB で書き込む**: このフォルダを Arduino IDE で開いて書き込みます（ボード: ESP32 Dev Module。PSRAM はどちらでもよい）。最初の起動で「INSTALLING THE LAUNCHER...」と出て自分を launcher の領域へ写し（約 10 秒）、再起動して機種の選択になります。
3. **SD カードに `/EMU` を作り、各機種の `.BIN` を置く**: Arduino IDE の「スケッチ」→「コンパイルしたバイナリを出力」で作った `<スケッチ名>.ino.bin` を、次の名前にして置きます。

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

ROM やディスクの置き場所（`/MSX1`、`/PC88`、`/X1`、`/MZ25`、`/MD`、`/PCE` など）は今までどおりです。

## 使い方

- **機種を選ぶ**: 各機種の起動メニューの「Next」で Enter を押すたびに、`.BIN` がある機種が順に変わります（MARK III は ROM の一覧で TAB かコントローラの C ボタン、メガドライブと PC エンジンは ROM の一覧で TAB かコントローラのボタン 3）。選んだ機種は `NEXT.TXT` に保存され、電源を入れ直すかリセットすると切り替わります。選んだあとでも、そのまま Run で今の機種を使えます。
- **EmuLauncher の画面**: 切り替えのときに「STARTING ...」と出ている間（1.5 秒）に ESC を押すと、機種の一覧から選び直せます。`NEXT.TXT` が無いときや、書いてある機種の `.BIN` が無いときも一覧が出ます。
- **USB での書き込み**: 各機種を今までどおり USB で書き込んでもかまいません（app0 に入り、EmuLauncher はそのまま残ります）。ただし `NEXT.TXT` にほかの機種が書いてあると、起動時にその機種へ切り替わります。

## 元に戻す（EmuLauncher を使わない状態にする）

### 単体の版を書き込んでも、ほかの機種が起動するとき

- 書き込んだスケッチのフォルダに `emu_switch.h` と `partitions.csv` があると、起動時に `/EMU/NEXT.TXT` を読みます。
- `NEXT.TXT` にほかの機種が書いてあれば、EmuLauncher がその機種の `.BIN` で app0 を上書きします。書き込んだ機種が一瞬で別の機種に替わるのはこのためです。

### 切り替えだけを止める

SD カードの `/EMU/NEXT.TXT` を消します。フラッシュの分け方は今のまま（EmuLauncher は残る）で、USB で書き込んだ機種がそのまま起動します。

### フラッシュを元の分け方に戻す（EmuLauncher を消す）

1. Arduino IDE の「ツール」→「Erase All Flash Before Sketch Upload」を「Enabled」にします。
2. 使う機種を USB で書き込みます。
   - `emu_switch.h` と `partitions.csv` の無いフォルダから書き込みます。リリース版はこの 2 つが無いので、そのまま使えます。
   - Partition Scheme は、その機種の README のとおりにします。
   - フラッシュ全体（EmuLauncher の領域や、どの領域から起動するかの記録を含む）を消してから書き込むので、元の 1 機種だけの状態に戻ります。
3. 書き込みが終わったら「Erase All Flash Before Sketch Upload」を「Disabled」に戻します。戻さないと、書き込むたびに全体を消します（時間がかかるだけで害はありません）。

SD カードの中身（ROM・ディスク・各機種の設定）は消えません。各機種の設定は SD に保存しているので、そのまま使えます。

## 注意

- **SD カードのピン**（`EmuLauncher.ino` と各機種の `.ino` の先頭近くの `SD_SCLK` / `SD_MISO` / `SD_MOSI` / `SD_CS`）: ボードによって違います。既定は TTGO VGA32（14 / 2 / 12 / 13）です。ORANGE ESPer は 14 / 35 / 12 / 13、スイッチサイエンスの FabGL 開発ボードは 14 / 35 / 2 / 13 です。FabGL 開発ボードは SD カードを MISO = 16、MOSI = 17 で配線していますが、ESP32-WROVER ではこの 2 本はモジュールの中で PSRAM に使われていて外にはつながっていない（NC）ため、FabGL ボード上で 16 → 35、17 → 2 にジャンパしてください。使うボードのブロックを有効にし、ほかはコメントにしてください（EmuLauncher と各機種で同じボードにします）。
- 各機種のフォルダの `partitions.csv` を消してビルドして USB で書き込むと、パーティションの分け方が元に戻り、EmuLauncher が使えなくなります（そのときは EmuLauncher をもう一度 USB で書き込みます）。
- `emu_switch.h` を消してビルドしたものは単体の版になり、起動メニューに「Next」が出ず、`NEXT.TXT` も読みません。
- 起動メニューに「(NO LAUNCHER)」と出るときは、EmuLauncher がまだ入っていません。

---

# English

# EmuLauncher (Switching Between Emulated Machines)

EmuLauncher is a boot program for switching between the MSX, MSX2+, MARK III, PC-8801mkIISR, X1, X1turbo, MZ-2500, Mega Drive, and PC Engine emulators on a TTGO VGA32.

- Build each emulator program separately as usual and place it in `/EMU` on the SD card.
- In each emulator's boot menu, select "Next" to choose the emulator that will start next. The selection is saved to `/EMU/NEXT.TXT`. It switches after a power cycle or reset.
- EmuLauncher writes the selected emulator to the SD card only when switching (10--20 seconds). If the same emulator remains selected, it boots as quickly as before.

## How It Works

The 4 MB flash is partitioned as follows (`partitions.csv`; the same file is used for all emulators and EmuLauncher).

| Name | Size | Contents |
|---|---|---|
| app0 | 2.75 MB | Emulator (written here by a USB upload) |
| launcher | 1.125 MB | EmuLauncher |

1. At startup, the emulator in app0 reads `/EMU/NEXT.TXT` from the SD card.
2. If the written machine matches the current emulator, it continues normally. If another machine is selected and its `.BIN` file exists in `/EMU`, it switches to EmuLauncher and restarts.
3. EmuLauncher writes the selected `.BIN` file to app0 and restarts.

## Setup

1. **For each emulator sketch**: Copy `emu_switch.h` and `partitions.csv` into the folder of each emulator sketch (the same files are used for every emulator).
   - Switching support and the "Next" item in the boot menu are added only when both files are present in the emulator sketch folder. Without them, the emulator builds and runs as a standalone program.

   Arduino IDE automatically uses `partitions.csv` in the sketch folder, so the board settings remain the same as before (ESP32 Dev Module). Configure PSRAM as described in each emulator's README. The Partition Scheme setting is not used.
2. **Upload EmuLauncher once by USB**: Open this folder in Arduino IDE and upload it (board: ESP32 Dev Module; PSRAM may be either enabled or disabled). On first startup, it displays "INSTALLING THE LAUNCHER..." and copies itself to the launcher partition (about 10 seconds), then restarts and shows the machine selection.
3. **Create `/EMU` on the SD card and place emulator `.BIN` files in it**: Use Arduino IDE's **Sketch > Export Compiled Binary** to create `<SketchName>.ino.bin`, rename it as shown below, and place it in `/EMU`.

| Machine | Filename | Sketch |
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

ROM and disk locations such as `/MSX1`, `/PC88`, `/X1`, `/MZ25`, `/MD`, and `/PCE` remain unchanged.

## Usage

- **Selecting a machine**: In the boot menu of any emulator, press Enter on "Next" to cycle through machines that have a `.BIN` file (MARK III: TAB or controller button C from the ROM list; Mega Drive and PC Engine: TAB or controller button 3 from the ROM list). The selected machine is saved to `NEXT.TXT`; it takes effect after a power cycle or reset. After selecting it, use "Run" to continue with the current emulator.
- **EmuLauncher screen**: When "STARTING ..." is shown during a switch (1.5 seconds), press ESC to open the machine list and choose again. The list also appears when `NEXT.TXT` is missing or when the selected machine's `.BIN` file is missing.
- **USB uploads**: You may still upload each emulator normally over USB (it goes into app0 and EmuLauncher remains intact). However, if `NEXT.TXT` contains another machine, startup will switch to that machine.

## Restoring Standalone Operation

### A standalone build starts a different machine

- If the folder used to build the standalone sketch contains `emu_switch.h` and `partitions.csv`, startup reads `/EMU/NEXT.TXT`.
- If `NEXT.TXT` specifies another machine, EmuLauncher overwrites app0 with that machine's `.BIN` file. This is why an uploaded machine can briefly appear to switch to another machine.

### Disabling switching

Delete `/EMU/NEXT.TXT` from the SD card. The current flash partition layout remains (and EmuLauncher stays installed), so the emulator uploaded over USB starts directly.

### Restoring the original partition layout (removing EmuLauncher)

1. In Arduino IDE, set **Tools > Erase All Flash Before Sketch Upload** to `Enabled`.
2. Upload the emulator you want to use over USB.
   - Upload it from a folder without `emu_switch.h` and `partitions.csv`. Release folders do not contain these files, so they can be used normally.
   - Set the Partition Scheme according to that emulator's README.
   - The upload erases the entire flash, including EmuLauncher and the boot-partition selection, restoring single-emulator operation.
3. After uploading, set **Erase All Flash Before Sketch Upload** back to `Disabled`. Leaving it enabled erases the entire flash before every subsequent upload, which is slow but not harmful.

The SD card contents (ROMs, disks, and emulator settings) are not erased. Emulator settings are stored on the SD card and remain available.

## Notes

- **SD card pins** (`SD_SCLK`, `SD_MISO`, `SD_MOSI`, and `SD_CS` near the beginning of `EmuLauncher.ino` and each emulator's `.ino`): These vary by board. The defaults are for TTGO VGA32 (14 / 2 / 12 / 13). ORANGE ESPer uses 14 / 35 / 12 / 13, and the Switch Science FabGL development board uses 14 / 35 / 2 / 13. On the FabGL development board, the SD card is wired with MISO = 16 and MOSI = 17, but on ESP32-WROVER these pins are used internally for PSRAM and are not connected externally (NC), so add jumpers from 16 to 35 and from 17 to 2 on the FabGL board. Enable the block for the board being used and comment out the other blocks (use the same board configuration in EmuLauncher and every emulator).
- Removing `partitions.csv` from an emulator folder, rebuilding, and uploading it by USB restores the original partition layout and disables EmuLauncher. Upload EmuLauncher again by USB to restore switching.
- Building after removing `emu_switch.h` produces a standalone build; "Next" disappears from the boot menu and `NEXT.TXT` is not read.
- If "(NO LAUNCHER)" appears in the boot menu, EmuLauncher is not installed.
