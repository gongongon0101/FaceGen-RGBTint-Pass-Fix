# FaceGen RGBTint Pass Fix — ビルド

Windows x64、VS2022 C++ Build Tools（MSVC 19.44 / Windows SDK）、CMake 3.24以上、Ninja、vcpkgを使用します。
VSの **x64 Native Tools Command Prompt** で作業してください。

同梱の `CommonLibSSE-NG-source.zip` を展開し、そのルートを `COMMONLIB_SOURCE` に指定します。
ビルドに使用したのはローカルに存在したalandtse系CommonLibSSE-NG 7.5.1のスナップショットです。
GitメタデータがないためコミットIDは特定していません。厳密な再現には同梱スナップショットを使ってください。
圧縮ファイルのSHA256は配布物の `FaceGen RGBTint Pass Fix_SHA256.txt` に記録しています。

```bat
cmake -S Source -B build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_TOOLCHAIN_FILE=C:/path/to/vcpkg/scripts/buildsystems/vcpkg.cmake -DVCPKG_TARGET_TRIPLET=x64-windows-static-md -DCOMMONLIB_SOURCE=C:/path/to/CommonLibSSE-NG
cmake --build build --target FaceGenRGBTintPassFix -j 6
```

依存パッケージは `vcpkg.json` を参照。今回の実ビルドでは既存のvcpkgインストールを `CMAKE_PREFIX_PATH` で指定しました。
vcpkgのbaselineは固定していないため、新規取得時は依存パッケージのバージョンが変わる可能性があります。

`CMakeLists.txt` がSEとAEを有効、VRを無効に固定します。
`RelWithDebInfo` の外部ライブラリはRelease構成に対応付け、Debug CRTの混在を防止しています。
メタデータはC++側で定義しているため、`add_commonlibsse_plugin` などで重複生成しないでください。

出力は `build/FaceGenRGBTintPassFix.dll` と同名PDBです。ゲーム用の配置先は `SKSE/Plugins/`。
コンパイル成功後も、対象ゲームとSKSEでの実機確認が必要です。

## 0.3.0について

0.3.0は元と同じCommonLibスナップショットを使用して実際に再ビルドしました。SE/AE有効・VR無効は維持しています。対応ランタイムはソースのruntimes配列を参照してください。SKSEメタデータはUsesAddressLibraryと既定のAddressLibraryV5フラグを使用し、CompatibleVersionsの16枠には列挙しません。実際のLoadでもruntimes配列により判定します。

## 移植根拠

- `RE/Offsets_VTABLE.h`: Lighting Shader = SE 305261 / AE 255053、Lighting Shader Property = SE 304424 / AE 254668。
- `RE/B/BSShader.h`: SetupTechnique / RestoreTechnique / SetupMaterial はスロット2 / 3 / 4。
- `RE/B/BSShaderProperty.h`: GetRenderPasses はスロット0x2A。使用するメンバー配置はソース内のstatic_assertで検査。
- 0.2.1ではarrayQueue、renderPassList、lastRenderPassStateへのアクセスを削除。
- `RE/B/BSRenderPass.h`: passEnumは0x18、nextは0x28。
- AE 1.6.1170のデータベースで、255053 = RVA 0x1ABE4C0、254668 = RVA 0x1AB5938を確認。

これらは静的な根拠です。1.6.1170のゲーム内フック・描画を実行した結果ではありません。




## 0.3.1
同じツールチェーンで再ビルド。RaceMenu b7の局所的なvtable修復を追加しました。仮想関数の置換元はゲーム本体のRGBTint材質vtable（AE ID 254751）。対象確認と未検証事項はValidation/RaceMenu_b7_CTD_analysis.mdを参照。

0.3.2: same build procedure. Added deleting-destructor slot 0 and per-slot rollback originals. See Validation/RaceMenu_b7_CTD_followup.md.

0.3.3: same build procedure. SKSE::Init now reserves a 128-byte trampoline for the UpdatePlayerTints entry hook (SE 51521 / AE 52396). See Validation/tint-guard-check-1.6.1130.txt.

0.3.4: same build procedure. The RaceMenu 0.5.0.0-beta repair (formerly called b7) now runs on every AE runtime (REL::Module::IsAE) instead of 1.7.99/1.7.104 only; log tags renamed to RACEMENU_050BETA_*.
