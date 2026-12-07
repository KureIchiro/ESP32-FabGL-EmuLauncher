# EmuLauncher（機種の切り替え）

TTGO VGA32 で、MSX・MSX2+・MARK III・PC-8801mkIISR・X1・X1turbo・MZ-2500・メガドライブ・PC エンジンのエミュレータを切り替えて使うための起動用プログラムです。各機種の起動メニューで「次に起動する機種」を選び、電源を入れ直すかリセットすると、その機種に切り替わります（切り替えるときだけ 10〜20 秒かかります）。
しくみは `TECHNICAL.md` にあります。

## 準備

1. **各機種のスケッチ**: 各機種のスケッチのフォルダに、`emu_switch.h` と `partitions.csv` をコピーします（全機種で同じファイル）。ボードの設定は今までどおりです（Partition Scheme の設定は使われません）。
2. **EmuLauncher を 1 回だけ USB で書き込む**: このフォルダを Arduino IDE で開いて書き込みます（ボード: ESP32 Dev Module。PSRAM はどちらでもよい）。最初の起動で「INSTALLING THE LAUNCHER...」と出て、約 10 秒で機種の選択になります。
3. **SD カードの `/EMU` に各機種の `.BIN` を置く**: Arduino IDE の「スケッチ」→「コンパイルしたバイナリを出力」で作った `<スケッチ名>.ino.bin` を、次の名前にします。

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

SD カードのピン配置は EmuLauncher の機種選択画面にある「SD PINS」で変更できます。左右キーで選び、設定は ESP32 に保存されます。SD カードを認識できない場合も同じ画面から選び直せます。

## GitHub Releases 用のビルド

Arduino CLI と ESP32 ボードパッケージをセットアップした Windows 環境で、プロジェクトルートの `build_release.bat` を実行します。`build_out/release` に次の3ファイルが作られます。

- `EmuLauncher-full.bin`: bootloader・パーティション・EmuLauncherを含む4MBの全体イメージ。esptoolで `0x0` から書き込みます。
- `Emulators-PSRAM-enabled.zip`: PSRAM有効設定でビルドした9機種の `/EMU` フォルダ。
- `Emulators-PSRAM-disabled.zip`: PSRAM無効設定でビルドした9機種の `/EMU` フォルダ。

EmuLauncherの書き込み例: `esptool.py --chip esp32 --port COMx write_flash 0x0 EmuLauncher-full.bin`。全体イメージの書き込みでは既存のパーティション、ファームウェア、設定が置き換わります。エミュレータZIPは使用するPSRAM設定のものを展開し、中の `EMU` フォルダをSDカードのルートにコピーしてください。

## 使い方

- **機種を選ぶ**: 各機種の起動メニューの「Next」で Enter を押すたびに、`.BIN` がある機種が順に変わります（MARK III・メガドライブ・PC エンジンは ROM の一覧で TAB かコントローラのボタン 3）。選んだあとでも、そのまま Run で今の機種を使えます。
- **選び直す**: 切り替えのときに「STARTING ...」と出ている間（1.5 秒）に ESC を押すと、機種の一覧から選べます。
- **SD ピンを選ぶ**: ESC で機種一覧を開き、上下キーで「SD PINS」を選んで左右キーで変更します。変更したピンは ESP32 に保存され、次の起動から使われます。
- 起動メニューに「(NO LAUNCHER)」と出るときは、EmuLauncher がまだ入っていません。

## 元に戻す

- **切り替えだけを止める**: SD カードの `/EMU/NEXT.TXT` を消します。USB で書き込んだ機種がそのまま起動します。
- **EmuLauncher を消す**: 「ツール」→「Erase All Flash Before Sketch Upload」を「Enabled」にして、`emu_switch.h` と `partitions.csv` の無いフォルダ（リリース版のまま）から使う機種を書き込みます。終わったら「Disabled」に戻します。SD カードの中身は消えません。
