# 配布者向けガイド

このリポジトリを GitHub で公開し、ユーザーが「追加のボードマネージャの URL」から
インストールできるようにするまでの手順と、仕組みの説明です。

## 配布の仕組み

```
git tag v0.1.0 → GitHub Actions (build.yml)
  ├─ minichlink をビルド      Linux x86_64 / Linux aarch64 / macOS universal / Windows x64
  ├─ Ardulink ファームをビルド  avr-gcc → ardulink_atmega328p.hex
  ├─ package                   ch32fun を取得して platform/ に配置 → tar.gz 化
  │                            ローカル HTTP サーバのインデックスから arduino-cli で
  │                            「ボードマネージャでのインストール」を再現し、全サンプルをコンパイル
  └─ release                   GitHub Release にアーカイブを添付
                               gh-pages ブランチの package_ardulink-ch32_index.json を更新
```

| 配布物 | 置き場所 |
|---|---|
| プラットフォーム `ch32v003-ardulink-<ver>.tar.gz` | GitHub Release |
| 書き込みツール `minichlink-<ver>-<host>.tar.gz / .zip` | GitHub Release |
| コンパイラ (xPack riscv-none-elf-gcc 14.2.0-3) | xPack の GitHub Release を直接参照 (再配布しない) |
| avrdude (Ardulink ファーム書き込み用) | Arduino 公式インデックスの `arduino:avrdude@6.3.0-arduino17` を参照 |
| インデックス `package_ardulink-ch32_index.json` | gh-pages ブランチ (GitHub Pages) |

インデックスは既存の内容にマージされるので、過去のバージョンもボードマネージャから選べます。

## 初回セットアップ

1. このリポジトリを GitHub に push します (公開リポジトリを推奨)。
2. **Settings > Actions > General > Workflow permissions** を
   **Read and write permissions** にします (Release 作成と gh-pages への push に必要)。
3. 最初のタグを push します (下の「リリース手順」)。成功すると `gh-pages` ブランチができます。
4. **Settings > Pages** で **Source: Deploy from a branch**、**Branch: gh-pages / (root)** を選びます。
5. README.md の `<OWNER>` / `<REPO>` を実際の値に置き換えます。
   インデックスの URL は次のとおりです。

   ```
   https://<OWNER>.github.io/<REPO>/package_ardulink-ch32_index.json
   ```

> private リポジトリでは `ubuntu-22.04-arm` ランナーが使えない場合があります。
> その場合 aarch64 Linux 版 minichlink はスキップされ (ジョブは失敗扱いになりません)、
> インデックスからもそのホストが省かれます。

## リリース手順

1. `platform/platform.txt` の `version=` を新しいバージョンにする
   (タグと一致しないと CI がエラーにします)
2. `platform/libraries/*/library.properties` の version も必要に応じて更新
3. コミットして push → CI が通ることを確認
4. タグを打って push

   ```sh
   git tag v0.1.0
   git push origin v0.1.0
   ```

5. Actions の **release** ジョブが終わったら、IDE のボードマネージャで新バージョンが
   表示されることを確認します (Pages の反映には数分かかることがあります)。

同じバージョンを出し直す場合は、GitHub の Release とタグを削除してからタグを打ち直してください
(インデックスの同じバージョンのエントリは置き換えられます)。

## 依存の更新

| 対象 | 変更する場所 | 備考 |
|---|---|---|
| ch32fun / minichlink | `deps.env` の `CH32FUN_REF` | `index-config.json` の `tools.minichlink.version` も上げる (同じバージョン番号で中身を変えない) |
| Ardulink ファーム | `deps.env` の `ARDULINK_FW_REF` | |
| libusb (macOS 版 minichlink) | `deps.env` の `LIBUSB_VERSION` | |
| コンパイラ | `index-config.json` の `tools.riscv-none-elf-gcc` | URL と SHA-256 は xPack の Release ページの `.sha` ファイルから。**rv32ec / ilp32e の multilib を含む版 (14.2.0-3 以降) であること**。GCC のバージョンが変わる場合は `platform.txt` の `compiler.cpp.multilib_include` 内の `14.2.0` も合わせる |
| avrdude | `index-config.json` の `externalToolsDependencies` と `platform.txt` の `tools.ardulink_fw.path` | 両方を同じバージョンに |

ch32fun を更新したときは、次も確認してください。

- `platform.txt` のリンカスクリプト生成 (`recipe.hooks.linking.prelink.1.pattern`) の定義が
  `ch32fun/ch32fun.mk` と一致しているか
- C++ のグローバルコンストラクタはコアの `main.c` が呼んでいる
  (固定中の ch32fun では `CallConstructors()` が `FUNCONF_USE_DEBUGPRINTF` 有効時しか定義されないため、
  `funconfig.h` で `FUNCONF_SUPPORT_CONSTRUCTORS 0` にしている)。ch32fun 側が直ったら戻してもよい

## ローカルでの開発

Arduino IDE / arduino-cli は スケッチブック`/hardware/<vendor>/<arch>/` に置いたプラットフォームも認識します。

Windows で `Filename too long` が出る場合は、作業フォルダを短いパスにしてください
(例: `BUILD_DIR=/c/tmp/ch32build bash scripts/fetch_ch32fun.sh`)。

```sh
# 1. ch32fun を取得 (platform/cores/ch32v003/ch32fun/ ができる)
bash scripts/fetch_ch32fun.sh

# 2. (任意) Ardulink ファームをビルド (avr-gcc が必要)
bash scripts/build_ardulink_fw.sh

# 3. スケッチブックにリンク (Linux / macOS の例)
#    ボードマネージャで入れたリリース版と区別するため、ベンダー名は別にしておく
mkdir -p ~/Arduino/hardware/ardulinkdev
ln -s "$PWD/platform" ~/Arduino/hardware/ardulinkdev/ch32v003

# 4. 全サンプルを全ボードでコンパイル
PACKAGER=ardulinkdev bash scripts/compile_examples.sh
```

この方法ではコンパイラと minichlink は自動で入らないので、先にボードマネージャから
一度リリース版をインストールしておいてください (ツールはそちらのものが使われます)。

パッケージとインデックスだけを手元で作る場合:

```sh
python3 scripts/package.py platform --version 0.1.0-local --no-firmware
bash scripts/build_minichlink.sh linux build/out/minichlink
python3 scripts/package.py tool --tag x86_64-linux-gnu --src build/out/minichlink
python3 scripts/gen_index.py --version 0.1.0-local --base-url http://127.0.0.1:8000/ \
    --repo OWNER/REPO --output dist/package_ardulink-ch32_index.json
```

(`gen_index.py` は必須ホストの minichlink がすべてそろっていないとエラーになります。
ローカル確認で一部だけ試すときは `index-config.json` の `optionalHosts` に一時的に追加してください)

## 対応チップを増やすとき

チップごとの違いは次の場所に集めています。

| 場所 | 内容 |
|---|---|
| `boards.txt` | `build.march` / `build.multilib_dir` (GCC の multilib)、`build.mcu_defines` (ch32fun の `CH32V003` / `CH32V006` + `CH32V00x`)、`build.ld_mcu` / `build.ld_index` (ch32fun.mk の `TARGET_MCU` / `TARGET_MCU_LD`)、`upload.maximum_size` / `maximum_data_size` |
| `cores/ch32v003/wiring_private.h` | タイマーの型、APB1 リセットレジスタ名、ADC 分解能などのレジスタ定義の差 (`CH32V00x` で切り替え) |
| `variants/<名前>/pins_arduino.h` | ピン名、アナログ入力、PWM ピン、Serial / Wire / SPI の既定ピン |

ch32fun.mk の該当 MCU のブロック (`-march`、`TARGET_MCU_LD`、`-D` 定義) と
`ch32fun.h` が読み込むレジスタ定義ヘッダ (V003 = `ch32v003hw.h`、V002–V007 = `ch32x00xhw.h`)
を確認し、コンパイル後に ELF のベクタテーブル (SysTick / USART1 / EXTI7_0 がコアのハンドラを
指していること) とメモリ配置 (`.map` の FLASH / RAM) を確認してください。

## 実機テストのチェックリスト

リリース前に、少なくとも 1 つの OS で次を確認してください。

- [ ] ボードマネージャからインストールできる
- [ ] Uno R3 に「ブートローダを書き込む」で Ardulink ファームを書き込める (Nano でも)
- [ ] Blink を → ボタンで書き込めて LED が点滅する (F4 / J4M6 / V006F8)
- [ ] SerialHello が USB-シリアル変換器で読める (48 MHz / 24 MHz の両方)
- [ ] Fade・ButtonInterrupt・AnalogReadSerial が動く (V006F8 は `analogReadResolution(12)` で 0–4095)
- [ ] I2CScanner でデバイスが見つかる
- [ ] Ardulink 書き込み装置選択時の「ブートローダを書き込む」(チップ全消去) が動く
