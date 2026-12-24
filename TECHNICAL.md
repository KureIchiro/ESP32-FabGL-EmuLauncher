# EmuLauncher: しくみ

## フラッシュの分け方

フラッシュ（4MB）を次のように分けます（`partitions.csv`。全機種と EmuLauncher で同じファイル）。

| 名前 | 大きさ | 中身 |
|---|---|---|
| app0 | 2.75MB | エミュレータ（USB で書き込むとここに入る） |
| launcher | 1.125MB | EmuLauncher |

Arduino IDE はスケッチのフォルダの `partitions.csv` を自動で使います。

## 起動の流れ

1. 電源を入れると app0 のエミュレータが起動し、SD の `/EMU/NEXT.TXT` を読みます。
2. 書いてある機種が自分なら、そのまま動きます（同じ機種のままなら今までと同じ速さで起動）。ほかの機種で、その `.BIN` が `/EMU` にあれば、EmuLauncher に切り替えて再起動します。
3. EmuLauncher はその機種の `.BIN` を app0 に書き込み、再起動します。`NEXT.TXT` が無いときや、書いてある機種の `.BIN` が無いときは機種の一覧を出します。

- 起動メニューの「Next」は ←→ で選ぶだけでは SD に書かず、Enter で決めたときだけ `NEXT.TXT` に書きます（2026-12-07）。`emu_switch.h` の SD の読み書きは POSIX の stat / open / read / write（Arduino の File と String はヒープを取るので使わない）。
- 起動の設定（SD のピン = MISO / MOSI の組み合わせ 3 種、MSX / MSX2 のキーボードの配列）は `emu_settings.h`（全機種と EmuLauncher で同じファイル）が ESP32 の NVS（名前空間 `emu`、`partitions.csv` の nvs）に保存し、次の起動から使います。書くのは変えたときだけ。
- 各機種の `.ino` は、`emu_switch.h` と `partitions.csv` があるときだけ切り替えの処理と起動メニューの「Next」が入ります。無ければ単体の版で、「Next」は出ず、`NEXT.TXT` も読みません。
- 各機種を USB で書き込むと app0 に入り、EmuLauncher はそのまま残ります。ただし `NEXT.TXT` にほかの機種が書いてあると、起動時にその機種へ切り替わります（書き込んだ機種が一瞬で別の機種に替わるのはこのためです）。
- `partitions.csv` を消してビルドして USB で書き込むと、パーティションの分け方が元に戻り、EmuLauncher が使えなくなります（そのときは EmuLauncher をもう一度 USB で書き込みます）。
- 「Erase All Flash Before Sketch Upload」はフラッシュ全体（EmuLauncher の領域や、どの領域から起動するかの記録を含む）を消してから書き込むので、元の 1 機種だけの状態に戻ります。戻さないと書き込むたびに全体を消します（時間がかかるだけで害はありません）。各機種の設定は SD に保存しているので、そのまま使えます。
- ROM やディスクの置き場所（`/MSX1`、`/PC88`、`/X1`、`/MZ25`、`/MD`、`/PCE`、`/SNES` など）は単体の版と同じです。
