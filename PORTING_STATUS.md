# 移植状況 / Porting status

更新: 2026-12-03（フォント設定全体/CoreText接続、window通知/close判断、実メニュー資産取得）。Phase 2は未完了。
**完成した視聴アプリではない。TVTest.appと配布ZIPは未生成。**


## 最新の再開位置（詳細履歴は下記）
- 最新保存: 2225b812（元メニュー既定表/論理ID共有）、a9dd1027（実機操作検証のLaunch Services起動）。フォント設定全体/CoreText接続・window通知/close判断・stockメニュー資産も保存済み。詳細は下記。
- 成功済みの部品を理由なく再実装しない。主窓controller/完成TVTest.appはまだない。

| Phase 2項目 | 実装・検証の区分 |
|---|---|
| 共有Theme/Style/INI/テーマ入力 | 部品実装済み。既存21テーマ/画素/異常系をテスト。GUI反映/保存は別途未完 |
| 文字・フォント | primary/旧形式の一回入力・共有Style::Font・限定CoreText接続まで実装済み。正cell高さ/装飾/既定font/他weight/fallback/GDI画素一致は未完 |
| macOS標準タイトル/ウィンドウ管理 | 標準NSWindow/Traffic Lights、3 command ID、delegate通知/close許可判断を実装。2xでresize/close許可拒否・6操作と完了通知カウンター/通知時状態の一致を検証済み。Spaces手動/複数画面/最低OSは未検証 |
| ステータス配置/入力 | 行/可変幅/矩形/hitをWindowsと共有済み。Macの実ステータスUIへの接続は未完 |
| TVTest固有主窓・メニュー/コマンド/フォーカス | 実主窓/メニューUI/入力/checked stateは未接続。元メニュー104項目（schema2、15 popup）を取得済み。独自GUIへ置換しない |
| 同条件GUI比較 | Windows実画面候補786x436/96DPIを取得・視覚確認。Mac全体との比較は未実施。native chromeは明示例外として別評価 |
| ローカル検証 | メニュー共有化後のDebug/Release/ASan+UBSan各30/30成功・native-window省略なし。独立共通19/19成功、menu-defaults解析0件 |
| Actions | 2225b812のWindows 47102399871は本家/移植とも成功、元メニュー実リソース照合も成功。macOS 47102399930は実行機待ち・steps空、成功未確認。先行011927e4のmacOS 46826661757はarm64 Debug/Release各29/29成功。最新変更のmacOS CIは検証待ち |

次は取得済みstock-menu.jsonと元のMenuOptions/AppCommand/Commandのruntime処理を調べ、実主窓・ステータス描画/操作・メニューへ接続する。CAppCommand::Closeはstandby/復帰/終了判断を含むのでnative closeへ単純置換しない。FontInputの全体解決や成功済み共有描画/配置/整数解析を再実装しない。正cell高さ/装飾/既定font/全weight等は未対応のまま保持し、未完項目を削除して完了扱いしない。Phase 3へは自動移行しない。

## リポジトリ
- 本家develop `7e8551454fc718a68ef4e8cc4060b194c1862581`から履歴を保って取得。
- 作業ブランチ: `macos-port`。developへ変更を加えていない。
- LibISDB `b8e4cbbec01a8131982b79374e4f6910f84eff2c`と再帰fdk-aacコミットは元のまま。サブモジュール作業ツリーも変更なし。
- 本家remoteは`upstream`、push URLは`DISABLED`として誤送信を防止。公開Fork [kanaxpon/TVTest](https://github.com/kanaxpon/TVTest)を作成し、`origin`へ登録済み。
- 基盤・CI・資料は機能別のローカルコミットとして保存。初回コミットには未設定時の端末由来情報が残る。現在の作成者は指定されたkanaxponとGitHub noreplyアドレス。ユーザーの「過去の履歴も含めて」の指定に従い、初回4件の作成者情報も含めて履歴を書き換えず送信した。
- GitHub CLIでkanaxponへの認証を確認し、全本家ブランチを含むForkを作成。`macos-port`を追跡pushし、既存タグも確認済み。PR・マージ・正式Releaseは作成していない。e03bf034のmacOS CIはDebug/Release成功。Windowsも本家基準/移植双方のビルド・本家テストと、独立テーマ/単位テストに成功。
- 2回目開始時のHEADは`e89315c6`。その時点で前回4コミットとCI定義をレビューし、既存3テストの成功を再確認してから変更した。
- 2回目終了時点では作成者が未設定で変更を未コミットで保持した。その後ユーザー指定のkanaxponとGitHub noreplyアドレスをリポジトリ内に設定済み。3回目開始時に再検証し、前回分を保存する。初回コミットの履歴書換・外部公開は行っていない。
- 前回分は5テストの再成功を確認して`fe7cfc9d`へ保存済み。作成者は指定済みのkanaxpon。当時の作業は機能別のローカルコミットへ保存し、後日ユーザー指定によりForkへpushした。

## 初回に実施・実装
1. WindowsのVisual Studio構成、GUI/描画/設定/プラグイン/DirectShowとLibISDBの共通コードを調査・分類。
2. 共通LibISDBの既存CMakeを再利用するトップレベルCMakeを追加。C++20、arm64、Debug/Release、CTest対応。
3. 本家ソースを変更せずビルドツリーのコピーに最小パッチを適用。Apple SiliconのmacOS判定、Darwinオフセット、非ゼロseekの成功判定、UTF-8のchar8_t/char境界を修正。
4. `tvtest-tsinspect`を実装。188バイト整列TSを一定メモリで読み、本家TSPacketで形式と連続性を診断。空/端数/読込エラーを終了値で通知する。
5. 本家テストを再利用し、TS異常系、4GiB超の疎ファイル、seek/EOF、CLI異常入力テストを追加。
6. 最小権限・公式ActionsのSHA固定・公開標準ランナー限定のmacOS/Windows CIを追加。macOSはarm64 Debug/Release、Windowsは本家固定コミットとの比較。
7. 開発ドキュメントを整備し、本家READMEへ日本語/英語の現状を追記。本家クレジット/ライセンスは保持。

## 継続作業2回目の実施内容
1. AGENTS/PLAN/STATUS/関連資料、前回コミット、CI定義、Git・サブモジュール状態を確認した。
2. POSIX版O_CREATのmode引数欠落、Createの無視、Truncateの意図しない作成を修正。Windows FileStreamWindowsの作成条件へ合わせ、新規ファイルはmode 0600（umask適用）で作る。
3. Read/Write/Flush/GetSize/GetPos/SetPosの失敗をerror_codeへ保持し、成功時の古いエラー解除、不正引数・巨大サイズの拒否を実装。短いread/EAGAINとEOFを区別する。部分write/EINTR/EAGAINは呼び出し元に返し、内部に無制限再試行を追加しない。
4. TS診断CLIの入力を本家FileStreamへ接続。固定入力バッファ（188×256バイト）で短いreadを蓄積し、既存のパケット検査・出力・終了値を維持。再生・サービス表示機能ではない。
5. 新規file-io回帰テストはパッチ追加前に失敗を確認後、修正後に成功。非ブロッキングpipeでshort read/EAGAIN/EOFを時間待ちなしで検証する。
6. 本家TSPacketParserFilter→AnalyzerFilterの統合テストを追加。合成PAT/PMT/SDT/EIT/TOTを20通りのPSI/入力分割で流し、サービスID/PMT/PCR/映像音声PID、ARIBサービス名/番組名、番組長、TOT時刻を検証。5テーブルのCRC拒否/復帰、ResetGraphで部分セクション・旧サービス・番組・時刻が破棄されることも確認した。
7. CMakeを番号順の複数パッチ適用へ拡張し、新規2テストへタイムアウトを設定。macOS CIの静的解析対象をPOSIXバックエンドまで広げ、資料を更新した。

独立したstd::ifstream経路を本家FileStreamへ統合し、既存フィルタ・RAII・固定長入力を利用して重複実装を減らした。
新しい入力抽象クラスや独自の実用PSI/ARIBパーサーは追加していない。テスト用CRCは独立したbitwise生成と既知のcheck値を使う。

## 継続作業3回目の実施内容
1. 前回の未コミット差分・資料・CI定義をレビューし、再ビルドと5テストを通して保存。GitHub連携の一覧は引き続き空で、対象Fork/Actions結果は確認できていない。
2. DrawUtil.hのRGBA/FillDirectionをDrawColor.hへ、Theme.hの色・単色・グラデーション型をThemeGradient.hへ分離。元の回転処理をinline化して同じヘッダで共有する。Win32 COLORREF変換とGDI描画経路は維持し、Windowsプロジェクトへ共有ヘッダを登録した。
3. Platform/macOS/ThemeDrawへCoreGraphics境界を実装。単色、不透明Normalの横/縦/左右対称/上下対称に対応する。元の単色Alpha無視、1論理ピクセル時のMixColor式を再現する。光沢/縞/半透明グラデーションは非対応でfalseを返す。
4. 同じ型を使う1x/2xのメモリビットマップテストを追加。方向、奇数幅の鏡像分割、1ピクセル幅、矩形範囲、clip/CTM/塗り色の復元、不正矩形・未対応スタイルの無描画、回転の復元を確認した。
5. CIへ新しい描画テストと静的解析を組み込み、関連資料を更新。CoreGraphics以外の新規依存ライブラリは追加していない。

初回の描画テストではビットマップの上下座標が合わず失敗した。テスト側がy-down変換を供給するよう修正し、境界の呼び出し契約を明記した。
主窓や独自UIは追加していない。これは描画プリミティブの移植であり、Windowsと同一外観のGUIが完成したという意味ではない。

## 継続作業4回目の実施内容
1. AGENTS/PLAN/STATUS/関連資料、直近4コミット、クリーンなGit状態を確認。開始HEADは`6919f286`。remoteはupstreamのみで、GitHub連携の一覧も空のため対象Fork/Actionsの結果は確認できていない。
2. 元のStyle.hからUnitType/IntValue/Size/MarginsをStyleValue.hへ分離し、名前・既定値・宣言を維持。Windows既存CStyleScaling/Style.cppは変更していない。
3. StyleScaling.hへToPhysicalPixelsを実装。本家の96/72/160の単位係数とMulDivの丸め仕様を用い、int64で中間演算し、不正DPI/単位・int範囲外をnulloptで返す。正当な負数-1とエラーを区別する。
4. DrawThemePixelsを追加。整数物理矩形、y-down/等方のbacking倍率、画素に整列した平行移動を検証し、倍率を一時的に打ち消す。これにより鏡像分割と1ピクセルfallbackが物理画素上で働き、DPIとbacking倍率が二重適用されない。
5. 単位golden/境界テストを追加し、描画テストを拡張。4方向の同じ物理矩形を1x/2xで画素比較し、Style変換→描画、1物理画素、CTM復元、不正倍率・回転・せん断・端数移動の無描画を確認した。
6. Windowsの実MulDivと480,024通りを比較する独立CMakeテストをCIへ追加。Mac上ではgolden部分だけを独立ビルド・実行できたが、Windows APIの比較は未実行。
7. 自己レビューと静的解析を実施し、Win32のmin/maxマクロに影響されない境界値記述にした。新規依存は追加せず、共有ヘッダ・Windowsプロジェクト・資料を更新した。

初回ビルドではテスト内のStyle名がCoreGraphics由来の型と曖昧になったため、TVTest::Styleで修飾して修正した。最終ビルドでは解消している。
GUI/フォント/設定読込やAppKitのDPI選択は未実装で、Windowsの画像一致は未検証。今回の成果は物理画素経路と数値変換の検証まで。

## 継続作業5回目の実施内容
1. AGENTS/PLAN/STATUS、前回コミットと残課題を確認。開始HEADはe37f46ba。GitHub連携のリポジトリ一覧は今回も空で、対象Fork/CIの実行結果は未確認。開始時からある.DS_Storeとdocs配下の未追跡ファイルは変更・コミットしない。
2. 本家のBorderType/BorderWidth/BorderStyleをThemeBorder.hへ分離。MixColorと明暗色の計算も共有ヘッダへ移し、元の式、型名、既定値を維持した。WindowsのGDI描画関数は変更していない。
3. DrawThemeBorderPixelsを実装。None/Solid/Sunken/Raised、各辺のDPI変換、上→下→左→右の描画順、1px経路の角の色、成功後の内側矩形更新に対応した。幅が外形を超えた場合も本家SubtractBorderRectと同じ反転した寸法を返し、実描画は外形へクリップする。
4. 描画テストへ1x/2x、3種の実描画枠、辺ごとの幅、Logical/Physical単位、DPI、0幅/None、角、内側/外側の無描画、過大な幅、clip/CTM/塗り色の復元を追加。不正種別・負幅・不明単位・変換オーバーフロー等で描画と出力矩形が変化しないことも確認した。
5. 自己レビュー、静的解析、元コードとの共有宣言・計算式の照合と資料更新を実施。関数境界の抽出スクリプトは一度マーカー不一致で中断したが、元コミットから対象を再取得して修正し、最終ビルドは成功した。

新しい描画抽象クラスは追加せず、既存の型・単位変換・GraphicsState RAIIを利用した。色空間は枠線全体で一度確保し、借用Contextの状態を復元する。
1px枠の角の期待値は本家ソースとGDI仕様から導いた。Windows実画像や極小矩形のGDI挙動との一致は未検証であり、GUI互換性完成を意味しない。

## 継続作業6回目の実施内容
1. AGENTS/PLAN/STATUS/関連資料、直近3コミット、Git状態を確認。開始HEADはe14cb910。GitHub連携の一覧は空で、対象Fork/CI結果は未確認。既存の未追跡.DS_Store/docs配下は変更しない。
2. FillType/FillStyle/BackgroundStyle/ForegroundStyle/StyleとGetSolidColor/MixStyleをThemeStyle.hへ共有化。宣言・既定値・合成順序を保ち、元のNone挙動を明示したcase以外は元コードを維持する。GDI描画関数は変更していない。
3. CoreGraphicsのFillStyle振り分けとDrawThemeBackgroundPixelsを実装。CThemeDrawと同じくDPI変換した枠を先に描き、内側へ単色/対応する通常グラデーションを配置する。
4. 未対応の塗りを事前に拒否し、無効な塗り/枠では画素と出力矩形を変更しない。成功時だけ内側矩形を返す。空・反転した内側は塗らず枠の成功を返す契約とした。資源確保失敗後の部分描画のロールバックは未対応。
5. 背景合成の1x/2x、DPI、枠の保持、塗りのみ/枠のみ/None、状態復元、空内部、無効スタイルの事前拒否を検証。CoreGraphicsなしで共有値のGetSolidColor/MixStyle/既定値を確認するテストを追加した。
6. Windows用の独立CMake構成にも共有値テストを追加し、COLORREF変換を確認する分岐を用意。Macの独立構成は2/2成功したが、Windows分岐・CIの実行は未検証。
7. 自己レビュー、共有型/合成コードの照合、静的解析、資料更新を実施。新規依存と公開操作はない。今回の最終テストに未解決の失敗はない。

新たな描画クラスを設けず、元の型/合成処理と既存の枠・塗り描画を組み合わせた。資源所有権とContextの借用・保存復元の境界を維持する。
Windowsの空領域での戻り値・実画像やAppKit/主窓との統合は未検証。前景型の共有化は文字描画の実装完了を意味しない。

## 継続作業7回目の実施内容
1. AGENTS/PLAN/STATUS/関連資料と直近3コミットを確認。開始HEADは106e4f14。LibISDBと再帰サブモジュールは固定コミット・無変更。既存の未追跡.DS_Store/docs配下は保持した。
2. GitHub連携のリポジトリ一覧は空、remoteはupstreamのみで、この移植のActions結果は取得できていない。ユーザーからリポジトリ作成の依頼を受けたが、連携に作成APIがなく、gh/Homebrewも未導入。公式手順を案内し、ユーザーのインストール・認証待ち。Fork作成/push/CIはまだ実施していない。
3. 本家DrawUtil.cpp/DrawUtil.h/Theme.cppのGlossyを確認し、CoreGraphicsの4方向へ移植。白混合比96/48、鏡像と通常の中央色/終端色、符号付き整数分割、COLORREF経路のAlpha無視を保った。Normal/Windows側の描画は維持する。
4. GlossyはNormalと異なり、1ピクセル時にも二分割後の有効な半領域を描く。負の原点でも元のゼロ方向への丸めを維持する。FillStyleとBackgroundStyleの既存入口から使える。
5. 描画テストに4方向・1/2/3/7/8物理ピクセル幅・1x/2x・負の原点・Alpha無視を追加。独立に算出した赤/青の色fixture、通常描画を使った分割照合、狭い幅の固定期待値を検証する。枠付き背景・clip/CTM/塗り色の復元、縞/未知種別/半透明Normalの無描画も確認した。
6. Debug/Release/ASan+UBSanをビルドし、各8/8成功。ThemeDrawのclang静的解析はdiagnostics 0。新規変更のコンパイラ警告・最終テスト失敗はない。自己レビューで元ソースの比率・分割・Alpha変換と対応範囲の表記を照合した。
7. 実装・テスト・資料を更新。既存の通常描画、GraphicsState/資源RAIIを利用し、新しい抽象クラス・バッファ・第三者依存は追加していない。GPL表記と本家の出典を維持する。

Windows実画像の補間比較、AppKit/主窓・CoreText、縞/半透明Normalは未実装または未検証。資源確保失敗後の部分描画のロールバックも引き続き未対応。

## 継続作業8回目の実施内容
1. AGENTS/PLAN/STATUS/関連資料、直近3コミット、CI設定、固定サブモジュールとGit状態を確認。開始HEADは53ed30a3。既存の未追跡.DS_Store/docsは保持した。
2. 53ed30a3の[macOS CI](https://github.com/kanaxpon/TVTest/actions/runs/46587584389)はDebug/Release両方でビルド・8/8テスト・静的解析・成果物保存に成功。[Windows CI](https://github.com/kanaxpon/TVTest/actions/runs/46587584376)では共有テーマ値/COLORREFと480,024通りの実MulDiv比較の独立ステップ成功を確認した。本家基準・移植双方でLibISDB/TVTestビルドと本家7ケース/85 assertionsも成功した。
3. 本家FillInterlacedGradientをCoreGraphicsへ移植。4方向、整数補間、奇数位置の黒48混合、原点基準の縞位相、COLORREFのAlpha無視を保つ。どちらかの寸法が1なら全体を元の中間色で塗る。
4. 絶対座標の式を同値な相対int64計算へ置き換え、演算オーバーフローを避ける。反復はクリップ外接矩形に重なる行/列に限定し、追加メモリO(1)。クリップで色補間や縞の原点を変えない。
5. 整数のGDI座標/寸法範囲を事前検証し、端数/範囲外は失敗する。背景入口も枠の前に検証し、不正な縞矩形で画素・出力矩形を変更しない。低水準・物理ピクセル・塗り/背景の既存入口へ接続した。
6. 固定RGB fixtureで4方向・1/2/4/5幅、1x/2x、交差軸1px、Alpha無視、負の原点・途中クリップ・位相、背景/状態復元、int上限幅の小ビットマップへのクリップ、端数/座標範囲外を検証。最初のテストでは2px鏡像と右端の期待値に誤りがあり、本家の式・半開区間へ照合して修正した。
7. Debug/Release/ASan+UBSanでビルド・各8/8テスト成功。ThemeDrawのclang静的解析はdiagnostics 0。今回のコードにコンパイラ警告・未解決の最終テスト失敗なし。自己レビューでは数値変換の前提、所有権、clip/CTM/塗り色/アンチエイリアス状態の保存境界、Windows非変更を確認した。
CIの取得ログはbuild/ci-macos-53ed30a3.logとbuild/ci-windows-53ed30a3.logへ保存し、個人パス等を含むためコミットしない。
8. WindowsのDrawUtil/Themeとサブモジュールは変更せず、既存の共有色計算・GraphicsState/資源RAIIを利用。新規抽象・巨大バッファ・依存ライブラリを追加せず、元の著作権/GPL表記を維持した。資料を更新した。

縞のWindows実画像比較、AppKit/CoreText/主窓との接続、半透明Normalは引き続き未実装または未検証。広い可視領域の描画時間は可視行/列数に比例する。資源確保失敗後の背景部分描画のロールバックは引き続き未対応。

## 継続作業9回目の実施内容
1. AGENTS/PLAN/STATUS/関連資料、直近3コミットと固定サブモジュールを確認。開始HEADは00e28d5c。既存の未追跡.DS_Store/docsは変更・コミットしていない。
2. 00e28d5cの[macOS CI](https://github.com/kanaxpon/TVTest/actions/runs/46589206860)と[Windows CI](https://github.com/kanaxpon/TVTest/actions/runs/46589206839)は全ジョブ成功。公式Actions更新後のNode 20非推奨警告は解消し、macOSにはランナー混雑のnoticeだけ残る。
3. 本家DrawUtil.cppのRGBA FillGradient/BlendAlphaを照合し、CoreGraphicsのNormal半透明描画を追加。RGB補間とAlpha補間を分け、端点を含む行/列ごとの整数Alpha、1px時の平均、鏡像分割後の色/Alpha反転を保つ。
4. RGBのCGGradientを一度確保して可視行/列だけ描き、追加メモリO(1)。int64のAlpha計算と整数座標の事前検証を使う。縞とクリップ範囲/矩形検証、通常描画とGradient確保を共有し、全矩形サイズの一時ビットマップや新しい抽象クラスを追加しない。
5. Alpha 0は描画せず、source-overの合成を指定する。clip/CTM/塗り色に加え、global Alphaと合成モードをRAIIで復元する。背景入口では枠を描く前に半透明の座標制約も検証し、不正入力で枠だけ残さない。
6. 4方向・1/2/4/5幅の固定Alpha列、1x/2x、透明部分、RGB/Alphaの独立補間、1px平均/鏡像・負の原点、途中クリップ、枠付き背景、global Alpha/合成モード復元、int上限幅の小ビットマップへのクリップ、不正矩形を検証した。RGBの合成丸めはCoreGraphics単体で±1階調、Alphaは固定値で照合する。
7. Debug/Release/ASan+UBSanのビルドと各8/8テスト、ThemeDrawの静的解析を実施。全構成で各8/8成功、静的解析diagnostics 0、新規コードのコンパイラ警告と未解決のテスト失敗はない。自己レビューでは通常不透明/光沢/縞の既存経路、Alpha数値変換、資源寿命、状態復元を確認した。Windowsコード・共有型・サブモジュールは変更していない。
8. GPL表記と元コードの出典を維持し、新規依存・秘密情報・実放送素材は追加していない。主窓・文字描画やWindows画像比較は未実装/未検証。GDIとの補間・合成丸めの一致は保証しない。資源確保失敗後の部分描画のロールバックは引き続き未対応。

## 継続作業10回目の実施内容
1. AGENTS/PLAN/STATUS/関連資料と直近3コミットを確認。開始HEADは9980c461。固定サブモジュールと既存の未追跡.DS_Store/docsは変更していない。
2. 9980c461の[macOS CI](https://github.com/kanaxpon/TVTest/actions/runs/46591126564)と[Windows CI](https://github.com/kanaxpon/TVTest/actions/runs/46591126747)の全ジョブ成功を確認した。今回の変更も6a8e176eで[macOS CI](https://github.com/kanaxpon/TVTest/actions/runs/46592080159)と[Windows CI](https://github.com/kanaxpon/TVTest/actions/runs/46592080122)が全ジョブ成功した。macOSは各9/9、Windows独立構成は3/3、本家基準/移植双方のLibISDB・TVTest x64 Releaseビルドと本家7ケース/85 assertionsに成功。
3. Style.cppのParseValue/ParseUnitから有効な数値文法・単位の意味を共有パーサーStyleParsing.hへ移した。符号付き10進数、単位なし/px/pt/dp、大文字・小文字を維持し、既存IntValueを返す。ASCII/wideの両方を同じ処理で扱う。
4. CRTのlong幅やオーバーフロー時の飽和に依存しないよう、限界を検査して数値を累積する。int上下限を受理し、範囲外/不正文法はnulloptで拒否する。旧Windowsの範囲外整数の飽和を受理していた挙動は意図的に変更し、有効な設定の意味は維持する。
5. Windowsの既存CStyleManager::ParseValueはnull引数検査・共有処理呼出し・成功時の出力代入だけとし、重複したParseUnitを除いた。Mac用のWin32代替型や独自INIエンジンは新設していない。O(文字数)、追加メモリO(1)。
6. 符号/単位/大文字小文字、ASCII/wide、上下限/範囲外、空白/不明単位/NUL、DPI変換をテスト。本家data/TVTest.style.iniの数値例301件を両文字型で検証し、CP932の元ファイルは変更しない。
7. Debug/Release/ASan+UBSanを再構成・ビルドして各9/9成功。独立Style構成は3/3成功。Style数値テストTUの静的解析diagnostics 0、新規パーサーの警告と未解決の最終テスト失敗なし。Workflow YAML/VSプロジェクトXMLとgit diff --checkも成功。
8. 自己レビューで有効入力の互換性、符号・範囲チェック、失敗時の出力不変、Windowsプロジェクト登録、元ライセンス・出典を照合した。共有処理・既存型・optionalを使って責務を分け、新規依存・秘密情報・放送素材は追加していない。

INIテキストの行/セクション/項目分割は共有化済み。macOSでのファイル入力・文字コード変換・検索/上書き順の適用、bool/文字列値と設定適用、AppKit主窓、CoreText、Windows実画像との比較は引き続き残る。今回は数値トークンの解釈と既存Windows入口への接続までで、macOSのStyleファイル読込完了ではない。

## 継続作業11回目の実施内容
1. AGENTS/PLAN/STATUS/関連資料と直近コミットを確認。開始HEADは65d4a8fd。開始時の65d4a8fdのCIはmacOS待機・Windows実行中で、追加前の実装6a8e176eは両OS成功済み。固定サブモジュールと既存の未追跡.DS_Store/docsは保持した。
2. 本家IniFile.cppのParse/CEntryとStringUtility::Trim、GetSectionEntries/FindSection/FindValue、StyleのLoadを照合。入力順の保持、最初のセクション/キーを探す処理とStyle内の順次Setによる上書きを区別し、検索・適用方針を新しいparserへ混ぜない。
3. IniParsing.hへ行走査・セクション名判定・項目分割を共有化し、Windowsの既存Parse/CEntryも同じ処理へ接続。CR/LF/CRLF、終端NUL、行頭のセミコロン、最初の等号、名前だけのspace/TAB除去、値の空白/引用符/コメント記号の未加工保持を維持する。
4. 元の長さ>3のセクション条件、先頭空白をセクションと認識しない挙動、重複・空行・名前のない行の順序も保持。CreateSection・検索・大文字小文字比較・保存・ロック・サイズ上限・WindowsのACP/UTF-16変換は変更しない。
5. char/wchar_t/char16_tで規則を検証。本家Styleファイルは有効項目0件のままで、コメントを明示的に外した数値例301件だけを共有Styleパーサーへ渡すコーパス検証も追加した。元ファイルのCP932バイト列は変更せず、Unicode文字や非ASCII空白が保持されることを確認した。
6. Debug/Release/ASan+UBSanを再構成・ビルドして各10/10成功。独立構成は4/4成功。INIテストTUの静的解析diagnostics 0、新規コードのコンパイラ警告と未解決のテスト失敗なし。YAML/VSプロジェクトXMLと差分検査も成功。
7. 自己レビューで元の条件分岐・改行の消費・コピー前のview寿命・public APIとオブジェクト構成の維持・無関係なファイル処理の非変更を確認。共有処理は入力借用の純粋処理でO(文字数)/追加メモリO(1)。元コミットとの照合でもWindowsのファイルI/O・保存・検索・セクション生成部分に差分がないことを確認した。Windows側で必要な文字列をコピーし、新しいINIエンジンや依存・全体状態を追加しない。
8. 本家の著作権/GPLと出典を維持。新規テストはGPL-2.0-or-later。秘密情報・放送素材・正式Release・有料サービス利用はない。実装e03bf034の[macOS CI](https://github.com/kanaxpon/TVTest/actions/runs/46593814401)はDebug/Release各10/10成功。[Windows CI](https://github.com/kanaxpon/TVTest/actions/runs/46593814412)の独立検証も成功し、本家基準/移植ともLibISDB・TVTest x64 Releaseビルドと本家7ケース/85 assertionsに成功した。65d4a8fdの資料更新だけの実行は次のpushにより自動キャンセルされた。

macOSのファイル読込・文字コード変換・セクション検索/設定適用、CoreText/AppKit主窓、Windows実画像との比較は未実装/未検証。テキスト規則の共有化を、macOSでのINIファイル読込完了とはしない。

## 継続作業12回目の実施内容
1. AGENTS/PLAN/STATUS/関連資料と直近コミットを確認。開始HEADは0d10bb43。前回実装e03bf034のmacOS/Windows CI全ジョブ成功を確認し、資料のみの[skip ci]と区別した。固定サブモジュールと既存の未追跡.DS_Store/docsは保持した。
2. macOSのLoadIniTextを追加。本家と同じ1MiB上限と2バイト以下を空として扱う規則を維持し、読込結果を所有u16stringとして共有INI/Styleへ渡せる。設定適用・保存は追加していない。
3. CP_ACPがないmacOSでは既定をCP932と明示。CoreFoundationのDOSJapaneseで変換し、UTF-8は明示指定、UTF-16LE BOMは優先する。CP932の日本語・一部Windows拡張文字、UTF-8とサロゲートペアを確認した。UTF-8 BOMの自動推測・UTF-16BE・不正文字列は受理しない。
4. open(O_RDONLY|O_CLOEXEC|O_NONBLOCK)と同じFDのfstatでregular file/サイズを検査。特殊ファイルで待機しないため、このOS境界ではフラグを指定できる小さなFD所有RAIIを用いる。TSの既存LibISDB FileStreamは変更しない。
5. サイズ取得時点の長さを上限内で読み、短いreadは蓄積、途中EOF/システムエラーは通知する。無制限再試行はない。失敗時は出力不変、成功時にだけ置き換えてerror_codeを解除する。同期APIをGUIへ接続していない。
6. 日本語/空白のパス、CP932の拡張文字、UTF-16LE/明示UTF-8、本家CP932ファイル、INI/Style/DPIへの接続、サイズ境界・短いファイル・symlink、欠落/ディレクトリ/FIFO/NULパス、不正符号化/サロゲート、出力不変とエラー解除を検証した。
7. Debug/Release/ASan+UBSanは各11/11成功、INI入力の静的解析diagnostics 0。最初にCoreFoundationの異なるenumを条件式で混ぜた警告が出たため、CFStringEncodingを明示して解消した。最終の新規コードに警告・未解決のテスト失敗はない。
8. 自己レビューで所有権、FDを検査してから読む順序、サイズ/文字数変換、サロゲート検査、失敗時出力、既存Windowsコードの非変更を確認。追加メモリは入力上限で制約し、CoreFoundation以外の依存や独自INI解析を追加しない。
9. 出典/GPL表記を保持し、システムframeworkは同梱しない。秘密情報・実放送素材・有料サービス・正式Releaseは追加していない。実装0097bae3の[Windows CI](https://github.com/kanaxpon/TVTest/actions/runs/46596487202)は本家基準/移植全ジョブ成功（独立4/4・本家7ケース/85 assertions）。[macOS CI](https://github.com/kanaxpon/TVTest/actions/runs/46596487195)はRelease成功、Debugはランナー待機中で、全体成功とはまだ報告しない。

不正入力をWindowsの置換文字処理や奇数UTF-16末尾のパディングと同じ扱いにはしない。CP932全マッピングのWindows比較、読込中の同時更新/切詰め・EINTR・close失敗は未検証。セクション/設定値の適用と保存、CoreText/AppKit主窓、Windows実画像比較は残る。

## 継続作業13回目の実施内容
1. AGENTS/PLAN/STATUS/関連資料、直近コミットと固定サブモジュールを確認。開始HEADは6a3875e8。前回実装0097bae3のmacOS Debug待機が解消し、両OS全ジョブ成功したことを確認した。既存の未追跡.DS_Store/docsは保持した。
2. StyleEntries.hへCStyleManager::Loadの値振分けを共有化。数値は既存ParseIntValue、boolは元の比較と先頭小文字t判定、文字列は外側の引用符だけを除き、既存のSetへ渡す。Windows側は元の大小文字比較を使い、StyleInfo・既存MapとSet/Getを置き換えない。
3. 共有VisitEntriesは最初のStyles節のみを順次列挙し、キーの大小文字を保持。不正値はスキップして前値を消さず、有効値の重複/型変更はsetterへ順番に渡す。macOSの既知節名/予約語はASCII比較とする。
4. macOSのReadStyleEntriesで既存のファイル入力からtyped setterへ接続。I/O/デコード失敗時はsetterを呼ばない。保持するデータはsetterがコピーし、戻り値は無視、例外は伝播し先行更新を巻き戻さない。項目ゼロでも読込成功となる。
5. char/wchar_t/char16_tで数値/bool/文字列、引用符内の空白・記号と空文字列、重複・型変更・不正値、最初の節と空の最初の節、キーの大小文字、欠落節/NULを検証。macOSではファイル→項目→setter→DPI変換と読込失敗時の無適用も確認した。
6. Debug/Release/ASan+UBSanで各12/12成功、独立構成は5/5成功。Style項目/入力テストTUの静的解析はdiagnostics 0、新規警告・未解決のテスト失敗なし。YAML/VS XMLと差分検査も成功。
7. 自己レビューと元ソース照合でSettings節のDPI/フラグ、既存Set/Get・単位変換が非変更と確認。DEBUGの不正トークンTRACEは残し、数値解釈失敗も表示する。view/一時値の寿命と既存Setへのコピーを確認した。
8. 本家の著作権/GPLを共有ヘッダへ保持し、新規コードはGPL-2.0-or-later。新規依存・別の設定モデル・サブモジュール変更・秘密情報・実放送素材・正式Release・有料サービスはない。実装35758427の[Windows CI](https://github.com/kanaxpon/TVTest/actions/runs/46600024571)は本家基準/移植ともビルド・本家7ケース/85 assertionsに成功し、独立テストも5/5成功。[macOS CI](https://github.com/kanaxpon/TVTest/actions/runs/46600024554)はDebug各12テストと解析が成功。Releaseはランナー待機中で、全体成功とは報告しない。

Style項目のboolでTRUE/Trueがfalseになる既存挙動は互換性のため維持し、欠陥の修正は分けて検討する。macOSのSettings節DPI/表示フラグ、GUI状態への適用、保存、CoreText/AppKit主窓と実画像比較は残る。

## 実行環境と検証
Apple Silicon arm64、実機OS表示 macOS 27.2.1 (26B131)、Apple Clang 21.0.0 (clang-2100.4.1.1)、SDK 27.2、CMake 3.31.6。
フルXcodeは未導入、Command Line Toolsを使用。診断CLIのLC_BUILD_VERSION minosは13.3。
最低対象macOS 13.3での実行は未検証。ARMバイナリをこの実機で実行した検証と区別する。

| 検証 | 結果 |
|---|---|
| arm64 Debugビルド + CTest | 成功、21/21。DebugではLibISDBのDEBUG定義も有効 |
| arm64 Releaseビルド + CTest | 成功、21/21 |
| Debug ASan + UBSan + CTest | 成功、21/21。実行範囲で指摘なし |
| 本家LibISDB単体テスト | 7ケース、85 assertions成功（CTestの1項目） |
| 追加の移植/CLI/描画テスト | 20 CTest項目成功。内容はTESTING.md |
| Style/テーマ独立構成 | Macはファイル名を含む13/13成功。ソース254757c5のWindows全体/独立13/13成功 |
| clang静的解析 | CLI/POSIX/ThemeDraw/Style単位/テーマ値/Style数値解釈/INI解析/Settings/レイアウト/Style入力/テーマ入力テストTUとINI入力でdiagnostics 0。全体解析ではない |
| Mach-O/動的依存 | 診断CLIはarm64、libc++.1.dylib/libSystem.B.dylibのみ。描画ライブラリはシステムCoreGraphicsを使用 |
| CMake再構成/再ビルド | パッチ再適用と増分ビルド成功 |
| Workflow YAML / WindowsプロジェクトXML | 既存の構文確認に加え、53ed30a3のmacOSワークフローとWindows独立ステップ実行成功 |
| Windows変更前/変更後ビルド | 254757c5の本家基準/移植ともLibISDB・TVTest x64 Releaseビルドと本家テスト成功 |
| GitHub Actions | ソース254757c5のWindows全ジョブ成功。追加arm64 CI設定f429fbc5（macos-26）は実行待ち/確認中。20回目の記録を参照 |

ビルドログはローカル`build/debug/build.log`、`build/release/build.log`、`build/sanitize/build.log`、CTestは各`Testing/Temporary/LastTest.log`。
診断結果は`build/tsinspect.plist`と`build/file-stream-posix.plist`。個人の絶対パスを含むローカルログはコミットしない。
描画の解析結果は`build/theme-draw.plist`。共有型抽出とCoreGraphicsコードには既存LibISDBの警告とは別に新たな警告がないことを確認した。
単位変換テストTUの解析結果は`build/style-scaling.plist`。Windows独立テストは53ed30a3のCIで実APIを使って成功した。
共有テーマ値の解析結果は`build/theme-values.plist`。Style数値の解析結果は`build/style-parsing.plist`。INIの解析結果は`build/ini-parsing.plist`。INI入力の解析結果は`build/ini-input.plist`。今回のWindows CIログは`build/ci-ini-input-windows.log`へ保存し、ローカルパス等を含むためコミットしない。
CIは公開標準ランナーの無料条件を公式資料で確認し、非公開リポジトリではジョブをスキップする。
macOS側は追加の依存バイナリ取得が不要なので、初期段階ではキャッシュを設けていない。

## 部分実装・未実装
Style項目の型付き読込は実装済み。最初のStyles節を数値/bool/引用符文字列としてsetterへ渡せる。Settings節のDPI/4フラグ入力とサイズ/余白取得も接続済み。GUI反映・保存は未実装。
macOSの読込専用INI入力は実装済み。1MiB上限内のregular fileをCP932/明示UTF-8/UTF-16LE BOMからUTF-16文字列へ変換し、共有INI/Style処理へ接続できる。既知の設定値はsetterへ通知する。GUIへの適用と保存は未実装。
共通ライブラリはコンパイル済み。TS→PAT/PMT/SDT/EIT/TOTの基本同期フィルタ接続は合成データで検証済み。EPGDatabaseへの蓄積、字幕/RecorderFilterの統合、視聴アプリへの接続は未実装。
テーマ描画は単色/通常（不透明・半透明）/光沢/縞グラデーションとNone/Solid/Sunken/Raised枠線を部分実装。AppKitの窓・イベント接続は未実装。テーマファイルは色/型付き設定の明示値入力まで接続済み、全体の補完規則は未実装。
枠と背景の合成、塗りの振り分け、共有型の色合成は実装済み。前景型は共有したが文字の表示は未実装。
Style単位の数値変換と物理ピクセル描画経路は実装済み。Style数値トークンの解釈は共有化・Windows接続済み。Styleファイルの既知項目読込は接続済み。UI倍率方針、複数画面のDPI変更処理は未実装。
以下はすべて未実装: 主窓/ステータス/メニュー/パネル/EPG/OSD/字幕GUI、映像音声デコード・同期・レンダリング、
1080i/59.94p、VideoToolbox/Metal/CoreAudio、Mirakurun/HTTP/TCP/UDP入力、チャンネル切替、視聴中録画、キャプチャ、
設定互換と保存先、ネイティブプラグイン、Retina/複数画面/全画面のGUI対応、.app/ZIP/正式署名/公証。
TS診断CLIは再生機能ではない。Windows用DLLをmacOSで動かす実装もない。

## 問題と制約
- 初回の追加テストでPOSIX SetPosの既存不具合を検出。lseekの非ゼロ成功を誤ってfalseにしていた。パッチと回帰テストで修正済み。
- UTF-8経路のchar8_tをstd::stringへ渡す型不整合と、Intel限定のmacOS判定/名前解決を修正済み。
- 本家の空白付きリテラル演算子はClang 21でdeprecated警告。UTF-8 ARIBStringのbasic_string<unsigned char>は非標準char_traitsでdeprecated警告。enumのフラグ/文字集合switchにも警告が残る。無条件な抑制・一括書換は行っていない。
- 将来のlibc++で非標準char_traitsが削除されるとビルド不能になる可能性。実際の削除版への対応は別作業。
- POSIX read/write等の詳細保持とEOF区別は今回修正した。Closeは既存void Closer契約を維持しておりclose失敗通知は未対応。EINTR信号注入、ENOSPC、部分write、close失敗は未検証。
- 診断CLIは188バイト整列限定、再同期や192/204バイト非対応。連続性判定は本家仕様を継承し、重複TSをエラーとして数える場合がある。
- GUI互換性、実放送/許諾TS再生、Mirakurun実機接続、長時間動作、A/V同期、リーク専用検査、TSan、ファジングは未検証。
- 外部TSの包括的安全性をこの小規模なテストだけでは保証しない。
- 低水準DrawThemeはcontext単位で動く。Style変換済み値にはDrawThemePixelsを使用し、鏡像分割と1ピクセル処理を物理画素へ揃える。Macの1x/2x比較は成功したが、Windows実MulDiv比較はCIで成功。GDI画像・補間や実ディスプレイとの比較は未検証。
- 共有型の分離によりWindows側のヘッダ/Rotate定義/プロジェクトにも小変更がある。Windows APIを維持する意図だが、Windowsの共有値/単位テストはCI成功。全体ビルドの状況は上記参照。
- 枠線もWindows画像との比較は未実施。負幅などの無効入力はMac側で明示的に拒否する。反転した内側矩形を使う後続処理では、非正の幅/高さを空領域として扱う必要がある。

## ライセンス・セキュリティ
GPL-2.0-or-laterを維持。今回macOSビルドではQt/FFmpeg/FDK等をリンクしていない。
合成テストデータのみ。実接続先、認証情報、放送録画、証明書は追加していない。
配布前に対応ソースと第三者ライセンスの監査が必要。SECURITY.mdの非公開報告先は未整備。
正式Release公開、署名/公証、管理設定変更、マージは行っていない。

## 次に優先する作業
1. f429fbc5のmacOS-26 arm64 CIを確認する。ソース実装254757c5のWindowsは成功済み。メタデータと初期補完は共有済み。GradientMap/BorderMap・Dark/Light・名前/Base・Fill設定解決は共有済み。一回の入力と最終描画取得は接続済み。次はファイル名補完/パスと文字/窓の境界へ進む。後続で失敗があれば修正を優先する。
2. Windowsの参照画像を取得する。既存Style読込を利用し、AppKitのUI倍率選択、CoreTextへ描画範囲を広げる。
3. 主窓・ステータス・メニューを本家の寸法/コマンド/資産で移植し、同条件比較を行う。
4. 基本解析統合は検証済み。複数サービス・複数セクション・PMT更新・descriptor境界・EIT schedule/EPGDatabase、ファイル異常系の残りを拡張する。その後、固定構成のデコーダとTSファイル再生へ進む。

## 変更ファイル一覧
基盤: `CMakeLists.txt`, `.gitignore`, `.gitattributes`, `patches/libisdb/0001-macos-portability.patch`, `patches/libisdb/README.md`。
コード/テスト: `tools/tsinspect.cpp`, `tests/portability.cpp`, `tests/tsinspect.py`。
CI: `.github/workflows/macos.yml`, `.github/workflows/windows.yml`。
資料: `AGENTS.md`, `PORTING_PLAN.md`, `PORTING_STATUS.md`, `ARCHITECTURE.md`, `BUILD_MACOS.md`,
`GUI_COMPATIBILITY.md`, `TESTING.md`, `CONTRIBUTING.md`, `SECURITY.md`, `THIRD_PARTY_LICENSES.md`, `README.md`。

設計は既存コード再利用・局所パッチ・固定メモリ・RAIIを優先し、不要な抽象クラスは追加していない。
自身の変更について、所有権・境界・異常入力・Windows互換性を保つ意図と未検証範囲・未対応表記・ライセンスをレビューした。

## 2回目の変更ファイル
`CMakeLists.txt`、`tools/tsinspect.cpp`、`tests/file_io.cpp`、`tests/stream_analysis.cpp`、`tests/tsinspect.py`、
`patches/libisdb/0002-posix-file-errors.patch`、`patches/libisdb/README.md`、`.github/workflows/macos.yml`、
`ARCHITECTURE.md`、`BUILD_MACOS.md`、`TESTING.md`、`PORTING_PLAN.md`、`PORTING_STATUS.md`、`README.md`。
新規ファイルにもGPL-2.0-or-laterを明記。第三者依存追加、ライセンス変更、実接続先や放送素材の追加はない。

## 3回目の変更ファイル
共有化: src/DrawColor.h、src/ThemeGradient.h、src/DrawUtil.h、src/Theme.h、src/Theme.cpp、src/TVTest.vcxproj、src/TVTest.vcxproj.filters。
実装/検証: src/Platform/macOS/ThemeDraw.h/.cpp、tests/theme_drawing.cpp、CMakeLists.txt、.github/workflows/macos.yml、.gitattributes（既存CRLFの空白検証設定）。
資料: AGENTS.md、ARCHITECTURE.md、BUILD_MACOS.md、GUI_COMPATIBILITY.md、TESTING.md、PORTING_PLAN.md、PORTING_STATUS.md、THIRD_PARTY_LICENSES.md、README.md。
元の著作権とGPL表記を共有ヘッダにも維持し、新規コードにはGPL-2.0-or-laterを明記。再配布不可素材や認証情報は追加していない。

## 4回目の変更ファイル
共有化/実装: src/StyleValue.h、src/StyleScaling.h、src/Style.h、src/Platform/macOS/ThemeDraw.h/.cpp、src/TVTest.vcxproj/.filters。
検証/CI: tests/style_scaling.cpp、tests/style-scaling/CMakeLists.txt、tests/theme_drawing.cpp、CMakeLists.txt、.github/workflows/macos.yml、.github/workflows/windows.yml。
資料: AGENTS.md、ARCHITECTURE.md、BUILD_MACOS.md、GUI_COMPATIBILITY.md、PORTING_PLAN.md、PORTING_STATUS.md、TESTING.md、README.md。
元のStyle値型のコードと著作権/GPL表記を維持し、新規コードはGPL-2.0-or-later。追加の依存ライブラリ、秘密情報、放送素材、正式配布物はない。

## 5回目の変更ファイル
共有化: src/ThemeBorder.h、src/Theme.h、src/Theme.cpp、src/ThemeGradient.h、src/TVTest.vcxproj/.filters。
実装/検証: src/Platform/macOS/ThemeDraw.h/.cpp、tests/theme_drawing.cpp。
資料: AGENTS.md、ARCHITECTURE.md、BUILD_MACOS.md、GUI_COMPATIBILITY.md、PORTING_PLAN.md、PORTING_STATUS.md、TESTING.md、README.md。
共有ヘッダで本家の著作権/GPL表記を保持し、CoreGraphicsの派生コードにも出典を明記。新規依存、秘密情報、再配布不可素材、公開操作はない。

## 6回目の変更ファイル
共有化: src/ThemeStyle.h、src/Theme.h、src/Theme.cpp、src/TVTest.vcxproj/.filters。
実装/検証: src/Platform/macOS/ThemeDraw.h/.cpp、tests/theme_drawing.cpp、tests/theme_values.cpp、tests/style-scaling/CMakeLists.txt、CMakeLists.txt、.github/workflows/windows.yml、.github/workflows/macos.yml。
資料: AGENTS.md、ARCHITECTURE.md、BUILD_MACOS.md、GUI_COMPATIBILITY.md、PORTING_PLAN.md、PORTING_STATUS.md、TESTING.md、README.md。
共有ヘッダに本家の著作権/GPL表記、新規テストにGPL-2.0-or-laterを維持。新しい第三者素材・依存・秘密情報は追加していない。

## 7回目の変更ファイル
実装/検証: src/Platform/macOS/ThemeDraw.h/.cpp、tests/theme_drawing.cpp。
資料: AGENTS.md、ARCHITECTURE.md、BUILD_MACOS.md、GUI_COMPATIBILITY.md、PORTING_PLAN.md、PORTING_STATUS.md、TESTING.md、README.md。
Windowsコード・サブモジュール・CI設定は変更していない。認証情報や実放送素材を追加せず、公開操作・有料サービス利用も行っていない。

## GitHubへの履歴保存 (2026-12-01)
ユーザー指定により公開Fork https://github.com/kanaxpon/TVTest を作成した。本家のdevelop/masterとタグを保ち、浅いcloneではないローカル履歴からmacos-portを送信した。最初の送信先HEADは79be10a2で、本家固定develop以降の移植コミット19件をすべて含む。サブモジュール参照は変更していない。
origin/macos-portを追跡設定し、本家upstreamのpush禁止は維持した。既存の未追跡.DS_Store/docs、ビルド成果物、認証情報は追加していない。コード変更・再ビルドは行わず、前回のローカル検証結果を維持する。
最初のpushでmacOS common coreとWindows baseline and regressionのActions開始を確認した。Fork作成コマンドは未対応オプションで一度中断し、指定を修正して成功。完了していないCIを成功とは報告しない。

## 8回目の変更ファイル
実装/検証: src/Platform/macOS/ThemeDraw.h/.cpp、tests/theme_drawing.cpp。
資料: AGENTS.md、ARCHITECTURE.md、BUILD_MACOS.md、GUI_COMPATIBILITY.md、PORTING_PLAN.md、PORTING_STATUS.md、TESTING.md、README.md。
Windowsコード・サブモジュール・CI設定の変更、新規依存・秘密情報・放送素材・有料サービス利用・正式Release公開はない。

## Actionsの警告対応 (2026-12-01)
ユーザー指摘により実行一覧と注釈を再確認。cea16221のmacOS Debug/Releaseは成功、Windowsは確認時点で実行中。79be10a2の2実行は次のpushでconcurrency設定によりキャンセルされており、テスト失敗ではない。
成功ジョブの注釈は旧公式ActionsのNode.js 20非推奨警告とmacOS arm64ランナーの混雑通知だった。警告を失敗と混同しないが、非推奨設定は更新する。
公式リリース・action.ymlを確認し、macOS/Windows両workflowのcheckoutをv7.0.1（3d3c42e5aac5ba805825da76410c181273ba90b1）、upload-artifactをv7.0.2（cf430e030ddbb5b0abf93d22962f4752f3646cd9）へSHA固定で更新した。どちらもNode 24を宣言し、使用中の入力が引き続き存在することを確認。checkoutの新しい制限は未使用のpull_request_target/workflow_runに関するもので、現行トリガーを変更する必要はない。
権限・認証の非永続化・無料の公開標準ランナー限定・7日保存を維持。YAML構文/差分を検証した。アプリコード変更がないため再ビルドは行わず、実際のActions互換性は次の実行で検証する。混雑通知はGitHub側の待ち時間の案内で、コード修正対象ではない。

## 9回目の変更ファイル
実装/検証: src/Platform/macOS/ThemeDraw.h/.cpp、tests/theme_drawing.cpp。
資料: AGENTS.md、ARCHITECTURE.md、BUILD_MACOS.md、GUI_COMPATIBILITY.md、PORTING_PLAN.md、PORTING_STATUS.md、TESTING.md、README.md。
公開Forkのmacos-portへ保存する。Windows描画・サブモジュール・CI設定の変更、正式Release公開、有料サービス利用はない。

## 10回目の変更ファイル
共有化/Windows接続: src/StyleParsing.h、src/Style.cpp、src/Style.h、src/TVTest.vcxproj/.filters。
検証/CI: tests/style_parsing.cpp、tests/style-scaling/CMakeLists.txt、CMakeLists.txt、.github/workflows/macos.yml、.github/workflows/windows.yml。
資料: AGENTS.md、ARCHITECTURE.md、BUILD_MACOS.md、GUI_COMPATIBILITY.md、PORTING_PLAN.md、PORTING_STATUS.md、TESTING.md、README.md。
本家の著作権/GPL表記を共有ヘッダに維持し、新規テストはGPL-2.0-or-later。サブモジュール・描画コードの変更、正式Release・マージ・履歴書換・有料サービス利用はない。

## 11回目の変更ファイル
共有化/Windows接続: src/IniParsing.h、src/IniFile.cpp、src/TVTest.vcxproj/.filters。
検証/CI: tests/ini_parsing.cpp、tests/style-scaling/CMakeLists.txt、CMakeLists.txt、.github/workflows/macos.yml、.github/workflows/windows.yml。
資料: AGENTS.md、ARCHITECTURE.md、BUILD_MACOS.md、GUI_COMPATIBILITY.md、PORTING_PLAN.md、PORTING_STATUS.md、TESTING.md、README.md。
サブモジュール・描画・WindowsファイルI/O/保存/文字コード変換の変更はない。viewの借用契約と未移植の読込範囲を資料へ明記した。

最終の記録更新はMarkdown資料だけの変更と照合し、[skip ci]で同一実装のCI再実行を省略する。実装e03bf034については両OSの完了結果を上記へ記録済み。

## 12回目の変更ファイル
実装/検証: src/Platform/macOS/IniInput.h/.cpp、tests/ini_input.cpp、CMakeLists.txt、.github/workflows/macos.yml。
資料: AGENTS.md、ARCHITECTURE.md、BUILD_MACOS.md、GUI_COMPATIBILITY.md、PORTING_PLAN.md、PORTING_STATUS.md、TESTING.md、THIRD_PARTY_LICENSES.md、README.md。
Windowsコード・サブモジュール・描画処理は変更していない。CoreFoundationはシステムframeworkとして使用し、追加パッケージを導入しない。

12回目の最終記録はMarkdown資料だけと照合して[skip ci]で保存する。同一実装の再実行を増やさず、実装0097bae3のmacOS Debug CIは待機状態を維持する。

## 13回目の変更ファイル
共有化/Windows接続: src/StyleEntries.h、src/Style.cpp、src/TVTest.vcxproj/.filters。
macOS接続/検証: src/Platform/macOS/StyleInput.h、tests/style_entries.cpp、tests/ini_input.cpp、tests/style-scaling/CMakeLists.txt、CMakeLists.txt、.github/workflows/macos.yml。
資料: AGENTS.md、ARCHITECTURE.md、BUILD_MACOS.md、GUI_COMPATIBILITY.md、PORTING_PLAN.md、PORTING_STATUS.md、TESTING.md、README.md。
描画・ファイルデコード・WindowsのSettings節と既存Set/Getは変更していない。

今回の解析結果はbuild/style-entries.plistとbuild/style-input.plist、成功CIのログはbuild/ci-style-entries-windows.logとbuild/ci-style-entries-macos-debug.logへ保存し、コミットしない。最終記録はMarkdown資料だけと照合して[skip ci]で保存し、待機中のmacOS Release実行は継続する。

## 継続作業14回目: 課題A Settings読込
開始HEADは6762970b。AGENTS/PLAN/STATUS、既存コード/直近履歴とCIを確認し、35758427のmacOS Release待機が解消して両OS全ジョブ成功したことを確認。既存の未追跡.DS_Store/docsと固定サブモジュールは保持する。
INIの最初の節/キー取得と引用符規則を共有化し、CSettingsのbool解釈をSettingsParsing.hへ共有化。Windowsは元の比較・固定バッファを維持する。macOSのReadStyleConfigurationは一回のファイル入力からSettingsのDPI/4フラグを先に、Styles項目を後にsetterへ渡す。既定値を新設せず、欠落/無効値では呼出し側の値を保つ。DPIは15文字までの厳密な正整数とし、WindowsのStrToIntによる不正値の部分解釈は模倣しない。
独立テスト6/6とmacOSファイル統合テスト成功。boolのyes/noと大小文字、値の非trim、最初の空/不正キーでの後続重複無視、引用符、Settings先行のDPI変換を検証。自己レビュー後に課題Aを保存し、課題Bのサイズ/余白取得へ継続する。全体3構成/CIの結果と変更ファイル一覧はセッション終了時に追記する。

## 継続作業14回目: 課題B サイズ・余白取得
CStyleManager::GetのSize/Margins取得をStyleLayout.hへ共有化した。幅/高さを両方検索し、余白は共通値→左/上/右/下の順で上書きする。欠落・型不一致では既定値を保持し、単位と負数も維持する。Windowsの既存Map/Set/単位変換は維持し、macOS入力→DPI→型付き項目→サイズ/余白→物理ピクセルの統合テストを追加した。
Debug/Release/ASan+UBSanのビルドとCTestは各14/14成功。独立構成7/7成功。settings-parsing/style-layout/style-inputのClang静的解析は各0件。自己レビューで検索順・既定値保持・部分成功・文字型3種を確認した。Windows実ビルドと今回のCIはpush後に確認する。


## 14回目の変更ファイルと再開情報
機能別コミット: e422632d（Settings入力）、df90fdaa（サイズ/余白取得）。どちらもorigin/macos-portへpush済み。
共有化/Windows接続: src/IniParsing.h、src/SettingsParsing.h、src/Settings.cpp、src/StyleEntries.h、src/StyleLayout.h、src/Style.cpp、src/TVTest.vcxproj/.filters。
macOS/検証: src/Platform/macOS/StyleInput.h、tests/settings_parsing.cpp、tests/style_layout.cpp、tests/ini_input.cpp、tests/style-scaling/CMakeLists.txt、CMakeLists.txt、.github/workflows/macos.yml。
資料: AGENTS.md、ARCHITECTURE.md、BUILD_MACOS.md、GUI_COMPATIBILITY.md、PORTING_PLAN.md、PORTING_STATUS.md、TESTING.md、README.md。
新規依存・第三者素材・秘密情報・実放送素材は追加せず、本家GPL表記と固定サブモジュールを維持。未追跡.DS_Store/docsは対象外。GUI・描画・保存・本家upstreamへのpush・履歴書換・マージ・正式Releaseは行っていない。
今回の追加3対象の解析結果はbuild/settings-parsing.plist、build/style-layout.plist、build/style-input.plist（各diagnostics 0）。WindowsプロジェクトXMLとgit diff --checkも成功。
CI: [Windows 46638537911](https://github.com/kanaxpon/TVTest/actions/runs/46638537911)と[macOS 46638537916](https://github.com/kanaxpon/TVTest/actions/runs/46638537916)はdf90fdaaを検証する。終了時点の状態は末尾に追記する。最終資料だけのコミットは[skip ci]とし、実装CIをキャンセル/重複実行しない。
残課題はGUI反映/保存、CoreText文字描画、AppKit倍率方針、Windows同条件画像比較と主窓・操作の移植。Settings/Stylesの入力境界は完了しているため理由なく再実装しない。

終了確認: df90fdaaのWindows本家基準/移植両ジョブ成功。LibISDB・TVTest x64 Release全体ビルドと本家テスト、移植側共通テスト7/7成功。macOS Debug/Releaseはランナー待機中。未完了ジョブを成功とは扱わない。ローカルDebug/Release/ASan+UBSan各14/14と独立7/7は成功済み。新規ソース警告0、既知のLibISDB警告は維持。次回は上記2実行の結果確認と失敗時の修正を最優先とする。

最終照合でWindows両ジョブの成功を確認したため上記を更新。ログはbuild/ci-settings-windows.logへ保存しコミットしない。macOSの待機中2ジョブのみ次回確認する。

## 継続作業15回目: 課題A 色トークン
開始HEAD f263fa81。AGENTS/PLAN/STATUS/関連資料、直近コミット、ブランチ・サブモジュールを確認した。前回df90fdaaのWindowsは成功。macOS 46638537916はジョブ開始前のランナー未確保で失敗（The job was not acquired by Runner of type hosted even after multiple attempts）。ソースのビルド失敗ではなく、失敗ジョブだけを再実行した。
CSettings::ReadColorの色トークンをSettingsParsing::ParseColorへ共有化した。先頭#・7文字・非trim・末尾切捨て・各2桁のHexStringToUInt部分変換/ゼロ・opaque RGBを保つ。Windowsは既存8文字バッファとCOLORREFを維持し、null出力は拒否する。char/wchar_t/char16_tの正常/不正/終端NUL/部分変換を独立7/7で検証。自己レビュー後に保存し、課題BのmacOSテーマ色入力へ進む。全体ビルド/CI結果は終了時に追記する。

## 継続作業15回目: 課題B テーマ色入力と描画接続
macOS ThemeInput.hのReadColorSchemeColorsは一度だけINIを読み、呼出し側で指定したColorScheme色キーを指定順で通知する。最初の節/キー・引用符・7文字バッファの規則を共有し、欠落/無効値は通知せず既定値を保持する。既存LoadIniText/SettingsParsing/ThemeColor/描画を再利用し、CColorSchemeの代替モデルや独自の既定色は作らない。setter戻り値は無視、例外は伝播、巻戻しなし。
本家21テーマのStatusBackを読み、Classicの実色#ddddddを確認し、1x/2xで同じ物理矩形へ描く統合テストを追加。重複/最初の不正値/引用符/空白/部分hex/欠落節・キー/読込失敗での無通知も検証した。
Debug/Release/ASan+UBSanのビルドとCTest各15/15成功、独立7/7成功。Settings/Theme入力の静的解析は各0件。自己レビューで借用/所有権・既存色変換・描画範囲と状態を確認した。新規依存/素材なし、固定サブモジュール・GPLを維持する。テーマ名/Base/塗り/方向/枠線/不足色の補完・保存・GUI接続は未実装。


## 15回目の変更と再開情報
機能別コミット: f269fb6d（Settings色トークン共有）、df5efcf0（macOSテーマ色入力/描画接続）。origin/macos-portへpush済み。
変更コード/検証: src/SettingsParsing.h、src/Settings.cpp、src/Platform/macOS/ThemeInput.h、tests/settings_parsing.cpp、tests/theme_input.cpp、CMakeLists.txt、.github/workflows/macos.yml。
資料: AGENTS.md、ARCHITECTURE.md、BUILD_MACOS.md、GUI_COMPATIBILITY.md、PORTING_PLAN.md、PORTING_STATUS.md、TESTING.md、README.md。
本家素材・ライセンス・固定サブモジュールを維持し、新規依存/秘密情報/実放送素材なし。未追跡.DS_Store/docs、ローカル解析/ビルドログはコミットしない。Windowsの色読込以外の状態/保存/GUIは変更していない。
続いてCColorSchemeの塗り/方向/枠線と補完順序を調査した。塗りの読込キー{}Styleと保存キー{}Typeの差、Style/Styles節の違い、不在と不正トークンで異なる補完分岐を確認し、PLANへ次回の注意点として記録した。今回は互換性へ影響する独自の修正は加えず、次回はこの順序を維持して共有化範囲を決める。
CI: [Windows 46642071101](https://github.com/kanaxpon/TVTest/actions/runs/46642071101)、[macOS 46642071150](https://github.com/kanaxpon/TVTest/actions/runs/46642071150)は実装df5efcf0を検証する。旧macOSランナー未確保の再実行（attempt 2）は新pushの同一branch concurrencyによりキャンセル済み。今回の成功実行で置換する。無料標準ランナーと最小権限は維持する。
ローカルDebug/Release/ASan+UBSan各15/15と独立7/7成功。build/settings-parsing.plistとbuild/theme-input.plist各diagnostics 0。自己レビュー済み。Windows実ビルド、今回のmacOS CI、Windows画像照合は結果が出るまで成功扱いしない。最終資料のみの保存は[skip ci]で実装CIを重複/中止しない。

CI中間確認: df5efcf0のmacOS Debug/Releaseはビルド・CTest各15/15・静的解析・成果物保存まで成功。ランナー混雑notice以外の注釈なし。Windowsは独立7/7成功・全体ビルド実行中。macOS証跡はbuild/ci-theme-input-macos.logへ保存する。


15回目終了確認: 実装df5efcf0はmacOS Debug/Release、Windows本家基準/移植の全4ジョブ成功。WindowsはLibISDB・TVTest x64 Release全体ビルドと本家7ケース/85 assertions、独立7/7成功。ログはbuild/ci-theme-input-windows.logへ保存。macOSもCTest各15/15と静的解析成功。既知のLibISDB警告は維持し、新規コードの問題を示す警告/解析指摘は検出していない。
今回の色入力2課題は完了し、次の塗り/方向/枠線と補完処理のソース調査まで進めた。次回はPLAN末尾の読込/保存キーと補完順序の注意点から再開し、既存CColorSchemeの責務を保って共有化する。CoreText/AppKit主窓・操作・保存・Windows実画像比較・視聴GUIは未実装/未検証のまま。資料のみの最終コミットは[skip ci]で保存する。

## 継続作業16回目: 課題A テーマの名前/解析共有
開始HEAD 0e1e1690。AGENTS/PLAN/STATUS/関連資料と直近コミット、ブランチ/サブモジュール、前回df5efcf0の両OS全CI成功を確認。既存未追跡.DS_Store/docsは保持する。
ThemeParsing.hへ本家の塗り/Gradient/方向/枠線の名前表と解析を共有化し、Windows CColorSchemeの読込/保存も同じ表を利用する。lstrcmpi、固定バッファ、キー、不在/不正値の分岐、初期値・補完マップ・LoadedFlagsの順序を維持する。非trimと3文字型、全列挙値・不正トークン・比較関数の注入を独立8/8で検証。WindowsプロジェクトXMLと差分をレビュー済み。次はmacOSの型付き入力へ接続する。

## 継続作業16回目: 課題B 型付きテーマ設定入力
ReadColorSchemeStylesとColorSchemeStyleKeysを追加し、指定した塗り/Gradient/方向キーはColorScheme節、枠線キーはStyle節から共有パーサーで読み、型付きsetterへ通知する。最初の節/キー、外側引用符、127文字バッファ境界、非trimと不正値スキップを維持する。Style/Typeキーの別名化やStyles節への置換は行わない。色APIと同じ借用/例外/失敗時無通知契約とする。
これは有効な明示値の入力だけであり、既定値リセット/継承/LoadedFlags/補完マップを模倣しない。完全なローダーはFindFirstValueで欠落と不正を区別する必要がある。
Debug/Release/ASan+UBSanの全体ビルド・CTest各16/16成功。独立8/8成功。theme-parsing/theme-inputの静的解析は各0件。型別入力・検索順/節・重複/不正値・Style/Type非別名化・欠落/失敗時の保持、ファイル→背景の塗り/Gradient/方向/枠線→1x/2x同一物理矩形と内側/枠の色を検証した。自己レビュー後に保存する。Windows全体/CI結果と資料は終了時に追記する。


## 16回目の変更と再開情報
機能別コミット: 88994767（本家のテーマ名前/解析共有）、f1b03efc（macOS型付き設定入力/描画接続）。origin/macos-portへpush済み。
コード/検証: src/ThemeParsing.h、src/ColorScheme.cpp、src/TVTest.vcxproj/.filters、src/Platform/macOS/ThemeInput.h、tests/theme_parsing.cpp、tests/theme_input.cpp、tests/style-scaling/CMakeLists.txt、CMakeLists.txt、.github/workflows/macos.yml。
資料: AGENTS.md、ARCHITECTURE.md、BUILD_MACOS.md、GUI_COMPATIBILITY.md、PORTING_PLAN.md、PORTING_STATUS.md、TESTING.md、README.md。
新規依存/素材/秘密情報/実放送素材なし。GPLと固定サブモジュール・本家資産を維持。未追跡.DS_Store/docsとビルド/解析ログはコミットしない。GUI・保存キー・補完表の変更はない。
続いて課題Cとして既存メタデータと不足色補完を調査し、PLAN末尾に具体的な適用順とフラグの差を記録した。BorderMapで型を継承してもBorderLoadedを立てない一方、色コピーはLoadedFlagsを立てる。Load時に独自のSetDefaultや未読込色を消す処理を追加しない。ColorInfo/GradientInfo/BorderInfoの共有化が次の実装で、補完表とロード全体はまだmacOS未実装。
CI: [Windows 46644207791](https://github.com/kanaxpon/TVTest/actions/runs/46644207791)、[macOS 46644207964](https://github.com/kanaxpon/TVTest/actions/runs/46644207964)は実装f1b03efcを検証する。結果は終了時に追記。ローカル3構成各16/16・独立8/8、静的解析2対象0件は成功済み。Windows実ビルド/CI成功は実行完了まで主張しない。資料だけの最終記録は[skip ci]とし実装CIを重複/中止しない。


16回目終了確認: 実装f1b03efcのWindows本家基準/移植ジョブとも成功。LibISDB・TVTest x64 Release全体ビルドと本家7ケース/85 assertions、移植側の独立8/8成功。build/ci-theme-settings-windows.logへ証跡を保存する。macOS Debug/Release CIはランナー待機中で、ローカル3構成各16/16の成功と区別する。次回はこのmacOS CIの完了/失敗理由を最初に確認する。未完了を成功扱いしない。
本家のGUI/資産/コマンドを維持し、未実装の主窓・CoreText・GUI反映・保存・視聴を完了扱いにしない。今回の機能別2コミットと最終資料をForkへ保存し、既存未追跡ファイルは保持する。

## 継続作業17回目: 課題A テーマ定数/メタデータ共有
開始HEAD 03b36206。AGENTS/PLAN/STATUS/関連資料、履歴・ブランチ/サブモジュールを確認。前回macOS 46644207964はまだランナー待機、Windowsは成功済み。最初の通常ネットワーク取得は制限で失敗し、権限付き読取で状態を確認した。
本家の234色/56グラデーション/55枠線の番号・名前・既定値・色参照・カスタム既定枠線をColorSchemeData.hと共有.incへ分離した。CColorSchemeの公開匿名enum/定数名とWindows COLORREF型を保持し、元と同じ行を再利用する。表の語句・順序・全行を元ソースと機械照合した。packed COLORREFと未指定Light色の0xffffffffを保持し、画素には既存ThemeColorを使う。
独立9/9成功。全メタデータのキー/色参照/件数/既定値/packed順序を検証。Windows実RGB比較も独立CIへ組込み、実行結果は終了時に追記する。自己レビュー後に保存し、順序付き色補完へ進む。

## 継続作業17回目: 課題B 順序付き色補完共有
ColorSchemeFallback.hへ、Gradientの色1→欠落色2とNormal設定、ColorMapの順序付きコピー、MixMapの混色を共有化した。Windowsは既存COLORREF配列/bitsetと元のMixColorを渡し、実行位置・フラグ更新・明示値優先・先行行を次行が利用する順序を維持する。補完表の全行/順序も元ソースと機械照合した。独自の状態モデルやリセットは追加しない。
初回の混色テストは単純平均の期待値で失敗。本家の128:127・255除算切捨てを確認し、実装を変えず期待値を19/39/59へ訂正、以後成功。独立10/10、Debug/Release/ASan+UBSanビルドとCTest各18/18成功。メタデータ/補完/ファイル統合の静的解析3対象は各0件。欠落源・明示先・連鎖コピー・混色・フラグ/Normal・再適用・ファイル入力との接続を検証した。
後半のGradientMap/BorderMap・Dark/Light補完、既定値/名前/Baseとローダー全体の接続はまだ未実装。前回macOS 46644207964は待機後に実行前失敗へ変わったため注釈を確認する。今回実装のCIで改めて検証する。

## 継続作業17回目: 課題C 独立Windowsテストの文字コード
追加レビューで、既存TVTestは/source-charset:utf-8指定済みだが、独立CMakeテストはMSVCのソース文字コードを指定していないことを確認。共有メタデータの日本語表示名を正しく扱うため、新規2ターゲットだけ/utf-8を指定した。日本語ラベルをASCIIのUnicodeエスケープ期待値と照合するテストを追加した。
変更後の対象2テストは独立構成とローカル3構成ですべて成功。今回の全体18/18は課題B後に成功済みで、追加テスト後は関係する2項目を再ビルド/検証した。静的解析も更新し0件。コード修正が入ったため新しいCIで実行し直し、前のfd03c24eの途中実行とは区別する。


## 17回目の変更と再開情報
コミット: 710b5627（番号/メタデータ共有）、fd03c24e（初期色補完共有）、79cecbed（MSVC日本語検証）。origin/macos-portへpush済み。
コード: src/ColorSchemeData.h、src/ColorSchemeFallback.h、共有ColorScheme*.inc、src/ColorScheme.h/.cpp、src/TVTest.vcxproj/.filters。
検証/CI: tests/color_scheme_data.cpp、tests/color_scheme_fallback.cpp、tests/theme_input.cpp、tests/style-scaling/CMakeLists.txt、CMakeLists.txt、.github/workflows/macos.yml。
資料: AGENTS.md、ARCHITECTURE.md、BUILD_MACOS.md、GUI_COMPATIBILITY.md、PORTING_PLAN.md、PORTING_STATUS.md、TESTING.md、README.md。
既存GUI/素材/設定キーとGPL表記・固定サブモジュールを維持する。新規依存・秘密情報・実放送素材なし。既存未追跡.DS_Store/docsとビルド/解析ログは対象外。正式Release/履歴書換/マージ/本家へのpushは行わない。
前回macOS 46644207964はランナー未確保（The job was not acquired by Runner of type hosted even after multiple attempts）でビルド開始前に失敗。ソース失敗と混同しない。今回の初回fd03c24eは文字コード修正の新pushで置換し、最終実装79cecbedの[Windows 46647248800](https://github.com/kanaxpon/TVTest/actions/runs/46647248800)と[macOS 46647248784](https://github.com/kanaxpon/TVTest/actions/runs/46647248784)を確認する。
最終変更後もローカル3構成の全体CTest各18/18成功。独立10/10は補完実装後に成功し、日本語検証追加後は関係する2項目も独立/3構成で成功。静的解析3対象は各0件。自己レビューでは番号・全表行・補完順・公開定数/型・所有権・文字コード・WindowsプロジェクトXMLと差分を照合した。
次の実装は後段GradientMap/BorderMapとDark/Light補完を同じ共有メタデータへ接続すること。ColorMap/MixMapは既に共有済みなので再実装しない。主窓/CoreText/GUI反映/保存/視聴は未実装・Windows画像比較は未検証。


17回目終了確認: 最終実装79cecbedのWindows本家基準/移植両ジョブ成功。LibISDB・TVTest x64 Release全体ビルド、本家7ケース/85 assertions、独立10/10（日本語名・Windows RGB比較を含む）成功。証跡はbuild/ci-scheme-fallback-windows.logへ保存する。macOS Debug/Releaseはランナー待機中で成功扱いしない。ローカル3構成の最終全体CTest各18/18、独立10/10と静的解析3対象0件は成功済み。
今回の3課題をレビュー・保存し、最終資料だけのコミットは[skip ci]とする。次回は上記macOS CIを確認し、失敗時は理由を調べて修正を優先する。メタデータ/初期色補完は再実装せず、後半のGradientMap/BorderMap・Dark/Light・名前/Baseと完全な読込へ進む。GUI/文字描画/保存/視聴とWindows実画像比較は引き続き未実装/未検証。

## 継続作業18回目: 課題A 後半のテーマ継承/補完
開始HEAD bf8f2a4d。AGENTS/PLAN/STATUS/関連資料、履歴・ブランチ/サブモジュールと前回CIを確認。79cecbedのWindowsは成功済み、macOS 46647248784は実行前失敗（注釈はランナー未確保を確認する）。既存未追跡.DS_Store/docsは保持する。
GradientMap/BorderMapの全行・順序を共有.incへ分離し、元ソースとの一致を機械照合。グラデーション継承は色1の読込状態だけを条件に2色/塗り全体をコピーする。枠線型の継承ではBorderLoadedを立てず、色コピーは型と独立してLoadedFlagsを更新する。最終Dark/Light補完は有効で異なるLight既定値を持つ未読込色だけに適用する。
Windowsの実行位置・型・フラグを維持し、共有メタデータを使う。独立10/10成功。色2だけ明示済みの場合の上書き、連鎖/明示色1保護、枠線型と色の独立性、両Baseの既定値と無変更範囲を検証。自己レビュー後に保存し、欠落/不正値を区別する設定入力へ進む。

## 継続作業18回目: 課題B 欠落/不正値を区別するFill設定読込
ColorSchemeSettings.hのLoadFillSettingsへ本家の既定値設定と欠落時だけの継承を共有化。Windowsは元のCSettings/127文字バッファ/lstrcmpiを渡し、Style/Typeを別名化しない。macOS ReadColorSchemeFillSettingsはColorScheme節を確認してから同じ処理を使い、欠落節/ファイル失敗時は出力不変。カラー等の無関係な値はリセットしない。
初回統合テストはTitleBarIconのキーを誤って指定して失敗。本家メタデータの正しいTitleBarIconBackGradientへテストを修正し、不正値でNormalへ戻る3文字型の検証も追加。独立11/11、Debug/Release/ASan+UBSanのビルドとCTest各19/19成功。後半補完/設定/ファイルの静的解析は各0件。21本家テーマの設定読込、最初の節/キー、継承/空/不正/再読込、欠落節と失敗時保持を検証した。
自己レビュー後に保存し、名前/Base入力へ進む。ファイル読込全体とGUI反映・保存は未完成と区別する。

## 継続作業18回目: 課題C テーマ名/Base入力
Baseのdark/light解析を共有化し、Windowsは元のenum・7文字バッファ・lstrcmpiを維持する。macOS ReadColorSchemeHeaderは日本語を含むNameとBaseを読み、最初の節/キー・引用符・127/7 UTF-16コード単位の上限・欠落/不正値の前値保持・明示空名の消去を維持する。ファイル/節の失敗時は両出力不変。ファイル名からの名前補完・保存先/GUI状態はこのAPIに含めない。
テスト追加時の確認関数への誤置換でビルド失敗を検出し修正。独立11/11、ローカルDebug/Release/ASan+UBSanの最終ビルドと全体CTest各19/19成功。静的解析3対象は各0件。自己レビューでoptional<bool>のfalse・名前の所有権・失敗時出力不変・借用viewの寿命・キー/表の順序とWindows型を確認した。次はこれらの部品を一回のファイル読込で本家の全順序へ接続する段階。


## 18回目の変更と再開情報（2026-12-02）
コミット: 7aa87460（後半補完）、2a8d6356（設定解決共有）、d80777cb（名前/Base入力）、44541b02（レビューによるBase判定互換修正）。origin/macos-portへpush済み。
コード: src/ColorSchemeFallback.h、ColorSchemeGradientMap.inc、ColorSchemeBorderMap.inc、ColorSchemeSettings.h、ColorScheme.cpp、src/Platform/macOS/ThemeInput.h、src/TVTest.vcxproj/.filters。
検証/CI: tests/color_scheme_fallback.cpp、color_scheme_settings.cpp、theme_input.cpp、tests/style-scaling/CMakeLists.txt、CMakeLists.txt、.github/workflows/macos.yml。
資料: AGENTS.md、ARCHITECTURE.md、BUILD_MACOS.md、GUI_COMPATIBILITY.md、PORTING_PLAN.md、PORTING_STATUS.md、TESTING.md、README.md。
本家の表/番号/公開型・キー・GUI資産・GPLと固定サブモジュールを維持。新規依存/秘密情報/実放送素材なし。既存未追跡.DS_Store/docs、ビルド/解析ログはコミットしない。本家push/履歴書換/マージ/正式Releaseなし。
前回macOS 46647248784は注釈のThe job was not acquired by Runner of type hosted even after multiple attemptsにより実行前失敗。実装d80777cbのWindows 46754543430は全ジョブ成功、macOS 46754543557は最終修正pushで実行前キャンセル。最終44541b02の[Windows 46755534785](https://github.com/kanaxpon/TVTest/actions/runs/46755534785)、[macOS 46755534657](https://github.com/kanaxpon/TVTest/actions/runs/46755534657)を確認する。結果は終了時に追記する。
自己レビューでは全表/順序の一致、Color1基準の継承、枠線フラグの不変、Base条件、欠落/不正値の分岐、借用view/所有名、バッファ、Windows比較関数・公開型・XMLを確認した。ローカル3構成各19/19・独立11/11・解析3対象0件は成功。Windows/CIは完了証跡でのみ成功とする。
次回は上記CIを最初に確認し、失敗があれば修正を優先する。実装は一回のファイル入力による全テーマ読込と枠線入力の共通接続・ファイル名補完が次。各補完/Fill解決/名前Baseを再実装しない。GUI・CoreText・保存・視聴とWindows実画像比較は未実装/未検証のまま。

追加レビュー修正: WindowsのBase補完条件を元の「Dark以外はLight」に合わせ、共有処理へのbool変換をm_BaseScheme != Darkとした。公開SetBaseSchemeはenumを検証せず保持するため、範囲外値でも元の三項式と同じ側を選ぶ必要がある。通常のDark/Lightの共有テストは成功済みで、Windows固有の呼出しは修正後CIで確認する。

CI中間確認: 最終44541b02のmacOS Debugはビルド・CTest19/19・静的解析・成果物保存まで成功、Releaseはランナー待機中。Windowsは共通11/11成功・全体ビルド中。macOS Debug証跡をbuild/ci-late-theme-debug.logへ保存する。


18回目終了確認: 最終44541b02のWindows本家基準/移植両ジョブ成功。LibISDB・TVTest x64 Release全体ビルド、本家7ケース/85 assertions、独立11/11成功。build/ci-late-theme-final-windows.logに証跡を保存。macOS Debugもビルド・CTest19/19・静的解析・成果物保存まで成功、Releaseはランナー待機中。未完了を成功扱いしない。
ローカルDebug/Release/ASan+UBSanは各19/19、独立11/11、静的解析3対象各0件が成功。最後のBase bool判定修正はWindows固有であり、修正後の上記Windows CIで全体ビルド成功を確認した。今回の3課題とレビュー修正は機能別コミットへ保存済み。最終資料だけは[skip ci]でCIを重複/中止しない。
次回はReleaseの結果確認から再開し、失敗があれば修正を優先する。その後は一回のファイル読込で全順序へ接続する。共有済みの後半補完・Fill設定解決・名前/Baseを重複実装しない。視聴GUIの完成やWindows実画像一致は主張しない。

## 継続作業19回目: 課題A 全体の読込順共有（2026-12-02）
開始HEAD 0d953d9f。AGENTS/PLAN/STATUS/関連資料、履歴・ブランチ/サブモジュールを確認。前回44541b02のmacOS Releaseは実行前にランナー未確保で失敗、Debug/Windowsは成功済み。注釈を確認する。既存未追跡.DS_Store/docsは保持する。
ColorSchemeLoad.hのStateViewは既存配列/bitsetへの借用viewだけとし、独自の所有状態を追加しない。SetDefaultValuesは元の既定値だけ、LoadValuesは明示色→初期補完→Fill解決→GradientMap→枠線入力→BorderMap→Base補完の順を共有する。WindowsのName/Base入力・公開型・SetDefault時のLoaded/名前保持、Load時の前色保持、節切替・バッファ・lstrcmpiを維持する。
独立12/12成功。既定値/Loadのライフサイクル、全順序・読み順・連鎖・塗りの上書き・再読込を検証。最初の枠線検証は元の色を入力しないテスト条件で失敗したためfixtureを補い、型と色の独立性を確認して成功。自己レビュー後に保存し、一回のmacOSファイル入力へ接続する。

## 継続作業19回目: 課題B 一回のmacOSテーマ入力
ReadColorSchemeはLoadIniTextを一度だけ呼び、既存Header処理と共有LoadValuesの全順序を接続する。Name/Base→Loadedリセット→明示色→初期補完→Fill→GradientMap→枠線→BorderMap→Baseの順、前値保持、欠落/不正の違いを保つ。I/O/デコード/必須節の失敗時は全出力不変。例外は伝播し部分更新を巻き戻さない。本家配列へのStateViewを使い、所有状態/GUIモデルを新設しない。初回利用のSetDefaultとLoadを混同しない。
本家21テーマの全値読込、Classicの名前/Base/2色/枠線、全出力の失敗時保持、前色を残す再読込を検証。Debug/Release/ASan+UBSanビルド・CTest各20/20成功、独立12/12成功。全順序/ファイル解析2対象は静的解析0件。自己レビュー後に保存し、最終色からの描画スタイル取得へ進む。ファイル名補完・パス状態・保存/GUI反映は未実装。

## 継続作業19回目: 課題C 最終色からの描画スタイル取得
ColorSchemeStyle.hへ本家GetGradientStyle/GetFillStyle/GetBorderStyleを共有化し、Windowsも同じ取得処理へ接続した。最終色配列とメタデータを参照し、キャッシュ/独自型を追加しない。元のGetFillStyleがSolid.Colorを変更しないこと、枠線幅を保持すること、色なしの透明既定値を保つ。無効index/null出力は無変更で拒否する。
本家Classicの一回入力→全補完→最終スタイル→背景描画を接続し、既知枠色#3384ffと1x/2xの同一物理4x4画素を比較。Debug/Release/ASan+UBSanの最終全体20/20と独立12/12成功。全読込/描画接続の静的解析2対象各0件。自己レビューでconst view・型/寿命・Getterの前値保持・節切替とNUL終端・元の出力未変更フィールドを確認した。ファイル名補完/パス状態、保存、GUI反映は残る。


## 19回目の変更と再開情報（2026-12-02）
コミット: b3bd789d（全値読込共有）、f14d7576（一回のmacOS入力）、87b0ceb8（最終描画スタイル取得）。origin/macos-portへpush済み。
コード: src/ColorSchemeLoad.h、ColorSchemeStyle.h、ColorScheme.cpp、ColorSchemeData.h、src/Platform/macOS/ThemeInput.h、src/TVTest.vcxproj/.filters。
検証/CI: tests/color_scheme_load.cpp、tests/theme_input.cpp、tests/style-scaling/CMakeLists.txt、CMakeLists.txt、.github/workflows/macos.yml。
資料: AGENTS.md、ARCHITECTURE.md、BUILD_MACOS.md、GUI_COMPATIBILITY.md、PORTING_PLAN.md、PORTING_STATUS.md、TESTING.md、README.md。
本家の公開型/配列/番号・キー・GUI資産とGPL・固定サブモジュールを維持。新規依存/秘密情報/実放送素材なし。既存未追跡.DS_Store/docsとローカルログはコミットしない。本家push・履歴書換・マージ・正式Releaseなし。
前回Release 46755534657は注釈The job was not acquired by Runner of type hosted even after multiple attemptsにより実行前失敗。今回の[Windows 46779084318](https://github.com/kanaxpon/TVTest/actions/runs/46779084318)と[macOS 46779084248](https://github.com/kanaxpon/TVTest/actions/runs/46779084248)は実装87b0ceb8を検証する。完了結果は終了時に追記する。
ローカル3構成各20/20・独立12/12・静的解析color-scheme-load/theme-input各0件成功。自己レビューで全順序、SetDefault/Loadの前値/フラグ、節切替・引用符→バッファ切捨て、借用/const/所有名、Baseの非Dark規則、Getterの未変更フィールドを確認した。Windows/CIは完了まで成功扱いしない。最終資料のみは[skip ci]で実装CIを重複/中止しない。
次回は上記CIの完了確認から再開し、失敗は優先修正する。一回のテーマ値読込は完成しているため再実装せず、ファイル名補完/パスの境界と文字/主窓へ進む。GUI全体の再現・Windows実画像比較・保存・視聴は未実装/未検証。


19回目終了確認: 実装87b0ceb8のWindows本家基準/移植両ジョブ成功。LibISDB・TVTest x64 Release全体ビルド、本家7ケース/85 assertions、独立12/12成功。証跡はbuild/ci-full-theme-windows.logへ保存。macOS Debug/Releaseはランナー待機中で成功扱いしない。ローカルDebug/Release/ASan+UBSan各20/20、独立12/12、静的解析2対象各0件は成功済み。
機能別3コミットと最終資料をorigin/macos-portへ保存し、資料のみの最終コミットは[skip ci]で実装CIを重複/中止しない。次回はmacOS CIを確認し、失敗なら修正を優先する。テーマ値の全読込・最終スタイル取得は再実装せず、ファイル名補完/パス保持と文字/窓の境界へ進む。GUI反映・保存・視聴とWindows実画像比較は未実装/未検証。

## 継続作業20回目: 課題A ファイル名補完共有（2026-12-02）
開始HEAD 6f47a423。AGENTS/PLAN/STATUS/関連資料、履歴・サブモジュールと前回CIを確認。87b0ceb8のWindowsは成功済み、macOSは開始時点でまだランナー待機。既存未追跡.DS_Store/docsを保持する。
ColorSchemeFile.hのFileNameFallbackへ本家Load(path)の127コード単位切捨て→拡張子削除を共有化し、WindowsはPathFindFileNameを維持して同じ補完処理を使う。空白/末尾ドット/先頭ドット/複数ドット/終端NULと無正規化を保つ。公式PathFindExtension仕様の空白制限を確認し、実装の細部はWindows PathRemoveExtensionWとの比較で検証する。
独立13/13成功。3文字型のルールと上限順序を検証し、Windowsでは5,471件の実API比較を実行するよう追加。自己レビュー後に保存し、macOSパス状態との接続へ進む。Windows実行結果は終了時に記録する。

## 継続作業20回目: 課題B macOSファイル名/パス状態
ReadColorSchemeFileを追加し、一回の全値入力に成功した後だけ指定されたネイティブパスを保持し、最終Nameが空ならファイル名補完を使う。元のCColorScheme::Load(path)と同じく既存の非空名・空白だけの名前を維持し、明示空名は補完対象とする。パスの絶対化/正規化/実体解決はしない。I/O/必須節失敗は全出力不変、変換/割当例外は伝播して途中更新を巻き戻さない。
日本語名・複数拡張子・127コード単位での切捨て、保持名・空白名、指定パスの./保持、全状態の失敗時保持を検証。Debug/Release/ASan+UBSanビルドと最終CTest各21/21、独立13/13成功、ファイル名/ファイル統合の静的解析2対象各0件。自己レビューでPath/LoadedPathの寿命・代入順・前値保持と元の固定長を確認した。Windowsの実API比較と全体ビルドはpush後に確認する。


## 20回目の変更と再開情報（2026-12-02）
コミット: fccbe8f4（ファイル名補完共有）、254757c5（macOS名前/パス状態）。origin/macos-portへpush済み。
コード/検証: src/ColorSchemeFile.h、ColorScheme.cpp、src/TVTest.vcxproj/.filters、src/Platform/macOS/ThemeInput.h、tests/color_scheme_file.cpp、tests/theme_input.cpp、tests/style-scaling/CMakeLists.txt、CMakeLists.txt、.github/workflows/macos.yml。
資料: AGENTS.md、ARCHITECTURE.md、BUILD_MACOS.md、GUI_COMPATIBILITY.md、PORTING_PLAN.md、PORTING_STATUS.md、TESTING.md、README.md。
公開型/名前/GUI資産・GPL・固定サブモジュールを維持。新規依存/秘密情報/実放送素材なし。Shlwapiは既存WindowsシステムAPIで新規配布物はない。既存未追跡.DS_Store/docsとローカルログはコミットしない。本家push/履歴書換/マージ/正式Releaseなし。
前回macOS 46779084248は待機後に実行前失敗へ変化。今回[Windows 46781367311](https://github.com/kanaxpon/TVTest/actions/runs/46781367311)、[macOS 46781367223](https://github.com/kanaxpon/TVTest/actions/runs/46781367223)は254757c5を検証する。Windows共通13/13（5471件のPathRemoveExtensionW比較を含む）は成功済みで、全体ビルド結果は終了時に追記する。
ローカル3構成各21/21・独立13/13・解析color-scheme-file/theme-input各0件成功。自己レビューでUTF-16コード単位と切捨て順、未指定/空/空白名、Path/LoadedPath寿命と代入順、前値・失敗時の全状態保持、XML/差分を確認した。
次の課題としてStatusView/Theme/TitleBar/PanelFormの文字描画を調査し、PLANに単一行/縦中央/省略/NOPREFIX、前景色とAlpha、フォントの呼出し元責務、状態/矩形の保持を記録した。文字描画そのものはまだ実装していない。最終資料のみは[skip ci]で保存して実装CIを重複/中止しない。


## macOSランナー改善（20回目・追加指示）
ユーザー指定のQiita記事 https://qiita.com/kojix2/items/234a475de2e94d845e47 を確認。記事はmacos/ubuntuという無効なラベルの訂正であり、現行macos-15はGitHub公式で標準arm64ラベル、CMakeもarm64指定済み。実行ジョブの要求ラベルもmacos-15であることをAPIで確認した。
継続する待機への試行として、別の公式標準arm64イメージmacos-26へ切り替える。ホストuname -mとビルド後のlipo -archsの双方でarm64単一アーキテクチャを検証し、CMakeのarm64とdeployment target 13.3も明示する。公開標準無料ランナー・非公開抑止・最小権限は維持し、有料/Intel/Rosettaの環境へは変更しない。ラベル訂正だけで混雑解消を保証せず、新しい実行で結果を確認する。公式根拠: https://docs.github.com/en/actions/reference/runners/github-hosted-runners 。

追加CI実装はf429fbc5。新しい[macOS 46782898441](https://github.com/kanaxpon/TVTest/actions/runs/46782898441)と[Windows 46782898148](https://github.com/kanaxpon/TVTest/actions/runs/46782898148)を確認する。旧macOS 46781367223は新pushで実行前キャンセル。ソース実装254757c5のWindows本家/移植・独立13/13は全成功で、追加CIコミットではアプリコードを変えていない。


20回目終了確認: ソース254757c5のWindows本家基準/移植両ジョブ成功。LibISDB・TVTest x64 Release全体ビルド、本家7ケース/85 assertions、独立13/13（5471件の実PathRemoveExtensionW比較を含む）成功。証跡はbuild/ci-scheme-file-windows.log。ローカル3構成各21/21・独立13/13・解析2対象0件も成功。
ユーザーの追加指示に対するf429fbc5のmacOS-26 Debug/Releaseは、終了確認時点では両方ランナー待機中。実際の要求ラベルmacos-26をAPIで確認した。arm64ビルド設定とホスト/生成物の確認は実装済みだが、待機改善や新ランナーの実行成功はまだ未確認。同時に再実行されたWindows 46782898148も進行中で、変更はmacOS workflowのみ。
新しいYAML構文/差分は成功。ローカル生成CLIのlipo -archsはarm64、CMakeのarch/targetはarm64/13.3で新検証手順と一致。アプリコードを変更していないため重複したローカル全ビルドは実施していない。資料だけの最終記録は[skip ci]で、待機中の新CIを中止しない。
次回はmacos-26 CIの状態を最初に確認し、実行後はuname/lipoと21テストの結果を見る。ファイル名補完とパス保持は再実装せず、PLANに記録した文字描画の契約から進める。GUI反映・保存・視聴とWindows実画像比較は未実装/未検証。

## 継続作業21回目: macOS Runner割当失敗の調査と軽減（2026-12-02）
開始HEAD 78737898、macos-port。AGENTS/PLAN/STATUS/関連資料、直前差分/履歴/固定サブモジュールを確認。前回Windows 46782898148は成功。macOS 46782898441は全体failure、Debug/Release両ジョブcancelled、steps空。check-run注釈は「The job was not acquired by Runner of type hosted even after multiple attempts」とarm64 capacity constraints。ビルド開始前のホスト割当失敗であり、空のlog-failedだけでは原因を確認できない。
ネット調査ではGitHub公式runnerリポジトリの同症状 https://github.com/actions/runner/issues/4833 と公式ドキュメント https://docs.github.com/en/actions/reference/runners/github-hosted-runners を確認。macos-26は有効な標準arm64ラベルであり、ラベル誤記ではない。
4063bf5dでworkflowの2構成matrixを単一arm64ジョブへ変更し、tools/ci-macos.shでDebug/Releaseのビルド・arm64検証・CTest・既存19対象の解析を順次実行する。必要な割当を2台から1台へ減らす軽減策で、GitHub側の初回割当成功は保証しない。Debug失敗時もReleaseを検証し、失敗を隠さない条件を設定。実行時間30分、構成別ログ/解析/CLI成果物を7日保存。標準公開無料・非公開抑止・最小権限・固定Action SHAを維持する。
新スクリプトによるローカルDebug/ReleaseビルドとCTest各21/21成功、両構成の19解析レポートすべてdiagnostics 0。bash/YAML構文とgit diff --check成功。自己レビューで旧解析19対象との一致、Release実行条件、pipefail、構成別パス/成果物、arm64/13.3指定を確認。アプリ/GUI/Windowsソースは変更していない。ASan+UBSanは今回未再実行（前回21/21成功）。最低OS/GUI実画像は未検証。
変更ファイルはworkflow・tools/ci-macos.sh・BUILD_MACOS.md・TESTING.md・PORTING_PLAN.md・PORTING_STATUS.md。資料追記時のPython文字コードエラーを検出し、資料は別の書込手段で更新した。GPL/サブモジュール/本家GUI資産を維持し、新規依存/秘密情報/実放送素材なし。既存未追跡.DS_Store/docsは保持・非コミット。本家push/履歴書換/マージ/正式公開なし。
新しい[macOS 46785890764](https://github.com/kanaxpon/TVTest/actions/runs/46785890764)は待機中、[Windows 46785890773](https://github.com/kanaxpon/TVTest/actions/runs/46785890773)は実行中。終了確認を追記する。次は割当/実行結果を確認し、未解消なら外部基盤課題として残す。その後の開発優先はPLAN記載の既存文字描画契約。テーマ読込/名前補完を再実装しない。

21回目終了確認: 修正4063bf5dはorigin/macos-portへpush済み。2026-12-02 10:18 JST時点でmacOS 46785890764は単一coreジョブのホスト割当待ち・steps空・新しい注釈なし、Windows 46785890773は実行中。新CI成功/基盤問題解消は未確認として残す。GitHub StatusはActions Operational表示だが、個別runの未割当を否定する根拠とはしない。無効なスクリプト引数がビルド前に終了コード2で拒否されることも確認した。
最終資料は[skip ci]で保存し、実行中/待機中のCIを中止しない。次回は上記runの最終状態とAnnotationsを最初に確認する。失敗が引き続きホスト未確保のみなら、アプリやラベルを推測で変更せず、基盤側の未解消事項として扱う。通常のビルド/テスト失敗が発生した場合は実ログを保存して修正を優先する。

## 継続作業22回目: 課題A CoreText単一行の初期描画境界（2026-12-02）
開始HEAD c865c646、macos-port。AGENTS/PLAN/STATUS/BUILD/TESTINGと直前差分/履歴/サブモジュールを確認。既存未追跡.DS_Store/docsは保持する。前回Windows 46785890773は成功、macOS 46785890764は今回ホストを取得してarm64検証とDebugを成功、Release実行中。基盤問題の恒久解消は断定しない。
本家Theme::Draw(Foreground)とStatusView/TitleBar/PanelFormの呼出しを確認し、DrawThemeTextPixelsを追加。既存ForegroundStyle/GetSolidColorを使い、None無描画・Solid/Gradientの128:127混色とAlpha無視を保持する。フォントは呼出し側の借用CTFontRef（物理ピクセルサイズ）とし、独自の既定フォントを選ばない。単一行・縦中央・左/水平中央・文字どおりの&・矩形/既存clip・末尾省略を実装。CTM/clip/文字行列/文字位置を復元する。CoreText/CoreFoundationはOS標準frameworkで新規配布依存なし。
これは最初の限定的な描画境界で、DrawText全体の互換実装ではない。改行/制御文字/不正UTF-16を無描画で拒否し、先頭NULで終端する。CoreTextのU+2026省略とGDIの単語境界/極小幅の挙動、Windowsとのフォントメトリクス/実画像一致は未検証。主窓・GUI接続・フォント設定読込は未実装。本家WindowsソースとGUI資産は変更しない。
初回ビルドのCoreFoundation未リンクを修正。状態テストは文字位置設定が文字行列も更新する仕様に合わせて前値取得を修正。最終Debug/Release/ASan+UBSanビルドとCTest各22/22成功、描画/新テストのClang解析は各0件。ReleaseのCIスクリプト解析段階は実行中のファイル更新で中断したため、最終スクリプトを後で再検証する（ビルド/22テストは完了証跡あり）。
変更はThemeDraw.h/.cpp・CMakeLists.txt・tests/theme_text.cpp・tools/ci-macos.sh・本記録。自己レビューで所有権、失敗前検証、文字状態の復元、二重倍率なし、元の前景色計算とWindows影響なしを確認。ライセンス/サブモジュールを維持し、秘密情報/放送素材なし。次に実テーマ入力→文字描画の接続と追加のクリップ/倍率検証へ進む。

## 継続作業22回目: 課題B 実テーマの文字色との接続
21本家テーマについてReadColorSchemeFileの全補完後のCOLOR_STATUSTEXTを既存ForegroundStyleへ渡し、CoreTextで日本語を含む文字を描く統合検証を追加した。Classicの#333333と各テーマの不透明画素RGB、1x/2xの同一物理画素を検証する。縦中央の同一中心テスト、既存clip内への描画とclip復元、結合文字/補助文字、C1制御文字の拒否も追加。テストのフォント指定はテスト内だけのHelveticaで、本体に既定フォントを新設していない。
最終Debug/Release/ASan+UBSanビルド・CTest各22/22成功。実行中に変更した旧スクリプトの解析中断後、最終スクリプトでDebug/Releaseをそれぞれ完走させ、20対象ずつの静的解析diagnosticsは全0件。最後の制御文字テスト追加後も両通常構成を再ビルド/全CTest成功。サニタイザも追加後の全体22/22成功。新規依存パッケージはなし。既存LibISDB非推奨警告は残り、固定サブモジュールを無関係に変更しない。
前回4063bf5dのmacOS 46785890764はホスト/生成CLI arm64、Debug/Releaseのビルド・各21テスト・解析・成果物保存まで全成功、Windows 46785890773も全成功。macOS証跡はbuild/ci-single-arm64-success.log。これは前回CI修正の実行証拠で、今回の文字描画のCI成功とは区別する。
資料: AGENTS.md、ARCHITECTURE.md、BUILD_MACOS.md、GUI_COMPATIBILITY.md、PORTING_PLAN.md、PORTING_STATUS.md、TESTING.md、README.mdを更新。自己レビューでCoreText/CFの所有権、初期失敗で無描画、原文字列/矩形の不変、CTM/文字状態復元、元の色計算、OS分離、CI解析範囲、実テーマ色と未検証項目の区分を確認した。本家Windows/GUI資産/ライセンス/固定サブモジュールは保持し、秘密情報・実放送素材・有料サービスの追加なし。既存.DS_Store/docsは非コミット。本家push・履歴書換・マージ・正式Releaseなし。
次はWindowsの同一条件で単一行の省略/フォントメトリクスと画面基準を確保し、フォント設定/寸法測定を接続してからStatusView/TitleBarの実窓へ進む。限定APIをDrawText全互換やPhase 2完了と扱わない。現在Phase 2の文字描画境界まで進み、主窓/メニュー/入力/コマンド/GUI比較と視聴は未実装。今回のコミット・CI番号は終了確認に追記する。

22回目終了確認: 実装7baffde8（単一行文字描画）と7dabaa1f（21テーマの文字色/レイアウト統合検証）はorigin/macos-portへpush済み。最終7dabaa1fの[macOS 46787730316](https://github.com/kanaxpon/TVTest/actions/runs/46787730316)は成功。ホスト/CLI arm64、Debug/Release各22/22、静的解析・成果物保存まで完了。成果物の両構成20レポートずつを取得しdiagnostics全0件を確認。capacity constraintsの注意注釈は残るがジョブ失敗ではない。CIログはbuild/ci-theme-text-macos.log、成果物はbuild/ci-theme-text-artifacts（非コミット）。
[Windows 46787730323](https://github.com/kanaxpon/TVTest/actions/runs/46787730323)も本家基準/移植の両ジョブ成功。共通検証と既存Visual Studio全体ビルドの完了を確認し、build/ci-theme-text-windows.logへ証跡保存。ローカルDebug/Release/ASan+UBSan各22/22と解析20対象ずつの0件も成功済み。git diff --check/bash構文・最終差分/サブモジュールを確認した。
最終資料のみ[skip ci]で保存する。次回は今回CI成功を理由なく再実行せず、Windows文字描画の比較基準とフォント設定/測定から再開する。CoreTextの限定描画境界と21テーマ色の接続は完了したが、GDI省略/フォントメトリクスと実画像一致は未検証。主窓・メニュー・操作/コマンド・保存/視聴は未実装で、Phase 2全体の完了ではない。

## 継続作業23回目: 課題A Windows文字描画の実測基準（2026-12-02）
開始HEAD 1063bb01、macos-port。AGENTS/PLAN/STATUS/ビルド・テスト資料、直前差分/履歴/サブモジュールを確認。前回macOS 46787730316・Windows 46787730323は成功済み。既存.DS_Store/docsは保持する。
Windows専用windows-text-reference-testを独立CTestへ追加。CreateFontWの要求Arial/-18と実際のGetTextFaceW/DPI、GetTextMetricsWの高さ/上昇/下降/internal leading、GetTextExtentPoint32W幅、DrawTextWのSINGLELINE/VCENTER/NOPREFIX/END_ELLIPSISの結果を36ケースのTSVとして保存する。英語の連続文字/単語/記号と日本語、1〜512pxの幅を使う。DT_MODIFYSTRINGは診断だけで、追加4文字と終端・ガード用の余裕を確保し、文字列はUTF-16 hexで記録する。本家アプリの呼出し・フォント・GUIは変更しない。
公式DrawTextW仕様 https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-drawtextw を確認した。実フォントや寸法を決め打ちせず、CoreTextとの一致を主張しない。Windows実行はCIで確認する。次にMac側の描画と同じ行による寸法測定を追加する。

## 継続作業23回目: 課題B CoreTextの寸法測定境界
MeasureThemeTextPixelsとThemeTextMetricsを追加。未省略の幅/上昇/下降/leadingを物理ピクセルで返す。描画とNUL/UTF-16/制御文字規則、CTLine生成、有限値検証を共有し、測定失敗は出力不変、空文字は全0。フォント/Contextを新規所有せず、既定フォントやウィジェット高さへの変換を追加しない。既存文字描画の配置/色/省略アルゴリズムは維持する。
WindowsとMacの比較用4文字列をtests/text_reference_samples.hへ共有した。Macのテストは要求Arial/18と実PostScript名、未省略の行寸法をmac-text-reference.tsvへ保存する。測定は単一MのCTFontGetAdvancesForGlyphs、NUL/空/不正UTF-16/改行/無効出力/失敗時保持を検証。実測値はMacの要求ArialがArialMT、英語行と日本語fallback行のleadingにも差があるため、元のGDI高さを推測で置き換えない。
ローカル最終Debug/Release/ASan+UBSanビルドと全CTest各22/22成功。Debug/Releaseの20対象ずつの解析レポートはdiagnostics全0件。ヘッダ整理後もDebug全ビルド/22テスト成功、Windowsの共有fixtureは次CIで確認する。初回のWindows実測テストはCIの独立検証ステップで成功済み、全体ビルドと成果物はまだ確認中。
変更: ThemeDraw.h/.cpp、tests/theme_text.cpp、tests/windows_text_reference.cpp、tests/text_reference_samples.h、CMakeLists.txt、macOS workflow、AGENTS/ARCHITECTURE/BUILD/GUI_COMPATIBILITY/PLAN/STATUS/TESTING。自己レビューで所有権・借用view・成功時のみ出力更新・CFIndex範囲・元の描画状態/色/倍率・共有fixtureの一致・OS分離を確認。GPL/本家GUI/固定サブモジュールを維持。新規依存/秘密情報/実放送素材なし。既存.DS_Store/docsと生成ログ/TSVは非コミット。本家push/履歴書換/マージ/正式公開なし。
Windows/GDIとCoreTextのフォントメトリクス、単語単位の省略・極小幅、GUI実画像の一致は未検証。フォント設定の適用とStyle行高/主窓/操作接続も未実装。次は実測値を確認し、根拠が得られた省略/フォント差から修正する。

## 継続作業23回目: 課題C 実測に基づく末尾省略の修正
2af08c2aのWindows 46789287211は本家基準/移植とも成功。独立14/14、本家7ケース85 assertionsと全体ビルドを確認。成果物build/ci-text-reference-windows内のwindows-text-reference.tsvで36ケースを取得。Arial/-18、実face Arial、DPI96、tmHeight21/internalLeading3/ascent17/descent4。英字連続文字列は幅176に対してMacのArialMT/18の未省略幅178.0224609375で、単に同じ要求名でも寸法が一致しない。日本語のfallback/丸めも含めて未解決として残す。
Windows実測では省略はU+2026ではなく3文字のperiodで、1〜20pxでも先頭文字+...を残していた。MacのU+2026と「tokenが入らなければ元文字列をclip」を修正し、3periodと最低先頭のcomposed cluster+...をclipする。最低表示が入る幅ではCoreTextの末尾切詰めを使う。サロゲート/結合文字を切断しないため先頭clusterを保持するが、これらのWindows側完全一致は未検証とする。単語/RTL/中央揃えの極小幅・実画素はまだ同等性を保証しない。
3periodの既知文字列との描画一致、狭幅の英字/結合文字/絵文字のprefix保持を追加。初回のstd::u16string未定義ビルドエラーは<string>の明示includeで修正。最終Debug/Release/ASan+UBSanの全ビルド・全CTest各22/22成功、変更した描画/テストのClang解析は各0件。直前の測定実装で全20対象の解析も両通常構成0件で成功済み。差分/bash/YAML構文と自己レビューで所有権・失敗前検証・UTF-16/CFIndex範囲・state復元・倍率・元の公開型/GUI資産保持を確認した。
前段macOS 46789287263も全成功（文字測定/省略修正より前のコード）。Windows生ログはbuild/ci-text-reference-windows.log、Mac/Windowsの実測ファイルはビルド/CI成果物で保持し、フォントファイルは同梱しない。新依存/有料サービス/秘密情報/実放送素材なし。次は最終版CIを確認し、フォント設定/行高とWindows画像の基準を進める。記録済みの未検証項目を省略修正だけで完了扱いしない。

23回目終了確認: 2af08c2a（Windows実測基準）、1abec944（描画と共通のCoreText寸法測定）、f4337012（GDI実測に基づく3period/最低prefix）の3課題を機能別コミットに保存しorigin/macos-portへpush済み。
最終f4337012の[macOS 46790815168](https://github.com/kanaxpon/TVTest/actions/runs/46790815168)は全成功。arm64、Debug/Release各22/22と解析/成果物保存を確認。取得した両構成20レポートずつはdiagnostics全0件、mac-text-reference.tsvの実フォントは両方ArialMT。生ログ/成果物はbuild/ci-text-metrics-macos.log・build/ci-text-metrics-macosへ非コミット保存。capacity constraintsの情報注釈は残るがジョブ成功。
[Windows 46790815181](https://github.com/kanaxpon/TVTest/actions/runs/46790815181)も本家基準/移植両ジョブ成功。独立14/14（実測36ケース含む）、本家7ケース85 assertions、既存Visual Studio全体ビルド成功。TSV36行とログをbuild/ci-text-metrics-windows・build/ci-text-metrics-windows.logへ取得。ローカル最終3構成各22/22、直前全20解析および最終変更2解析0件も成功。最終差分/サブモジュール/ライセンス/未追跡保持を確認した。資料だけは[skip ci]で保存する。
次の接続箇所はStatusOptions.cppのStyleUtil::ReadFontSettings(Font, compatible=true)、Settings.cppのLOGFONT読込、Style.cpp::GetFontHeightとStatusView::CalcTextHeight。LOGFONTのカンマ順・空項目/前値・固定バッファ・旧設定互換とpointサイズを先に確認する。行高は元のtmHeightにmax(Extra-internalLeading,0)を加え、EM用FontHeightはtmHeight-internalLeadingを使う。今回のCoreText行寸法へ無条件置換しない。フォント設定/行高の移植、単語/RTL/中央極小幅/フォント/画像比較、AppKit主窓・操作・保存・視聴は残る。成功済みの今回CIや測定/省略を理由なく繰り返さず、この契約から再開する。

## 継続作業24回目: 課題A 本家の行高計算共有
開始HEAD 2dd7afe3、macos-port。AGENTS/PLAN/STATUS/ビルド・テスト資料、履歴/差分/固定サブモジュールを確認。前回macOS 46790815168とWindows 46790815181は成功済み。既存.DS_Store/docsは保持する。
FontMetrics.hへStyle::GetFontTextHeightを共有化し、Windows Style.cppのGetFontHeightも同じ式へ接続。通常値はtmHeight+max(Extra-internalLeading,0)を維持し、int64で計算してint範囲外だけnullopt/呼出し側0で拒否する（元の符号付きオーバーフローを防ぐ）。TEXTMETRIC出力は従来どおり未調整の値で、EM用の高さやCoreText leadingへ置換しない。
実測21/3とExtraの境界、159,681通りの有効な組合せ、int上下限/オーバーフローを検証する独立テストを追加。Debug全体ビルド/CTest結果は確認後追記。自己レビューで既存式の順序・IntValue変換・未調整TEXTMETRICと固定サブモジュール保持を確認。次にLOGFONTの文字列フィールド分割を共有化する。

## 継続作業24回目: 課題B フォント設定フィールド規則の共有
FontSettingsParsing.h::ReadFontFieldsへ元のLOGFONT文字列の分割規則を共有化し、Windows Settings.cppも使用する。先頭ASCII空白だけ除去し、末尾空白・タブ・NUL終端・空の先頭項目で失敗・後続空項目の前値保持・追加項目無視を維持。Windowsは元の64文字入力バッファ、faceの31文字コピー、StrToInt/StrToUIntと初期化/代入順をそのまま使う。借用viewはcallback中のみ有効で、数値解釈/LOGFONT適用は共有パーサーに混ぜない。
char/wchar_t/char16_tの固定ケースと、元の可変バッファ分割処理を比較する計58,824ケースを追加。Debug全体24/24成功（行高の単独追加時は23/23成功）。MSVCの本家アプリを含むWindows実行結果はpush後確認する。ヘッダ/プロジェクトのCRLF、XMLフィルター名、数値変換前のNUL終端と最大63文字、空項目での元状態保持をレビューした。

## 継続作業24回目: 課題C Macのフォント設定項目入力
Platform/macOS/FontInput.h::ReadFontSettingFieldsを追加。既存LoadIniTextとFindFirstValue→先頭63 UTF-16コード単位→共有フィールド分割へ接続する。最初のセクション/キー・引用符・既定CP932/UTF-16LEなどの既存入力を再利用し、欠落/不正face/IO失敗でcallbackを呼ばない。借用viewは保持時コピー、callback例外は伝播し巻戻ししない。同期入力はGUIから呼ばない。
これはLOGFONT値/旧Name/Size/PointSizeを解決するAPIではなく、raw4項目の入力境界。face31文字化やCTFont選択は未実装。元の63コード単位上限でsurrogateが分割される場合も字句段階で勝手に正規化せず、将来のOSフォント選択境界と区別する。日本語名/引用符/重複/空項目・欠落/IO失敗・長い入力/上限順序を検証した。
最終ローカルDebug/Release/ASan+UBSanの全ビルド/CTest各24/24、独立共通構成15/15成功。22対象の解析を実行した後、最終変更のfont-metrics/font-settings/ini-inputのClang解析を再実行して各0件。XML/YAML/bash/差分・CRLF・IntValue変換・fieldコピーの63文字上限とNUL終端・所有権/失敗時保持を自己レビューした。Windows実行はpush後確認する。
変更: FontMetrics.h/FontSettingsParsing.h、Style.cpp/Settings.cpp、TVTest.vcxproj/.filters、Mac FontInput.h、tests/font_metrics.cpp/font_settings.cpp/ini_input.cpp、CMake/独立CMake/CI解析と関連資料。GPL/本家GUI資産・公開型/固定サブモジュールを維持し、新規依存/秘密情報/実放送素材/有料サービスなし。既存.DS_Store/docsとログは非コミット。本家push/履歴書換/マージ/正式公開なし。
残課題は旧フォント設定とPointSizeの解決・CTFont選択・GUIへの適用/画像比較。今回の3部品をフォント設定全体の完了と扱わず、次回はStyleUtil::ReadFontSettingsとサイズ変換から再開する。

24回目終了確認: 921cbd10（行高共有）、4d3d7b1d（元のフォント項目分割共有）、44b8f59e（Macのraw項目入力）の3課題を機能別に保存しorigin/macos-portへpush済み。
最終44b8f59eの[macOS 46799586879](https://github.com/kanaxpon/TVTest/actions/runs/46799586879)はホスト取得待ち後に実行し、arm64/Debug/Release・各24/24テスト・解析/成果物保存まで全成功。取得した両構成22レポートずつはdiagnostics全0件。証跡はbuild/ci-font-macos.log・build/ci-font-macosへ非コミット保存。
[Windows 46799586706](https://github.com/kanaxpon/TVTest/actions/runs/46799586706)も本家基準/移植の両ジョブ成功。独立16/16、本家7ケース85 assertionsと既存Visual Studio全体ビルド成功。Settings.cppとStyle.cppの変更をMSVCで確認し、build/ci-font-windows.logへ証跡保存。ローカル最終3構成各24/24、独立15/15と最終変更3対象の解析0件も成功済み。最終差分/XML/サブモジュールと未追跡保持を確認し、資料だけ[skip ci]で保存する。
次回の注意: 名前項目の読込成功時はlfWidth/太さ/装飾等を初期化する一方、lfHeightは保持する。後続の空項目は「名前適用後」の状態を保持するので、共有字句分割の値だけでLOGFONT全体の前値保持を判断しない。StyleUtil::ReadFontSettingsはnonnullならキー欠落でもtrueを返し、.PointSize読込が成功した0はUndefinedを設定して旧高さからの再推定を行わない。これらの解決規則と旧Name/Size/Weight/Italicを接続することが次の優先。AssignFontSizeFromLogFontのabs(lfHeight)境界も安全性を確認してから移植する。フォント選択/GUI適用・画像比較・主窓/操作・保存/視聴は未実装/未検証のまま。

## 継続作業25回目: 課題A フォント高さからのpointサイズの安全な解決
開始HEAD 5274866c、macos-port。AGENTS/PLAN/STATUS/ビルド/テスト資料、履歴/差分/固定サブモジュールと前回CIを確認。前回macOS 46799586879・Windows 46799586706は全成功。既存.DS_Store/docsは保持。
FontSize.hへ明示PointSizeの0→Undefined/非0→Pointと、abs(lfHeight)*72/DPIの丸めを共有化。Style.cpp::AssignFontSizeFromLogFontとStyleUtil.cpp::ReadPointSizeも使用する。CSettingsのint読込は欠落/空の失敗時に出力不変とソース確認した。INT_MINのabsとint結果のoverflowを64bit計算で防ぎ、無効DPI/表現不能時はfalse/サイズ出力不変とする（元の未定義abs/エラー-1採用を修正）。通常値はMulDivの正数半整数切上げと同じ。根拠は https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-muldiv 。
整数上下限、0/負の明示PointSize、16,008組の高さ/DPIを検証。Windowsでは実MulDivと比較する。PointSizeをMac入力へ接続する前にCSettings intの15文字上限/StrToIntWの部分変換・符号・overflowを22ケースのnative診断TSVへ追加し、CI成果物へ保存する。数値規則をStyleParsingの厳格トークンと混同しない。ビルド/CI結果は後段で追記する。

## 継続作業25回目: 課題B CSettings整数値の互換入力
5814b12dのWindows 46803205595は本家基準/移植とも成功。native整数診断22ケースをbuild/ci-size-reference内へ取得した。StrToIntW実測は+12とタブ先頭を0、数字の後ろの文字は打切り、overflowは下位32bit（2147483648→INT_MIN、4294967296→0）だった。公式ページの符号/空白説明から推測せず、実APIを基準とする。
SettingsInteger.h::ParseIntegerはCSettings::Read(int)の15コード単位上限・NUL終端・空だけ失敗/非空不正は0・先頭minus/10進部分変換・下位32bitを実装。符号付きoverflowは使わずuint32/bit_castで表現する。Styleの厳格数値/単位解析、LOGFONTの63文字項目、flagsのbase0解釈とは区別する。WindowsのCSettings::Read(int)はnative APIのまま維持する。
3文字型の固定ケースに加え、Windowsでは全65,536 UTF-16先頭文字とoverflow/上限例をStrToIntWと比較するテストを用意した。Macの固定ケースは成功済み、全native比較は最終CIで確認する。前段macOS 46803205593も成功し、サイズ変換のWindows側16,008組のMulDiv比較を含め全体成功を確認した。

## 継続作業25回目: 課題C MacのPointSize/高さのサイズ解決
ReadFontSizeSettingを追加。.PointSizeの非空は0/不正文字→0/負値も明示扱いとして優先し、0はUndefined。欠落/空だけ、渡されたLOGFONT高さとDPIから共有のサイズ推定を行う。明示値はDPIを使わず、失敗時はSize/ExplicitPointSizeの両出力を保持する。最初の節/キー・引用符/15コード単位上限と既存INI読込を使う。旧Name/Size/Weight/ItalicとLOGFONT全体の状態解決/CTFont選択はまだ含まない。
最終ローカルDebug/Release/ASan+UBSanビルドと全CTest各26/26成功、独立17/17成功。24対象ずつの解析の後、native観測による符号規則修正と最終I/O検証追加を行い、変更3対象のClang解析を再実行し各0件。差分/bash/XML/YAML/CRLF、数値範囲/uint32計算、元の単位/出力保持/借用と所有権を自己レビューした。全UTF-16先頭文字のWindows比較は最終CIで確認する。
変更: FontSize.h/SettingsInteger.h、Style.cpp/StyleUtil.cpp、TVTest.vcxproj/.filters、FontInput.h、font_size/settings_integer/ini_input/Windows実測テスト、CMake/CIと関連資料。GPL・本家GUI/公開型・固定サブモジュールを維持し、新規依存・秘密情報・実放送素材・有料サービスなし。既存.DS_Store/docs、生成TSV/ログは非コミット。本家push/履歴書換/マージ/正式公開なし。次は旧形式を含むフォント全体の解決とOS選択/GUI反映の契約を進める。

25回目終了確認: 5814b12d（安全な高さ/明示pointサイズとnative診断）、5fff79c0（CSettings整数互換）、fd37bfd3（MacのPointSize優先解決）の3課題を機能別に保存しorigin/macos-portへpush済み。
最終fd37bfd3の[macOS 46804948412](https://github.com/kanaxpon/TVTest/actions/runs/46804948412)は全成功。arm64、Debug/Release各26/26、解析/成果物保存まで完了。取得した両構成24レポートずつはdiagnostics全0件。証跡はbuild/ci-point-macos.log・build/ci-point-macosへ非コミット保存。
[Windows 46804948521](https://github.com/kanaxpon/TVTest/actions/runs/46804948521)も本家基準/移植両ジョブ成功。独立18/18、MulDiv比較16,008組、全65,536 UTF-16先頭文字/長整数のStrToIntW比較、本家7ケース85 assertionsと既存Visual Studio全体ビルドを確認。code-unit prefixのSpace/Plus/Unicodeを含めnativeと一致した。build/ci-point-windows.logに保存。最終ローカル3構成各26/26、独立17/17、変更3対象の解析0件も成功。最終差分/サブモジュール/ライセンスと未追跡保持を確認し、資料だけ[skip ci]で保存する。
次は旧Name/Size/Weight/Italicを含むフォント全体の解決。primary Font成功時と旧Name成功時では初期化するフィールドが違うため、元のStyleUtil::ReadFontSettingsの順序と前値を維持する。今回のサイズ成分/整数規則を再実装せず、全体入力では同じINIスナップショットからまとめて解決して二度読込の状態不一致を避ける。LOGFONTの63文字項目/flagsとCSettings整数の15文字を混同しない。OSフォント選択・GUI適用/画像比較、主窓・操作・保存・視聴は未実装/未検証のまま。

## Phase 2 継続管理への切替
管理者のフェーズ単位継続方針をAGENTS/PLANへ反映。現状はPhase 2未完了。フォント全体/旧形式・OSフォント選択、実主窓/ステータス/メニュー、操作/コマンド、Windows画像/操作比較を残し、個別課題成功を終了条件にしない。フェーズ完了後は次へ自動移行しない。

### Phase 2進行中: ステータス行配置
StatusLayout.hへ本家CalcRowsの推定/実適用を共有化し、Windows StatusView.cppも同じ規則へ接続。FullRow/ForceFullRow、最大通常行、前項目の改行、全行幅設定の順序を維持。幅合計をint64へ移し、表現不能なfull幅では安全な1行を返す。既存SetActualWidthの拒否/クランプは呼出し側に残す。
18,432条件の元アルゴリズム比較（行数とsetter要求）と空リストを追加、Debug全27/27成功。Phase 2は未完で、続いて可変幅/矩形/ヒット領域の共有へ進む。現時点の成功で作業終了しない。

### Phase 2進行中: 可変幅・項目矩形・Windows実画面候補
StatusLayoutに最後の可変項目への余幅配分とRECT互換の項目矩形計算を共有化。Windows CalcLayout/GetItemRectByIndexを接続し、空/非表示項目、改行を可視性より先に評価、クライアント外へ伸びる幅をclipしない元の規則を維持した。加算はint64、矩形overflow/無効index/null出力は拒否する。既存SetActualWidthのクランプ/通知は変更しない。Debug27/27成功、他構成とCIは継続確認中。
Windows実GUI候補取得を追加。ビルドした本家TVTestを明示INI・nodriver/nodshow/noview/noplugin/noepg/silent・固定800x450で起動し、実クライアント寸法/DPI/クラス名とPrintWindow画像候補を保存する。GUI環境がなければcapture.jsonに理由を残す診断であり、GUI比較成功とは扱わない。パーサー/ビルド/テストの失敗とは分離し、比較は未検証のまま。MacにPowerShellがないためscript実行はWindows CIで確認する。

### Phase 2進行中: OSフォント選択とAppKit境界
ThemeFontで要求familyが存在する場合のnormal/bold/italicをCreate-owned CTFontへ接続。存在しないfamilyや未対応weightを別fontへ黙って置換せずnot_supported。0はfamily default、400 normal、700 boldを初期範囲とし、その他weight/alias/GDI glyph fallbackの一致は未検証として残す。
NativeWindowライブラリを追加し、AppKitの作成/リサイズ/破棄/GUIメインスレッド所有、反転content view、物理pixels/backing倍率、既存Theme/CoreTextへの借用paint callbackを実装。TVTest.appや完成GUIのダミーは追加していない。通常の制限下でWindowServer未接続を検出したが、GUI接続を許可した実行ではライフサイクルと描画が成功した。
AppKitのimplicit base transformと明示bitmap CTMの差を実測/Apple資料で確認。共有pixel rendererの検証を緩めず、ネイティブ境界に再利用する64M pixel上限のsRGB bitmapを置いて描画/合成する。キャッシュの色判定はdisplay/calibrated NSColorへの変換と保存成分を区別し、上下markerのRGB/Alpha完全一致で検証する。空のキャプチャ先を描画前にsRGBタグへ揃える。描画例外はnoexcept callbackの呼出し側で明示観測する。サブピクセルサイズ/過大なbufferは拒否し、file I/Oは境界に入れない。
Windows 46813636552は本家/移植全ビルド/テスト成功。実client画像候補を取得して視覚確認し、元PNG/metadataをtests/reference/windowsへ保存した。786x436/96DPIで本家title/statusが描画されている。MacとのGUI比較成功ではない。Macの主窓controller/メニュー/入力・既定font/旧設定の全体解決は未完であり、Phase 2継続中。

### Phase 2追加指示: native title bar/window management
管理者の明示例外をAGENTS/PLAN/GUI_COMPATIBILITYへ反映。作成途中のNativeWindowは既に標準NSWindow(titled/closable/miniaturizable/resizable)であり、Windows風ボタンは未実装なので流用する。full-screen-primary/managed Spacesと標準操作の委譲・コントロール実体の検証を追加する。Windows版やTVTest固有UIをこの例外で再設計しない。Phase 2全体は継続中。

追加指示反映後の確認: 標準NSButton実体/左右順序、FullScreenPrimary/Managed、performCloseによる非表示を実WindowServer(2x)で確認。Debug/Release/ASan+UBSan全ビルドと各29/29テスト成功、変更3対象Clang解析0件。fullscreen/zoom/minimizeのアニメーションとMission Control/Spacesの手動操作は未検証で、Phase 2完了条件から除外しない。前段167eb9d6のmacOS 46813636853も成功。新変更はこれからCIへ送り、その間に次の未完項目を進める。自己レビューでbitmapの辺上限を描画時にも適用し、異種enum演算警告を明示型変換で修正した。固定サブモジュール/Windows window処理/OSS資産保持、新依存/実放送素材/秘密情報なし。

### Phase 2継続: 標準ウィンドウ操作の実測
通常CTestを成功理由に終了せず、追加要件の最小化/復帰・zoom/復帰・fullscreen/解除へ進んだ。明示--window-actionsモードを追加し、実WindowServer/2xで6操作すべて成功。fullscreenはstyle bitだけではなくDidEnter/DidExit通知で完了を判定し、各待機はテスト専用event pump/5秒上限。通常CTestやproductionに待機を混ぜない。Mission Control/Spaces手動操作・複数画面・最低OS検証は残る。eb3474f0をpush済み、macOS 46819584829はqueued、Windows 46819584709は進行中。これらの完了を確認するまで新変更のpushで取消しない。次のPhase 2未完項目は旧形式を含むfont全体解決、TVTest主窓/ステータス/メニュー/コマンド入力と同条件GUI比較。

レビュー継続で2点を修正: SetClientSizeのpixel整列検証はmainScreenではなく対象windowのbackingScaleを使う（異なる倍率の画面へ移動後の境界）。不正UTF-16/NUL title・未設定paint・失敗時size不変と半point整列を追加検証。共有矩形のoverflow拒否後にWindows StatusViewが未初期化RECTを読む経路を発見し、失敗時はhit/入力/再描画を行わず、button-upではcaptureを解放する。通常のWindows GUI/タイトルバー挙動は変更しない。矩形int境界の拒否/境界内成功を追加。

### Phase 2継続: ステータス入力の当たり判定共有
Windows WM_MOUSEMOVEの可視項目先頭優先/左上inclusive・右下exclusiveの判定をStatusLayout::HitTestへ接続。描画と同じ矩形getterを借用し、失敗/空/反転矩形はhitしない。capture/single-mode/HotItem通知は既存処理に残す。境界、非表示、重なり、取得失敗とWindows実PtInRectの5,989点比較を追加した。主窓command/input bridge全体の完了ではない。

後続レビュー/入力共有のローカル最終確認: Debug/Release/ASan+UBSanの全ビルドと各29/29テスト成功（native-windowのSKIPなし）。変更3対象native-window/native-window-test/status-layoutのClang解析diagnostics各0件。先行eb3474f0のWindows 46819584709は成功、Mac 46819584829は実行中。最終Windows変更は次のpushで実MSVC/本家全体とPtInRect比較を確認する。自己レビューで標準actions以外の独自window状態変更を追加していないこと、失敗RECTの利用なし、借用callback寿命・buffer上限・CRLF維持を確認した。

描画境界の追加レビュー: native resize後も物理pixel非整列をceilで勝手に伸縮せず描画失敗として観測可能にし、AppKitキャプチャ先の確保前にも辺上限を検証する。管理者指定の標準resize操作は変更せず、現在の描画器の対応範囲と区別する。複数画面・非整列サイズ時の最終GUI方針は実主窓接続時の残課題。

### Phase 2継続: ネイティブタイトル文字列の更新
標準chromeの例外でTVTest固有タイトル内容まで失わないよう、SetTitleを追加。Createと同じUTF-16/NUL検証を共有し、NSWindow.titleを更新する。日本語/補助平面文字・空タイトル・失敗時の前値保持・標準ボタン維持を検証する。番組名等の組立ては本家主窓ロジック側に残し、独自タイトル描画やダミー主窓は追加しない。

タイトル更新のローカルDebug/Release/ASan+UBSan各29/29成功、native-window/同testの最終Clang解析0件。df838df2のmacOS 46821163583はarm64 Debug/Release各29/29、Windows 46821163577は独立19/19（PtInRect 5,989点比較を含む）・本家7ケース85 assertionsと本家/移植全ビルド成功。証跡をbuild/ci-hit-window-*.logへ保存。先行eb3474f0の両構成各29解析0件、実native窓1xも成果物で確認（ローカルは2x）。Phase 2必須の主窓controller/メニュー/操作全体/同条件画像比較は未完のまま。

## 今回の引継ぎ・Phase 2未完
実行枠の残量による中断に備えて最新状態を保存する。個別機能/CI成功をPhase 2完了やPhase 3移行の理由にしない。主窓controller・実ステータス/メニュー・コマンド/入力/フォーカス・font全体解決・同条件GUI比較は未実装/未接続。標準window管理は実装済みだが、Mission Control/Spacesの実移動・複数画面/最低OSは検証待ちとして残す。

f7707d19の[macOS 46822124036](https://github.com/kanaxpon/TVTest/actions/runs/46822124036)はarm64 Debug/Release各29/29、native-window省略なし（1x）。取得した両構成各29解析レポートのdiagnostics全0件、証跡はbuild/ci-title-final-macos.log・build/ci-title-final-macos-artifacts。ローカルは最終Debug/Release/ASan+UBSan各29/29（2x）と変更解析0件。標準6操作は明示実行で完了通知まで確認済み。自己レビューでTitle生成/更新の検証を共有し、前値保持・callbackの借用/所有権・再利用bitmap上限・OS action委譲を確認した。Windowsタイトルバー・OSS資産・固定サブモジュールは維持、放送素材/秘密情報/新規依存なし。既存.DS_Store/docsは保持する。

次回は最新CI結果とこの先頭の再開表から継続する。成功済みの描画/整数/行高/行配置/hit/native操作を理由なく作り直さない。フォント全体はSettings.cpp/StyleUtil.cppの旧形式とprimaryで異なる初期化順を一回のINIスナップショットへ接続する。次に既存StatusView/StatusItems/MainWindow/Commandを調べ、同じ資産/ID/スタイルを使う主窓controllerと実GUIを接続する。標準タイトルには既存のタイトル組立て結果をSetTitleで渡し、番組名生成を二重実装しない。
追加調査候補: 既存CalcLayoutは変換Borderを作りながらSubtractBorderRectに元Borderを渡す。本家と同じ挙動なので今回無根拠に変更していない。高DPIのWindows/Mac同条件比較で扱いを確認する。極端な余白値では共有計算より前の既存Margins::Horz/Vert等のint加算も境界確認が必要。今回のint64レイアウト共有をGUI全体のoverflow対策完了と扱わない。

最終確認: f7707d19の[Windows 46822124003](https://github.com/kanaxpon/TVTest/actions/runs/46822124003)は本家/移植の両ジョブ成功。共通19/19、本家7ケース85 assertions、既存Visual Studio全体ビルド成功。build/ci-title-final-windows.logへ保存した。最終macOSも上記の両構成29/29・各29解析0件で成功。新規変更の未解決重大不具合は自己レビューと実行した検証の範囲では検出していないが、Phase 2全体の未実装/未検証を完了扱いしない。
全ソース変更は機能別6コミット（d5385a18、167eb9d6、eb3474f0、e1543c6b、df838df2、f7707d19）でorigin/macos-portへpush済み。最後の資料更新のみ[skip ci]で保存し、成功済みソースCIは再実行しない。次回はこの再開位置からPhase 2を続ける。Phase 3は管理者指示待ち。

## Phase 2再開: フォント設定全体
開始HEAD 3bff3da3、macos-port。AGENTS/PLAN/STATUS/ビルド・テスト資料、直前差分/固定サブモジュールを確認。前回f7707d19のmacOS 46822124036/Windows 46822124003は成功。既存.DS_Store/docsは保持する。
Style::FontをStyleFont.hへ移動し、WindowsのLOGFONT型/constructor/equalityを維持。MacのFontDescriptionは同じ設定フィールドを保持するデータで、Win32 API/ABIエミュレーションではない。face適用の共通処理をWindows Settings/StyleUtilとMacで共有し、primaryがwidth/weight/italicをリセット、legacy Nameは保持、高さはどちらも保持する元の契約を維持した。
Mac ReadFontSettingsは一回のINI入力からprimary/旧Name/Size/Weight/Italic/.PointSizeを解決し、失敗時はFont/explicitフラグを変更しない。旧キーはprimary失敗かつcompatible時だけ、旧Name欠落でも数値キーは独立適用する。非空PointSizeは不正→0も優先、0はUndefined。63コード単位font数値と15コード単位CSettings整数を分離し、flagsはWindowsの32bit CRT base0/符号/部分変換/overflow飽和を明示実装した。Native Windowsで全65,536 UTF-16先頭文字と長数/overflowをStrToIntW/wcstoulに比較するテストを追加。ローカル対象テスト成功、全構成/CI確認は継続中。

この設定全体のローカル最終確認: Debug/Release/ASan+UBSan各29/29（native窓省略なし）、独立共通18/18成功。font-settings/settings-integer/ini-inputのClang解析diagnostics各0件。長い数値を15文字で切らないこと、face31コード単位でsurrogateが分割されても入力段階では勝手に正規化しないこと、primary/legacyのリセット差・欠落/明示0・失敗時出力保持をレビュー/検証した。Windowsの元LOGFONT型はaliasとして維持し、数値読込は元APIのまま。全native整数/flags比較と既存アプリのMSVCビルドはpush後のCIで確認する。次はこのStyle::FontをCoreText選択へ接続する。

Windows a61540d1の46825613438でnative flagsの比較が失敗（共通検証で停止、全アプリビルドは未実施）。StrToIntWと異なり、wcstoulは多数のUTF-16空白/数字を受け入れることを全先頭文字の実測で確認した。ASCIIだけとした実装判断を修正し、観測されたwide CRTの固定表へ合わせる。ホストのlocale/Unicode版へ依存せず、全65,536比較を残す。Microsoft公式CRT資料も確認したが、文字分類の詳細はnative実測を基準にする: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/strtoul-strtoul-l-wcstoul-wcstoul-l 。Unicodeゼロ/hex前置き/複数字の系列比較も追加し、修正のCIを優先する。

e826d175のWindows 46826341050で残った差は17数字体系のゼロのみ。系列診断で全角/Arabicゼロもoctal/hex前置き判定へ使われることを実測（全角0x7→7、全角08→0）。digit変換を基数判定にも使用するよう修正。テストの期待値を緩めずnative比較を継続する。

### Phase 2継続中: 設定からCoreText選択への接続（作業ツリー）
共有Style::Fontを受けるCreateThemeFontを追加。元のRealizeFontSizeの符号/0/ScaleFont無効時の高さ保持と既存ToPhysicalPixelsを使い、DPI変換を一度だけ行う。負のEM高さと既定charset/precision/pitch/qualityの初期範囲だけを選択し、正のcell高さ・幅・回転・下線/打消線等は黙って捨てずnot_supported。既定font/全weight/GDI画素一致は未完。1回INI入力→共有設定→192DPIの32px bold/italic CTFontという結合テスト、ScaleFont無効/Undefined/0・INT_MIN・不正face/未対応属性の拒否を追加。同期INI入力はCLIテストで行い、GUI/libraryの描画ループへは追加していない。

### Phase 2継続: 既存windowコマンドのOS接続（作業ツリー）
MainWindow.cppのCM_MINIMIZE/CM_MAXIMIZE、AppCommand.cppのCM_FULLSCREEN/CM_CLOSEとresource.hを確認。WindowCommands.hで既存IDを標準AppKit actionへ接続する小さな関数を追加。最小化は本家と同じ待機/復帰toggleで、拡大はnative zoom、全画面はnative fullscreenへ委譲。CM_CLOSEは本家で待機/復帰を含み、CM_EXITも終了確認等を含むため、このOS関数が横取りせずアプリcontroller側へ残す。command manager/checked state/メニュー/入力全体は未接続。実操作テストを既存ID経由へ切替え、productionに待機を入れない。

windowコマンドの実操作で全画面が通らず調査。標準マスク/要求受付は正常だがNSApp.active/keyがfalseだった。読み取り診断で前面com.apple.loginwindow・locked=1を確認し、画面ロックという実行環境制約を特定。ロック解除/認証操作は行っていない。通常AppKit lifecycle/active key前提をテストへ反映し、前提を満たせない場合は77/SKIPとして実装成功と区別する。通常の描画/ライフサイクルCTestは成功、今回の既存ID経由fullscreen実操作は検証待ち。最小化/復帰/zoomの途中結果だけで全体を合格と扱わない。診断用バンドルはbuild内だけで、製品TVTest.appを追加していない。ここを理由にPhase 2完了条件を変更しない。

011927e4のmacOS 46826661757/Windows 46826661625は全成功。Mac arm64 Debug/Release各29/29、Windows独立19/19（全65,536のStrToIntW/wcstoul比較、Unicodeゼロ系列を含む）、本家7ケース85 assertions・本家/移植全アプリビルド成功。生ログ/成果物はbuild/ci-font-full-*へ保存。先行2回のwide CRT比較失敗を無視せず修正済みで、ASCIIのCSettings整数規則は変更していない。
後続のCoreText/command接続もローカルDebug/Release/ASan+UBSan各29/29と独立共通18/18成功。変更5解析diagnostics各0件。通常native-windowは2xで実行され、省略なし。明示window-actionsだけは画面ロックでactive/key前提を満たせず77/SKIPとなることを確認し、全画面操作の成功とは扱わない。例外握りつぶしや無制限待機/再試行なし、C++共有型/WindowsGUI/固定サブモジュール/OSSを維持、新依存/秘密情報/実放送素材なし。

### Phase 2継続: ネイティブwindow通知
画面ロックで実操作検証が進まない間、主窓接続に必要なwindow delegateを実装。resize/backing変更・全画面完了・最小化/復帰・WillCloseをGUIメインスレッドで借用callbackへ通知し、OS操作そのものは変更しない。DelegateはweakなNSWindow.delegateへ渡し、Implがstrongに所有。Destroyはpaint/event callbackとdelegateを先に外す。WillCloseは終了/待機判断やclose vetoではない。実WindowServer/2xでresize通知時の物理寸法、無効sizeでは通知なし、callback解除後は呼ばれないこと、native closeの通知とDestroyでの解除を検証した。fullscreen/backing画面移動等の実通知は画面ロック/複数画面未提供で検証待ち。view/delegate確保失敗時に半端なwindowを残さないようCreateもレビュー修正した。

同じwindow lifecycle境界に標準windowShouldCloseの借用bool callbackを追加。本家MainWindow::OnClose/ConfirmExitを将来接続するための入口で、アプリの録画確認/待機/終了判断自体を再実装しない。既定は標準close許可、拒否ではvisibleを保ちWillCloseを送らず、許可時だけ通知/closeする。Destroy時はvalidatorも解除し再呼出ししない。ロック中でもこの標準closeの許可/拒否は通常の実WindowServerテストで検証できる。

### Phase 2継続: Windows実メニュー資産の取得
Windows専用windows-menu-referenceを追加。ビルドしたTVTest.exeをAS_DATAFILE/AS_IMAGE_RESOURCEで読み、コードやpluginを実行せずIDM_MENUの階層・raw文字列（&/TAB含む）・ID/type/stateをUTF-8 JSONへ出力する。独自にメニュー文字列/順序を作らない。32階層/4096項目/1024 UTF-16文字の上限、API失敗/不正UTF-16/出力close失敗を検査。Native User32 menu/loaded moduleはRAIIで破棄する。Windows CIの本家アプリbuild後に必須の資産検証を行い、既知zoom/fullscreen/closeコマンドの存在を確認して成果物へ保存する。GUIアクセス不要だが、このMac環境ではWin32実行不可のため実検証はCI待ち。runtimeで追加/変更されるメニューやMacメニューUI全体の完了ではない。

メニュー取得のレビューで空のpopupとleafを区別するsubmenu boolも保存し、元のトポロジーを失わないようにした。出力はPowerShellの独立JSONパーサーでも検証し、先頭の元日本語メニューラベルをgoldenとして確認する。イベント/closeの最終ローカルDebug/Release/ASan+UBSan各29/29（native省略なし）、共通18/18、変更2解析0件。生成されたObjC++コンパイルフラグにもASan/UBSanが適用されていることを確認した。

f0cc3071のWindows 46829978740は全成功。macOS 46829978858はsteps空のままhost未割当で失敗（job cancelled、workflow failure）。注釈は“The job was not acquired by Runner of type hosted even after multiple attempts”とarm64 capacity constraints。build/ci-connect-macos-annotations.jsonへ保存。アプリ/テスト失敗としては扱わないがCI成功とも扱わない。arm64/macOS-26/単一Debug+Releaseジョブは維持し、検証を削減・x86代替・有料runner・無制限再試行は行わない。後続のevent/close/menu資産追加を新コミットとして必要な最終CIへ送る。

84714d45のWindows 46883795640は共通19/19、本家7ケース85 assertionsと本家/移植全build、menu抽出/独立JSON/日本語ラベル検証が成功。104項目の実データを取得した。レビューでpopupのMIIM_IDが一時的なHMENU由来値（root 3539583等）であることを確認。コマンドとして扱えないためschema2ではsubmenuのidをnullとし、一時的ハンドルを保存しない。leafの本来のコマンドIDは維持し、必須ID検証もleafのみ対象とする。階層/ラベル/type/state/submenu属性は保持する。runtimeで付加されるpopupの論理ID/動的項目は既存MenuOptions/command処理への接続が別途必要で、stock資産だけで再実装しない。

管理者の画面ロック解除後、2xの実機で既存ID経由の6操作すべて成功（native-actions-unlocked.png.result=PASS）。Fullscreen/mini復帰のdelegate通知と実状態の一致も追加検証する。ロック由来の検証待ちは解除されたが、Mission Control/Spacesの手動移動・複数画面/最低OS・実GUI比較は残る。
def67a3dのWindows 46885974599は全成功。schema2 JSONをMacの独立パーサーでも確認し、104 nodes/15 popupで全popup id=null、leafの整数IDと元文字列/階層を維持。元データをtests/reference/windows/stock-menu.jsonへ保存して次のUI接続に使える状態にした。
macOS-26のhost未確保が繰返すため、公式一覧で公開標準/無料/ARM64であるmacos-15を確認し、一回の代替検証へ切替える。architecture guard/Debug+Release/全テスト/解析/権限/公開限定は維持する。供給不足解消を保証せず、実行結果を確認する。出典: https://docs.github.com/en/actions/reference/runners/github-hosted-runners と https://github.com/actions/runner-images 。

2026-12-03の後続確認: 6操作は解除直後の実機実行で成功済み。通知別カウンターを追加した再検証は、その後active/key前提を満たせず77だったため、追加カウンターの実通知確認は検証待ちとして残す。通常Debug/Release/ASan+UBSan各29/29は成功。元のMenu schema2参照104項目/15 popupをGPLの出典付きで保存し、手作業で階層を再設計せず再開できる状態にした。macOS-15への代替CIは成功を推定せず結果確認する。

### Phase 2継続: 元メニューの論理コマンド接続
CMainMenuの14 submenu位置、CMenuOptionsの35既定項目（ID/TextID/Command）を元の順序の.incへ共有化。Windowsの公開匿名enum/型/値と既定表は維持し、Macも同じMenuDataを使えるようにする。ID↔Command・submenu位置の3処理も本家のfirst-match/未知ID通過/区切り規則を共有した。これによりschema2のpopupを一時的handleに依存せず元の論理menu commandへ接続できる。独自のメニュー階層/IDは作らない。
35件と元の14 popup位置/論理commandのgolden、区切りのfirst-match・通常action/未知/plugin ID/整数境界の通過契約を検証する。Windows exporterは実リソースのroot構造を共有35項目と突き合わせ、popup位置/区切り/leaf commandを独立に検証する。runtimeのユーザー並替え/動的メニュー/主窓UIは未接続。

2225b812へメニュー共有化を保存/push。ローカルDebug/Release/ASan+UBSan各30/30（native省略なし）、独立共通19/19成功、menu-defaults解析0件、Visual Studio XML/差分検査成功。Windowsの実リソース照合は47102399871で継続確認中、macOS 47102399930はsteps空の実行機待ち。前回27d2bef4のWindows 47100099219は成功、macOS 47100099234は待機中に後続へ置換されcancelled。CI成功とは扱わない。

実機追加検証: 管理者の解除後も直接CLI起動は前面状態を失ってfullscreen失敗、次回はactive/key未成立で77となった。通常Launch Servicesで既存検証bundleを起動すると全6操作とEntered/Exited/Miniaturized/Deminiaturized各1回・通知時state一致までPASS。新しいtools/test-native-window-actions.shでも2x/PASSを再確認（build/debug/native-window-actions.QyB3VI）。毎回別成果物で古いPASS誤読を防ぎ、SKIP/失敗を区別する。製品TVTest.appは追加していない。Spaces手動移動/複数画面/最低OSと実主窓/GUI比較は未完のまま。

2225b812のWindows 47102399871は本家/移植両ジョブ成功。共通20/20、本家7ケース85 assertions、全Visual Studio build、実メニュー35 root照合/104項目出力/独立JSON検証を確認。取得JSONは保存済みstock-menu.jsonと完全一致。証跡はbuild/ci-menu-defaults-windows.log・build/ci-menu-defaults-windows-artifacts。GitHub Issuesはリポジトリ側で無効、残課題は本書/PLANで管理する。

次の実GUI資産調査: DrawUtil::CMonoColorBitmapは8bit DIBのpalette色ではなくindex値、24bitはblue byteをalphaに使い、32bitは元RGBAをpremultiplyする。ImageIO実測でCapture16.bmp（48x16、8bit無圧縮）/Capture32.bmp（96x32、8bit RLE）は8bit indexed/rowbytes 48・96の展開済みproviderを返した。StatusBar_Favorites16.bmp（24bit）は32bit RGB/skip-alphaへ展開される。単純なグレースケール描画への置換では元契約を失うので行わない。元リソースを使うicon描画境界の実装/Windows画素照合は未着手。独自BMP/RLE decoderを増やさず、indexed/24/32bitの元契約とCGImage出力を明示検証してから接続する。
