# 移植状況 / Porting status

更新: 2026-12-01。初回作業、Phase 0初期調査とPhase 1ローカル基盤。
**完成した視聴アプリではない。TVTest.appと配布ZIPは未生成。**

## リポジトリ
- 本家develop `7e8551454fc718a68ef4e8cc4060b194c1862581`から履歴を保って取得。
- 作業ブランチ: `macos-port`。developへ変更を加えていない。
- LibISDB `b8e4cbbec01a8131982b79374e4f6910f84eff2c`と再帰fdk-aacコミットは元のまま。サブモジュール作業ツリーも変更なし。
- 本家remoteは`upstream`、push URLは`DISABLED`として誤送信を防止。ユーザーのForkはまだないと確認済み。
- 基盤・CI・資料は機能別のローカルコミットとして保存。Git作成者設定が未設定のため端末由来の情報が自動採用された。外部未公開。公開前にユーザーのGitHub用作成者情報を確認し、今回の未公開コミットのメタデータを整える必要がある。
- GitHub連携にFork作成機能がなく、ブラウザもGitHub未ログインのため公開Fork作成/push/PR/CI実行は未実施。

## 今回実施・実装
1. WindowsのVisual Studio構成、GUI/描画/設定/プラグイン/DirectShowとLibISDBの共通コードを調査・分類。
2. 共通LibISDBの既存CMakeを再利用するトップレベルCMakeを追加。C++20、arm64、Debug/Release、CTest対応。
3. 本家ソースを変更せずビルドツリーのコピーに最小パッチを適用。Apple SiliconのmacOS判定、Darwinオフセット、非ゼロseekの成功判定、UTF-8のchar8_t/char境界を修正。
4. `tvtest-tsinspect`を実装。188バイト整列TSを一定メモリで読み、本家TSPacketで形式と連続性を診断。空/端数/読込エラーを終了値で通知する。
5. 本家テストを再利用し、TS異常系、4GiB超の疎ファイル、seek/EOF、CLI異常入力テストを追加。
6. 最小権限・公式ActionsのSHA固定・公開標準ランナー限定のmacOS/Windows CIを追加。macOSはarm64 Debug/Release、Windowsは本家固定コミットとの比較。
7. 開発ドキュメントを整備し、本家READMEへ日本語/英語の現状を追記。本家クレジット/ライセンスは保持。

## 実行環境と検証
Apple Silicon arm64、実機OS表示 macOS 27.2.1 (26B131)、Apple Clang 21.0.0 (clang-2100.4.1.1)、SDK 27.2、CMake 3.31.6。
フルXcodeは未導入、Command Line Toolsを使用。診断CLIのLC_BUILD_VERSION minosは13.3。
最低対象macOS 13.3での実行は未検証。ARMバイナリをこの実機で実行した検証と区別する。

| 検証 | 結果 |
|---|---|
| arm64 Debugビルド + CTest | 成功、3/3。DebugではLibISDBのDEBUG定義も有効 |
| arm64 Releaseビルド + CTest | 成功、3/3 |
| Debug ASan + UBSan + CTest | 成功、3/3。実行範囲で指摘なし |
| 本家LibISDB単体テスト | 7ケース、85 assertions成功（CTestの1項目） |
| 追加の移植/CLIテスト | 2 CTest項目成功。内容はTESTING.md |
| clang静的解析 | tools/tsinspect.cppでdiagnosticsなし。全体解析ではない |
| Mach-O/動的依存 | arm64、libc++.1.dylib/libSystem.B.dylibのみ |
| CMake再構成/再ビルド | パッチ再適用と増分ビルド成功 |
| Workflow YAML | Ruby YAMLパーサーで構文確認済み。GitHub上での実行検証は未実施 |
| Windows変更前/変更後ビルド | 未実施。MSVC/Windows実行環境なし |
| GitHub Actions | 未実施。Fork/pushなし。成功とは報告しない |

ビルドログはローカル`build/debug/build.log`、`build/release/build.log`、`build/sanitize/build.log`、CTestは各`Testing/Temporary/LastTest.log`。
診断結果は`build/tsinspect.plist`。個人の絶対パスを含むローカルログはコミットしない。
CIは公開標準ランナーの無料条件を公式資料で確認し、非公開リポジトリではジョブをスキップする。
macOS側は追加の依存バイナリ取得が不要なので、初期段階ではキャッシュを設けていない。

## 部分実装・未実装
共通ライブラリのTS/EPG/字幕解析・RecorderFilterはコンパイル済みだが、視聴アプリへの接続は未実装。
以下はすべて未実装: 主窓/ステータス/メニュー/パネル/EPG/OSD/字幕GUI、映像音声デコード・同期・レンダリング、
1080i/59.94p、VideoToolbox/Metal/CoreAudio、Mirakurun/HTTP/TCP/UDP入力、チャンネル切替、視聴中録画、キャプチャ、
設定互換と保存先、ネイティブプラグイン、Retina/複数画面/全画面のGUI対応、.app/ZIP/正式署名/公証。
TS診断CLIは再生機能ではない。Windows用DLLをmacOSで動かす実装もない。

## 問題と制約
- 初回の追加テストでPOSIX SetPosの既存不具合を検出。lseekの非ゼロ成功を誤ってfalseにしていた。パッチと回帰テストで修正済み。
- UTF-8経路のchar8_tをstd::stringへ渡す型不整合と、Intel限定のmacOS判定/名前解決を修正済み。
- 本家の空白付きリテラル演算子はClang 21でdeprecated警告。UTF-8 ARIBStringのbasic_string<unsigned char>は非標準char_traitsでdeprecated警告。enumのフラグ/文字集合switchにも警告が残る。無条件な抑制・一括書換は行っていない。
- 将来のlibc++で非標準char_traitsが削除されるとビルド不能になる可能性。実際の削除版への対応は別作業。
- 本家POSIX入出力の一部はread/write失敗の詳細保持が不十分。今回CLIは独立した標準ifstreamで読込失敗とEOFを区別する。録画/ネットワークへつなぐ前にLibISDB側の異常処理を精査する。
- 診断CLIは188バイト整列限定、再同期や192/204バイト非対応。連続性判定は本家仕様を継承し、重複TSをエラーとして数える場合がある。
- GUI互換性、実放送/許諾TS再生、Mirakurun実機接続、長時間動作、A/V同期、リーク専用検査、TSan、ファジングは未検証。
- 外部TSの包括的安全性をこの小規模なテストだけでは保証しない。

## ライセンス・セキュリティ
GPL-2.0-or-laterを維持。今回macOSビルドではQt/FFmpeg/FDK等をリンクしていない。
合成テストデータのみ。実接続先、認証情報、放送録画、証明書は追加していない。
配布前に対応ソースと第三者ライセンスの監査が必要。SECURITY.mdの非公開報告先は未整備。
正式Release公開、署名/公証、管理設定変更、マージは行っていない。

## 次に優先する作業
1. GitHubへログインした環境で本家developを含む公開Forkを準備し、移植ブランチをpush。macOS/Windows CIの実結果を取得する。
2. Windows基準のスクリーンショット/操作とGUI依存をさらに精査し、AppKit/CG/CoreText境界で既存Theme/Styleの再利用を実証する。
3. 主窓・ステータス・メニューを本家の寸法/コマンド/資産で移植し、同条件比較を行う。
4. LibISDBフィルタグラフへ合成PAT/PMT/EIT等を接続し、解析統合テストを拡張。その後、固定構成のデコーダとTSファイル再生へ進む。

## 変更ファイル一覧
基盤: `CMakeLists.txt`, `.gitignore`, `.gitattributes`, `patches/libisdb/0001-macos-portability.patch`, `patches/libisdb/README.md`。
コード/テスト: `tools/tsinspect.cpp`, `tests/portability.cpp`, `tests/tsinspect.py`。
CI: `.github/workflows/macos.yml`, `.github/workflows/windows.yml`。
資料: `AGENTS.md`, `PORTING_PLAN.md`, `PORTING_STATUS.md`, `ARCHITECTURE.md`, `BUILD_MACOS.md`,
`GUI_COMPATIBILITY.md`, `TESTING.md`, `CONTRIBUTING.md`, `SECURITY.md`, `THIRD_PARTY_LICENSES.md`, `README.md`。

設計は既存コード再利用・局所パッチ・固定メモリ・RAIIを優先し、不要な抽象クラスは追加していない。
自身の変更について、所有権・境界・異常入力・Windowsソース不変・未対応表記・ライセンスをレビューした。
