# Cream Grit drumlogue — VINYL preview (historical v0.8)

![Cream Grit — lo-fi audio effect](docs/assets/cream-grit-banner.png)

[Release / ダウンロード](https://github.com/ufotone/Cream-Grit/releases/tag/v0.9.2-preview.1) · [現行3ユニットのガイド](DRUMLOGUE.md) · [English](#english) · [v0.7の基本機能](BACKPORT.md)

現行0.9.2では連続サーフェスノイズを削除し、BPM追従で4拍あたり軽いクリック2回へ変更しました。以下は旧版の記録です。現行仕様は[DRUMLOGUE.md](DRUMLOGUE.md)を参照してください。

Current 0.9.2 removes the continuous surface bed and produces two light BPM-following clicks per four beats. The text below documents the older release; see [DRUMLOGUE.md](DRUMLOGUE.md#english) for current behavior.

## 日本語

drumlogue版に、レコードのサーフェスノイズとランダムな小さなクラックル（チリチリ音）を加える **VINYL** を追加しました。MASTER版・DELAY版の両方で利用できます。**実機の動作・負荷・聴感は未確認の試作版です。**

| 項目 | 内容 |
|---|---|
| VINYL | 0〜100%、初期値0（OFF） |
| 音 | 薄いサーフェスノイズ＋ランダムな短いチリチリ音 |
| 動作 | 入力音量から独立。無音時にも鳴ります |
| 配置 | 各エフェクトの後、LEVELと出力リミッターの前 |
| 音量調整 | VINYLでノイズ量、LEVELで音声とノイズをまとめて調整 |
| OFF | 短くフェードし、完全な0になって生成を休止 |

これは録音されたレコード音の再生ではなく、軽いフィルターと乱数で作る手続き的なノイズです。ピッチの揺れは再現しません。既存のRADIOは入力に追従するFM風ノイズで、VINYLとは独立しています。VINYLのON/OFFでRADIOの乱数列は変わりません。

最初はVINYLを50前後から試してください。小さい値で細かく調整できるよう、量には二乗カーブを使っています。25はごく薄く、50は薄い質感、100はノイズを強調する方向です。入力やLEVELによって聴こえ方は変わります。MASTERでは無音時にも鳴り、DELAY版では入力のSENDが0でもFXリターンを開いているとノイズが聴こえます。

初期状態と既存の内蔵プリセットはすべてVINYL=0です。v0.9ではMASTERの空間系をCream Spaceへ分離したため、MASTERのパラメーター位置は変更されています。旧プログラムではFXプリセットを読み直してください。MASTERは20項目、DELAYは19項目になりました。旧プログラムから呼び出す場合も、最初にVINYLの値を確認してください。v0.6以前からの変更は[逆移植ガイド](BACKPORT.md)を参照してください。

### テンポ同期とクラックルの頻度（v0.9.0）

1小節（4拍）を仮想レコード1周として、1周に最大2回の発音機会を置きます。それぞれ75%の確率で発音し、位置にも小さなランダム差を付けるため、平均は1周約1.5回です。隣り合う発音機会の間には最低約1.5拍を確保し、密集したぷつぷつ音を抑えます。サーフェスノイズは連続のままです。

120 BPMなら1周2秒、90 BPMなら約2.67秒。テンポ変更には周期の途中から追従します。SDKのFX側が受け取るのはBPMであり、シーケンサーの小節頭・再生位置は受け取らないため、これは周期のテンポ追従です。再生開始や小節頭への位相ロックではありません。VINYLの再有効化やFX resetでは内部周期を開始し直します。

### ゆっくり薄いRING（v0.9.0）

RINGはON/OFFのまま、ON時を15%・2 Hz（0.5秒周期）に変更しました。前版の50%・230 Hzよりゆっくり薄い揺れです。低周波で揺れが打ち消されないよう、平均音量補正の追従を500 msへ遅くしています。正弦波による確認では、揺れの深さ約14.9%、平均ゲイン約0.995でした。RINGは固定周波数で、VINYLの小節周期とは別です。VST版の設定は変更していません。

### 導入

- `cream_grit_master.drmlgunit` → `Units/MasterFXs/`
- `cream_grit.drmlgunit` → `Units/DelayFXs/`
- 本体の表示名・unit IDは従来と同じで、同じスロットの既存版を置き換えます。使用していた版を控えてから入れ替えてください。
- firmware 1.00以上、48 kHz、SDK API 2.0を前提とします。

### 負荷と確認内容

ノイズ生成器の状態は60 bytes（MSVC x64測定）。MASTER全体の構成・メモリについては現行ガイドを参照してください。VINYL自体は音声バッファやサンプル素材を使いません。オーディオ処理中の動的メモリ確保はありません。VINYL=0では乱数・フィルターの生成処理を休止します。公開パラメーター上限24項目以内です。実機CPUの余裕を保証するものではありません。

確認内容：デジタル無音と原音のOFF時保持、ノイズ量の単調増加、30〜300 BPMと小数テンポでの頻度・周期・テンポ変更追従、最大値の有限性・ピーク・DC成分、クラックル成分、ステレオ、ブロック長独立性、resetの再現性、インプレース処理、LEVEL追従、OFF後の完全休止、RADIOへの非干渉、UIの範囲制限とプリセット初期値。既存のDSP・API・空間系・VST比較テストも実行します。

テスト信号でのVINYL単独出力は、25 / 50 / 100でそれぞれ約−71.4 / −59.3 / −47.3 dBFS RMS、100でピーク約0.0203、平均約0.0000004でした。これはLEVEL=0 dB、4秒間の固定テストの測定値で、実機での聴感評価ではありません。

## English

Adds **VINYL**, a layer of record surface noise and small random crackles, to both the drumlogue MASTER and DELAY editions. **Hardware operation, load and listening quality remain untested; this is a preview.**

| Control | Behavior |
|---|---|
| VINYL | 0–100%; defaults to 0 (OFF) |
| Sound | Quiet surface noise plus random short dust crackles |
| Activity | Independent of input level; also audible on silence |
| Position | After the effects, before LEVEL and the output limiter |
| Level | VINYL adjusts noise amount; LEVEL adjusts audio and noise together |
| OFF | A short fade reaches exact zero and suspends generation |

This is lightweight procedural noise made with filters and random numbers, not playback of a record-noise sample. It does not model wow/flutter. RADIO remains the separate input-following FM-style noise layer. Toggling VINYL does not change RADIO's random sequence.

Start around VINYL=50. A squared amount curve allows finer adjustment at low settings: 25 is very subtle, 50 adds a light texture, and 100 emphasizes the noise. Audibility depends on the input and LEVEL. MASTER produces noise on silence; the DELAY edition can produce noise with input SEND at zero while its FX return is open.

VINYL defaults to zero in all built-in presets. The v0.9 spatial split changes MASTER control positions; reload an FX preset for old programs. MASTER now exposes 20 controls and DELAY 19. Check VINYL's value when recalling an older program. For changes from v0.6 and earlier, see the [backport guide](BACKPORT.md#english).

### Tempo-following sparse crackles (v0.9.0)

One virtual record revolution is one four-beat bar, with at most two event opportunities. Each fires with 75% probability and a small random position offset, averaging about 1.5 events per revolution. Adjacent opportunities are at least approximately 1.5 beats apart, avoiding dense clusters. The surface-noise bed stays continuous.

At 120 BPM, a revolution lasts two seconds; at 90 BPM, about 2.67 seconds. Tempo changes are followed without restarting the current cycle. The FX API supplies BPM, not the sequencer's bar position or transport location, so this is tempo-rate following, not phase lock to playback start or bar heads. Re-enabling VINYL or resetting the FX starts a new internal cycle.

### Slower, subtler RING (v0.9.0)

RING remains ON/OFF, but ON now selects 15% and 2 Hz (a half-second cycle), replacing 50% and 230 Hz. Mean-level compensation follows over 500 ms at low frequencies so it does not cancel the desired slow movement. On the sine-wave test, depth is about 14.9% and mean gain about 0.995. RING has a fixed frequency, separate from VINYL's bar cycle. VST settings are unchanged.

### Installation

- `cream_grit_master.drmlgunit` → `Units/MasterFXs/`
- `cream_grit.drmlgunit` → `Units/DelayFXs/`
- Display names and unit IDs are unchanged; each replaces the previous edition in the same slot. Keep a copy of the version you were using.
- Requires firmware 1.00+, 48 kHz and SDK API 2.0.

### Load and validation

The noise generator holds 60 bytes of state on MSVC x64. See the current guide for the complete MASTER architecture and memory totals. VINYL itself uses no audio buffers or sample assets and performs no dynamic allocation during processing. VINYL=0 suspends the random/filter generation. Exposed controls remain within the SDK limit of 24. These facts do not establish hardware CPU headroom.

Checks cover digital silence and unity audio with VINYL off; monotonically increasing amount; density/cycle/live-tempo tracking at 30–300 BPM including fractional tempo; finite maximum output, peaks and DC; crackle content; stereo behavior; callback-size independence; repeatable reset; in-place processing; LEVEL tracking; exact suspension after fading off; RADIO independence; UI clamping; and preset defaults. Existing DSP, API, spatial and VST-comparison tests are also run.

On the fixed four-second test at LEVEL=0 dB, isolated VINYL output at 25 / 50 / 100 measures approximately −71.4 / −59.3 / −47.3 dBFS RMS. At 100, peak is approximately 0.0203 and mean approximately 0.0000004. These measurements are not hardware listening results.
