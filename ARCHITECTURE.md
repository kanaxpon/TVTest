# Architecture

## 現在実装されている構成
`tools/tsinspect.cpp` → 本家LibISDB `TSPacket` → パケットヘッダ・形式・連続性の診断。
CLIは同期的な単一スレッド。ファイルを最大256パケット分ずつ読み、8,192 PID分の固定カウンタを保持する。
時間計算量O(ファイルサイズ)、追加メモリはO(PID数)でファイル長に依存しない。
読み込みはLibISDB FileStreamのRAII、パケット領域はLibISDB所有。完全な188バイトを確保してからパーサーへ渡す。
先頭から188バイト整列したTSのみ。192/204バイト、再同期、PESデコード、視聴には対応しない。

CMakeは本家LibISDBの共通CMakeをそのまま使う。ビルドツリーの`vendor/LibISDB`にソースをコピーし、
`patches/libisdb/0001-macos-portability.patch`、`0002-posix-file-errors.patch`の順で適用する。ソースツリー、固定サブモジュール、Windowsプロジェクトは変更しない。
本家更新時はパッチ適用失敗をエラーとし、コピー側を手修正して解決しない。
UTF-8は既存の`std::string` APIを維持し、char8_tリテラルの表現バイトをchar経由で参照する。
macOS判定とDarwinの64-bit POSIXオフセットを修正し、シーク成功判定を`lseek >= 0`にする。

## ファイル入力と解析の統合検証
CLIのファイル入力も本家FileStream/POSIX経路を再利用する。短いreadは固定長の入力ブロック（188×256バイト）まで蓄積し、EOF/端数/エラーを区別する。
Read/Write/Flush/GetSize/GetPos/SetPosは失敗時のerror_codeを保持し、成功時は過去のエラーをクリアする。
EOFは非ゼロ長のreadが0を返した場合だけ設定する。短いreadやEAGAINはEOFではない。
部分writeは実際の書き込み数を返す。EINTR/EAGAINは呼び出し元へ渡し、ライブラリ内で無制限の再試行を行わない。
新規作成はmode 0600（umask適用）、Create/New/TruncateはWindows版の存在・排他・切詰め動作を基準とする。
Closeは既存のvoid Closer APIを維持しており、close自体の失敗通知は今回の対応範囲に含めていない。

統合テストは本家`TSPacketParserFilter → AnalyzerFilter`を同期接続し、合成PAT/PMT/SDT/EIT/TOTを流す。
TSの入力分割とPSIセクション分割、CRC不正後の復帰、ResetGraphでの部分セクション/サービス/番組/時刻の破棄を検証する。
フィルタはスタック上で寿命を管理し、接続解除してから破棄する。実アプリの入力ワーカー/GUIとの接続は未実装。

## テーマ描画の共通型とmacOS境界
DrawUtil.hのRGBA/FillDirectionをDrawColor.hへ、Theme.hのThemeColor/SolidStyle/GradientStyle等をThemeGradient.hへ分離した。
GradientStyle::Rotateは元の処理をinline化して共有し、Theme.cppの重複定義を除いた。WindowsのCOLORREF変換は_WIN32内に残し、Mac用のWin32ダミー型は導入しない。
Windowsのプロジェクトには新しい共有ヘッダを登録した。クラス名、enum順序、コンストラクタと既定値を維持する。Windowsの実ビルドは未検証。

Platform/macOS/ThemeDrawは元のSolidStyle/GradientStyleを受け、CoreGraphicsへ描画する。Contextは借用、色空間/gradientはRAIIで所有する。
呼び出し元のclip/CTM/塗り色を保存復元する。単色、Normal（不透明/半透明）、Glossy/Interlacedの4方向に対応する。Glossy/Interlacedは本家COLORREF経路と同じくAlphaを無視する。
低水準DrawThemeは現在のcontext単位で描画する。Style値の入力には新しいDrawThemePixelsを使用する。
StyleValue.hは元のUnitType/IntValue/Size/Marginsを共有する。StyleScaling.hのToPhysicalPixelsは96/72/160の係数と整数演算で変換し、失敗をoptionalで返す。WindowsのCStyleScalingは元のMulDiv経路を維持する。
DrawThemePixelsはStyle変換済みの物理矩形とbacking倍率を受け、contextの等方y-down変換・整数平行移動を検証してから逆倍率を一時適用する。contextのclip/CTMは元に戻す。
これにより元の鏡像分割や1ピクセル処理を物理画素へ適用できる。DPIの選択、AppKit接続、Windowsの実描画との互換性は未検証。描画先Contextをスレッド間で共有する設計ではない。

枠線はThemeBorder.hの本家型を使う。MixColorはThemeGradient.hへinline化し、明暗色の式も共有する。WindowsのGDIの描画処理は元のまま残す。
DrawThemeBorderPixelsは単位/DPIの検証を全辺で終えてから描画し、色空間を一度確保して4辺を塗る。外形と逐次縮小した領域へクリップし、1px経路の角を補正する。
Contextは借用し、clip/変換/塗り色を保存復元する。成功後にだけ内側矩形を更新する。過大な枠幅では内側の幅/高さが負になるため、後続の背景・文字描画は空領域を判定する必要がある。

ThemeStyle.hは本家のFillStyle/BackgroundStyle/ForegroundStyle/StyleとGetSolidColor/MixStyleを共有する。Noneを明示したswitch分岐以外は元の合成処理を維持する。
CoreGraphicsのFillStyle入口は既存の単色/通常/光沢/縞グラデーションへ振り分ける。背景入口は塗りの対応可否を先に確認し、枠幅をDPI変換して描画した後、正の内側領域だけを塗る。
背景の出力矩形は成功時にだけ更新する。空・反転した内側は塗らず枠の成功を返す。資源確保の失敗で生じる部分描画のロールバックは対応範囲に含めていない。

GlossyはDrawUtil.cppの矩形二分割を通常のDrawNormalで描く。鏡像以外でも二分割し、前半だけ白を96/48で混合する。新規の描画抽象・画像バッファ・依存を増やさず、既存のGraphicsStateと資源RAIIを利用する。整数の負座標ではゼロ方向への丸めを保ち、幅1でも有効な半領域を描く。Windows側のDrawUtil/Themeコードは変更しない。

InterlacedはDrawUtil.cppの1行/列単位の整数補間と原点からの奇数位置への黒48混合を実装する。絶対座標の式を同値な相対位置のint64計算へ置き換え、int範囲内の整数座標/寸法を描画前に検証する。追加メモリはO(1)、反復はクリップ外接矩形と重なる軸方向の行/列数だけとし、クリップで位相をリセットしない。実クリップはCoreGraphicsへ委ねる。背景入口でも外形を事前検証し、不正矩形で枠だけ残さない。

半透明Normalは既存と同じ不透明RGBのCGGradientを一度確保し、BlendAlpha相当のint64整数補間で行/列ごとにAlphaを設定してsource-overで描く。RGBとAlphaを一緒に補間しない。1px時は元のRGB中間色とAlpha平均を使う。鏡像の1px処理は不透明経路と異なるため、分割後の空領域をスキップする。元コードの全矩形サイズの一時ビットマップを新設せず、可視行/列だけ反復する。縞と矩形検証・クリップ範囲の計算を共有し、global Alpha/合成モードも保存復元する。

## Style数値トークンの共有
StyleParsing.hのParseIntValueはstring_view/wstring_viewから既存IntValueを返す。符号付き10進数と単位なし/px/pt/dpの文法をStyle.cppから移し、数値は範囲を検査しながら累積する。CRTのlong幅・オーバーフロー時の飽和・ロケールに依存せず、int範囲外/不正文法はnulloptを返す。処理はO(文字数)、追加メモリO(1)。Windowsの既存CStyleManager::ParseValueはnull引数検査と成功時の出力代入を行う薄い境界にする。
空白の除去は従来のLoad側に残し、単体パーサーが勝手に文法を広げない。共有コードからWin32型は参照しない。INI全体のセクション・キー・文字コード・上書き規則やbool/文字列は未移植であり、新しい独自INIエンジンを追加したものではない。

## INIテキスト解析の共有
IniParsing.hはCIniFile::Parse/CEntryから行走査・セクション名認識・項目の分割を抽出する。文字型に依存せず、入力viewを借用するO(文字数)/追加メモリO(1)の純粋処理とし、Win32型・ファイルI/O・文字コード変換・検索/保存状態を持たない。Windowsの既存Parse/CEntryもこの処理を利用し、必要な文字列をコピーして寿命を維持する。
CR/LF/CRLF、終端NULでの停止、先頭だけのセミコロンコメント、最初の等号、名前だけの空白/TAB除去と値の未加工保持を維持する。[x]単体をセクションと認識しない元の長さ>3条件、セクションの先頭空白を受け付けない挙動も保つ。重複や空行は消去しない。既存のCreateSection、検索、大文字小文字比較、上書き・保存・ロック・サイズ制限・ACP/UTF-16変換はWindows側に残し、今回変更しない。

## macOSの読込専用INI入力
Platform/macOS/IniInputのLoadIniTextはregular fileを読み、所有するu16stringを返す。open(O_RDONLY|O_CLOEXEC|O_NONBLOCK)とfstatで同じFDの種類・サイズを検証してから読む。特殊ファイルのopenによる待機を防ぐため、ここではPOSIXフラグを指定できる小さなFD所有RAIIを用いる。TS入力のLibISDB FileStreamは変更しない。
本家CIniFileの1MiB上限と2バイト以下を空として扱う規則を維持する。サイズ取得時点の長さだけ読み、短いreadは蓄積し、途中EOF/システムエラーは返す。内部の無制限再試行は設けず、同期APIをGUI作業へ接続しない。失敗時は出力不変、成功時にだけ置き換えて古いerror_codeを消す。
macOSにはCP_ACPがないため、既定をWindows日本語CP932と明示する。CoreFoundationのDOSJapanese（Windows 932）で変換し、UTF-8は明示指定する。UTF-16LE BOMは優先する。UTF-8 BOMもUTF-8指定時だけ処理し、UTF-16BEや不正文字列・不正サロゲートは拒否する。Windowsの置換文字処理/奇数UTF-16末尾パディングと不正入力時まで同一とはしない。設定適用/保存や同時更新への完全なスナップショット保証は今回の範囲に含めない。

## 型付きStyle項目の適用境界
StyleEntries.hのApplyValueはCStyleManager::Loadのtrim・数値/bool/引用符文字列の振分けを共有する。Windowsは元の大小文字比較を渡し、既存Setへ委譲する。既存StyleInfo/MapやSet/Get/単位変換の実装は置き換えない。不正値はsetterを呼ばず、後の有効値だけが順次適用される。
VisitEntriesは共有INI走査で最初のStyles節だけを列挙し、キーを正規化せず順番どおりtyped setterへ渡す。Macの既知予約語/節名比較はASCII範囲に限定する。boolは比較が大小文字無視でも先頭が小文字tの時だけtrueになる本家の挙動を維持する。
macOSのReadStyleEntriesは既存LoadIniTextの成功後に列挙する。I/O/デコード失敗時はsetterを呼ばない。setterは保持する名前/値をコピーする。戻り値はファイル読込成功を表し、項目ゼロでも成功する。setterの戻り値は元のLoadと同じく無視し、例外は伝播する。先行したsetter更新の巻戻しは提供しない。ReadStyleEntries単独はSettings節を含めない。ReadStyleConfigurationがSettingsを先に通知する。GUI反映・保存は含めない。

## 移植後に目指す境界（主窓接続は未実装）
既存AppCore/Command/Channel/Theme/Style/GUIロジックを基準とし、OSハンドルを利用する箇所から切り離す。

```
MainWindow/Panel/EPG/Settings + 既存コマンド・テーマ・資産
    ↕ UI状態・入力・描画命令
AppKit / CoreGraphics / CoreText 境界（Objective-C++候補）
    ↕ アプリケーションの状態遷移
Mirakurun/HTTP/TCP/UDP/ファイル入力
    → LibISDBのTS解析・サービス選択・EPG・字幕解析
    ├→ 録画（TSを再エンコードせず保存）
    └→ 映像/音声デコード → 同期 → Metal/CoreAudio候補
```

`CoreEngine`のDirectShow ViewerFilterとBonDriver生成はWindowsに残す。共通解析へCOMを持ち込まない。
設定のパースと保存先選択、テーマの意味と描画API、字幕解析と文字描画は別の責務として扱う。

## 並行処理・所有権の設計条件（未実装）
UI操作はメインスレッド、入力・解析・デコード・音声・録画は必要な責務ごとに配置する。
キューには容量と破棄方針を設定し、録画中のデータ損失は通知する。A/Vには共通の時間軸と音声クロックを検討する。
チャンネル切替は入力をキャンセルしてワーカーを停止し、世代ID等で古いフレームを排除する。
停止のロック中にjoinやUIコールバックを行わない。バッファの所有権は移動または明示した共有所有で受け渡す。
これらの実装・計測・ThreadSanitizer検証は今後の作業であり、現時点の保証ではない。


## 設定とレイアウトの接続（継続作業14回目）
SettingsParsing.hは本家CSettingsのyes/no/true/false解釈を共有する。Settingsは大小文字を区別せず、最初の節・最初のキーを使い、外側の引用符だけを除く。bool値の空白は除去しない。Stylesの既存boolの先頭小文字判定とは別の契約である。
ReadStyleConfigurationは一回のファイル読込から、SettingsのDPI・HandleDPIChanged・ScaleFont・UseDarkMenu・DarkDialogを先に通知し、Stylesを後に通知する。欠落・無効値は呼出し側の既定値を保持する。Windows固定バッファに合わせDPIは先頭15文字、boolは先頭7文字を解釈する。macOS DPIは厳密な正の整数のみとし、StrToIntの不正値の部分解釈は模倣しない。
StyleLayout.hは既存Getのサイズ/余白検索を共有し、共通余白→各辺の上書き順、未指定値、単位を保持する。新しい設定モデルは作らず、既存Windows Mapと呼出し側setter/getterへ接続する。GUIへの反映・保存・CoreText/AppKit主窓・Windows実画像比較は未実装。同期入力はGUIスレッドから呼ばない。借用viewを保持する場合はコピーし、setter例外は伝播し巻戻しは行わない。


## テーマ色入力（継続作業15回目）
SettingsParsing::ParseColorは本家CSettings::ReadColorの先頭#・7文字・非trimと各2桁のHexStringToUInt変換を共有する。不正hexも成分ごとに読めたところまでの値（先頭不正は0）になる既存挙動を維持し、Alphaは255とする。Windowsは固定バッファとCOLORREF変換を保つ。
macOS ThemeInput.hのReadColorSchemeColorsはLoadIniTextを一回呼び、指定したColorSchemeキーを指定順で通知する。最初の節/キー・外側引用符・7文字切捨てを維持する。欠落/無効値は通知せず、呼出し側の既定値を保つ。callbackが保持する名前/値はコピーする。setter戻り値は無視、例外は伝播し、先行更新を巻き戻さない。読込/デコード失敗時には通知しない。同期I/OはGUIスレッドから呼ばない。
これは色入力だけであり、CColorSchemeの名前/Base・色補完マップ・塗り/グラデーション/方向/枠線・保存・GUI接続は含まない。本家の既定色や不足項目の補完を独自に作らない。


## テーマ設定の型付き入力（継続作業16回目）
ThemeParsing.hの名前表を本家CColorSchemeの読込と保存で共用し、塗り/Gradient/方向/枠線のenumを解析する。名前の順序・保存語は維持する。Windowsは元のlstrcmpi比較と固定バッファを使い、既定値・欠落時だけの継承・不正値時の挙動・LoadedFlags・補完マップの分岐は変更しない。Macの既知予約語比較はASCIIの大小文字非区別、値のtrimはしない。
ReadColorSchemeStylesは一回のファイル読込から、ColorSchemeStyleKeysで指定した既存キーを塗り→Gradient→方向→枠線のグループ順で型付きsetterへ通知する。枠線はStyle節、他はColorScheme節。最初の節/キー・外側引用符・127文字バッファ境界を維持し、有効な明示値だけを通知する。これは完全なCColorSchemeの構築順ではない。欠落と不正値を通知有無から推測せず、完全なローダーではFindFirstValueの結果を使って区別する。
色入力と同じ借用/例外/失敗時無通知契約とし、GUIスレッドで同期I/Oを呼ばない。読込{}Styleと保存{}Typeの違い、StyleとStyles節の違いを勝手に統一しない。既定値/継承/不足色補完・名前/Base・保存・GUIへの反映はmacOS未実装。


## テーマメタデータと初期補完（継続作業17回目）
ColorSchemeData.hと共有.incへ本家の234色・56Gradient・55枠線の番号/名前/既定値/色参照とカスタム既定枠線を分離した。WindowsのCColorSchemeは元の公開匿名enumとCOLORREF型を保ち、同じ行を再利用する。共有.incは宣言内の断片で、複数のclass/namespace/配列で使うためガードを付けない。元データとの全行・順序一致を機械照合した。色の表はpacked COLORREF（0x00BBGGRR）と未指定Light色の0xffffffffを保ち、画素を扱う際は既存ThemeColorへ接続する。
ColorSchemeFallback.hは本家の初期補完を共有する。ApplyGradientColorFallbacksで色1→欠落色2とNormal設定、その後ApplyColorFallbacksでColorMap→MixMapを適用する。明示値を上書きせず、設定したLoadedFlagsは後続行で利用する。Windowsは既存配列/bitsetと元のMixColorを使い、macOSは同じ処理へThemeColorを渡せる。混色は128:127・255除算切捨てを維持する。入力状態のリセットは行わない。
後半のGradientMap/BorderMapとDark/Light補完・名前/Base・ファイルローダー全体・保存・GUI反映は未実装。これらを省いた入力/初期補完を完全なテーマ読込と呼ばない。


## 後半補完と設定解決（継続作業18回目、2026-12-02）
ColorSchemeFallback.hにGradientMap/BorderMapと最終Dark/Light補完を共有化した。表の全行と順序を元ソースと照合済み。グラデーションは色1のLoaded状態だけを条件として2色と塗り全体を継承するため、色2のみ明示済みでも上書きされる。枠線の型継承ではBorderLoadedを変更せず、色の継承は型と独立してLoadedFlagsを立てる。最終Base補完は異なる有効Light既定値を持つ未読込色だけを対象とする。
ColorSchemeSettings::LoadFillSettingsは元の既定値設定→明示値→欠落時だけの継承を共有する。127コード単位・非trim・{}Style読込を維持し、Windowsは元のCSettings/lstrcmpiを渡す。空や不正値が存在した場合は継承しない。色等の無関係な状態はリセットしない。metadataキーは元の128文字バッファ内に収まるASCIIであることを検証する。
macOS ReadColorSchemeFillSettingsは節の存在確認後に同じ解決処理を使う。ReadColorSchemeHeaderは名前とBaseを入力し、欠落/不正値は前値を保持し、明示空名は消去する。127/7 UTF-16コード単位を保つ。欠落節/入力失敗で出力不変。名前は所有文字列へコピーし、Baseは既存enumへ変換するためのboolで表す。同期I/OはGUIスレッドから呼ばず、例外は伝播する。
一回のファイル入力で全段階をまとめるローダー、ファイル名からの名前補完、GUI反映・保存は未実装。後半補完の部品が実装済みであることと、テーマ全体の読込完了を区別する。


## 一回のテーマ入力と描画接続（継続作業19回目、2026-12-02）
ColorSchemeLoad.hのStateViewは元の色/Fill/枠線配列とLoadedへの借用viewで、所有する代替モデルを作らない。SetDefaultValuesとLoadValuesを分離し、本家の前色・名前・フラグのライフサイクルを維持する。LoadValuesは既存の補完/Fill解決を全順序で呼び、Windows CColorSchemeも同じ処理を使う。WindowsはColorScheme→Styleの節切替、CSettingsの引用符処理・固定バッファとlstrcmpiを維持し、色は元どおり先頭7コード単位を解釈する。
macOS ReadColorSchemeはLoadIniTextを一回だけ呼び、Name/Base→Loadedリセット/明示色→初期補完→Fill→GradientMap→枠線→BorderMap→Baseへ接続する。初回の配列はSetDefaultValuesで初期化し、Loadで勝手に初期化しない。I/O/デコード/必須節失敗は全出力不変。例外は伝播し途中更新は巻き戻さない。同期I/OをGUIスレッドで呼ばない。
ColorSchemeStyle.hは補完後の色配列から既存Themeスタイルを取得する。本家GetFillStyleと同じくSolid.Colorは上書きせず、Border幅も保持する。色なしは透明、無効index/null出力は無変更で拒否する。Windowsも同じ取得を使う。Classicの全ファイル入力→最終背景→1x/2x同一物理画素の接続を検証した。
ファイル名からの名前補完、読込元パスの保持、保存/GUI反映は未実装。この段階はテーマ値全体の読込・描画接続であり、GUI全体の再現やWindows実画像比較の完了ではない。


## ファイル名とパスの境界（継続作業20回目、2026-12-02）
ColorSchemeFile.hのFileNameFallbackは本家Load(path)の127コード単位の固定長コピー→拡張子除去を共有する。先頭/末尾/複数ドット、空白、終端NULを保持し、trim・case・Unicode正規化はしない。basenameの取得はWindows PathFindFileNameとmacOS native path.filename()の各OSへ残す。拡張子の空白制限はMicrosoft仕様を参照し、細部はWindows PathRemoveExtensionWとの5,471件比較で照合する。
macOS ReadColorSchemeFileは一回の全値入力の成功後に指定されたnativeパスをそのまま記録し、最終Nameが空の場合だけbasenameで補完する。明示空名は補完、既存非空名と空白だけの名前は維持する。I/O/必須節の失敗はパスを含む全出力不変。名前変換/割当例外は伝播して部分更新を巻き戻さない。パスの絶対化・正規化・実体解決はしない。POSIXの不正Unicodeファイル名からUTF-16への変換例外はこの契約に従う。
初回のSetDefaultと再読込の前値保持は従来どおり。GUI反映・保存・視聴は未実装。文字/窓の表示境界を次に進める。

CoreText初期境界（22回目）: DrawThemeTextPixelsは既存ForegroundStyleからGetSolidColorで色を解決し、OS側でCTLineへ接続する。フォントとContextは借用、生成したCF/CGオブジェクトはRAIIで所有する。フォントサイズ/矩形は物理ピクセルで受け、backing倍率を一度だけ除く。文字位置/文字行列はgraphics stateに依存せず明示復元する。UIのフォント選択・状態/コマンド・ウィンドウは別責務として未実装。GDI全フラグ/省略/フォント一致を提供する汎用互換層ではない。
