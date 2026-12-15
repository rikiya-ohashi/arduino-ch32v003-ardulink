# CH32V003 / CH32V006 Arduino パッケージ (Ardulink 版)

**WCH-Link なしで、Arduino Uno R3 / Nano を書き込み器にして CH32V003 / CH32V006 をワンクリック書き込み**
するための Arduino IDE 用ボードパッケージです。

- 「追加のボードマネージャの URL」に 1 行登録するだけでインストールできます
  (RISC-V コンパイラと書き込みツール minichlink も自動で入ります)
- Uno / Nano を書き込み器 (Ardulink) にするファームウェアの書き込みも、IDE の
  「ブートローダを書き込む」で完結します
- あとは普通の Arduino と同じく **→ (書き込み) ボタン 1 回** で CH32V003 / CH32V006 に書き込めます
- Windows / macOS / Linux 対応

> **ステータス: 0.2.0 (CH32V006F8 に対応)**
> CI でボードマネージャからのインストールと全サンプルのコンパイルを確認していますが、
> 実機での動作確認はまだ限定的です (CH32V006 は実機未確認)。不具合は Issue で報告してください。

---

## 必要なもの

| もの | 備考 |
|---|---|
| Arduino IDE 2.x (1.8.19 も可) | arduino-cli でも使えます |
| Arduino **Uno R3** または **Nano** (ATmega328P / 16 MHz) | CH340 の互換機も可。Uno R4・Nano Every・Leonardo などは **不可** |
| CH32V003 / CH32V006 のボード | CH32V003F4P6 (TSSOP20)、CH32V003F4U6 (QFN20)、CH32V003J4M6 (SOP8)、CH32V006F8U6 (QFN20)、CH32V006F8P6 (TSSOP20) |
| 1 kΩ の抵抗 1 本、ジャンパワイヤ | SWIO 線に直列に入れます |
| (任意) USB-シリアル変換器 | `Serial` の出力を PC で見るとき |

---

## 1. インストール

1. Arduino IDE の **ファイル > 基本設定** (macOS は **Arduino IDE > 設定**) を開き、
   **追加のボードマネージャの URL** に次の URL を追加します。

   ```
   https://rikiya-ohashi.github.io/arduino-ch32v003-ardulink/package_ardulink-ch32_index.json
   ```

   > 上の URL で読み込めない場合は
   > `https://raw.githubusercontent.com/rikiya-ohashi/arduino-ch32v003-ardulink/gh-pages/package_ardulink-ch32_index.json`
   > でも動作します。
   > フォークして自分で配布する場合は [docs/MAINTAINING.md](docs/MAINTAINING.md) を参照してください。

2. **ツール > ボード > ボードマネージャ** で `CH32V003` (または `CH32V006`) を検索し、
   **CH32V003 / CH32V006 (Ardulink)** をインストールします。
   (0.1.0 を入れている場合は **更新** を押すと CH32V006 が選べるようになります)

---

## 2. Uno / Nano を Ardulink にする (最初の 1 回だけ)

CH32V003 / CH32V006 はまだつながなくて構いません。

1. Uno / Nano を USB で PC につなぐ
2. **ツール > ボード > CH32V003 / CH32V006 (Ardulink) > CH32V003F4 (TSSOP20 / QFN20)**
   (どのボードを選んでも可)
3. **ツール > ポート** で Uno / Nano のポートを選ぶ
4. **ツール > 書き込み装置** で次を選ぶ
   - 通常: **Ardulink firmware installer: Uno R3 / Nano (115200 baud bootloader)**
   - 古いブートローダの Nano 互換機 (普段 "ATmega328P (Old Bootloader)" を選んでいるもの):
     **Ardulink firmware installer: Nano old bootloader (57600 baud)**
5. **ツール > ブートローダを書き込む** を実行

「ブートローダの書き込みが完了しました」と出れば OK です。

- 実際には Uno / Nano のブートローダ経由で Ardulink ファームウェアを書き込んでいるだけなので、
  **Uno / Nano のブートローダは消えません**。普通の Arduino として別のスケッチを書き込めば元に戻ります。
- 書き込み後、**書き込み装置** の選択は元に戻さなくても通常の書き込みには影響しません。

---

## 3. 配線

```
 Arduino Uno / Nano                     CH32V003 / CH32V006
 ──────────────────                     ────────────────────────────────
   D8  ───[ 1 kΩ ]────────────────────  PD1 (SWIO)   V003F4P6: 18 番ピン
                                                       V003J4M6:  8 番ピン
                                                       QFN20 (V003F4U6 / V006F8U6) と
                                                       V006F8P6 はデータシートで確認
   GND ───────────────────────────────  VSS (GND)
   5V  ───────────────────────────────  VDD          ※ 下の注意を参照
```

- **1 kΩ の直列抵抗は必ず入れてください** (Ardulink の推奨配線)。
- **GND の共通接続は必須** です。
- 電源について
  - CH32V003 / CH32V006 は 5 V でも動作します (電源電圧の範囲はデータシートで確認)。ボード上の他の部品が 3.3 V 専用なら、
    5V の代わりに Uno / Nano の **3.3V** ピンから給電してください。
  - (上級) VDD を 5V ではなく **D9** につなぐと、Ardulink が書き込み時にターゲットの電源を
    制御できます。ピン 1 本から給電するので消費電流の小さい回路に限られます。
    5V / 3.3V との **同時接続はしないでください**。この使い方は実機での検証がまだ十分ではありません。
- ターゲットのボードに USB 給電コネクタがある場合でも、GND は必ず Arduino とつないでください。

---

## 4. スケッチを書き込む

1. **ツール > ボード** で使うチップを選ぶ (**CH32V003F4**、**CH32V003J4M6**、**CH32V006F8** のいずれか)
2. **ツール > ポート** で Ardulink を書き込んだ Uno / Nano のポートを選ぶ
3. **→ (書き込み)** ボタンを押す

**ファイル > スケッチ例 > CH32V003 Basics > Blink** から試すのがおすすめです。
(`LED_BUILTIN` は F4 / V006F8 = PD0、J4M6 = PC4。ボードの LED が別のピンなら書き換えてください)

「書き込み装置を使って書き込む」を使う場合は、**書き込み装置** に
**Ardulink (Arduino Uno / Nano as SWIO programmer)** を選びます (動作は通常の書き込みと同じ)。
この状態で「ブートローダを書き込む」を実行するとターゲット (CH32V003 / CH32V006) の **フラッシュ全消去** になります。

### ボードメニュー

| メニュー | 選択肢 |
|---|---|
| Clock | **48 MHz (内蔵 HSI + PLL, 既定)** / 24 MHz (内蔵 HSI) / 48 MHz (外付け 24 MHz 水晶 + PLL, F4 / V006F8 のみ) |
| Optimize | **-Os (既定)** / -O2 / -Og |

---

## 5. 使える機能とピン

ピンは `PC0`、`PD4` のように **ピン名で指定** してください (`pinMode(PD4, OUTPUT)` など)。
数字 (`13` など) は Arduino Uno のピン番号とは対応しません。
**CH32V006F8 も CH32V003F4 と同じピン名・同じ割り当てで使えます** (違いは ADC の分解能とメモリ容量)。

| 機能 | ピン / 内容 |
|---|---|
| デジタル入出力 | PA1 PA2 PC0–PC7 PD0–PD7 (PD1 = SWIO、PD7 = NRST なので通常は使わない)。`INPUT_PULLUP` / `INPUT_PULLDOWN` / `OUTPUT_OPEN_DRAIN` 対応 |
| `analogRead()` | A0=PA2 A1=PA1 A2=PC4 A3=PD2 A4=PD3 A5=PD5 A6=PD6 A7=PD4 (基準は VDD)。既定は 10 bit (0–1023)。CH32V006 の ADC は 12 bit なので `analogReadResolution(12)` で 0–4095 が得られます |
| `analogWrite()` (PWM) | TIM1: PD2 PA1 PC3 PC4 / TIM2: PD4 PD3 PC0 (PD7)。既定 8 bit・約 1 kHz。`analogWriteResolution()`、`analogWriteFrequency(Hz)` (全 PWM 共通) |
| `Serial` | USART1: TX = PD5、RX = PD6 (受信バッファ 64 byte)。`Serial.printf()` も使用可 |
| `Wire` (I2C) | SDA = PC1、SCL = PC2 (**外付けプルアップ抵抗 4.7 kΩ 程度が必要**)。マスターのみ |
| `SPI` | SCK = PC5、MOSI = PC6、MISO = PC7。CS は任意のピンを `digitalWrite` で制御 |
| `attachInterrupt()` | 全ピン可。`RISING` / `FALLING` / `CHANGE` / `LOW`(=FALLING)。**同じ番号のピンは同時に 1 本だけ** (例: PC3 と PD3 は不可) |
| 時間 | `millis()` `micros()` `delay()` `delayMicroseconds()` (SysTick) |
| その他 | `String`、`Print` / `Stream`、`pulseIn()`、`shiftOut()`、`random()`、`map()`、`dtostrf()`、`PROGMEM` 互換マクロ |

### 制限事項・注意

- **`Serial` の出力は Ardulink (Uno / Nano) 経由では見られません。** PD5 / PD6 に
  USB-シリアル変換器をつないでください (`SerialHello` サンプル参照)。
- `analogRead(2)` のような **数字指定は避けて `A2` や `PC4` を使ってください**。
  このパッケージのピン番号では `2` は PA2 (= A0) を意味します。
- `tone()`、`EEPROM`、I2C スレーブ、USB は未対応です (CH32V003 / CH32V006 に EEPROM / USB はありません)。
- `Serial.print(1.23)`・`dtostrf()`・`String(1.23)` の小数表示は **単精度 (有効数字 約 7 桁)** です
  (AVR の Arduino と同じ)。Flash 節約のため、表示処理自体は浮動小数点演算を使いません。
- `printf` 系での `float` 表示 (`%f`) は無効です (容量節約のため)。どうしても必要な場合は
  `platform.local.txt` に `compiler.c.elf.extra_flags=-u _printf_float` を書きます (Flash を大きく消費します)。
- メモリは **CH32V003 = Flash 16 KB / RAM 2 KB、CH32V006 = Flash 62 KB / RAM 8 KB** です。
  目安: Blink 約 1.2 KB、Serial 使用で約 1.9 KB、`Serial.printf` で +約 3 KB、
  `float` の掛け算・割り算で +約 2〜3 KB (どちらも FPU がないため)。
  `double` を使うと一気に約 8 KB 増えるので、CH32V003 では避けてください。
  CH32V006 は整数の乗算命令を持っているので、整数の掛け算は CH32V003 より速くなります。
- **J4M6 (SOP8)** の 8 番ピンは SWIO と PD4 / PD5 が共用、1 番ピンは PD6 と PA1 が共用です。
  PD4 / PD5 を出力にすると次回の書き込みを妨げることがあるので、使う場合は `setup()` の先頭に
  `delay(3000);` などを入れておくと復旧が楽になります。J4M6 では `Serial` も SWIO と競合します。

---

## 6. トラブルシューティング

| 症状 | 対処 |
|---|---|
| ボードマネージャに表示されない | URL の打ち間違いを確認し、IDE を再起動。プロキシ環境では IDE のネットワーク設定を確認 |
| 書き込みで Ardulink に接続できない | ポートが Uno / Nano か確認 → 「2. Uno / Nano を Ardulink にする」をやり直す → 互換機は「Nano old bootloader」も試す |
| 接続はできるがチップが見つからない | D8–1 kΩ–PD1 の配線、GND 共通、CH32V003 の電源を確認。ブレッドボードの接触不良も多い原因です |
| 書き込めていたのに急に書き込めなくなった | スケッチが SWIO (PD1、J4M6 では 8 番ピン) を別用途に使っている可能性。CH32V003 の電源を入れ直した直後に書き込みを押す。D9 給電の配線にすると書き込みごとに電源が入れ直されるので復旧しやすくなります |
| Linux で `Permission denied` | `sudo usermod -aG dialout $USER` を実行して再ログイン。Ubuntu で CH340 互換機が認識されない場合は `brltty` をアンインストール |
| Windows で DLL が見つからないというエラー | Microsoft Visual C++ 再頒布可能パッケージ (x64) をインストール |
| macOS で「開発元を検証できません」 | システム設定 > プライバシーとセキュリティ で minichlink の実行を許可 |
| `Serial` の文字化け | ボードメニューの Clock とスケッチのボーレートを確認。変換器の GND もつなぐ |

詳細なログは **ファイル > 基本設定 > 「より詳細な情報を表示する」** の「書き込み」にチェックを入れると表示されます。

---

## リポジトリ構成

```
.
├── platform/                         ← ボードマネージャで配布されるプラットフォーム本体
│   ├── platform.txt                  ビルド・書き込みレシピ
│   ├── boards.txt                    CH32V003F4 / CH32V003J4M6 / CH32V006F8
│   ├── programmers.txt               Ardulink / Ardulink ファームウェア書き込み用
│   ├── cores/ch32v003/               Arduino API (ch32fun の上に実装)
│   │   └── ch32fun/                  ← CI が取得 (Git 管理外)
│   ├── variants/                     ピン定義 (ch32v003f4 / ch32v003j4 / ch32v006f8)
│   ├── libraries/                    Wire / SPI / CH32V003_Basics (サンプル)
│   └── firmware/ardulink/            Uno / Nano 用 Ardulink ファーム (.hex は CI がビルド)
├── scripts/                          取得・ビルド・パッケージ化・インデックス生成
├── .github/workflows/build.yml       CI / リリース
├── index-config.json                 ボードマネージャ用インデックスの設定
├── deps.env                          外部ソースの固定バージョン
└── docs/MAINTAINING.md               配布者向け手順
```

配布の仕組みやリリース手順は [docs/MAINTAINING.md](docs/MAINTAINING.md) を参照してください。

---

## ライセンス

このリポジトリのコードは [MIT License](LICENSE) です。
同梱・利用している外部ソフトウェア (ch32fun / minichlink、Ardulink、xPack GCC、libusb、avrdude) の
ライセンスは [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) を参照してください。

## 謝辞

- [ch32fun](https://github.com/cnlohr/ch32fun) (cnlohr ほか) — ランタイムと書き込みツール minichlink
- [arduino-ch32v003-swio (Ardulink)](https://gitlab.com/BlueSyncLine/arduino-ch32v003-swio) (Mark Boldyrev) — Arduino を SWIO 書き込み器にするファームウェア
- [xPack GNU RISC-V Embedded GCC](https://xpack-dev-tools.github.io/riscv-none-elf-gcc-xpack/) — コンパイラ
