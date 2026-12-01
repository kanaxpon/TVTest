# Third-party licenses

## この段階でビルド/リンクするもの
- TVTest: GPL-2.0-or-later。本家`README.md`と`doc/License.txt`、各ソースのDBCTRADO著作権を保持。
- LibISDB: GPL-2.0-or-later。`src/LibISDB/README.md`と`Documents/License.txt`、各ソースの表記を保持。
- Catch（本家同梱のテスト用ヘッダ）: Boost Software License 1.0。`src/LibISDB/Thirdparty/Catch/catch.hpp`内の表記を確認。診断CLIにはリンクしない。
- libc++ / libSystem: Appleのシステムライブラリを使用。バンドルへのコピーは行わない。
- CoreFoundation: macOSのシステムframeworkをINI文字コード変換に使用。バンドルへのコピーは行わない。
- CoreGraphics: macOSのシステムframeworkをテーマ描画境界で使用。バンドルへのコピーは行わない。共有ヘッダへ分離した本家コードの著作権/GPL表記は保持する。

今回の成果物はソースと開発用CLIのみ。GPLバイナリ配布時は対応する本家コミット、パッチ、ビルド手順、ライセンスを含む対応ソースを提供する必要がある。

## 取得されるがmacOS共通ビルドではリンクしないもの
fdk-aacサブモジュール（Fraunhofer FDK AAC個別ライセンス）、DirectShow BaseClasses、FAAD2、libmad、liba52、
TVTest_Image配下のlibjpeg/libpng/zlib、madVR等が既存Windowsツリーに存在する。
これらの存在はmacOSでの採用や再配布承認を意味しない。Windows既存ライセンスを削除しない。
fdk-aacの採用時は特許/ライセンス条件とGPL構成との適合を個別に解決する。

## 採用前に判断する候補
Qt 6はモジュールごとのGPL/LGPL/商用条件と依存物を確認する。
FFmpegは基本LGPL-2.1-or-later、構成によりGPLやv3等へ変わる。`--enable-nonfree`の再配布不可構成は採用しない。
採用モジュールとフラグを固定し、ライセンス表記・ソース提供要件を満たすまで配布しない。
macOS専用フォントやWindowsフォントの再配布権を仮定しない。

公式参照: https://doc.qt.io/qt-6/licensing.html 、 https://ffmpeg.org/legal.html 。
本書は初期調査の一覧であり、まだ行っていない最終配布ライセンス監査の完了を表すものではない。
