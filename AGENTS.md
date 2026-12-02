# TVTest macOS port: agent instructions

## 目的と最重要原則
既存TVTestそのものをApple Siliconへネイティブ移植する。新しいテレビアプリの設計ではない。
**既存GUI・デザイン・操作性を独自デザインへ変更してはならない。コードの可読性を最優先する。**
明示例外: macOSのタイトルバー/ウィンドウ管理は標準NSWindowとネイティブTraffic Lights（左上の赤・黄・緑）を優先する。閉じる/最小化/フルスクリーン/拡大、移動/リサイズ、Mission Control/SpacesはmacOS標準へ委ね、Windows風の管理ボタンを模倣描画しない。Windows版にはこの例外を適用せず変更しない。ステータス/サイドバー/操作パネル/右クリックメニュー/番組表/設定/OSD/テーマ等のTVTest固有GUIは従来どおり忠実に維持する。
本家コード、アイコン、テーマ、スタイル、著作権、Git履歴を維持し、差分を最小化する。
Wine、Rosetta、仮想マシンを動作の前提にしない。

## 作業開始
`PORTING_PLAN.md`、`PORTING_STATUS.md`、`git status`、現在ブランチ、直前差分、サブモジュールを確認する。
現在はPhase 2の描画・設定入力・AppKitウィンドウ境界。TVTest主窓controller/視聴GUIはまだない。ダミーアプリを完成品として追加しない。

## フェーズ単位の継続開発
現在のPhase 2の完了条件と未完了項目を確認し、優先順に実装・ビルド・テスト・修正・レビューを繰り返す。個別機能、ビルド/テスト成功、コミット、報告、資料更新は終了条件ではない。一つを解決したら直ちに同一フェーズの次の課題へ進む。完了済み作業を理由なく繰り返さない。
技術的に進められない課題は理由を記録し、同一フェーズの他の進行可能な課題を進める。途中でもPORTING_STATUS.mdへ実装/検証/残課題と再開位置を記録する。
フェーズ完了は、必須実装すべて、必要なビルド/テスト/Actions成功、レビュー完了、新規変更による未解決の重大不具合なし、関連資料と実装の一致、STATUS更新を満たした場合だけとする。環境制約で検証できない必須項目は「実装済み・検証待ち」とし、完了扱いしない。終了条件を緩和したり未実装項目を削除して形式的に完了させない。
終了/中断できるのは、現在のフェーズの全条件達成、利用上限/実行環境の制約、管理者判断が不可欠かつ同一フェーズに他の進行可能課題がない場合、または管理者の明示停止だけ。フェーズ完了後は次フェーズへ自動移行せず、管理者の指示を待つ。過去の自動移行指示はこの方針で置き換える。
完了時は、フェーズ状況・実装機能・主要設計判断・ビルド/テスト/Actions・レビュー・Windows影響・GUI再現・既知問題/未検証・コミット・次フェーズ予定を報告する。品質/GUI再現/テスト品質を下げて早期完了させない。

## 設計・C++方針
可読性、正確性、安全性、互換性、保守性を重視する。KISS/DRY/YAGNI、責務の分離、凝集度を判断基準とし、原則の適用自体を目的としない。
共通処理にはC++20（固定LibISDBの要件）を使う。既存Windowsの言語設定は維持する。
RAII、所有権の明確化、型安全性、const、境界検証を徹底する。不要なnew/deleteや共有可変状態を増やさない。
無制限キュー、GUIスレッドのブロック、無制限再試行、例外の握りつぶしを禁止する。
命名とスタイルは編集対象に合わせる。無関係な整形、全面的なモダナイズ、過剰な抽象化は禁止。

## 構成とOS分離
- `src/`: 本家Windowsアプリ。`.sln`、`.vcxproj`を維持する。
- `src/LibISDB/`: 本家コミット固定サブモジュール。直接改変しない。
- `patches/libisdb/`: 再適用可能な最小パッチ。CMakeがビルドツリーのコピーに適用する。
- `tools/`, `tests/`: 移植診断CLIと合成データによる検証。
- `src/DrawColor.h`, `src/ThemeGradient.h`: 本家から分離した共有描画型。独自の代替型へ置き換えない。
- `src/ThemeBorder.h`: 本家の枠線型と色計算。辺の描画順と1px枠の四隅の色を維持する。内側矩形が反転しうる契約を確認する。
- `src/ThemeStyle.h`: 本家のFill/Background/Foreground/Style型と合成処理。背景はDPI変換した枠→内側の塗りつぶしの順で描画し、未対応スタイルを先に拒否する。
- `src/IniParsing.h`: 本家INIの行・セクション・項目規則を共有する。コメント、重複、値の空白/引用符、短いセクション名の既存挙動を勝手に正規化しない。返すviewは入力を借用する。ファイルI/O・文字コード・検索/上書きは別責務。
- `src/StyleEntries.h`: 本家Loadの型付き項目振分け。最初のStyles節・キーの大小文字・有効値の順次Set・不正値のスキップを維持する。TRUEの先頭小文字判定も互換性のため保持。setterは保持するデータをコピーし、例外時の巻戻しは提供しない。
- `src/SettingsParsing.h`: Settingsのboolはyes/no/true/falseを大小文字非区別で解釈する。ParseColorは#と先頭7文字・非trim・各2桁hexの部分変換/ゼロを維持する。Styles固有のbool規則とは混同しない。macOS ReadStyleConfigurationはSettingsを先に通知し、欠落/無効値は呼出し側の既定値を保つ。
- `src/StyleLayout.h`: サイズは幅/高さを両方検索し、余白は共通値→左/上/右/下の順で上書きする。欠落時の値と単位を保持する。
- `src/StyleParsing.h`: Windows/Mac共通の数値トークン解釈。ASCII/wideで符号・10進数・単位なし/px/pt/dpを一致させる。空白除去は呼び出し元の責務。int範囲外は拒否する。INI全体の読込完了と混同しない。
- `src/StyleValue.h`, `src/StyleScaling.h`: 共有Style型と物理ピクセル変換。dpを一般的な1/96インチのDIPへ変更しない。Style変換後はDrawThemePixelsへ渡し、backing倍率を二重適用しない。
- `src/ColorSchemeData.h`, `src/ColorScheme*.inc`: 本家234色/56Gradient/55枠線の番号・メタデータ。共有.incはclass/namespace両方で再利用するためガードを付けない。公開匿名enum、行順・日本語名、packed COLORREFと未指定Light色を維持する。
- `src/ColorSchemeFallback.h`: 色1→欠落色2/Normal、ColorMap→MixMapの順とフラグ更新を維持する。明示先は上書きせず、GradientMap→枠線入力→BorderMap→Dark/Lightの位置とフラグも維持し、各段階を勝手にまとめたりリセットしない。
- `src/ColorSchemeLoad.h`: StateViewは既存配列への借用だけ。LoadとSetDefaultのライフサイクルを分け、Loadedと名前/前色の扱いを維持する。一回読込の全順序とWindowsの節/バッファ/比較を保つ。
- `src/ColorSchemeFile.h`: native basenameを受け、127コード単位切捨て→拡張子除去の順を保つ。空白/ドットの規則はWindows実APIと照合する。パス分割はOS境界で行い、名前やパスを正規化しない。
- `src/ColorSchemeStyle.h`: 最終配列から本家Gettersを解決する。Solid.Colorと枠幅の前値を保持し、色なしは透明。無効index/null出力は無変更で拒否する。
- `src/ColorSchemeSettings.h`: Fill設定の既定値と欠落時だけの継承、Base解析を共有する。存在する空/不正値を欠落と同一視しない。借用viewは次のGetまで有効であること。
- `src/ThemeParsing.h`: 本家の塗り/Gradient/方向/枠線の名前表と非trim解析。Windowsはlstrcmpiと保存語を維持する。欠落と不正値の補完分岐は解析外で保持する。
- `src/Platform/macOS/ThemeInput.h`: 指定した色/型付き設定キーを読み、既定値/不足色補完は新設しない。枠線はStyle節、他はColorScheme節。Style/Type/Stylesを別名化しない。最初の節/キーと引用符規則を維持し、保持するcallback引数はコピーする。Fill設定解決/名前Base入力ではColorScheme節の欠落を出力変更前に拒否する。ReadColorSchemeは一回入力から全値へ接続済み。ReadColorSchemeFileは成功後だけ指定パスを保持し、空名を補完する。GUI反映/保存は含めず、テーマ全体の移植完了と混同しない。
- `src/Platform/macOS/IniInput.h/.cpp`: 読込専用INI入力。1MiB上限と短いファイル規則、既定CP932/明示UTF-8/UTF-16LE BOMを区別する。特殊ファイルを拒否し、失敗時は出力不変。同期APIをGUI作業中に呼ばない。
- `src/Platform/macOS/`: CoreGraphics等のOS描画境界。対応外のスタイルを成功扱いしない。Glossyは本家の白混合比96/48、符号付き整数分割、Alpha無視を保ち、Normalの1px処理と区別する。Interlacedは原点基準の縞位相・黒/48・交差軸も含む1px fallbackを維持し、int64計算と可視領域だけの反復を使う。半透明NormalはRGBとAlphaの補間を分け、行/列ごとの端点Alpha、1px平均と鏡像の色反転を維持する。
- `src/StatusLayout.h`: 本家の行/可変幅/矩形/先頭可視項目hitを共有する。GetItemRectの失敗を無視してRECTを使わない。半開境界/非表示/改行/既存setterのクランプと通知を保つ。
- `src/Platform/macOS/NativeWindow.h/.mm`: 標準NSWindow/Traffic LightsとAppKit actionを使用するOS境界。主窓controllerの完成と混同しない。作成/操作/破棄はGUIメインスレッド、描画callback/dataはDestroyまで借用。共有描画guardを緩めず再利用sRGB bufferへ描き、16384 pixels/辺・64M pixels/非整列拒否を維持する。標準actionのアニメーション待機はテスト専用で、productionへ入れない。WindowServerなし/active keyになれない実操作のSKIPは成功と区別する。delegateはImplが所有し、event/close判断callbackは借用する。Destroy時に全callbackを解除し、WillClose通知とアプリ終了判断を混同しない。
- `src/Platform/macOS/ThemeFont.h/.cpp`: 初期family一致/weight 0・400・700/italicをCreate-owned CTFontへ接続する。未対応family/weight/aliasを黙って代替せずnot_supportedとする。共有Style::Fontからの選択はDPI変換一回と高さ符号/ScaleFont無効を保つ。正のcell高さ・幅/回転/装飾など未対応制約は拒否する。既定fontやGDI fallback全体の一致は未検証。
- `CMakeLists.txt`, `.github/workflows/`: macOS基盤、Windows回帰確認。
- `src/Platform/macOS/ThemeDraw.h/.cpp`の文字境界: CTFontRefは呼出し側が選択した物理ピクセルサイズを借用する。前景のNone/混色/Alpha無視、文字行列/位置・clip/CTMを保持する。MeasureThemeTextPixelsは未省略の行寸法を返し、失敗時は出力不変。leadingをGDI internal leadingやStyleの追加高さと混同しない。初期の単一行APIをDrawText全互換と扱わず、改行/制御文字の拒否と未検証のGDI省略/フォント差を維持する。
AppKit/Objective-C++はOS境界に集約し、TS/EPG/ARIBを再実装しない。

## ビルドとテスト
`BUILD_MACOS.md`と`TESTING.md`に従う。最低限Debug/ReleaseのビルドとCTestを実施する。
変更に応じてASan/UBSan、静的解析を使う。Windowsの成功やCIの成功は実際の実行証跡なしに主張しない。
GUIはWindowsの同一条件のスクリーンショットと操作手順で比較する。

## Git・OSS・セキュリティ
`develop`へ直接変更せず`macos-port`または専用作業ブランチを使う。機能単位で差分を管理する。
本家へpushしない。force push、履歴書換、未承認のマージ・正式公開を禁止する。
GPL-2.0-or-laterと第三者ライセンスを維持する。配布時は対応ソースを提供する。
ネットワーク・TS・設定値は信頼しない。TLS検証を無効にしない。認証情報、実サーバー情報、放送素材をコミットしない。
有料サービスを使わない。CIは最小権限で、非公開リポジトリでは自動実行を抑止する。

## 作業終了
自分の変更をレビューし、必ず`PORTING_STATUS.md`を更新する。
作業・変更ファイル・実装機能・設計理由・可読性・ビルド・テスト・CI・未検証項目・問題・ライセンス/セキュリティ・残課題・次の優先作業を、成功/失敗/未実施を区別して報告する。
会話は自然で親しみやすい日本語で行う。

フォント境界: FontMetrics.hの行高式は元のGDI整数メトリクスで使い、CoreText leadingと混同しない。FontSettingsParsing.hは空項目/先頭ASCII空白/末尾空白と借用viewを保持し、数値変換は呼出し側へ残す。macOS FontInput.hの項目入力は63 UTF-16コード単位まで。ReadFontSizeSettingは.PointSize優先/0はUndefined/欠落と空だけ高さから推定する。ReadFontSettingsは単一入力でprimary/旧Name/Size/Weight/ItalicとPointSizeまで解決する。StyleFont.hの共有Style::FontはWindowsで元のLOGFONT型を維持する。既定/設定フォントからのOS選択全体とGUI適用は未完。SettingsInteger.hはCSettings intの15文字とfontフィールドの63文字を分け、StrToIntW decimalとWindows32bit CRT base0 flagsを別APIで解釈する。Style数値と混同しない。
