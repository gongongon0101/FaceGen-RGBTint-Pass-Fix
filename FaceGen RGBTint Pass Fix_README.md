# FaceGen RGBTint Pass Fix 0.3.4 — RaceMenu 0.5.0.0-betaの対策を1.6系へ拡大

**RaceMenu 0.5.0.0-betaの材質まわりのCTD対策を、1.7.99 / 1.7.104に加えて1.6系のAEでも動くようにしました。1.6系でのゲーム内動作は未確認です。**

MO2でのMOD名: houseCARL - FaceGen RGBTint Pass Fix SE-AE Runtime Support

## 0.3.4の修正

### 背景

1.6.1170のテスト報告で、次の2点が分かりました。
- RaceMenu 0.4.20と0.3.3の組み合わせでは、PamaDeadlyFurnitureのオーブンからスパイクで死ぬ場面でもCTDしませんでした。0.3.3の顔色の再計算時のCTD対策は機能しています。
- RaceMenu 0.5.0.0-betaに替えると、オーブンで肌の色が変わる途中でCTDしました。

このCTDは、1.7.104で報告されていたものと同じでした。RaceMenu 0.5.0.0-betaの材質テーブル（`skee64.dll+0x654D50`）の、中身が空のスロットを呼んでいます。
0.3.2から入っている対策は1.7.99 / 1.7.104でしか動かない条件だったため、1.6.1170では実行されていませんでした。
RaceMenu 0.5.0.0-betaはAE用のAddress Library（`versionlib-*.bin`）を読むので、1.6系のAEでも動作し、同じ不具合が起きます。

### 変更内容

- RaceMenu 0.5.0.0-beta向けの修復を、AEのすべての対応ランタイム（1.6.317〜1.7.104）で行うようにしました。SEでは行いません。
- 安全条件は従来どおりです。`skee64.dll` のビルド日時、サイズ、14スロットすべてが0.5.0.0-betaと一致したときだけ修復します。
- ログの名前を `RACEMENU_B7_*` から `RACEMENU_050BETA_*` に変更しました。
- 0.3.3の顔色の再計算時のCTD対策と、従来の描画補正は変更していません。

### 確認するログ

- `START version=0.3.4 runtime=...`: 新版の読み込み。
- `RACEMENU_050BETA_REPAIRED count=7 includes deleting destructor`: RaceMenu 0.5.0.0-betaの修復成功。
- `RACEMENU_050BETA_SKIP ...`: SE、RaceMenu未導入、またはDLLが0.5.0.0-betaと一致しないため、修復していません。
- `RACEMENU_050BETA_INACTIVE ...`: ゲーム側の置換元の検査、または書き込みに失敗。
- `TINT_GUARD_ACTIVE` / `TINT_UPDATE_GUARD ...`: 0.3.3の顔色の再計算時のCTD対策。

### 0.3.4の検証状況

- MSVC x64 RelWithDebInfoで実際にビルドしました。
- WindowsでのDLL読み込み、SKSEエクスポート、0.3.4のメタデータ、23ランタイムの模擬Query検査に合格しました。
- Nexusで公開されている `RaceMenu Anniversary Edition v0-5-0-0` の `skee64.dll` は、以前調べたファイルとSHA256まで同じでした（`35cd7d6e…`）。
- そのDLLで、14スロットと不正なデストラクターを静的に再確認しました（`Validation/racemenu-050beta-check.txt`）。
- 1.6.1170のテスト報告のクラッシュ箇所が、1.7.104のときと同じであることを照合しました。
- 修復に使うゲーム側のRGBTint材質テーブル（AE ID 254751）について、1.6.1130の実行ファイルで型情報 `BSLightingShaderMaterialFacegenTint` と、14スロットすべてが実行可能な関数であることを確認しました（`Validation/rgbtint-vtable-check-1.6.1130.txt`）。
- AE ID 254751は、1.6.353 / 1.6.629 / 1.6.1130 / 1.6.1170 / 1.6.1179 / 1.7.99のデータベースに存在します。
- **1.6系でのゲーム内での修復実行とCTDの解消は未確認です。1.6.1130以外の実行ファイルでは、ゲーム側の材質テーブルの中身を確認していません（起動時には、各スロットがゲーム本体内の実行可能な関数であることを検査します）。**

Validation内の `RaceMenu_b7_*` などのファイルは過去の調査記録で、b7は0.5.0.0-betaの公開前の呼び名です。

## 0.3.3の修正

### 症状と原因

PamaDeadlyFurnitureのオーブンなどがRaceMenu（NiOverride）で顔に肌色を設定すると、顔の材質がFaceGenからFaceGenRGBTintへ入れ替わります。
その状態で `Game.UpdateTintMaskColors()` が呼ばれると、ゲーム本体の顔色更新処理（Address Library: SE 51521 / AE 52396）が材質の種類を確かめずに「Player face tint」テクスチャを書き込みます。
RGBTint材質では、その位置に肌色の数値が入っています。ゲームはこの数値を古いテクスチャとして解放しようとして、CTDします。
報告されたクラッシュログ（1.6.1170）の壊れたポインター値 `0x3F5DDDDE3F5DDDDE` は、肌色の数値 0.8667 が2つ並んだものでした。

### 対策

- この顔色更新処理の入口にフックを追加しました。
- プレイヤーの顔の材質がRGBTintのときは、テクスチャを書き込みません。代わりに、プレイヤーのNPCレコードの肌色を材質の色に設定します。
- 顔の材質が通常のFaceGenなら、元の処理をそのまま実行します。
- この間、顔は肌色1色で表示されます。メイクや汚れなどの模様は、RGBTint材質では表示できません。
- 顔の3Dが作り直されると（ロード、セル移動、RaceMenuを開いたときなど）、通常の材質と模様に戻ります。
- 起動時に、関数の先頭命令と書き込み命令の並びを確認します。想定と違う場合はこの対策だけを無効にし（`TINT_GUARD_INACTIVE`）、従来の補正は動作を続けます。

### 確認するログ

- `START version=0.3.4 runtime=...`: 新版の読み込み。
- `TINT_GUARD_ACTIVE prologueBytes=...`: 今回の対策の設置成功。
- `TINT_GUARD_INACTIVE ...`: 対象のコードが想定と違うため、今回の対策は設置していません。
- `TINT_UPDATE_GUARD skipped face texture store ...`: 実際にテクスチャの書き込みを止め、肌色を設定した記録。
- `DATA_LOADED active=true tintGuard=true`: 従来の補正と今回の対策が両方有効。

### 0.3.3の検証状況

- MSVC x64 RelWithDebInfoで実際にビルドしました。
- WindowsでのDLL読み込み、SKSEエクスポート、0.3.3のメタデータ、23ランタイムの模擬Query検査に合格しました。
- 1.6.1170のクラッシュログと、1.6.1130の実行ファイルの同じ関数（RVA 0x954F30）を照合しました。クラッシュした命令は、どちらの版でも関数先頭から+0x141の `lock xadd` です。
- 1.6.1130では、先頭命令の判定と書き込み命令のパターン一致を静的に確認しました（`Validation/tint-guard-check-1.6.1130.txt`）。
- ID 52396は1.6.353 / 1.6.629 / 1.6.1130 / 1.6.1170 / 1.6.1179 / 1.7.99、SEのID 51521は1.5.97のデータベースに存在します。
- **1.6.1130以外の実行ファイルでは、先頭命令を確認していません。SE 1.5.97の実行ファイルは暗号化されていて解析できませんでした。先頭命令が想定と違う版では、今回の対策は自動で無効になります。**
- **ゲーム内でのフック設置、CTDの回避、顔の色の表示は未確認です。**

## 0.3.2の修正（RaceMenu 0.5.0.0-beta対策、継続）

0.3.1のログでは6箇所の修復成功を確認できましたが、その後RaceMenu 0.5.0.0-betaの材質デストラクターでクラッシュしていました。
このデストラクターはDLL先頭8バイトを関数ポインターとして呼び出しています。DLLの実データ値 `0x0000000300905A4D` と、新しいクラッシュ先が完全に一致しました。

0.3.2では、前回の6スロットにデストラクター（slot 0）を加えた7スロットを、ゲーム本体の同じRGBTint材質の関数に置き換えます。失敗時は各スロット固有の元の値へ戻します。

- 0.3.2 / 0.3.3の対象はSkyrim 1.7.99 / 1.7.104と、確認済みRaceMenu 0.5.0.0-betaの組み合わせ（0.3.4でAE全体に拡大）。
- RaceMenuのPE情報と14スロットすべてが一致した場合だけ適用。
- 置換元はAddress Libraryで解決し、ゲーム本体内の実行可能な関数であることを検査。
- 残る7スロットは逆アセンブルで確認し、同じPEヘッダー呼び出しは見つかりませんでした。呼び出し先まで含めたゲーム内動作は未検証です。
- 従来の描画パス補正も維持。RaceMenuのDLLファイルは書き換えません。修復はプロセスのメモリー上だけです。

## 導入と試験

ゲームを終了し、0.3.3以前の本MODを無効にして、このZIPへ置き換えてください。RaceMenuはそのまま使用します。
次のログを確認し、同じ場面で再現試験してください。

- `START version=0.3.4 runtime=...`: 新版の読み込み。
- `RACEMENU_050BETA_SLOT slot=0 ...`: デストラクターの置換先。
- `RACEMENU_050BETA_REPAIRED count=7 includes deleting destructor`: 新しい7箇所の修復成功。
- `RACEMENU_050BETA_SKIP`: 対象外またはDLL構成が不一致。
- `RACEMENU_050BETA_INACTIVE`: 置換元検査や書き込みの失敗。
- `ACTIVE` / `DATA_LOADED active=true` は従来の描画フック設置を示し、材質修復成功の判定とは別です。

再発した場合は、0.3.4のプラグインログと新しいクラッシュログを確認してください。

## 0.3.2の検証状況

- MSVC x64 RelWithDebInfoで実際にビルド。
- WindowsのDLL読み込み、SKSEエクスポート、0.3.2メタデータ、23ランタイムの模擬Query検査に合格。
- 実RaceMenu 0.5.0.0-betaの14スロットと、デストラクターの不正な間接呼び出しを静的検証。
- DLLヘッダー値と新しいクラッシュ先の一致を検証。
- 1.7.99の追加材質vtable ID 254751は前回データベースで確認済み。
- **1.7.104での0.3.2実行、デストラクター置換、顔の描画、CTD解消は今回未確認。**

詳しい追跡結果は `Validation/RaceMenu_b7_CTD_followup.md` を参照してください。

## 以下は0.3.0から継続する対応範囲と機能



MO2でのMOD名: houseCARL - FaceGen RGBTint Pass Fix SE-AE Runtime Support

1.5.97 / 1.6.1170だけに限定されていた読み込み条件を、下記23ランタイムに拡張した試験版です。
1.7.99と1.7.104を含みます。すべて同じ `SKSE/Plugins/FaceGenRGBTintPassFix.dll` を使用します。ESPはありません。

## 対象ランタイム

- SE: 1.5.3、1.5.16、1.5.23、1.5.39、1.5.50、1.5.53、1.5.62、1.5.73、1.5.80、1.5.97。
- AE: 1.6.317、1.6.318、1.6.323、1.6.342、1.6.353、1.6.629、1.6.640、1.6.659（GOG）、1.6.1130、1.6.1170、1.6.1179（GOG）。
- AE 1.7系: 1.7.99、1.7.104。

各番号の末尾は `.0` です。本体と一致するSKSE64およびAddress Libraryが必要です。
VR、旧32bit LE、Epic、Windows Store/Game Pass、表にない古いSEや未知の将来バージョンは対象外です。
したがって「Skyrimの全リリースで動作確認済み」という意味ではありません。

## 0.3.0の変更

- SKSEメタデータの2バージョン限定宣言をAddress Library利用宣言へ変更。
- QueryとLoadの許可条件を23ランタイムへ拡張。未知の将来バージョンは引き続き拒否。
- 同梱CommonLibSSE-NG 7.5.1に実装済みのAddress Library形式5読み取りと、その対応フラグを維持。
- 0.2.1の描画補正処理を維持。補正条件、使用vtableスロット、材質とパスの書き換え方は変更していません。

## 検証状況

**ビルド・ゲーム外検証済み／ゲーム内動作は未検証の試験版です。**

- Windows x64、VS2022 MSVC、RelWithDebInfoでDLLと同梱CommonLibを実際にビルド。
- WindowsでDLLを読み込み、3つのSKSEエクスポートと0.3.0のメタデータを検査。
- Address Library利用フラグと形式5対応フラグを確認。
- 23ランタイムの模擬Query受理を確認。NULL、エディタ、VR、Epic、未知バージョンの拒否を確認。
- SE上記10版、AE 1.6.353 / 1.6.629 / 1.6.1130 / 1.6.1170 / 1.6.1179、1.7.99の実データベースで必要なIDの存在と非ゼロRVAを確認。
- 1.7.99は形式5の実データベースで確認。1.7.104および残るAE版のデータベースは今回入手できず、ID検査未実施。
- 公式CommonLibのヘッダー（コミットはValidationの検証記録を参照）で、使用するスロット2/3/4/0x2Aとメンバー配置を照合。
- 使用する material=0x78、passEnum=0x18、next=0x28 はコンパイル時にも検査。

模擬Queryの成功は、実際のSKSEからのLoad成功を意味しません。IDの存在とヘッダー照合も、実行時のvtable内容や描画の正しさを保証しません。
実際のSKSE起動、フック設置、顔の描画、元のCTDの改善、他の描画MODとの併用は、すべての対象版で今回未検証です。

## 必要なもの

- 対象表のSkyrim SE/AEと、その実行ファイルに対応するSKSE64。
- その実行ファイルに対応するAddress Library for SKSE Plugins。
  - SE: `SKSE/Plugins/version-1-5-<build>-0.bin`
  - AE/1.7: `SKSE/Plugins/versionlib-1-<minor>-<build>-0.bin`
  - 例: `versionlib-1-7-99-0.bin`、`versionlib-1-7-104-0.bin`。
- Microsoft Visual C++ x64ランタイム（VS2022互換）。

本配布物にAddress Libraryのデータベースは含めていません。ゲームに対応したものを別途導入してください。
SKSE公式: https://skse.silverlock.org/
Address Library: https://www.nexusmods.com/skyrimspecialedition/mods/32444

## 導入

1. Skyrimを終了する。
2. 旧版のFaceGen RGBTint Pass Fixと、旧名のPDA Face Pass Fixを無効にする。
3. このZIPをMO2にインストールし、有効にする。ZIP直下のSKSEがData内へ配置される構成です。
4. 対応するSKSEから起動し、下記のログを確認する。

`PDAFaceTintPassFix.dll` と `FaceGenRGBTintPassFix.dll` を同時に読み込ませないでください。
今回の作成では、既存のMO2環境へのインストール・差し替え・有効化は行っていません。

## 動作

頭の材質がFaceGenからFaceGenRGBTintへ変わった後に残る、材質と描画パス／techniqueの不一致を補正します。
SetupMaterialでFaceGen technique（feature 4）とRGBTint材質（feature 5）を検出するとRGBTint techniqueへ切り替えます。
GetRenderPassesの戻り値に含まれる古いFaceGenパスをRGBTint用へ書き換えます。
arrayQueue、renderPassList、lastRenderPassStateへの追加アクセスは行いません。
顔色そのものの変更やFaceGen全般の不具合修正ではありません。

## 起動・動作確認

通常のログ場所は `Documents/My Games/Skyrim Special Edition/SKSE/` です。GOGでは別のゲーム用フォルダになる場合があります。

- `skse64.log`: FaceGenTintPassFixの `loaded correctly` を確認。
- `FaceGenTintPassFix-<pid>.log`: `START version=0.3.4 runtime=...` を確認。
- `ACTIVE runtime=...` と `DATA_LOADED active=true`: フック設置成功。
- `TECHNIQUE_REPAIR` / `PASS_RETARGET`: 対象の不一致を検出し補正した記録。
- `INACTIVE`: フック設置失敗。

`ACTIVE`だけで描画の正しさやCTD解消までは確認できません。問題が起きていた場面で再確認してください。
不具合報告には正確な本体バージョン、SKSEバージョン、エラー全文、上記ログを添えてください。
戻す場合はゲームを終了し、本MODを無効にして旧版に戻します。

## ソースと検証記録

SourceにC++、CMake、vcpkg manifest、使用したCommonLibソーススナップショットを同梱しています。
ビルド手順は `Source/FaceGen RGBTint Pass Fix_BUILD.md`、検証記録はValidationを参照してください。

