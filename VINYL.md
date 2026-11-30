# Cream Grit drumlogue — VINYL preview

![Cream Grit — lo-fi audio effect](docs/assets/cream-grit-banner.png)

[Release / ダウンロード](https://github.com/ufotone/Cream-Grit/releases/tag/v0.8.0-preview.1) · [English](#english) · [v0.7の基本機能](BACKPORT.md)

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

これは録音されたレコード音の再生ではなく、軽いフィルターと乱数で作る手続き的なノイズです。ピッチの揺れやレコードの回転周期を再現する機能ではありません。既存のRADIOは入力に追従するFM風ノイズで、VINYLとは独立しています。VINYLのON/OFFでRADIOの乱数列は変わりません。

最初はVINYLを50前後から試してください。小さい値で細かく調整できるよう、量には二乗カーブを使っています。25はごく薄く、50は薄い質感、100はノイズを強調する方向です。入力やLEVELによって聴こえ方は変わります。MASTERでは無音時にも鳴り、DELAY版では入力のSENDが0でもFXリターンを開いているとノイズが聴こえます。

初期状態と既存の内蔵プリセットはすべてVINYL=0です。VINYLは末尾に追加し、v0.7.0-preview.1の既存パラメーターの位置は変更していません。MASTERは24項目、DELAYは18項目になりました。旧プログラムから呼び出す場合も、最初にVINYLの値を確認してください。v0.6以前からの変更は[逆移植ガイド](BACKPORT.md)を参照してください。

### 導入

- `cream_grit_master.drmlgunit` → `Units/MasterFXs/`
- `cream_grit.drmlgunit` → `Units/DelayFXs/`
- 本体の表示名・unit IDは従来と同じで、同じスロットの既存版を置き換えます。使用していた版を控えてから入れ替えてください。
- firmware 1.00以上、48 kHz、SDK API 2.0を前提とします。

### 負荷と確認内容

ノイズ生成器の状態は36 bytes（MSVC x64測定）。パラメーター用の状態を含め、DSP全体では前版から44 bytes増加しています。音声バッファやサンプル素材の追加、オーディオ処理中の動的メモリ確保はありません。VINYL=0では乱数・フィルターの生成処理を休止します。公開パラメーター上限24項目以内です。実機CPUの余裕を保証するものではありません。

確認内容：デジタル無音と原音のOFF時保持、ノイズ量の単調増加、最大値の有限性・ピーク・DC成分、クラックル成分、ステレオ、ブロック長独立性、resetの再現性、インプレース処理、LEVEL追従、OFF後の完全休止、RADIOへの非干渉、UIの範囲制限とプリセット初期値。既存のDSP・API・空間系・VST比較テストも実行します。

テスト信号でのVINYL単独出力は、25 / 50 / 100でそれぞれ約−70.8 / −58.8 / −46.7 dBFS RMS、100でピーク約0.084、平均約−0.000012でした。これはLEVEL=0 dB、4秒間の固定テストの測定値で、実機での聴感評価ではありません。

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

This is lightweight procedural noise made with filters and random numbers, not playback of a record-noise sample. It does not model wow/flutter or a record's rotation cycle. RADIO remains the separate input-following FM-style noise layer. Toggling VINYL does not change RADIO's random sequence.

Start around VINYL=50. A squared amount curve allows finer adjustment at low settings: 25 is very subtle, 50 adds a light texture, and 100 emphasizes the noise. Audibility depends on the input and LEVEL. MASTER produces noise on silence; the DELAY edition can produce noise with input SEND at zero while its FX return is open.

VINYL defaults to zero in all built-in presets. It is appended at the end without moving any v0.7.0-preview.1 control indices. MASTER now exposes 24 controls and DELAY 18. Check VINYL's value when recalling an older program. For changes from v0.6 and earlier, see the [backport guide](BACKPORT.md#english).

### Installation

- `cream_grit_master.drmlgunit` → `Units/MasterFXs/`
- `cream_grit.drmlgunit` → `Units/DelayFXs/`
- Display names and unit IDs are unchanged; each replaces the previous edition in the same slot. Keep a copy of the version you were using.
- Requires firmware 1.00+, 48 kHz and SDK API 2.0.

### Load and validation

The noise generator holds 36 bytes of state on MSVC x64. Including parameter state, the full DSP object grows by 44 bytes from the previous edition. It adds no audio buffers, sample assets or dynamic allocation during audio processing. VINYL=0 suspends the random/filter generation. Exposed controls remain within the SDK limit of 24. These facts do not establish hardware CPU headroom.

Checks cover digital silence and unity audio with VINYL off; monotonically increasing amount; finite maximum output, peaks and DC; crackle content; stereo behavior; callback-size independence; repeatable reset; in-place processing; LEVEL tracking; exact suspension after fading off; RADIO independence; UI clamping; and preset defaults. Existing DSP, API, spatial and VST-comparison tests are also run.

On the fixed four-second test at LEVEL=0 dB, isolated VINYL output at 25 / 50 / 100 measures approximately −70.8 / −58.8 / −46.7 dBFS RMS. At 100, peak is approximately 0.084 and mean approximately −0.000012. These measurements are not hardware listening results.
