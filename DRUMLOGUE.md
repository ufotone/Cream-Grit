# Cream Grit + Cream Space — v0.9.2 preview

![Cream Grit](docs/assets/cream-grit-banner.png)

[Release・ダウンロード](https://github.com/ufotone/Cream-Grit/releases/tag/v0.9.2-preview.1) · [English](#english)

## 日本語

音の質感を作るMASTERと、Wide Spaceを残すREVERBユニットを分離しました。**実機の動作・CPU負荷・聴感は未確認です。**

| ファイル | 本体スロット・コピー先 | 役割 |
|---|---|---|
| cream_grit_master.drmlgunit | MASTER / `Units/MasterFXs/` | ローファイ、ピッチ、COMP、VINYL、TAPE、パン |
| cream_grit.drmlgunit | DELAY / `Units/DelayFXs/` | ローファイ処理＋従来のテンポ同期エコー。VINYLとTAPEも搭載 |
| cream_space.drmlgunit | REVERB / `Units/ReverbFXs/` | Wide Spaceのコーラス＋モノラルエコー＋ステレオリバーブ |

### 今回の変更

- **VINYL**：仮想レコード1周（4拍）につき軽いクラックルを2回鳴らします。位置に小さなランダム差を付け、少なくとも約1.5拍は間隔を空けます。連続したサーフェスノイズはありません。
- **マスターテンポ追従**：120 BPMなら1周2秒。変更途中でも周期をリセットせず追従します。ただしSDKがFXへ渡すのはBPMで、小節頭や再生位置ではありません。シーケンサーへの位相ロックではなく周期の追従です。
- **RING**：MASTERから削除しました。DELAY版はON時15%・2 Hz（0.5秒周期）を維持します。
- **TAPE**：0〜100%、初期値OFF。0.4 Hzのワウと7 Hzのフラッターで実際に再生位置と音程を揺らします。TAPE=100のテストでは音程偏差RMS約24.8 cents、ピーク約48.5 cents。50ではRMS約12.4 centsです。音量トレモロだけの処理ではありません。
- **MASTERの空間系を分離**：内蔵エコーとリバーブを削除し、Cream Spaceへ移しました。MASTERのWide SpaceプリセットはWorn Tapeへ変更。元のWide SpaceはCream Spaceに保存しています。
- **NEON**：パラメーター平滑化を4要素並列化し、4ラインFDNのフィードバック混合にも使用。PCではスカラーへフォールバックします。

VINYLとTAPEは独立です。VINYLは入力が無音でも鳴り、LEVELで音声と一緒に調整できます。TAPEは音声の時間軸を揺らす処理で、無音からノイズを生成しません。TAPE動作時の中心遅延は約5 ms、OFF時は遅延のない完全バイパスです。ON/OFFを短くクロスフェードします。TAPEのワウ／フラッターとRINGは固定周波数で、VINYLだけが本体BPMに追従します。

### Cream Grit Mのつまみ

| 名前 | 範囲（初期値） | 説明 |
|---|---|---|
| GRIT | 0–100%（65） | 中高域のローファイ加工量 |
| CLOCK | −24–0（0） | 仮想サンプルクロック。SAMPLEの保持感にも作用 |
| BODY | 0–100%（40） | 低域の厚み・圧縮感 |
| TONE | 0–100%（55） | 加工音の明るさ |
| SPLIT | 150–1,200 Hz（350） | 低域保護の境界 |
| BITS | 6–16（12） | 量子化ビット数 |
| DRIVE | 0–100%（30） | 中高域の飽和感 |
| LEVEL | −24–＋6 dB（0） | 最終出力音量 |
| RADIO | 0–100%（10） | 入力に追従するFM風ノイズ |
| PITCH | −36–＋24半音（0） | 独立したピッチシフト |
| P-MIX | 0–100%（100） | ピッチ音への置き換え量 |
| PAN | 0–100%（0） | ランダムパンの幅 |
| TAPE | 0–100%（0） | ワウ＆フラッターの深さ |
| P-RATE | 0.1–8 Hz（1） | 次のパン位置を選ぶ速さ |
| P-WAVE | SINE / SQUARE（SINE） | パンの滑らかな移動／切り替え |
| COMP | 0–100%（0） | ステレオ連動の全帯域圧縮 |
| P-MODE | DRUM / SAMPLE（DRUM） | 従来方式／サンプラー風。CLEANなし |
| VINYL | 0–100%（0） | 4拍あたり2回の軽いクラックル（連続ノイズなし） |

P-SCOPEはHIGH固定です。PITCH=0またはP-MIX=0ならピッチ段は休止します。MASTERは18項目、DELAYは19項目。DELAYにはPAN・CHORUSはなく、ECHO・NOTE・FEEDBACKを残し、TAPEは末尾に追加しています。

### Cream Space / Wide Space

REVERBスロットでCream Spaceを選び、初期設定のWide Spaceサウンドを使用します。内蔵パートのREVERB SENDと本体のRETURN量で掛かり具合を調整してください。**ウェット専用**なので原音を追加しません。

| 名前 | 範囲（Wide Space初期値） |
|---|---|
| CHORUS | 0–100%（30） |
| ECHO | 0–100%（25） |
| NOTE | 9種類（1/8） |
| FEEDBACK | 0–85%（30） |
| REVERB | 0–100%（18） |
| R-DECAY | 0.3–8秒（1.8） |
| R-DAMP | 0–100%（60） |
| LEVEL | −24–＋6 dB（0） |
| C-RATE | 0.1–3 Hz（0.8） |
| C-DEPTH | 0–100%（50） |

エコーは本体テンポに追従し、NOTEは1/32、1/16T、1/16、1/8T、1/16D、1/8、1/4T、1/8D、1/4です。Tは三連、Dは付点。各量を0にするとその処理は休止します。R-DECAYは、MASTERから移したCream Space側では調整可能です。

元のWide Spaceの空間処理と配合を維持し、同じ入力でのウェット成分比較では最大差約1.1×10⁻⁸でした。ただし本体のSEND／RETURN経路と処理順序が変わるため、旧MASTER一体版と全体の音が完全一致するわけではありません。外部AUDIO INは本体で行き先を選ぶ方式なので、MASTERとREVERBへの同時送信や原音との混合は保証していません。基本は内蔵パートの独立したREVERB SENDで使う構成です。

### 導入時の注意

**MASTERのパラメーター位置を変更しています。旧プログラムのFX設定を控え、導入後は各パラメーターを再設定してください。** MASTERの表示名とunit IDは同じで既存版を置き換えます。Cream Spaceは別IDのREVERBユニットです。DELAYは従来のつまみ位置を維持してTAPEだけを末尾に追加しています。firmware 1.00以上、48 kHz、SDK API 2.0を前提とします。

### メモリ・検証

| ユニット | 音声バッファ | DSPオブジェクト（MSVC x64） |
|---|---:|---:|
| Cream Grit M | 34,816 bytes（34 KiB） | 35,340 bytes |
| Cream Grit DELAY | 130,820 bytes | 131,364 bytes |
| Cream Space | 117,316 bytes | 117,616 bytes |

TAPEの追加音声バッファは2,048 bytes。VINYL生成器の状態は44 bytesです。オーディオ処理中の動的メモリ確保はありません。MASTER単体は軽くなりましたが、複数ユニットを併用した本体全体のCPU／RAM余裕は未確認です。

ホスト上のDSP・API・プリセット・4入力MASTER・レベル／ピッチ／テンポ・OFF時バイパス・最大設定・再現性・ブロック長テスト、3種のARMビルドを確認。ARMエミュレーターではNEON演算・Wide Space比較・TAPEの音程変化テストが通過しました。生成コードでNEONの4レーン演算を確認しています。エミュレーターでの成功は実機の動作保証や速度測定ではありません。

## English

The MASTER texture processor and the REVERB unit preserving Wide Space are now separate. **Hardware operation, CPU headroom and listening quality are untested.**

| File | Hardware slot / destination | Role |
|---|---|---|
| cream_grit_master.drmlgunit | MASTER / `Units/MasterFXs/` | Lo-fi, pitch, COMP, VINYL, TAPE and panning |
| cream_grit.drmlgunit | DELAY / `Units/DelayFXs/` | Lo-fi with the existing tempo echo; also VINYL and TAPE |
| cream_space.drmlgunit | REVERB / `Units/ReverbFXs/` | Wide Space chorus, mono echo and stereo reverb |

### Changes

- **VINYL:** two light clicks per virtual four-beat revolution, with slight random timing variation and at least approximately 1.5 beats between events. There is no continuous surface-noise bed.
- **Master tempo:** a revolution lasts two seconds at 120 BPM. Tempo changes preserve internal cycle phase. The FX API supplies BPM, not bar position or transport location, so this follows tempo rate without phase-locking to sequencer bar heads.
- **RING:** Removed from MASTER. DELAY retains 15% / 2 Hz, a half-second period.
- **TAPE:** 0–100%, initially OFF. A 0.4 Hz wow and 7 Hz flutter move playback position and pitch. At 100, the test measures about 24.8 cents RMS and 48.5 cents peak pitch deviation; at 50, about 12.4 cents RMS. This is not just amplitude tremolo.
- **Spatial split:** MASTER no longer contains echo or reverb; Cream Space preserves those returns. MASTER's Wide Space preset becomes Worn Tape. The original Wide Space mix is retained in Cream Space.
- **NEON:** four-lane parameter smoothing and the four-line FDN feedback mix use NEON, with a scalar fallback on desktop platforms.

VINYL and TAPE are independent. VINYL runs on silence, and LEVEL controls noise together with audio. TAPE moves the audio time axis and generates no noise from silence. Its active center delay is about 5 ms; OFF is a fully transparent bypass with no delay. ON/OFF uses a short crossfade. TAPE wow/flutter and RING use fixed frequencies; only VINYL follows master BPM.

### Cream Grit M controls

| Name | Range (default) | Function |
|---|---|---|
| GRIT | 0–100% (65) | Mid/high lo-fi amount |
| CLOCK | −24–0 (0) | Virtual sample clock, also affecting SAMPLE holding |
| BODY | 0–100% (40) | Bass weight and compression |
| TONE | 0–100% (55) | Processed brightness |
| SPLIT | 150–1,200 Hz (350) | Bass-protection crossover |
| BITS | 6–16 (12) | Quantization depth |
| DRIVE | 0–100% (30) | Mid/high saturation |
| LEVEL | −24–+6 dB (0) | Final output level |
| RADIO | 0–100% (10) | Input-following FM-style noise |
| PITCH | −36–+24 semitones (0) | Independent pitch shift |
| P-MIX | 0–100% (100) | Replacement amount with shifted sound |
| PAN | 0–100% (0) | Random-pan width |
| TAPE | 0–100% (0) | Wow/flutter depth |
| P-RATE | 0.1–8 Hz (1) | Rate of choosing a new pan destination |
| P-WAVE | SINE / SQUARE (SINE) | Smooth movement / position switching |
| COMP | 0–100% (0) | Stereo-linked full-band compression |
| P-MODE | DRUM / SAMPLE (DRUM) | Original / sampler-like; no CLEAN |
| VINYL | 0–100% (0) | Two light clicks per four beats; no continuous hiss |

P-SCOPE is fixed to HIGH. PITCH=0 or P-MIX=0 suspends pitch processing. MASTER exposes 18 controls; DELAY exposes 19. DELAY has no PAN or CHORUS, retains ECHO / NOTE / FEEDBACK, and appends TAPE at the end.

### Cream Space / Wide Space

Select Cream Space in the REVERB slot and load Wide Space. Adjust each internal part's REVERB SEND and the hardware return level. It is **wet-only**, with no extra dry signal.

| Name | Range (Wide Space default) |
|---|---|
| CHORUS | 0–100% (30) |
| ECHO | 0–100% (25) |
| NOTE | 9 divisions (1/8) |
| FEEDBACK | 0–85% (30) |
| REVERB | 0–100% (18) |
| R-DECAY | 0.3–8 seconds (1.8) |
| R-DAMP | 0–100% (60) |
| LEVEL | −24–+6 dB (0) |
| C-RATE | 0.1–3 Hz (0.8) |
| C-DEPTH | 0–100% (50) |

Echo follows master tempo. NOTE divisions are 1/32, 1/16T, 1/16, 1/8T, 1/16D, 1/8, 1/4T, 1/8D and 1/4; T means triplet and D dotted. A zero effect amount suspends that processing. R-DECAY is adjustable again in the separate Cream Space unit.

The original Wide Space spatial algorithms and mix are preserved: the same-input wet-return comparison has about 1.1×10⁻⁸ maximum error. Hardware send/return routing and processing order differ, so the overall result is not guaranteed identical to the old integrated MASTER preset. AUDIO IN selects a routing destination; simultaneous MASTER/REVERB feeding and dry mixing are not guaranteed. The basic supported arrangement uses internal parts' independent REVERB SEND controls.

### Installation cautions

**MASTER parameter positions have changed. Record old FX settings, configure the parameters again after installation.** MASTER keeps its existing name and unit ID and replaces the previous edition. Cream Space is a separate REVERB unit with its own ID. DELAY keeps previous control positions and only appends TAPE. Requires firmware 1.00+, 48 kHz and SDK API 2.0.

### Memory and validation

| Unit | Audio buffers | DSP object (MSVC x64) |
|---|---:|---:|
| Cream Grit M | 34,816 bytes (34 KiB) | 35,340 bytes |
| Cream Grit DELAY | 130,820 bytes | 131,364 bytes |
| Cream Space | 117,316 bytes | 117,616 bytes |

TAPE adds a 2,048-byte audio buffer; VINYL holds 44 bytes of state. Audio processing performs no dynamic allocation. MASTER alone is smaller, but combined hardware CPU/RAM headroom across multiple units is unverified.

Validation covers host DSP/API/presets, four-input MASTER, levels/pitch/tempo, OFF bypass, extreme settings, repeatable reset, callback-size independence and all three ARM builds. ARM emulation passes NEON arithmetic, Wide Space comparison and TAPE pitch-motion tests. Generated code contains four-lane NEON instructions. Emulation is not hardware verification or a speed benchmark.

## 0.9.1 / Cream Space 0.1.1

日本語：drumlogueファームウェアとの互換性のため、全3ユニットでプリセット数を0にし、PRESETページの表示を無効にしました。起動時の初期値と音作り用のパラメーターは維持しています。MASTERの未使用Reverbパラメーターと関連宣言を削除し、Reverb実装をCream Space専用に分離しました。MASTERの20個の表示パラメーターの順序は0.9.0と同じです。

English: All three units now advertise zero presets to disable the PRESET page for drumlogue firmware compatibility. Startup defaults and sound controls are retained. Unused MASTER reverb parameters and declarations are removed; the reverb implementation now belongs exclusively to Cream Space. MASTER retains the same 20 visible parameter positions as 0.9.0.

## 0.9.2

日本語：MASTERからCHORUS・RINGの表示、処理、専用状態・コーラス音声バッファを削除しました。MASTERは18項目で、CHORUS以降の位置が変わります。旧FX設定を控えて導入後に再設定してください。DELAY版のRINGとCream Spaceのコーラスは維持します。MASTER・DELAY共通のVINYLは連続した「サー」というノイズを廃止し、4拍あたり2回の軽いクラックルだけに変更。タイミングに小さな揺れを残します。BPM追従であり、小節頭への同期ではありません。VINYL量は0でOFF、上げるとクリック音量が増えます。

English: MASTER removes the CHORUS and RING controls, processing, dedicated state and chorus audio buffer. It now has 18 controls; positions after CHORUS have shifted. Record existing FX settings and configure again after installation. DELAY retains RING, and Cream Space retains chorus. VINYL in both MASTER and DELAY now contains only two light clicks per four beats, with slight timing variation and no continuous hiss. Rate follows BPM without locking to bar starts. VINYL amount controls click level; zero is OFF.

TAPE（MASTER・DELAY）：揺れ幅を従来の4倍に拡張しました。新しい10%は従来の40%相当。100%の測定値は約24.8セントRMS・最大約48.5セントで、よれたテープのような強い音程変動になります。0は遅延なしのバイパスです。

TAPE (MASTER and DELAY): pitch-wander depth is now four times the previous range. New 10% matches old 40%. At 100%, measured motion is about 24.8 cents RMS / 48.5 cents peak for a strongly worn-tape sound. Zero remains a delay-free bypass.
