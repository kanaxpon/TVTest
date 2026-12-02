デジタル放送汎用視聴プログラム実装研究資料
==========================================
デジタル放送汎用視聴プログラム実装研究資料(略称 TVTest)は、パーソナルコンピュータ上において、デジタル放送の視聴を行うプログラムの実装を研究する目的で頒布される研究資料です。

この資料は MPEG-2 TS を扱うための基本的な機能を実装しています。  
CAS 処理は実装されていないため、一般のテレビ放送を視聴することはできません。


依存ライブラリ
--------------
* [DirectShow BaseClasses](https://github.com/Microsoft/Windows-classic-samples/tree/master/Samples/Win7Samples/multimedia/directshow/baseclasses)
* [Fraunhofer FDK AAC](https://github.com/mstorsjo/fdk-aac)
* [FAAD2](https://github.com/knik0/faad2)
* [libmad](http://www.underbit.com/products/mad/)
* [liba52](http://liba52.sourceforge.net/)
* [libjpeg](http://www.ijg.org/)
* [libpng](http://libpng.org/)
* [zlib](http://zlib.net/)


ライセンス
----------
GNU General Public License v2.0 or later (GPL-2.0-or-later)


---

## 非公式macOS移植 / Unofficial macOS port

既存TVTestのGUI・操作性と本家の履歴を維持してApple Siliconへ移植する開発ブランチです。
**現在は共通ライブラリと診断CLIの基盤段階であり、テレビを視聴できるmacOSアプリはまだありません。**
本家TVTestの公式macOS版ではありません。既存Windowsコードとライセンスを保持しています。

対応済み: LibISDB共通部分のarm64ビルド、ARIB/ユーティリティの本家テスト、POSIXファイル/TSパケット検証、合成PAT/PMT/SDT/EIT/TOTによるサービス・番組・時刻の解析統合テスト、188バイトTS診断CLI、CoreGraphicsの単色/通常（半透明を含む）/光沢/縞グラデーション描画境界、macOSの読込専用INI入力・INIテキスト解析・型付きStyle項目読込・Style数値解釈・単位変換と物理ピクセル描画、単色/凹み/浮き出し枠線と背景合成。
未対応: GUI、映像/音声再生、Mirakurun/ネットワーク受信、EPG/字幕表示、視聴アプリの録画/設定/プラグイン連携。
暫定デプロイ対象macOS 13.3以降、Apple Clang、C++20、CMake 3.24以上、Python 3。最低OSでの実行は未検証。
ビルド・使い方は[BUILD_MACOS.md](BUILD_MACOS.md)、進捗は[PORTING_STATUS.md](PORTING_STATUS.md)、
参加方法は[CONTRIBUTING.md](CONTRIBUTING.md)、ライセンス一覧は[THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md)。

This is an unofficial, early-stage native Apple Silicon port of TVTest, preserving upstream history,
GUI design and behavior. It is not a replacement TV application and is not an official upstream macOS release.
The shared LibISDB core, a partial CoreGraphics theme backend and a 188-byte TS diagnostic CLI build on arm64; **there is no playable TVTest.app yet**.
GUI, media playback, Mirakurun/network input, EPG/caption display and application-level recording/settings/plugin integration are not implemented.
The provisional deployment target is macOS 13.3 or later (not runtime-tested at that minimum).
Build with Apple Clang, C++20, CMake 3.24+ and Python 3; see the build guide and status linked above.
TVTest and LibISDB remain GPL-2.0-or-later, with DBCTRADO and upstream contributors credited in their original notices.
See the contributing guide before submitting focused changes. The public project fork is https://github.com/kanaxpon/TVTest.

macOS移植はDPI/Styleとテーマ値全体の一回読込・補完・描画接続、ファイル名補完・読込元パス保持まで検証済み。CoreTextの限定的な単一行文字描画・寸法測定も検証済みだが、Windows実画像一致は未検証。GUI反映・保存・主窓・視聴アプリは未実装。詳細はPORTING_STATUS.mdを参照。
