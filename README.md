# EmuLauncher（機種の切り替え）

TTGO VGA32 で、MSX・MSX2+・MARK III・PC-8801mkIISR・X1・X1turbo・MZ-2500 のエミュレータを切り替えて使うための起動用プログラムです。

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

ROM やディスクの置き場所（`/MSX1`、`/PC88`、`/X1`、`/MZ25` など）は今までどおりです。

## 使い方

- **機種を選ぶ**: 各機種の起動メニューの「Next」で Enter を押すたびに、`.BIN` がある機種が順に変わります（MARK III は ROM の一覧で TAB かコントローラの C ボタン）。選んだ機種は `NEXT.TXT` に保存され、電源を入れ直すかリセットすると切り替わります。選んだあとでも、そのまま Run で今の機種を使えます。
- **EmuLauncher の画面**: 切り替えのときに「STARTING ...」と出ている間（1.5 秒）に ESC を押すと、機種の一覧から選び直せます。`NEXT.TXT` が無いときや、書いてある機種の `.BIN` が無いときも一覧が出ます。
- **USB での書き込み**: 各機種を今までどおり USB で書き込んでもかまいません（app0 に入り、EmuLauncher はそのまま残ります）。ただし `NEXT.TXT` にほかの機種が書いてあると、起動時にその機種へ切り替わります。

## 注意

- 各機種のフォルダの `partitions.csv` を消してビルドして USB で書き込むと、パーティションの分け方が元に戻り、EmuLauncher が使えなくなります（そのときは EmuLauncher をもう一度 USB で書き込みます）。
- `emu_switch.h` を消してビルドしたものは単体の版になり、起動メニューに「Next」が出ず、`NEXT.TXT` も読みません。
- 起動メニューに「(NO LAUNCHER)」と出るときは、EmuLauncher がまだ入っていません。
