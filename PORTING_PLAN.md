# TVTest macOS移植計画

## 調査基準 (2026-12-01)
空の作業ディレクトリから、本家 https://github.com/DBCTRADO/TVTest のdevelopを履歴を省略せず取得。
TVTest: `7e8551454fc718a68ef4e8cc4060b194c1862581`。
LibISDB: `b8e4cbbec01a8131982b79374e4f6910f84eff2c`。
再帰サブモジュールfdk-aac: `c41c3c7516ea8d0d78a53b96b30bed3a29745cc6`。
ブランチはdevelop/master、本作業ではdevelopからmacos-portを作成。公開Fork https://github.com/kanaxpon/TVTest を作成し、移植履歴を含むmacos-portをpush済み。
本家への書き込みは行わない。既存READMEとライセンスは維持する。

## 実ソース調査による分類
「再利用可能」はmacOSアプリへの接続まで完成しているという意味ではない。

| 分類 | 対象・根拠 | 方針 |
|---|---|---|
| 1 変更なしで再利用 | LibISDB `TS/Tables`, `PSITable`, `Descriptors`, `PIDMap`, `PESPacket`, `EPG/EPGDatabase`, `MediaParsers/*` | 本家共通CMakeのライブラリを使用。PAT/PMT/NIT/SDT/EIT/TOT等の解析を再実装しない |
| 1 変更なしで再利用 | LibISDB `Filters/AnalyzerFilter`, `EPGDatabaseFilter`, `TSPacketParserFilter`, `TSPacketCounterFilter`, `RecorderFilter` | 共通ターゲットでコンパイル。個別の統合・異常入力検証は今後必要 |
| 2 軽微な修正 | `LibISDBBase.hpp`のIntel限定macOS判定、`Base/FileStreamPOSIX.cpp`のoff64_tとlseek、`Base/ARIBString.hpp`のUTF-8型、POSIXの作成フラグ/権限/エラーとEOF | ビルド時パッチ。元サブモジュールは不変 |
| 3 抽象化 | TVTest `BasicWindow`, `MainWindow`, `AppMain`, `AppCore`, `Command`, `Accelerator` | HWND/WndProc/WM_COMMANDからウィンドウ・入力境界を分離し、コマンドと状態遷移を残す |
| 3 抽象化 | `Theme`, `ThemeDraw`, `Style`, `StyleUtil`, `ColorScheme`, `DPIUtil` | 色・寸法・テーマキーは維持。Win32 RECT/HDC、DPI取得を境界へ |
| 3 抽象化 | `Settings`, `IniFile`, `ChannelList`, `ChannelManager` | 既存形式/順序を維持。IniFileのCreateFile、UTF-16、Windowsパスを個別移植 |
| 3 既存分岐活用 | LibISDB `Utilities/Thread`, `Lock`, `ConditionVariable`, `Base/FileStream*` | 標準スレッド/同期とPOSIX経路を再利用。GUIタイマーはMainWindowのSetTimerを分離 |
| 4 OS代替 | `DrawUtil`のGDI FillRect/GdiGradientFill、`Graphics`のGDI+、`DirectWrite`のD2D/COM | CoreGraphics/CoreText境界へ。描画命令、寸法、文字配置の意味を維持 |
| 4 OS代替 | `CoreEngine`が生成するBonDriverSourceFilter/ViewerFilter、LibISDB `Windows/Viewer/DirectShow`とレンダラー群 | TS解析とは分離し、入力・デコーダ・映像音声出力のみmacOS実装 |
| 4 OS代替 | `TVTest.rc`, `resource.h`, `Resource/*`, `Dialog`, `Options`と各設定ダイアログ | 同じID・項目順序・アイコンを参照する資産変換とメニュー/設定UIの移植 |
| 5 バイナリ互換困難 | TVTest `Plugin.cpp`のLoadLibrary、SDKのWin32型、LibISDB `Windows/Base/BonDriver` | Windows DLLの直接実行は非対応。将来ネイティブABIを別途検討 |

`ProgramGuide.cpp`はWM_PAINT/WM_COMMAND、`StatusView`、`PanelForm`、`SideBar`、`ControlPanel`もWin32 UIに結合している。
GUIクラス全体を無修正でコンパイルできる状況ではない。GUIロジックの抽出範囲は段階ごとに精査する。
字幕はCaptionParser/CaptionFilterのコンパイルまで。ARIB字幕の描画・DRCS・タイミングは別の移植課題。

## Windows基準
`src/TVTest.sln`はWin32/x64、Debug/Release/Release_MD。`Common.props`はVS2019 v142/VS2022 v143、Windows SDK 10.0。
TVTestは`stdcpplatest`、LibISDB共通CMakeはC++20。別のLibISDB.slnとLibISDBWindows.lib、DirectShow BaseClasses、AAC等が必要。
ローカルmacOSにはMSVC/Windows SDKがない。CIは固定本家コミットと移植ブランチを別ジョブで比較し、53ed30a3では両方のx64 Releaseビルド・本家テストに成功した。実行証跡はSTATUS参照。

## 技術比較・判断
| 候補 | 親和性・GUI再現性・保守性 | コスト・性能・依存・テスト | 判断 |
|---|---|---|---|
| AppKit + Objective-C++ + CoreGraphics/CoreText | C++を維持し、OS窓/入力と既存描画モデルを接続できる。文字メトリクスは要比較 | macOS専用の実装は必要。システム依存のみ。GUI比較が不可欠 | GUI境界の第一候補。実証前の暫定判断 |
| Qt 6カスタム描画 | C++親和性は高い。標準Widgetへの置換は互換性を損ねるため不可 | 再現には個別実装が必要。配布サイズ、追加依存、モジュール別ライセンス確認 | 今回は追加しない。AppKit実証後に比較再評価 |
| Win32限定互換層 | 呼出構造を残しやすい | GDI/COM/ダイアログ/リソース/メッセージの広範囲な模倣は高コスト。見かけの型だけのスタブは禁止 | 小さな値型/描画境界だけ検討。汎用Win32実装は採用しない |
| FFmpeg | TS入力後のMPEG-2/AVC/HEVC/AACとbwdifの候補 | VideoToolboxとの接続、A/V同期、ビルド構成別ライセンスが必要 | Phase 3で構成を固定して導入検証。現時点では未リンク |
| VideoToolbox + Metal + CoreAudio/AudioToolbox | OSのデコード/描画/出力境界に限定できる | コーデックごとのHW可用性、SWフォールバック、同期の検証が必要 | 段階導入候補。MPEG-2 HW対応を仮定しない |
| 標準C++/POSIX | 既存LibISDB分岐と親和性が高くテスト可能 | 追加の実行時依存が少ない | 今回採用 |

最低デプロイターゲットは暫定macOS 13.3（libc++ std::formatのランタイム境界を考慮）。最低OSでの実行保証は未検証。
ツールチェーンはXcode/CLT 15.3以降を目安とし、実際の検証版はSTATUS参照。C++20はLibISDBのconcepts/bit/formatに合わせる。
長期保守とOSのセキュリティ更新状況を踏まえ、正式配布前に最低OSを再決定する。

## フェーズと終了条件
| Phase | 終了条件 | 現在 |
|---|---|---|
| 0 調査 | コミット/ライセンス/OS依存を記録し、Windows基準とGUI方式を実証 | 初期調査済み。Windows基準CI成功。GUI実証は未完 |
| 1 基盤 | arm64 Debug/Release、共通LibISDB、異常系テスト、CI実行成功 | ローカル3構成と53ed30a3のmacOS/Windows CI成功 |
| 2 最小GUI | 本家レイアウト/資産/コマンドで主窓・ステータス・メニューを比較 | 共通描画型とCoreGraphicsの単色/通常（半透明を含む）/光沢/縞・枠線・背景境界を部分実装。標準AppKit窓/描画境界は実装・実機検証済み。TVTest主窓controller/メニュー/入力/同条件比較は未完 |
| 3 TS再生 | 許諾TSでデコード/音声/同期/1080i→59.94pを実測 | 診断CLIのみ。再生未実装 |
| 4 ネットワーク | 公式Mirakurun APIとHTTP/TCP/UDP、取消/再接続/切替のモック試験 | 未着手 |
| 5 GUI機能 | EPG/OSD/字幕/設定/テーマ/操作を同条件比較 | 未着手 |
| 6 録画等 | 録画・キャプチャ・設定互換を異常系含め検証 | 未着手 |
| 7 安定化 | 長時間/A-V同期/CPU/メモリ/通信復旧/画質を実測 | 未着手 |
| 8 配布 | .app/依存同梱/ライセンス/署名区分/ZIP/対応ソースを検証 | 未着手 |

次はAppKit描画境界で既存Theme/Styleの再利用を実証し、GUIの独自再設計を避ける。
Mirakurunは接続先未提供・未実装。API確認は実装時に公式仕様で行う。

## 参照
- https://developer.apple.com/xcode/cpp/ （C++ツールチェーン機能）
- https://docs.github.com/en/actions/reference/runners/github-hosted-runners （公開標準ランナーは無料、macos-15 arm64）
- https://doc.qt.io/qt-6/licensing.html （モジュール別GPL/LGPL/商用）
- https://ffmpeg.org/legal.html （LGPL基盤と構成によるGPL等）
具体的な第三者ライセンスは`THIRD_PARTY_LICENSES.md`。採用前に公式ソースと実際のビルド構成を照合する。

## 継続作業 (2026-12-01、2回目)
共通FileStreamのPOSIXエラー/EOF/ファイル作成を移植差分として修正し、TS診断CLIも本家FileStreamへ接続した。
本家TSPacketParserFilter→AnalyzerFilterの合成PAT/PMT/SDT/EIT/TOT統合テストを追加。基本サービス/番組/時刻取得とリセットを実証した。
サービス/番組のGUIまたはCLI表示、EPGDatabaseへの蓄積、ネットワーク視聴を実装したものではない。
次の優先課題は引き続きFork/CI、GUI描画境界とWindows参照の確保、複数サービス等の解析統合範囲拡張。

## 継続作業 (2026-12-01、3回目)
本家DrawUtil/Themeから色とグラデーション型・回転処理を共有ヘッダへ分離し、CoreGraphics描画境界を追加した。
元の型をそのまま受けるためGUIの配色/状態モデルを新設しない。WindowsのCOLORREF変換とGDI描画は維持する。
まず単色と不透明Normalの4方向に範囲を限定し、対応外は明示的にfalseを返す。ビットマップ検証とWindows画像比較は区別する。
AppKit主窓、CoreText、Style単位/DPI、枠線・光沢等の移植と比較が残る。現時点ではAppKit採用の実証完了とはしない。

## 継続作業 (2026-12-01、4回目)
Styleの単位/値型を共有化し、本家の単位係数とMulDiv仕様に基づくToPhysicalPixelsを実装した。
CoreGraphicsのDrawThemePixelsで変換済み物理矩形を受け、1x/2xの画素比較とDPI/backing倍率の二重適用防止を検証する。
Windows既存CStyleScalingは維持し、実MulDivと照合する独立テストをCIへ追加した。Windows実行は未検証。
Styleファイルの読込、UI倍率選択、CoreText、AppKit主窓、Windowsの画像比較は残る。

## 継続作業 (2026-12-01、5回目)
本家のBorderType/BorderWidth/BorderStyleとMixColor/明暗色計算を共有化し、CoreGraphicsへ枠線描画を追加した。
描画順、DPIによる各辺の幅、1px枠の角、描画後の内側矩形をテストする。元のGDI描画は保持する。
Windows画像比較は未検証で、極小矩形のGDI挙動との一致を保証しない。Style読込、背景との統合、CoreText、AppKit主窓は今後の作業。

## 継続作業 (2026-12-01、6回目)
本家の塗り/背景/前景/Style型とGetSolidColor/MixStyleを共有化し、枠→内側の背景合成をCoreGraphicsへ接続した。
未対応塗りを先に拒否し、成功時だけ内側矩形を返す。空の内側は無描画で枠の成功を返し、Windowsの戻り値との一致は未保証。
CoreGraphicsなしの共有値テストを独立構成にも追加し、Windows CIでの共有ヘッダ/COLORREF検証を用意した。Windows実行・画像比較は未検証。
次はStyle/テーマの読込、光沢/縞/半透明、CoreText、AppKitの主窓とイベント接続へ進む。

## 継続作業 (2026-12-01、7回目)
本家FillGlossyGradientの4方向、白の混合比、整数分割とCOLORREFのAlpha無視をCoreGraphicsへ移植した。
既存の通常グラデーション描画とRAIIを利用し、低水準/物理ピクセル/背景の各入口で扱う。Windowsの描画コードは変更しない。
1x/2x、狭い/奇数幅、負の原点、色fixture、背景統合を検証。Windows画像の補間一致、AppKit GUIとの接続は未検証。
次はFork作成とCI、Style/テーマ読込、縞/半透明Normal、CoreText、主窓とイベント接続へ進む。

## 継続作業 (2026-12-01、8回目)
53ed30a3のmacOS Debug/Release CI成功とWindows本家基準/移植ビルド・本家テスト・共有テーマ値/MulDiv検証成功を確認した。
本家FillInterlacedGradientの色/位相/1px fallbackをCoreGraphicsへ移植。相対int64計算と可視行/列だけの反復で巨大矩形の不要な描画を避ける。WindowsのGDIコードは変更しない。
固定RGB・1x/2x・4方向・クリップ・背景・座標異常をローカル検証。GUI主窓、Windows画像比較、Style/テーマ読込、半透明Normal、CoreTextは残る。

## 継続作業 (2026-12-01、9回目)
00e28d5cのmacOS/Windows全ジョブ成功とNode 20非推奨警告の解消を確認した。
通常グラデーションの半透明経路を追加。元のRGB/Alphaの分離、端点Alpha整数補間、1px平均、鏡像の分割/反転を維持する。CGGradientと既存RAII、可視行/列だけの反復を使い、新規バッファ/依存は追加しない。
ローカル3構成で単体/背景/状態復元/異常入力を検証。Windows実画像の補間・合成丸めとの比較、Style/テーマ読込、CoreText、AppKit主窓は残る。

## 継続作業 (2026-12-01、10回目)
Style.cppの数値/単位解釈をStyleParsing.hへ共有化し、Windowsの既存ParseValueも同じ処理へ接続した。有効な符号付き10進数と単位の意味を維持し、範囲外は明示的に拒否する。
ASCII/wide、本家Styleファイルの数値例301件とDPI変換、境界・異常入力を検証。Windows独立テストとmacOS静的解析にも組み込み、6a8e176eのmacOS/Windows全CIジョブ成功を確認した。
これは数値トークンの解釈段階。INI全体の文字コード/セクション/キー/上書き順、bool/文字列/設定適用、CoreText、AppKit主窓は引き続き残る。

## 継続作業 (2026-12-01、11回目)
本家INIの行・セクション名・項目分割規則をIniParsing.hへ共有化し、Windowsの既存Parse/CEntryも利用する。コメント/重複/空行/値の空白と引用符、改行と終端NUL、短いセクションの既存挙動を維持する。
char/wchar_t/char16_t、本家Styleファイルの無効化済み項目と数値例301件を検証し、実装e03bf034のmacOS/Windows全CIジョブも成功した。ファイルI/O、文字コード変換、検索/上書き/保存はWindowsの既存処理を保つ。
次はこのテキスト境界をmacOSのファイル入力・文字コード変換と接続し、設定適用を検証する。CoreText/AppKit主窓と実画像比較も残る。

## 継続作業 (2026-12-01、12回目)
macOSに読込専用INI入力を追加した。本家の1MiB上限/短いファイル規則とUTF-16LE BOMを維持し、CP_ACPの代わりに既定CP932・明示UTF-8を区別する。共有INI/Style処理へ渡せる所有UTF-16文字列を返す。
本家CP932ファイル、日本語パスと拡張文字、サロゲート、入力異常・サイズ・出力不変を検証。不正文字列は置換せず拒否する。Windows側のI/O/文字コード処理は変更しない。
次は読み込んだセクション/設定値の適用と既存の検索・上書き規則を接続する。保存、CoreText、AppKit主窓、実画像比較は残る。

## 継続作業 (2026-12-01、13回目)
本家Loadの型付き値振分けをStyleEntries.hへ共有化し、Windowsの既存Setを利用する。macOSはReadStyleEntriesでファイル入力から最初のStyles節の数値/bool/文字列をsetterへ渡せる。
最初の節、重複順序、キーの大小文字、型変更と不正値スキップ、引用符・空白、boolの元の先頭小文字判定を検証。別の設定モデルを新設せず、既存の型とSet境界を利用する。
Settings節のDPI/表示フラグ入力とサイズ/余白取得は接続済み。UI状態・コマンドとの接続、保存、CoreText/AppKit主窓と実画像比較は残る。


## 設定とレイアウトの接続（継続作業14回目）
SettingsParsing.hは本家CSettingsのyes/no/true/false解釈を共有する。Settingsは大小文字を区別せず、最初の節・最初のキーを使い、外側の引用符だけを除く。bool値の空白は除去しない。Stylesの既存boolの先頭小文字判定とは別の契約である。
ReadStyleConfigurationは一回のファイル読込から、SettingsのDPI・HandleDPIChanged・ScaleFont・UseDarkMenu・DarkDialogを先に通知し、Stylesを後に通知する。欠落・無効値は呼出し側の既定値を保持する。Windows固定バッファに合わせDPIは先頭15文字、boolは先頭7文字を解釈する。macOS DPIは厳密な正の整数のみとし、StrToIntの不正値の部分解釈は模倣しない。
StyleLayout.hは既存Getのサイズ/余白検索を共有し、共通余白→各辺の上書き順、未指定値、単位を保持する。新しい設定モデルは作らず、既存Windows Mapと呼出し側setter/getterへ接続する。GUIへの反映・保存・CoreText/AppKit主窓・Windows実画像比較は未実装。同期入力はGUIスレッドから呼ばない。借用viewを保持する場合はコピーし、setter例外は伝播し巻戻しは行わない。


## テーマ色入力（継続作業15回目）
SettingsParsing::ParseColorは本家CSettings::ReadColorの先頭#・7文字・非trimと各2桁のHexStringToUInt変換を共有する。不正hexも成分ごとに読めたところまでの値（先頭不正は0）になる既存挙動を維持し、Alphaは255とする。Windowsは固定バッファとCOLORREF変換を保つ。
macOS ThemeInput.hのReadColorSchemeColorsはLoadIniTextを一回呼び、指定したColorSchemeキーを指定順で通知する。最初の節/キー・外側引用符・7文字切捨てを維持する。欠落/無効値は通知せず、呼出し側の既定値を保つ。callbackが保持する名前/値はコピーする。setter戻り値は無視、例外は伝播し、先行更新を巻き戻さない。読込/デコード失敗時には通知しない。同期I/OはGUIスレッドから呼ばない。
これは色入力だけであり、CColorSchemeの名前/Base・色補完マップ・塗り/グラデーション/方向/枠線・保存・GUI接続は含まない。本家の既定色や不足項目の補完を独自に作らない。

次の調査で注意する本家規則: ColorSchemeの塗り読込は{}Style、保存は{}Typeという異なるキーを使う。移植時に勝手に同一化しない。Gradient/GradientDirectionはColorScheme節、枠線はStyle節であり、Styles節と混同しない。CColorScheme::Loadの色1から色2への補完・LoadedFlags・色/混色/GradientMap/BorderMapの順序と、不在と不正トークンで異なる分岐を先に精査する。今回はその実装を変更していない。


## テーマ設定の型付き入力（継続作業16回目）
ThemeParsing.hの名前表を本家CColorSchemeの読込と保存で共用し、塗り/Gradient/方向/枠線のenumを解析する。名前の順序・保存語は維持する。Windowsは元のlstrcmpi比較と固定バッファを使い、既定値・欠落時だけの継承・不正値時の挙動・LoadedFlags・補完マップの分岐は変更しない。Macの既知予約語比較はASCIIの大小文字非区別、値のtrimはしない。
ReadColorSchemeStylesは一回のファイル読込から、ColorSchemeStyleKeysで指定した既存キーを塗り→Gradient→方向→枠線のグループ順で型付きsetterへ通知する。枠線はStyle節、他はColorScheme節。最初の節/キー・外側引用符・127文字バッファ境界を維持し、有効な明示値だけを通知する。これは完全なCColorSchemeの構築順ではない。欠落と不正値を通知有無から推測せず、完全なローダーではFindFirstValueの結果を使って区別する。
色入力と同じ借用/例外/失敗時無通知契約とし、GUIスレッドで同期I/Oを呼ばない。読込{}Styleと保存{}Typeの違い、StyleとStyles節の違いを勝手に統一しない。既定値/継承/不足色補完・名前/Base・保存・GUIへの反映はmacOS未実装。

次の補完移植で保つ順序: 明示色読込/LoadedFlagsリセット→色1から色2の補完とNormal設定→ColorMap→MixMap→塗り/Gradient/方向（欠落時継承）→GradientMap→枠線既定値/明示読込→BorderMap→Dark/Lightの未読込色補完。BorderMapの型継承ではBorderLoadedを立てず、色コピーではLoadedFlagsを立てる。Load冒頭に独自のSetDefaultを追加しない。ColorInfoの色/名前、GradientInfoの方向/2色、BorderInfoの型/色の本家メタデータを先に共有化する必要がある。今回は表や補完処理を変更していない。


## テーマメタデータと初期補完（継続作業17回目）
ColorSchemeData.hと共有.incへ本家の234色・56Gradient・55枠線の番号/名前/既定値/色参照とカスタム既定枠線を分離した。WindowsのCColorSchemeは元の公開匿名enumとCOLORREF型を保ち、同じ行を再利用する。共有.incは宣言内の断片で、複数のclass/namespace/配列で使うためガードを付けない。元データとの全行・順序一致を機械照合した。色の表はpacked COLORREF（0x00BBGGRR）と未指定Light色の0xffffffffを保ち、画素を扱う際は既存ThemeColorへ接続する。
ColorSchemeFallback.hは本家の初期補完を共有する。ApplyGradientColorFallbacksで色1→欠落色2とNormal設定、その後ApplyColorFallbacksでColorMap→MixMapを適用する。明示値を上書きせず、設定したLoadedFlagsは後続行で利用する。Windowsは既存配列/bitsetと元のMixColorを使い、macOSは同じ処理へThemeColorを渡せる。混色は128:127・255除算切捨てを維持する。入力状態のリセットは行わない。
後半のGradientMap/BorderMapとDark/Light補完・名前/Base・ファイルローダー全体・保存・GUI反映は未実装。これらを省いた入力/初期補完を完全なテーマ読込と呼ばない。


## 後半補完と設定解決（継続作業18回目、2026-12-02）
ColorSchemeFallback.hにGradientMap/BorderMapと最終Dark/Light補完を共有化した。表の全行と順序を元ソースと照合済み。グラデーションは色1のLoaded状態だけを条件として2色と塗り全体を継承するため、色2のみ明示済みでも上書きされる。枠線の型継承ではBorderLoadedを変更せず、色の継承は型と独立してLoadedFlagsを立てる。最終Base補完は異なる有効Light既定値を持つ未読込色だけを対象とする。
ColorSchemeSettings::LoadFillSettingsは元の既定値設定→明示値→欠落時だけの継承を共有する。127コード単位・非trim・{}Style読込を維持し、Windowsは元のCSettings/lstrcmpiを渡す。空や不正値が存在した場合は継承しない。色等の無関係な状態はリセットしない。metadataキーは元の128文字バッファ内に収まるASCIIであることを検証する。
macOS ReadColorSchemeFillSettingsは節の存在確認後に同じ解決処理を使う。ReadColorSchemeHeaderは名前とBaseを入力し、欠落/不正値は前値を保持し、明示空名は消去する。127/7 UTF-16コード単位を保つ。欠落節/入力失敗で出力不変。名前は所有文字列へコピーし、Baseは既存enumへ変換するためのboolで表す。同期I/OはGUIスレッドから呼ばず、例外は伝播する。
一回のファイル入力で全段階をまとめるローダー、ファイル名からの名前補完、GUI反映・保存は未実装。後半補完の部品が実装済みであることと、テーマ全体の読込完了を区別する。

次は一度LoadIniTextして、ColorScheme節の検証→Name/Base→LoadedFlagsリセット/明示色→初期補完→LoadFillSettings→GradientMap→枠線既定値/明示値→BorderMap→Base補完の順で接続する。共有済み処理を再実装せず、前値保持と出力失敗契約を決めてから接続する。既存Theme::FillStyleへ描画用の色を設定する場合は、補完がすべて終わった色配列から反映する。


## 一回のテーマ入力と描画接続（継続作業19回目、2026-12-02）
ColorSchemeLoad.hのStateViewは元の色/Fill/枠線配列とLoadedへの借用viewで、所有する代替モデルを作らない。SetDefaultValuesとLoadValuesを分離し、本家の前色・名前・フラグのライフサイクルを維持する。LoadValuesは既存の補完/Fill解決を全順序で呼び、Windows CColorSchemeも同じ処理を使う。WindowsはColorScheme→Styleの節切替、CSettingsの引用符処理・固定バッファとlstrcmpiを維持し、色は元どおり先頭7コード単位を解釈する。
macOS ReadColorSchemeはLoadIniTextを一回だけ呼び、Name/Base→Loadedリセット/明示色→初期補完→Fill→GradientMap→枠線→BorderMap→Baseへ接続する。初回の配列はSetDefaultValuesで初期化し、Loadで勝手に初期化しない。I/O/デコード/必須節失敗は全出力不変。例外は伝播し途中更新は巻き戻さない。同期I/OをGUIスレッドで呼ばない。
ColorSchemeStyle.hは補完後の色配列から既存Themeスタイルを取得する。本家GetFillStyleと同じくSolid.Colorは上書きせず、Border幅も保持する。色なしは透明、無効index/null出力は無変更で拒否する。Windowsも同じ取得を使う。Classicの全ファイル入力→最終背景→1x/2x同一物理画素の接続を検証した。
ファイル名からの名前補完、読込元パスの保持、保存/GUI反映は未実装。この段階はテーマ値全体の読込・描画接続であり、GUI全体の再現やWindows実画像比較の完了ではない。

次はファイル名補完/パスの責務を本家Load(path)と照合し、CoreText/AppKitの表示境界とWindows参照画像の準備へ進む。Solid.ColorをGradient.Color1へ独自にコピーするなど既存Getterの意味を変更しない。保存やUI状態の設計変更は読込処理と混ぜない。


## ファイル名とパスの境界（継続作業20回目、2026-12-02）
ColorSchemeFile.hのFileNameFallbackは本家Load(path)の127コード単位の固定長コピー→拡張子除去を共有する。先頭/末尾/複数ドット、空白、終端NULを保持し、trim・case・Unicode正規化はしない。basenameの取得はWindows PathFindFileNameとmacOS native path.filename()の各OSへ残す。拡張子の空白制限はMicrosoft仕様を参照し、細部はWindows PathRemoveExtensionWとの5,471件比較で照合する。
macOS ReadColorSchemeFileは一回の全値入力の成功後に指定されたnativeパスをそのまま記録し、最終Nameが空の場合だけbasenameで補完する。明示空名は補完、既存非空名と空白だけの名前は維持する。I/O/必須節の失敗はパスを含む全出力不変。名前変換/割当例外は伝播して部分更新を巻き戻さない。パスの絶対化・正規化・実体解決はしない。POSIXの不正Unicodeファイル名からUTF-16への変換例外はこの契約に従う。
初回のSetDefaultと再読込の前値保持は従来どおり。GUI反映・保存・視聴は未実装。文字/窓の表示境界を次に進める。

文字境界の着手調査: CStatusItem::DrawTextはSINGLELINE/VCENTER/NOPREFIXを基本に、水平中央と末尾省略のフラグを使う。TitleBar/PanelFormも同系列。Theme::Draw(Foreground)はNoneで無描画成功、未知Fillは失敗、Gradientは既存MixColorで前景色を作り、COLORREF変換でAlphaを無視する。呼出し側で選んだフォントを使い、文字色/背景モードを復元し、矩形はコピーする。CoreTextの初期範囲を決める前にこれらを同条件比較し、無断のフォント/配置変更や広範なDT_*互換層は作らない。


macOS CI追加対応: macos-15は公式arm64ラベルだったが待機が継続したため、ユーザー指示で別の公式標準arm64環境macos-26へ切替。ホストと生成物のarm64を検証し、CMake targetも明示する。今後はこの設定の実行結果を確認し、ラベル変更だけで解消したと推測しない。

継続作業21回目: macos-26でも前回CIはステップ開始前にホスト未確保で失敗した。同様の報告は https://github.com/actions/runner/issues/4833 を参照。Debug/Releaseを単一arm64ジョブへまとめ、必要なVM割当を2台から1台へ減らす。テスト/解析の範囲は維持するが、GitHub側の供給不足解消は保証しない。新規GUI実装より先にこの実行結果を確認する。

継続作業22回目: CoreTextの単一行文字描画境界を追加。Theme::ForegroundStyleの色、縦中央/水平中央、literal &、クリップ/末尾省略と物理ピクセルを検証する。これは限定範囲の初期実装であり、改行/制御文字は拒否、GDI単語境界省略・フォントメトリクス/Windows実画像は未照合。次はWindows側の同一入力で基準を取り、フォント設定と寸法測定の責務を固めてからStatusView/TitleBarのAppKit接続へ進む。フォントを無断で置換した主窓やダミー完成アプリは作らない。

継続作業23回目: Windows実APIの36ケース（4文字列×9幅）の省略文字列/フォント寸法と、Macの同一fixtureによる実フォント/行寸法をCI成果物へ保存する。MeasureThemeTextPixelsは描画と共通の検証/CTLine生成・測定を使う。数値の取得とWindows互換の確立を区別し、実フォントとfallback/文字幅/丸め/省略規則の差を観測してから変更する。

23回目の比較結果: GDIの3periodと最低先頭保持を根拠としてMacの省略表示を修正。Arial要求でも英字の未省略幅はWindows176とMac178.0224609375で差があり、GDIの21-3=18という高さ契約をCoreText行高へ直接置換しない。次はフォント設定と本家Style/行高の接続、Windowsの同一条件画像を優先し、文字描画の完了や主窓完成を主張しない。

24回目: 行高の原式をFontMetrics.hへ共有し、Windows呼出しも接続。LOGFONTのフィールド字句規則も共有し、Windowsの数値変換/固定バッファとMacのraw項目入力を分けた。フォント設定の完了にはStyleUtil::ReadFontSettingsの旧Name/Size/Weight/Italicと.PointSize、AssignFontSizeFromLogFontのサイズ解決、OS別フォント選択が残る。CoreTextの行高で原式やEM高さを置換せず、GUIへのフォント適用とWindows画面比較を次へ進める。

25回目: 高さ→pointサイズを共有しabs(INT_MIN)/overflowを防止、明示.PointSizeの0/非0単位規則をWindowsと共有した。Macのサイズ成分は.PointSize優先と空/欠落時だけ旧高さへ戻る。SettingsIntegerの15文字・部分変換・下位32bitをnative比較する。残りは旧Name/Size/Weight/Italicを含むフォント全体の状態/既存初期化順、OSフォント選択・GUI適用と画像比較。サイズ成分の完成を主窓/フォント全体の完成と混同しない。

## Phase 2 継続管理（管理者方針更新）
完了条件は既存表の「本家レイアウト/資産/コマンドで主窓・ステータス・メニューを比較」のまま維持する。必要なビルド/テスト/CI・レビュー・重大不具合なし・資料/STATUS一致も必須。以下を未完のまま削除/緩和しない。
- フォントの旧形式/全体解決、OSフォント選択、文字メトリクス/省略の比較。
- 本家の主窓・タイトル/ステータス/メニューと既存資産・Styleを接続する実GUI。
- マウス/キーボード/コマンドとフォーカス・倍率/サイズ変更の接続。
- Windows版の同条件画像/操作による比較と必要な修正。
- 最終のarm64 Debug/Release、Windows回帰、テスト/Actions/レビューと資料の一致。
個別課題やCI成功で終了せず、制約で進められない課題は理由を記録して同フェーズの別課題へ進む。Phase 2完了後のPhase 3移行は管理者の指示待ちとする。

### Phase 2の明示例外: macOS標準ウィンドウ管理
管理者追加指示により、タイトルバーとウィンドウ管理は標準NSWindow/Traffic Lightsを使用する。左上3ボタンはOSの実コントロールで、close/minimize/fullscreen/zoomと移動/resize/Mission Control/SpacesをOSへ委譲する。Windows風の管理ボタンは実装しない。Windows版は変更しない。
既存Phase 2の比較条件はTVTest固有のクライアントUIを対象として維持する。Windows参照画像内のWindows側タイトルバー/管理ボタンはmacOSの再現対象から除き、macOSのネイティブ領域と分けて評価する。ステータス/サイドバー/パネル/右クリック/番組表/設定/OSD/テーマ等はこの例外で再設計しない。Phase 2全体の必須実装/検証条件は引き続き未達のまま。

標準タイトルバーでもTVTest固有のタイトル文字列（番組名等）の意味は維持する。NativeWindow::SetTitleは既存ロジックが組み立てたUTF-16文字列をNSWindow.titleへ更新し、不正UTF-16/NULは前タイトルを変えず拒否する。タイトル文字列の組立て自体は再実装せず、将来の主窓controller接続に残す。

Phase 2継続: Style::Fontを共有し、Macの単一INI入力によるprimary/旧形式/pointサイズの全体解決を実装。Windowsのface初期化も共有した。OSフォント選択・実GUI適用とWindows比較の必須条件は残す。

共有font設定→限定CoreText選択と既存windowコマンド3IDの標準action接続を追加。Font matching全体/装飾/既定font、主窓/状態/入力/メニューとGUI比較は残る。画面ロックによりactive/keyを作れず、追加ID経由fullscreen実操作は検証待ち。
