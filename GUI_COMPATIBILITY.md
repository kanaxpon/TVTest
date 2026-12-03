# GUI互換性

## 基準となる本家構造
`MainWindow`/`BasicWindow`のウィンドウとメッセージ処理、`StatusView`/`StatusItems`、`SideBar`、`PanelForm`、
`ControlPanel`、`ChannelPanel`/`ChannelDisplay`、`ProgramGuide`、`OSD`関連、`Options`と各設定ダイアログを基準とする。
`DrawUtil`はGDI、`Graphics`はGDI+、`DirectWrite`はD2D/DirectWrite。`ThemeDraw`、`Style`、`ColorScheme`が外観の意味を持つ。
`TVTest.rc`/`resource.h`、`src/Resource`、`data/TVTest.style.ini`、`data/Themes`は移植資産として保持する。

## 再現方針
AppKitは窓とイベントの境界、CoreGraphics/CoreTextは既存描画の実行先の候補とする。
標準macOS部品の見た目へ全面変更しない。メニュー階層、コマンドID、設定順序、右クリック操作、ショートカットを維持する。
スタイルの論理寸法とRetinaバックバッファ倍率を分離し、フォントはライセンス確認後に文字幅・行高を比較する。
Windows専用フォントの無断同梱は禁止。TVTest.style.iniの既存キーの意味を変えない。

## 現在の対応状況
標準NSWindowのnative Traffic Lights・最小化/復帰・zoom/復帰・fullscreen/解除を実機で確認済み。主窓controllerやTVTest固有GUI全体の一致は未完。以下は描画部品の段階的な実装記録であり、末尾の最新状況と区別する。
画面全体の再現済み項目はまだない。RGBA/単色/グラデーション型と回転処理をDrawColor.h/ThemeGradient.hへ分離し、Windows側も同じ定義を参照する。
CoreGraphics境界で単色、不透明NormalのHorz/Vert/HorzMirror/VertMirrorを部分実装した。元の単色Fillと同じくAlphaを無視し、通常グラデーションの1論理ピクセル幅では元のMixColor式を使う。
Glossyの4方向も部分実装済み。本家FillGlossyGradientの整数分割、白の混合比96/48、通常/鏡像の中央色・終端色、COLORREF変換によるAlpha無視を維持する。1ピクセル幅でもNormalの全体midpointへ置き換えず、有効な半領域を描く。
Interlacedも本家の整数補間・黒48の奇数行/列・原点基準の縞位相・Alpha無視を維持する。どちらかの寸法が1なら全体を元の中間色で塗る。整数のGDI範囲内の矩形を要求し、クリップから見える行/列だけ反復する。
半透明NormalはRGBの通常補間と別に、元のBlendAlphaの整数式で各行/列のAlphaを計算しsource-overで合成する。1px幅はAlphaの平均を使い、鏡像は整数分割した各半領域で色/Alphaを反転する。縞と同じ整数座標/寸法の制約を設ける。文字、テーマ全体の補完規則、AppKit窓、メニュー、EPG、字幕、OSD、設定、全画面、録画表示は未実装。
枠線はNone/Solid/Sunken/RaisedをDrawThemeBorderPixelsで部分実装した。BorderWidth/BorderStyleと明暗色・MixColorの式を本家から共有化し、各辺の幅をDPI変換する。
FillStyle/BackgroundStyle/ForegroundStyle/StyleとGetSolidColor/MixStyleをThemeStyle.hへ共有化した。Windows側も同じ型と合成ロジックを参照する。
DrawThemePixels(FillStyle)はNone/単色/対応する通常・光沢・縞グラデーションを選択し、DrawThemeBackgroundPixelsはCThemeDrawと同じ枠→内側の順に描く。背景は枠を上書きしない。
未知種別・不正方向や縞/半透明Normalの不正矩形などを描画前に拒否し、スタイル不正時は枠だけを残さず出力矩形も変更しない。成功時だけ内側矩形を返す。Graphics資源確保失敗後の部分描画を巻き戻す処理は未実装。
枠幅により内側が空・反転した場合、Mac側は枠だけの無描画領域として成功し、その内側矩形を返す。この戻り値はWindowsの空領域への塗りつぶし結果との一致を保証しない。
上→下→左→右の描画順、1px GDI経路の四隅の色、単色枠のAlpha無視を保つ。内側矩形は成功時のみ更新し、幅が外形を超える場合は本家SubtractBorderRectと同じ反転した寸法を返す。画素描画は外形へクリップする。
Noneと0幅は無描画。不正種別、負幅、不明単位、変換オーバーフロー等は出力を変更せず失敗する。負幅の受理など本家の不正入力時の挙動は互換性の保証対象にしていない。
1x/2x、辺ごとの幅、DPI、四隅、内側/外側の無描画、過大な幅とclip/CTM/塗り色の復元をビットマップで検証した。GDIの実画像、特に極小矩形との一致は未検証。
1x/2xのメモリビットマップで方向、奇数幅の鏡像分割、描画範囲、クリップ・CTM・塗り色の復元、対応外入力の無描画を確認した。Windows画像との比較ではない。
StyleのUnitType/IntValue/Size/MarginsをStyleValue.hへ分離した。ToPhysicalPixelsは本家と同じ96/72/160の単位係数を使い、MulDivの仕様に沿った整数丸めで変換する。無効単位・DPI・オーバーフローはnulloptで区別する。Windows既存CStyleScalingの実装は変更しない。
StyleParsing.hのParseIntValueで数値トークンの文法と単位解釈を共有し、WindowsのCStyleManager::ParseValueも同じ処理を呼ぶ。単位なし/px/pt/dp、符号、単位の大文字・小文字を維持する。オーバーフローは元のCRTによる飽和を受け入れず失敗とする。不正入力の挙動変更で、有効な設定の意味は変えない。ASCII/wideと本家の数値例301件、DPI変換への接続を検証した。INI全体の読込、CP932/UTF-16/UTF-8の選択、bool/文字列値、キーや上書き規則は未移植。
新しいDrawThemePixelsは変換済みの整数物理ピクセル矩形を受ける。呼び出し元のy-down/等方backing倍率を検証してから倍率を打ち消し、鏡像の分割と1ピクセルfallbackを物理画素上で行う。
同じ物理矩形が1x/2xで同じ画素になることと、Style→DPI→描画で倍率が二重に掛からないことをビットマップで検証した。回転/せん断/非等方倍率/端数画素の平行移動や不一致の倍率は無描画で拒否する。
低水準DrawThemeは従来どおり現在のcontext単位で描画する。Style値を渡す場合はDrawThemePixelsを利用する。DPIとbacking倍率は別の入力であり、AppKit側のUI倍率選択方針や画面間移動は未実装。
Windows実MulDivとの480,024通りの比較は53ed30a3のCIで成功。GDIの画像、補間、実ディスプレイとの比較は引き続き未検証で、画素単位の互換性を保証するものではない。
既存GUIの削除や簡略版への置換は行っていない。macOSの不可避な差異も現時点では実証できていない。

Glossyの1x/2x・4方向・1/2/3/7/8ピクセル幅・負の原点・Alpha無視・枠との合成・clip/CTM/塗り色復元を検証した。色の期待値は本家ソースから導出し、通常グラデーションによる二分割描画とも照合した。Windowsの補間・実画像をgoldenにした比較は未実施。

Interlacedは1x/2xの固定RGB期待値、4方向、偶数/奇数/1px・交差軸1px、負の原点・途中クリップ、int上限幅のクリップ、背景・状態復元を検証した。Windows実画像の取得・比較は今後必要。

半透明Normalは4方向・1/2/4/5幅・1x/2x・固定Alpha端点・RGB/Alphaの独立補間・透明部分・途中クリップ・枠付き背景・global Alpha/合成モード/clip/CTM/塗り色復元・int上限幅を検証した。CoreGraphicsのRGB合成丸めはテストで1階調まで許容するが、これはWindows実画像との許容差を決定したものではない。WindowsのGdiAlphaBlendと補間/丸めの一致は未検証。

INIテキストの行/セクション/項目分割を本家からIniParsing.hへ共有化し、Windows側も利用する。char/wchar_t/char16_tでコメント、値の空白/引用符、重複の順序、改行・終端NULを検証した。既存ファイルのコメント付き数値例を有効な設定に変えず、数値例301件をStyleパーサーへ接続して検証する。macOSのファイルI/O・文字コード変換と既知設定の入力は下記のとおり接続済み。GUIへの適用は未実装。

macOSのLoadIniTextでCP932/明示UTF-8/UTF-16LE BOMの読込専用入力を実装した。本家Styleファイルを共有INI処理へ渡せる。CP932の日本語と一部Windows拡張文字、UTF-16サロゲートなどを検証したが、CP932全マッピングとWindows APIの完全照合は未実施。型付き値と既知Settingsの読込は下記のとおり接続済み。保存とGUI接続は未実装。

Styleの項目振分けを共有化し、Windowsの元のSetとmacOSのtyped setterへ接続した。最初のStyles節だけを選び、大小文字の異なるキーを同一視せず、重複を順次適用する。不正値では前値を消さない。引用符内の空白と記号、空文字列、boolの既存の大小文字の癖を保持する。Settings節のDPI・4フラグ入力とサイズ/余白取得は接続済み。GUI接続と保存は未実装。

## 比較方法
同じ本家コミット、設定、内容、クライアント領域寸法、倍率でWindows/macOSの画像を取得する。
主窓、ステータス/サイドバー、パネル、メニュー、設定全ページ、EPG、OSD、字幕、録画、ダークテーマを比較する。
配色・アイコン・余白・文字サイズ・文字送り・表示順をチェックし、マウス/キー操作を同一手順で再現する。
Retina 1x/2x、複数画面、リサイズ、全画面遷移も対象。許容差は比較実験に基づいて決める。
Windows実機/参照スクリーンショット未取得のため、現在すべて未検証。
上記の「未検証」はWindowsとの比較を指し、CoreGraphics単体のビットマップテストとは区別する。
差異の理由・影響・代替実装をここに追記してから互換性を評価する。


テーマ色入力はReadColorSchemeColorsで指定キーを読める。本家21テーマを読み、Classicの色から1x/2xの同一物理ピクセル描画への接続を検証した。テーマ全体の既定値/補完・塗り/方向/枠線読込とGUI反映は未実装。Windows実画像との比較は未実施。


塗り/Gradient/方向/枠線の明示値もReadColorSchemeStylesで型付き入力できる。合成ファイルの設定から背景の枠→内側描画、1x/2xの同一物理矩形まで検証した。テーマ全体の既定値・継承・不足色補完は未実装。Windowsの実画像比較やGUIの完成を意味しない。


本家テーマの定数/メタデータを共有し、色2補完・順序付きコピー・混色をWindows/Macで共有した。明示値/欠落/連鎖/Normalとフラグ、ファイル入力との接続を検証済み。後半の補完とテーマ全体の読込・GUI反映はまだ未実装。


後半のGradientMap/BorderMap・Dark/Light補完、欠落時だけの設定継承、名前/Base入力も部品として接続済み。本家21テーマのFill設定読込と失敗時保持を検証した。一回の入力で全テーマを構築するローダー・GUI反映・保存は引き続き未実装。


ReadColorSchemeは一回のファイル入力で名前/Base・色・全補完・Fill/枠線まで接続済み。本家21テーマを読み、Classicの最終スタイルから既知枠色と1x/2xの物理4x4画素を比較した。元のGetterのSolid.Color/枠幅保持も維持する。ファイル名補完・パス保持・保存・GUI反映とWindows実画像比較は未完了。


ReadColorSchemeFileは全値入力に加えて、成功時の指定パス保持と空名へのファイル名補完まで接続済み。日本語/長い名前・空白名・既存名・失敗時保持を検証し、補完は本家の127コード単位→拡張子除去の順を維持する。GUI反映・保存・文字/窓の表示は未実装。

文字描画の初期境界（22回目）: DrawThemeTextPixelsは呼出し側のCTFontRefを借用し、既存ForegroundStyleのRGB/混色で単一行を描く。矩形/フォントは物理ピクセルで二重倍率を避け、縦中央・左/水平中央・literal &とクリップを検証する。末尾省略はCoreTextのU+2026を使用する初期実装で、GDIの単語/極小幅での省略・フォントメトリクスと同一性は未実証。改行/制御文字/不正UTF-16は未対応として拒否する。21テーマからの文字色入力は接続済みだが、AppKit主窓・既存GUIの画面/操作比較・既定フォント選択は未実装/未検証。

文字寸法の比較基準（23回目）: WindowsのGetTextMetricsW/GetTextExtentPoint32W/DrawTextWとMacの未省略CoreText行寸法を、共有の英語/記号/日本語fixtureで記録する。要求フォント/実フォントと単位を記録し、異なるフォントファイルやfallbackの可能性を残す。測定APIは追加済みだが、本家の整数行高・余白・省略文字列・GUI画像との一致はまだ別途検証する。

23回目の実測修正: Windowsの36ケースで3periodと狭幅の先頭文字保持を確認し、MacもU+2026から「...」へ変更した。最低表示は先頭composed cluster+...をclipする。通常の末尾切詰めはCoreTextを利用する。英語/日本語の未省略幅にOS間の差があり、単語・RTL・中央揃えの極小幅・実画素/フォントメトリクスの完全一致は引き続き未検証。

24回目: 行高計算は原GDI全高/internalLeading/Extraの式を保持し、フォント入力は末尾空白や空項目による前値保持を維持する。Macはraw項目の入力境界までで、既定フォント変更や旧設定/PointSizeからのCTFont選択は行っていない。今回の共通化だけでフォント寸法/GUI画面の一致を保証しない。

25回目: 明示.PointSizeの0はUndefinedで旧高さへのfallbackを禁止する。負の明示値も元の単位規則を保持する。高さ推定は元のMulDiv丸めと比較し、invalid DPI/overflowはサイズ状態を変更しない。native StrToIntWの符号/部分変換を使い、数値を勝手に正規化しない。フォント全体/選択・画面寸法の一致は未実証のまま。

## 明示例外: タイトルバーとウィンドウ管理（管理者追加指示）
macOSでは左上の赤・黄・緑をNSWindowのstandardWindowButtonで提供し、独自のWindows風ボタンは描かない。close/minimize/fullscreen/zoomと移動/resize/Mission Control/SpacesはAppKit標準動作を使用する。Windows側は従来のまま。
Windows参照画像のカスタムタイトルバー/管理ボタンとmacOSネイティブタイトルバーを同一画素比較しない。クライアント内のTVTest固有UIを揃えて比較し、ネイティブ枠/タイトルバーは別途OS仕様/操作を検証する。Traffic Lights以外のTVTest固有ステータス・サイドバー・パネル・右クリックメニュー・番組表・設定・OSD・テーマの再現要件は緩和しない。

標準タイトルバーでもTVTest固有のタイトル文字列（番組名等）の意味は維持する。NativeWindow::SetTitleは既存ロジックが組み立てたUTF-16文字列をNSWindow.titleへ更新し、不正UTF-16/NULは前タイトルを変えず拒否する。タイトル文字列の組立て自体は再実装せず、将来の主窓controller接続に残す。

Phase 2続行: 共有Style::FontからCoreText選択へ接続。元の高さ符号/0/ScaleFont無効・ToPhysicalPixelsを使い、physical DPIを一度だけ適用する。負のEM高さ・既定属性と既存weight範囲のみ対応し、正のcell高さ/幅/回転/下線/打消線等は未対応として拒否する。INI→共有設定→192DPI/32px bold+italicを結合検証する。GDIの完全なfont matching/装飾/既定フォントやGUI比較の完了ではない。
WindowCommands.hは既存CM_MINIMIZE（復帰toggle）/CM_MAXIMIZE/CM_FULLSCREENを標準NSWindow actionへ接続する。CM_CLOSEの待機/復帰とCM_EXITの終了処理はアプリcontrollerへ残す。checked state/メニュー/入力/主窓全体は未接続。明示--window-actionsテストは通常のNSApplication lifecycle上で動かし、active/keyになれない場合は77/SKIP（出力.resultもSKIP）で実操作未検証と区別する。2026-12-02の追加実測時は画面ロックでこの前提を満たせなかった。ロック解除や認証操作は行わない。通常のnative-window CTestは描画/ライフサイクルを別に検証する。

NativeWindowのEventHandlerは標準NSWindowDelegateのresize/backing/fullscreen完了/mini復帰/WillCloseを借用通知する。GUIスレッドで問い合わせだけ可能、同期の破棄/変更/再入は禁止。Implがweak delegateの寿命を所有し、Destroyで通知/描画callbackを先に解除する。resizeとcloseは通常テストで実検証、fullscreen/複数画面backingの実通知は検証待ち。通知は主窓controllerやcommand checked stateへの接続全体の完成を意味しない。

メニュー資産: Windows CIのwindows-menu-referenceはビルド済みTVTest.exeのIDM_MENUをdata-onlyで読み、raw文字列/ID/階層/type/stateをUTF-8 JSONに保存する。depth32/total4096/label1024コード単位まで。必須コマンド存在を検証するが、runtimeの動的メニューや画面/操作の同一性は別途未検証。Macメニューはこの元資産と既存command managerの状態を接続し、独自の階層やIDを作らない。

メニュー既定構成の共有: MainMenuSubmenus.inc/MenuDefaults.incは元の14 popup位置と35項目を維持する。MenuData.hの論理ID変換をWindows CMenuOptionsも使用する。stockリソースとの一致をWindows exporterで検証し、popupの一時的HMENUをcommand IDとして使わない。ユーザー並替え・動的項目・checked/enabled状態・Macの実メニュー表示/入力は未接続。
