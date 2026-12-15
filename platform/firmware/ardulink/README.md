# Ardulink ファームウェア (Arduino Uno R3 / Nano 用)

このフォルダの `ardulink_atmega328p.hex` は、Arduino Uno R3 / Nano (ATmega328P, 16 MHz) を
CH32V003 の SWIO 書き込み器にするファームウェアです。

- 元ソース: <https://gitlab.com/BlueSyncLine/arduino-ch32v003-swio> (MIT-0, Mark Boldyrev)
- 使用コミット: リポジトリ直下の `deps.env` の `ARDULINK_FW_REF`
- ビルド: `scripts/build_ardulink_fw.sh` (CI が `avr-gcc` で自動ビルドしてパッケージに同梱)

`.hex` は Git には含めません (CI の成果物のみ)。

## 書き込み方 (Arduino IDE)

1. ツール > ボード: **CH32V003F4** (または J4M6)
2. ツール > ポート: Uno / Nano の COM ポート
3. ツール > 書き込み装置: **Ardulink firmware installer: Uno R3 / Nano (115200 baud bootloader)**
   - 旧ブートローダの Nano 互換機は **Ardulink firmware installer: Nano old bootloader (57600 baud)**
4. ツール > **ブートローダを書き込む**

Uno/Nano 自体のブートローダはそのまま残るので、いつでも普通の Arduino に戻せます。

## 配線

| Arduino | CH32V003 | 備考 |
|---|---|---|
| D8 | PD1 (SWIO) | **1 kΩ 直列抵抗** を入れる |
| GND | GND | 必須 |
| 5V (または 3.3V) | VDD | 常時給電 (推奨) |
| D9 | VDD | 代替: 書き込み時に電源を入れ直す場合のみ。5V/3.3V 給電とは併用しない |
