# macOSビルド

現在作れるのはLibISDB共通ライブラリ、CoreGraphicsテーマ描画ライブラリ、移植テスト、TS診断CLI。TVTest.appは未実装。
macOSでは描画にCoreGraphics.framework、INI文字コード変換にCoreFoundation.frameworkをリンクする。追加パッケージの導入は不要。描画単体テストはメモリ上のビットマップ、native-windowテストは実AppKitウィンドウを使用する。
最低デプロイターゲットは暫定macOS 13.3、必須対象はApple Silicon arm64。
最低OSでの実行は未検証。実機確認環境は`PORTING_STATUS.md`参照。
Styleの単位変換と物理ピクセル描画もテスト対象。AppKit境界は後述のnative-windowで検証する。主窓controllerと実画面間移動時の倍率選択は未完。
テーマ描画ライブラリには単色/通常（半透明を含む）/光沢/縞グラデーションに加え、単色・凹み・浮き出し枠線の物理ピクセル描画を含む。新しい依存パッケージは不要。
FillStyleの振り分けと枠→内側を描くBackgroundStyleの合成も実装済み。Style数値トークンの共有パーサーは実装済み。INIの行/セクション/項目切分けも共有化済み。macOSの読込専用INI入力も実装済み。既定CP932、明示UTF-8、UTF-16LE BOMを読み、共有解析へ渡せるUTF-16文字列を返す。ReadStyleEntriesで最初のStyles節の数値/bool/引用符文字列を型付きsetterへ渡せる。Settings節のDPI/4フラグの入力も接続済み。限定的な単一行文字描画と寸法測定は実装済み。GUI反映・保存は未実装。

必要なもの: Git、Apple ClangとmacOS SDK（Xcode/Command Line Tools 15.3以降が目安）、CMake 3.24以上、Python 3。
今回の検証はCMake 3.31.6。本家LibISDBに合わせC++20を使用する。

## 取得
移植履歴を含む公開Forkから取得する場合:

```sh
git clone --branch macos-port --recurse-submodules https://github.com/kanaxpon/TVTest.git TVTest
```

本家を直接取得する場合:

```sh
git clone --branch develop --recurse-submodules https://github.com/DBCTRADO/TVTest.git TVTest
cd TVTest
git switch -c macos-port
```

上記だけではこの移植差分は含まれない。移植差分のコミット/パッチが別途必要。
この作業ディレクトリは既にmacos-portを準備済み。
固定コミットは`PORTING_PLAN.md`参照。サブモジュール取得には`git submodule update --init --recursive`を使う。

## 構成・ビルド・テスト

```sh
cmake -S . -B build/debug -DCMAKE_BUILD_TYPE=Debug -DCMAKE_OSX_ARCHITECTURES=arm64
cmake --build build/debug --parallel 4
ctest --test-dir build/debug --output-on-failure
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=arm64
cmake --build build/release --parallel 4
ctest --test-dir build/release --output-on-failure
```

CMake未導入の場合はHomebrew等、またはプロジェクト内だけの仮想環境を使用できる:

```sh
python3 -m venv .tools/venv
.tools/venv/bin/python -m pip install cmake==3.31.6
```

その場合`cmake`/`ctest`を`.tools/venv/bin/cmake`/`.tools/venv/bin/ctest`に読み替える。環境はGit管理対象外。

## 診断ツール

```sh
build/debug/tvtest-tsinspect /path/to/authorized.ts
file build/debug/tvtest-tsinspect
otool -L build/debug/tvtest-tsinspect
```

188バイト整列したTSのパケット数と形式/連続性等のエラー数を表示する。終了値0=検査成功、1=不正/空/端数データ、2=引数/入出力エラー。
入力には本家LibISDBのFileStreamを使用し、EOFと読込失敗を区別する。デコード、EPG表示、サービス一覧のCLI表示、再生を行うツールではない。連続性判定は本家TSPacketの挙動（重複パケットをエラーと扱う等）をそのまま用いる。

## .app・配布・署名
現段階では.app、インストーラー、配布ZIPは生成しない。GUI実装後にMACOSX_BUNDLE、資産、依存ライブラリ同梱、rpathを検証する。
開発版はアドホック署名、正式配布はDeveloper IDと公証を区別する。正式署名/公証は未実施。
Gatekeeperを無効化する手順は提供しない。正式Release公開には管理者の明示承認が必要。

## トラブルシューティング
- LibISDBがない: サブモジュール初期化を実行。
- パッチ適用失敗: 固定コミットとパッチを照合。失敗を無視したりビルドツリーを手編集しない。
- `<format>`/concepts関連エラー: C++20対応Clang/libc++とSDKを確認。
- `char_traits<unsigned char>`エラー: 新しいlibc++で本家ARIBStringが使う非標準特殊化が削除されている可能性がある。現在は非推奨警告として残る。適合コンテナへの移行を別途検討し、無条件に警告抑制しない。
- Xcode未導入でもCLTとSDKがあれば本基盤はビルドできる。WindowsのMSBuildはmacOSでは実行できない。


テーマ色入力はReadColorSchemeColorsで指定キーを読める。本家21テーマを読み、Classicの色から1x/2xの同一物理ピクセル描画への接続を検証した。テーマ全体の既定値/補完・塗り/方向/枠線読込とGUI反映は未実装。Windows実画像との比較は未実施。


塗り/Gradient/方向/枠線の明示値もReadColorSchemeStylesで型付き入力できる。合成ファイルの設定から背景の枠→内側描画、1x/2xの同一物理矩形まで検証した。テーマ全体の既定値・継承・不足色補完は未実装。Windowsの実画像比較やGUIの完成を意味しない。


本家テーマの定数/メタデータを共有し、色2補完・順序付きコピー・混色をWindows/Macで共有した。明示値/欠落/連鎖/Normalとフラグ、ファイル入力との接続を検証済み。後半の補完とテーマ全体の読込・GUI反映はまだ未実装。


後半のGradientMap/BorderMap・Dark/Light補完、欠落時だけの設定継承、名前/Base入力も部品として接続済み。本家21テーマのFill設定読込と失敗時保持を検証した。一回の入力で全テーマを構築するローダー・GUI反映・保存は引き続き未実装。


ReadColorSchemeは一回のファイル入力で名前/Base・色・全補完・Fill/枠線まで接続済み。本家21テーマを読み、Classicの最終スタイルから既知枠色と1x/2xの物理4x4画素を比較した。元のGetterのSolid.Color/枠幅保持も維持する。ファイル名補完・パス保持・保存・GUI反映とWindows実画像比較は未完了。


ReadColorSchemeFileは全値入力に加えて、成功時の指定パス保持と空名へのファイル名補完まで接続済み。日本語/長い名前・空白名・既存名・失敗時保持を検証し、補完は本家の127コード単位→拡張子除去の順を維持する。GUI反映・保存・文字/窓の表示は未実装。


CIのmacOS標準ランナーはmacos-26の実行機未確保が続いたため、現在は標準arm64のmacos-15で代替検証する。Configureでarm64/deployment target 13.3を明示し、実行ホストのuname -mと生成CLIのlipo -archsもarm64単一を確認する。OSラベルはビルド環境の指定で、アプリの最低対象は従来の13.3のまま（最低OS実行は未検証）。公式の標準公開ランナーを使い、混雑解消は実行証跡で確認する。

CIは単一のarm64ジョブでDebug→Releaseを順次検証する。ローカルでも `bash tools/ci-macos.sh Debug` / `bash tools/ci-macos.sh Release` で同じ手順を実行できる（CMake/CTestがPATHに必要）。構成別build/debug・build/releaseへビルド/CTestログと19対象の解析結果を保存する。Debug失敗時もホスト検証が成功し取消されていなければReleaseを実行し、Debugの失敗は保持する。30分制限は実行時間であり、割当待ちを延長するものではない。

単一行文字描画の初期境界DrawThemeTextPixelsを追加したため、描画ライブラリはOS標準のCoreText/CoreFoundationもリンクする。フォントは呼出し側が物理ピクセルサイズのCTFontRefで指定する。初期family選択は後述のThemeFontへ追加したが、既定フォント/設定全体の対応付け・AppKit主窓controllerは未実装。CIの解析対象は文字テストを含む20対象になった。

文字寸法はMeasureThemeTextPixelsで未省略のCoreText行から取得できる。フォント/サイズ/入力規則は文字描画と共通で、結果は物理ピクセルの幅・上昇・下降・leading。ウィジェット高さやWindows TEXTMETRICに自動変換せず、既存Styleの寸法処理とは分離する。テスト/CI成果物のmac-text-reference.tsvに実フォント名を含めて記録する。

24回目: ReadFontSettingFieldsは単一フォント設定のカンマ項目を読める（原規則の63コード単位上限）。旧Name/Size/Weight/Italic・PointSizeの解決とCTFont生成は未実装。共有行高/設定項目テストを追加し、通常macOS CTestは24件、独立共通構成は15件（Windowsは実測診断を含む16件）、CI解析は22対象になった。

25回目: FontSizeFromLogHeightとMakeFontPointSize、ReadFontSizeSettingを追加。後者は.PointSizeと高さの優先順位を解決するサイズ成分で、旧Name/Size/Weight/ItalicやCTFont生成は含まない。CSettings intと同じ15コード単位の部分変換を使う。通常macOS CTestは26件、独立共通構成は17件（Windowsは18件）、CI解析は24対象。

## Phase 2: AppKitウィンドウ境界と標準ウィンドウ管理

管理者の明示例外として、macOSのタイトルバーとウィンドウ管理は標準NSWindowへ委譲する。赤・黄・緑はstandardWindowButtonの実体を使用し、閉じる/最小化/zoom/fullscreenは標準actionへ送る。Managed/FullScreenPrimaryでSpaces/Mission Controlへの参加を維持する。Windows風ボタンは描画しない。Windows側のウィンドウ管理は変更しない。TVTest固有のステータス/サイドバー/操作パネル/メニュー/番組表/設定/OSD/テーマの再現方針は維持する。

tvtest-macos-windowはARC/Objective-C++20とOS標準AppKitのライブラリ境界であり、主窓controllerや完成TVTest.appではない。メインスレッドで作成/操作/破棄し、描画callbackとdataは借用する。再利用sRGB bitmapは16384 pixels/辺、64M pixelsまでとし、共有描画の物理pixel契約を維持する。ThemeFontはfamily完全一致と0(default)/400/700・italicの初期範囲のみで、未対応family/weightは成功扱いしない。

tvtest-native-windowは実WindowServer上で標準3ボタン、作成/リサイズ/閉じる、2x backingの寸法と描画上下のRGB/Alpha完全一致を検証する。WindowServerがなければ77でSKIPし、検証成功と区別する。fullscreen/zoom/最小化と復帰は実機の明示実行で成功（fullscreenは完了通知まで待つ）。Mission Control/Spacesの実操作は未検証。CTestは29項目、Clang解析は29対象。tests/reference/windowsの実画面候補は786x436/96DPI。Windowsタイトルバーは保持した原本のままとし、Macとの比較では標準chromeを除いたTVTest固有領域を比較する。GUI一致の合格証拠ではない。

Phase 2フォント設定全体: StyleFont.hで元のStyle::Fontを共有する。WindowsはネイティブLOGFONT/既存比較のまま。Mac ReadFontSettingsは同じface初期化と既存INI/整数/サイズ解析を使い、一回の入力でprimary/旧形式/pointサイズを解決する。FontDescriptionはOS選択前のデータであり、GDIの完全互換を提供しない。装飾/幅/weight/charset等の実フォントへの対応付け、既定fontとGUI適用/比較は別の未完項目。同期ファイル入力をGUIスレッドへ追加しない。

CIホスト供給対応（2026-12-03）: macos-26のステップ開始前host未確保が繰返したため、公式公開標準ARM64のmacos-15で代替検証する。Intel/有料largeへ切替えず、uname/lipo、arm64指定、Debug/Release・全CTest/解析は維持する。供給状況は外部制約であり、実行されていないCIを成功と扱わない。
