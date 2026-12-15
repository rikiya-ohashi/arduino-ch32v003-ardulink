# Third-party notices

このパッケージは次の外部ソフトウェアを同梱、またはインストール時にダウンロードします。
各ライセンス本文は配布アーカイブ内の `LICENSE.*` ファイル、または各プロジェクトを参照してください。

| ソフトウェア | 用途 | 配布形態 | ライセンス |
|---|---|---|---|
| [ch32fun](https://github.com/cnlohr/ch32fun) (ch32fun.c / ch32fun.h / ch32v003hw.h / ch32fun.ld ほか) | ランタイム (スタートアップ・レジスタ定義・リンカスクリプト) | プラットフォームに同梱 (`cores/ch32v003/ch32fun/`, `LICENSE` 付き) | MIT |
| minichlink (ch32fun 内) | CH32V003 への書き込み (Ardulink 経由) | ツールとしてビルド済みバイナリを配布 (`LICENSE.ch32fun` 付き) | MIT |
| [arduino-ch32v003-swio (Ardulink)](https://gitlab.com/BlueSyncLine/arduino-ch32v003-swio) — Mark Boldyrev | Uno / Nano 用 SWIO 書き込みファームウェア | ビルドした `.hex` をプラットフォームに同梱 | MIT-0 |
| [libusb](https://libusb.info/) | minichlink の USB アクセス (Linux / macOS 版は静的リンク、Windows 版は DLL を同梱) | minichlink に含む | LGPL-2.1-or-later |
| [xPack GNU RISC-V Embedded GCC](https://github.com/xpack-dev-tools/riscv-none-elf-gcc-xpack) 14.2.0-3 | コンパイラ (GCC, binutils, newlib) | xPack の配布物をインストール時に直接ダウンロード (再配布しない) | GPL-3.0 (GCC Runtime Library Exception 付き)、newlib は BSD 系 |
| [avrdude](https://github.com/avrdudes/avrdude) 6.3.0-arduino17 | Ardulink ファームの書き込み | Arduino 公式パッケージ (`arduino:avrdude`) を参照 | GPL-2.0-or-later |

## LGPL (libusb) について

minichlink は libusb をリンクしています。libusb のソースコードは
<https://github.com/libusb/libusb> から入手できます。minichlink のソースは
<https://github.com/cnlohr/ch32fun> (使用コミットは `deps.env` の `CH32FUN_REF`) にあり、
`scripts/build_minichlink.sh` を使って任意の libusb と再リンクしたバイナリを作ることができます。
