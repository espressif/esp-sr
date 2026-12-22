声学回声消除 (AEC)
====================

:link_to_translation:`en:[English]`

概述
----

ESP-SR AEC（Acoustic Echo Cancellation）模块提供高性能声学回声消除功能，可有效消除扬声器播放声音在麦克风中的回声，广泛应用于语音唤醒、语音通话、全双工人机交互等场景。

``AEC_MODE_SR_\*``\ （语音识别）和 ``AEC_MODE_VOIP_\*``\ （语音通话，VC）在本版本仍可运行，并将在 V3.1 移除。新产品请使用 FD、DRAEC 或 AECNET。

.. list-table::
   :header-rows: 1
   :widths: 22 32 46

   * - 应用场景
     - 模式
     - 说明
   * - 全双工对话 (FD)
     - ``AEC_MODE_FD_LOW_COST``, ``AEC_MODE_FD_HIGH_PERF``
     - 线性滤波加非线性残留回声抑制。全双工对话的默认选择。
   * - 远场 (DRAEC)
     - ``AEC_MODE_DR_LOW_COST``, ``AEC_MODE_DR_HIGH_PERF``
     - 单麦或多麦线性回声消除与去混响（不含非线性处理）。``AFE_TYPE_FAR_FIELD`` 和 ``AFE_TYPE_MIMO`` 选用这组 AEC，建议配合 AECNET1 或 BSS 使用。
   * - 残留回声，神经网络 (AECNET1)
     - ``AEC_MODE_AECNET1``
     - 先由 DRAEC 做线性消除，再用神经网络抑制剩余回声并自带降噪能力。播放声较大、DRAEC 之后仍能听到回声时使用。
   * - 语音识别 (SR)
     - ``AEC_MODE_SR_LOW_COST``, ``AEC_MODE_SR_HIGH_PERF``
     - 用于唤醒词识别的线性 AEC。**不再支持，会在后续 v3.1 版本后删除**，请改用 FD。
   * - 语音通话 (VC)
     - ``AEC_MODE_VOIP_LOW_COST``, ``AEC_MODE_VOIP_HIGH_PERF``
     - 8 kHz / 16 kHz 通话 AEC。**不再支持，会在后续 v3.1 版本后删除**，请改用 FD。

.. note::

   一般全双工产品使用 ``AEC_MODE_FD_LOW_COST``。
   DR AEC（DRAEC）是纯线性 AEC，不包含非线性处理，不适合单独使用；建议配合 **AECNET1**\ （``AFE_TYPE_FAR_FIELD``）或 **BSS**\ （``AFE_TYPE_MIMO``）一起使用。

音频测试
--------

以下示例基于同一组远端与近端录音（16 kHz、单声道、16-bit PCM），在未开启其他前端算法的条件下对比 **FD AEC**、**DR AEC** 与 **AECNET1** 的回声消除效果。

.. note::

   **DR AEC**\ （``AEC_MODE_DR_LOW_COST`` / ``AEC_MODE_DR_HIGH_PERF``）是一种\ **线性 AEC（linear AEC）**\ ，不包含非线性处理（NLP），不适合单独使用。建议配合 **AECNET1**\ （``AFE_TYPE_FAR_FIELD``）或 **BSS**\ （``AFE_TYPE_MIMO``）一起使用。

.. only:: html

   .. raw:: html

      <style>
      .aec-demo-hint {
        font-size: 0.9em;
        color: #5c6b7a;
        margin: 0 0 12px 0;
      }
      .aec-demo-list {
        display: flex;
        flex-direction: column;
        gap: 14px;
        margin: 12px 0 20px 0;
      }
      .aec-audio-card {
        border: 1px solid #d9dee5;
        border-radius: 8px;
        background: #fafbfc;
        padding: 12px 14px 10px 14px;
      }
      .aec-card-header {
        display: flex;
        flex-wrap: wrap;
        align-items: baseline;
        justify-content: space-between;
        gap: 8px;
        margin-bottom: 8px;
      }
      .aec-card-title {
        font-weight: 600;
        color: #172b4d;
        font-size: 0.98em;
      }
      .aec-card-desc {
        color: #4b5563;
        font-size: 0.88em;
        margin-left: 8px;
      }
      .aec-card-dl {
        font-size: 0.84em;
        white-space: nowrap;
      }
      .aec-spec-row {
        display: flex;
        align-items: stretch;
        gap: 6px;
      }
      .aec-spec-yaxis {
        display: flex;
        flex-direction: column;
        justify-content: space-between;
        font-family: monospace;
        font-size: 10px;
        line-height: 1;
        color: #667085;
        text-align: right;
        min-width: 34px;
        padding: 2px 0;
        user-select: none;
      }
      .aec-spec-main {
        flex: 1 1 auto;
        min-width: 0;
      }
      .aec-spec-viewport {
        position: relative;
        width: 100%;
        height: 92px;
        border-radius: 4px;
        overflow: hidden;
        cursor: pointer;
        background: #0b0712;
        user-select: none;
      }
      .aec-spec-viewport img {
        display: block;
        width: 100%;
        height: 100%;
        object-fit: fill;
        pointer-events: none;
        margin: 0 !important;
        max-width: none !important;
      }
      .aec-playhead {
        position: absolute;
        top: 0;
        bottom: 0;
        left: 0%;
        width: 2px;
        background: #38bdf8;
        box-shadow: 0 0 4px rgba(56, 189, 248, 0.95);
        pointer-events: none;
        opacity: 0;
        transform: translateX(-1px);
      }
      .aec-playhead.is-active {
        opacity: 1;
      }
      .aec-hoverline {
        position: absolute;
        top: 0;
        bottom: 0;
        left: 0%;
        width: 1px;
        border-left: 1px dashed rgba(255, 255, 255, 0.8);
        pointer-events: none;
        opacity: 0;
      }
      .aec-hover-time {
        position: absolute;
        top: 4px;
        left: 0%;
        transform: translateX(-50%);
        background: rgba(15, 23, 42, 0.85);
        color: #f8fafc;
        font-family: monospace;
        font-size: 10px;
        padding: 1px 5px;
        border-radius: 3px;
        pointer-events: none;
        opacity: 0;
        white-space: nowrap;
      }
      .aec-spec-viewport:hover .aec-hoverline,
      .aec-spec-viewport:hover .aec-hover-time {
        opacity: 1;
      }
      .aec-spec-xaxis {
        position: relative;
        height: 15px;
        margin-top: 3px;
        font-family: monospace;
        font-size: 10px;
        color: #667085;
        user-select: none;
      }
      .aec-spec-xaxis span {
        position: absolute;
        top: 0;
        transform: translateX(-50%);
      }
      .aec-spec-xaxis span:first-child {
        transform: translateX(0);
      }
      .aec-card-audio {
        width: 100%;
        height: 36px;
        margin-top: 6px;
        display: block;
      }
      </style>

      <p class="aec-demo-hint">点击频谱图任意位置可直接跳转并播放。所有频谱图采用统一频率范围（0–8 kHz）与幅度色标（−95 至 −20 dBFS）。</p>

      <div class="aec-demo-list" id="aec-demo-list">
        <div class="aec-audio-card" data-duration="53.246">
          <div class="aec-card-header">
            <div><span class="aec-card-title">远端参考信号</span><span class="aec-card-desc">扬声器播放参考信号（<code>aec_in_far.wav</code>）</span></div>
            <a class="aec-card-dl" href="../_static/aec_in_far.wav" download="aec_in_far.wav">下载 WAV</a>
          </div>
          <div class="aec-spec-row">
            <div class="aec-spec-yaxis"><span>8 kHz</span><span>4 kHz</span><span>0 kHz</span></div>
            <div class="aec-spec-main">
              <div class="aec-spec-viewport" title="点击跳转并播放">
                <img src="../_static/aec_spec_in_far.png" alt="aec_in_far.wav 频谱图" draggable="false" />
                <div class="aec-playhead"></div>
                <div class="aec-hoverline"></div>
                <div class="aec-hover-time">0:00.0</div>
              </div>
              <div class="aec-spec-xaxis">
                <span style="left:0%">0s</span><span style="left:18.78%">10s</span><span style="left:37.56%">20s</span><span style="left:56.34%">30s</span><span style="left:75.12%">40s</span><span style="left:93.90%">50s</span>
              </div>
            </div>
          </div>
          <audio class="aec-card-audio" controls preload="none" src="../_static/aec_in_far.wav"></audio>
        </div>

        <div class="aec-audio-card" data-duration="53.246">
          <div class="aec-card-header">
            <div><span class="aec-card-title">近端麦克风信号</span><span class="aec-card-desc">麦克风采集含回声的信号（<code>aec_in_near.wav</code>）</span></div>
            <a class="aec-card-dl" href="../_static/aec_in_near.wav" download="aec_in_near.wav">下载 WAV</a>
          </div>
          <div class="aec-spec-row">
            <div class="aec-spec-yaxis"><span>8 kHz</span><span>4 kHz</span><span>0 kHz</span></div>
            <div class="aec-spec-main">
              <div class="aec-spec-viewport" title="点击跳转并播放">
                <img src="../_static/aec_spec_in_near.png" alt="aec_in_near.wav 频谱图" draggable="false" />
                <div class="aec-playhead"></div>
                <div class="aec-hoverline"></div>
                <div class="aec-hover-time">0:00.0</div>
              </div>
              <div class="aec-spec-xaxis">
                <span style="left:0%">0s</span><span style="left:18.78%">10s</span><span style="left:37.56%">20s</span><span style="left:56.34%">30s</span><span style="left:75.12%">40s</span><span style="left:93.90%">50s</span>
              </div>
            </div>
          </div>
          <audio class="aec-card-audio" controls preload="none" src="../_static/aec_in_near.wav"></audio>
        </div>

        <div class="aec-audio-card" data-duration="53.216">
          <div class="aec-card-header">
            <div><span class="aec-card-title">FD AEC</span><span class="aec-card-desc">全双工 AEC 输出结果（<code>aec_test_fd.wav</code>）</span></div>
            <a class="aec-card-dl" href="../_static/aec_test_fd.wav" download="aec_test_fd.wav">下载 WAV</a>
          </div>
          <div class="aec-spec-row">
            <div class="aec-spec-yaxis"><span>8 kHz</span><span>4 kHz</span><span>0 kHz</span></div>
            <div class="aec-spec-main">
              <div class="aec-spec-viewport" title="点击跳转并播放">
                <img src="../_static/aec_spec_fd.png" alt="aec_test_fd.wav 频谱图" draggable="false" />
                <div class="aec-playhead"></div>
                <div class="aec-hoverline"></div>
                <div class="aec-hover-time">0:00.0</div>
              </div>
              <div class="aec-spec-xaxis">
                <span style="left:0%">0s</span><span style="left:18.79%">10s</span><span style="left:37.58%">20s</span><span style="left:56.37%">30s</span><span style="left:75.17%">40s</span><span style="left:93.96%">50s</span>
              </div>
            </div>
          </div>
          <audio class="aec-card-audio" controls preload="none" src="../_static/aec_test_fd.wav"></audio>
        </div>

        <div class="aec-audio-card" data-duration="53.216">
          <div class="aec-card-header">
            <div><span class="aec-card-title">DR AEC</span><span class="aec-card-desc">去混响线性 AEC 输出结果（<code>aec_test_dr.wav</code>）</span></div>
            <a class="aec-card-dl" href="../_static/aec_test_dr.wav" download="aec_test_dr.wav">下载 WAV</a>
          </div>
          <div class="aec-spec-row">
            <div class="aec-spec-yaxis"><span>8 kHz</span><span>4 kHz</span><span>0 kHz</span></div>
            <div class="aec-spec-main">
              <div class="aec-spec-viewport" title="点击跳转并播放">
                <img src="../_static/aec_spec_dr.png" alt="aec_test_dr.wav 频谱图" draggable="false" />
                <div class="aec-playhead"></div>
                <div class="aec-hoverline"></div>
                <div class="aec-hover-time">0:00.0</div>
              </div>
              <div class="aec-spec-xaxis">
                <span style="left:0%">0s</span><span style="left:18.79%">10s</span><span style="left:37.58%">20s</span><span style="left:56.37%">30s</span><span style="left:75.17%">40s</span><span style="left:93.96%">50s</span>
              </div>
            </div>
          </div>
          <audio class="aec-card-audio" controls preload="none" src="../_static/aec_test_dr.wav"></audio>
        </div>

        <div class="aec-audio-card" data-duration="53.184">
          <div class="aec-card-header">
            <div><span class="aec-card-title">AECNET1</span><span class="aec-card-desc">DR AEC + 神经网络掩码输出结果（<code>aec_aecnet1.wav</code>）</span></div>
            <a class="aec-card-dl" href="../_static/aec_aecnet1.wav" download="aec_aecnet1.wav">下载 WAV</a>
          </div>
          <div class="aec-spec-row">
            <div class="aec-spec-yaxis"><span>8 kHz</span><span>4 kHz</span><span>0 kHz</span></div>
            <div class="aec-spec-main">
              <div class="aec-spec-viewport" title="点击跳转并播放">
                <img src="../_static/aec_spec_aecnet1.png" alt="aec_aecnet1.wav 频谱图" draggable="false" />
                <div class="aec-playhead"></div>
                <div class="aec-hoverline"></div>
                <div class="aec-hover-time">0:00.0</div>
              </div>
              <div class="aec-spec-xaxis">
                <span style="left:0%">0s</span><span style="left:18.80%">10s</span><span style="left:37.61%">20s</span><span style="left:56.41%">30s</span><span style="left:75.21%">40s</span><span style="left:94.01%">50s</span>
              </div>
            </div>
          </div>
          <audio class="aec-card-audio" controls preload="none" src="../_static/aec_aecnet1.wav"></audio>
        </div>
      </div>

      <script>
      (function () {
        var root = document.getElementById("aec-demo-list");
        if (!root) return;
        var cards = Array.prototype.slice.call(root.querySelectorAll(".aec-audio-card"));
        var audios = cards.map(function (c) { return c.querySelector("audio"); });

        function fmtTime(sec) {
          var m = Math.floor(sec / 60);
          var s = sec - m * 60;
          return m + ":" + (s < 10 ? "0" : "") + s.toFixed(1);
        }

        cards.forEach(function (card) {
          var audio = card.querySelector("audio");
          var viewport = card.querySelector(".aec-spec-viewport");
          var playhead = card.querySelector(".aec-playhead");
          var hoverline = card.querySelector(".aec-hoverline");
          var hoverTime = card.querySelector(".aec-hover-time");
          var fallbackDur = parseFloat(card.getAttribute("data-duration")) || 0;
          var pendingRatio = null;
          var rafId = null;

          function getDur() {
            return (Number.isFinite(audio.duration) && audio.duration > 0) ? audio.duration : fallbackDur;
          }

          function syncPlayhead() {
            var dur = getDur();
            if (dur > 0) {
              var pct = Math.max(0, Math.min(100, (audio.currentTime / dur) * 100));
              playhead.style.left = pct.toFixed(3) + "%";
              playhead.classList.add("is-active");
            }
          }

          function tick() {
            syncPlayhead();
            if (!audio.paused && !audio.ended) {
              rafId = window.requestAnimationFrame(tick);
            } else {
              rafId = null;
            }
          }

          audio.addEventListener("play", function () {
            audios.forEach(function (other) {
              if (other !== audio && !other.paused) {
                other.pause();
              }
            });
            if (!rafId) rafId = window.requestAnimationFrame(tick);
          });

          audio.addEventListener("pause", function () {
            if (rafId) {
              window.cancelAnimationFrame(rafId);
              rafId = null;
            }
            syncPlayhead();
          });

          audio.addEventListener("timeupdate", syncPlayhead);
          audio.addEventListener("seeked", syncPlayhead);
          audio.addEventListener("ended", function () {
            if (rafId) {
              window.cancelAnimationFrame(rafId);
              rafId = null;
            }
            syncPlayhead();
          });

          audio.addEventListener("loadedmetadata", function () {
            if (pendingRatio !== null && Number.isFinite(audio.duration) && audio.duration > 0) {
              audio.currentTime = pendingRatio * audio.duration;
              pendingRatio = null;
              syncPlayhead();
              audio.play().catch(function () {});
            }
          });

          viewport.addEventListener("mousemove", function (e) {
            var rect = viewport.getBoundingClientRect();
            if (rect.width <= 0) return;
            var ratio = Math.max(0, Math.min(1, (e.clientX - rect.left) / rect.width));
            var pct = ratio * 100;
            hoverline.style.left = pct.toFixed(3) + "%";
            hoverTime.style.left = Math.max(5, Math.min(95, pct)).toFixed(3) + "%";
            hoverTime.textContent = fmtTime(ratio * getDur());
          });

          viewport.addEventListener("click", function (e) {
            var rect = viewport.getBoundingClientRect();
            if (rect.width <= 0) return;
            var ratio = Math.max(0, Math.min(1, (e.clientX - rect.left) / rect.width));
            if (Number.isFinite(audio.duration) && audio.duration > 0) {
              audio.currentTime = ratio * audio.duration;
              syncPlayhead();
              audio.play().catch(function () {});
            } else {
              pendingRatio = ratio;
              playhead.style.left = (ratio * 100).toFixed(3) + "%";
              playhead.classList.add("is-active");
              audio.load();
            }
          });
        });
      })();
      </script>

.. only:: latex

   .. list-table::
      :header-rows: 1
      :widths: 30 70

      * - 文件名
        - 说明
      * - :download:`aec_in_far.wav <../../_static/aec_in_far.wav>`
        - 远端信号（扬声器播放参考信号）
      * - :download:`aec_in_near.wav <../../_static/aec_in_near.wav>`
        - 近端信号（麦克风采集含回声的信号）
      * - :download:`aec_test_fd.wav <../../_static/aec_test_fd.wav>`
        - FD AEC 输出音频
      * - :download:`aec_test_dr.wav <../../_static/aec_test_dr.wav>`
        - DR AEC 输出音频
      * - :download:`aec_aecnet1.wav <../../_static/aec_aecnet1.wav>`
        - AECNET1 输出音频


使用方式
--------

AEC 模块提供两种集成方式：

方式一：直接调用 AEC API
^^^^^^^^^^^^^^^^^^^^^^^^

适用于需要对 AEC 模块进行细粒度控制的场景。头文件为 :project_file:`include/esp32s3/esp_aec.h`。

**基本流程：**

1. **创建 AEC 实例**

   .. code-block:: c

      #include "esp_aec.h"

      aec_handle_t *aec = aec_create(
          16000,              // 采样率 (Hz)，目前仅支持 16000
          4,                  // 滤波器长度，推荐值 4，数值越大资源消耗越多
          1,                  // 麦克风通道数
          AEC_MODE_FD_LOW_COST // 工作模式。SR 和 VC 将在 V3.1 移除。
      );

   或使用高级配置：

   .. code-block:: c

      aec_config_t config = {
          .mic_num       = 1,
          .ref_num       = 1,
          .out_num       = 1,
          .filter_length = 4,
          .sample_rate   = 16000,
          .caps          = MALLOC_CAP_PSRAM | MALLOC_CAP_8BIT,
          .mode          = AEC_MODE_FD_LOW_COST,
          .nlp_level     = AEC_NLP_LEVEL_AGGR,
      };
      aec_handle_t *aec = aec_create_from_config(&config);

2. **获取帧长度**

   .. code-block:: c

      int frame_size = aec_get_chunksize(aec);

3. **分配音频缓冲区**

   .. code-block:: c

      int16_t *mic  = heap_caps_aligned_alloc(16, frame_size * sizeof(int16_t), MALLOC_CAP_8BIT);
      int16_t *ref  = heap_caps_aligned_alloc(16, frame_size * sizeof(int16_t), MALLOC_CAP_8BIT);
      int16_t *out  = heap_caps_aligned_alloc(16, frame_size * sizeof(int16_t), MALLOC_CAP_8BIT);

   .. warning::

      所有输入/输出缓冲区必须为 **16 位有符号整数 (int16_t)**，并建议使用 ``heap_caps_aligned_alloc(16, ...)`` 进行 16 字节对齐分配。

4. **处理音频帧**

   完整处理（线性滤波 + 非线性处理）：

   .. code-block:: c

      aec_process(aec, mic, ref, out);

   或分步处理：

   .. code-block:: c

      aec_linear_process(aec, mic, ref, out);  // 线性滤波
      aec_nlp_process(aec, out);                // 非线性后处理（可选），仅对AEC_MODE_FD_LOW_COST或AEC_MODE_FD_HIGH_PERF模式有效

5. **释放资源**

   .. code-block:: c

      aec_destroy(aec);
      free(mic); free(ref); free(out);

方式二：通过 AFE 模块使用
^^^^^^^^^^^^^^^^^^^^^^^^^

适用于需要同时使用 AEC、NS（降噪）、VAD（语音检测）、WakeNet（唤醒词）等多种音频前端算法的场景。具体使用方法请参考 :doc:`Audio Front End <../audio_front_end/README>` 模块文档。

NLP 级别说明
------------

非线性处理（NLP）用于进一步抑制残余回声，可通过 ``aec_nlp_level_t`` 配置, 目前只对FD模式有效：

.. list-table::
   :header-rows: 1
   :widths: 30 70

   * - 级别
     - 说明
   * - ``AEC_NLP_LEVEL_NORMAL``
     - 普通级别，回声抑制一般，对语音损伤较小
   * - ``AEC_NLP_LEVEL_AGGR``
     - 激进级别（默认），回声抑制更强，可能会对近端语音质量产生一定影响
   * - ``AEC_NLP_LEVEL_VERYAGGR``
     - 非常激进级别，回声抑制最强，可能对近端语音质量有较大影响

资源消耗
--------

ESP32-P4、ESP32-S31 与 ESP32-S3 使用同一套 AEC 参数，各有一张 1 到 4 麦的实测表。ESP32-P4 和 ESP32-S3 小节里还保留旧的单通道 SR 和 VC 数据，这些行将在 V3.1 移除。

**测试方法：** 调用 ``aec_create(16000, 4, mic_num, mode)``，再用 ``aec_process()`` 计时。内存是 ``aec_create`` 占用的堆。CPU 占用是 ``aec_process`` 平均耗时除以帧长。

下图用同一把尺比较 12 种配置的单核 CPU 占用。虚线是 100%。线右侧的配置在一帧时间内处理不完。

.. only:: html

   .. figure:: ../../_static/AEC_CPU_Usage_Comparison_EN.png
      :alt: ESP32-P4、ESP32-S31、ESP32-S3 在 FD、DR、AECNET1 和 1 到 4 麦下的 CPU 占用
      :width: 100%

      CPU 占用是 ``aec_process`` 平均耗时除以帧长。

ESP32-S3
^^^^^^^^

ESP32-S3 v0.1。

.. list-table:: ESP32-S3，1 到 4 个麦克风
  :header-rows: 1
  :widths: 18 10 16 14 20 14

  * - 模式
    - 麦克风数
    - 内部 RAM (KB)
    - PSRAM (KB)
    - 每帧耗时 (ms)
    - CPU 占用 (%)
  * - FD_LOW_COST
    - 1
    - 12.4
    - 106.1
    - 6.48 / 32
    - 20.3
  * - FD_LOW_COST
    - 2
    - 12.4
    - 176.1
    - 12.91 / 32
    - 40.3
  * - FD_LOW_COST
    - 3
    - 12.4
    - 246.1
    - 19.31 / 32
    - 60.3
  * - FD_LOW_COST
    - 4
    - 12.4
    - 316.2
    - 26.24 / 32
    - 82.0
  * - DR_LOW_COST
    - 1
    - 0.2
    - 131.6
    - 6.07 / 32
    - 19.0
  * - DR_LOW_COST
    - 2
    - 0.2
    - 254.0
    - 9.60 / 32
    - 30.0
  * - DR_LOW_COST
    - 3
    - 0.2
    - 408.6
    - 14.16 / 32
    - 44.2
  * - DR_LOW_COST
    - 4
    - 0.2
    - 595.2
    - 20.24 / 32
    - 63.3
  * - AECNET1
    - 1
    - 14.2
    - 867.9
    - 34.35 / 64
    - 53.7
  * - AECNET1
    - 2
    - 28.2
    - 1695.0
    - 62.18 / 64
    - 97.2
  * - AECNET1
    - 3
    - 42.3
    - 2554.1
    - 91.80 / 64
    - 143.4
  * - AECNET1
    - 4
    - 56.3
    - 3445.3
    - 124.09 / 64
    - 193.9

.. note::

  - FD 为 ``AEC_MODE_FD_LOW_COST``，DR 为 ``AEC_MODE_DR_LOW_COST``，AECNET1 为 ``AEC_MODE_AECNET1``。
  - 16 kHz，``filter_length`` 为 4，一路参考信号。输出通道数等于麦克风数。``aec_process()`` 包含 NLP。
  - FD 和 DR 的帧长是 32 ms，AECNET1 的帧长是 64 ms。
  - 测试条件：ESP32-S3 v0.1 @ 240 MHz，指令 cache 32 KB，数据 cache 64 KB，数据 cache 行 64 B。Octal PSRAM 8 MB @ 80 MHz。
  - 平均值丢掉前 8 帧，统计随后 48 帧满幅噪声。内存列不含 PCM 缓冲区。
  - 三麦 AECNET1 的 CPU 占用是 143.4%，四麦是 193.9%。这两种配置单核都不能在一帧时间内处理完。

下面的表保留早先的单通道 SR、VC 和 FD 数据。

.. list-table::
  :header-rows: 1
  :widths: 20 15 15 20 20

  * - 模式
    - 内部 RAM (KB)
    - PSRAM (KB)
    - 每帧耗时 (ms)
    - CPU 占用 (%)
  * - SR_LOW_COST
    - 18.8
    - 64.0
    - 2.29 / 32
    - 7.2
  * - SR_HIGH_PERF
    - 8.2
    - 100.1
    - 4.51 / 32
    - 14.1
  * - VOIP_LOW_COST
    - 26.9
    - 64.1
    - 4.37 / 16
    - 27.3
  * - VOIP_HIGH_PERF
    - 69.2
    - 66.6
    - 5.05 / 16
    - 31.6
  * - FD_LOW_COST
    - 30.9
    - 90.0
    - 6.28 / 32
    - 19.6
  * - FD_HIGH_PERF
    - 20.3
    - 126.2
    - 8.08 / 32
    - 25.3

.. note::

  - SR/FD 模式帧长为 32 ms，VOIP 模式帧长为 16 ms。
  - 测试条件：ESP32-S3 @ 240 MHz，CONFIG_ESP32S3_DATA_CACHE_64KB=y,CONFIG_ESP32S3_DATA_CACHE_LINE_64B=y。
  - 实际资源消耗可能因芯片型号、编译优化等级和具体配置略有差异。

ESP32-P4
^^^^^^^^

ESP32-P4 v3.1。

.. list-table:: ESP32-P4，1 到 4 个麦克风
  :header-rows: 1
  :widths: 18 10 16 14 20 14

  * - 模式
    - 麦克风数
    - 内部 RAM (KB)
    - PSRAM (KB)
    - 每帧耗时 (ms)
    - CPU 占用 (%)
  * - FD_LOW_COST
    - 1
    - 12.4
    - 106.1
    - 3.00 / 32
    - 9.4
  * - FD_LOW_COST
    - 2
    - 12.4
    - 176.1
    - 5.84 / 32
    - 18.3
  * - FD_LOW_COST
    - 3
    - 12.4
    - 246.1
    - 8.73 / 32
    - 27.3
  * - FD_LOW_COST
    - 4
    - 12.4
    - 316.2
    - 12.01 / 32
    - 37.5
  * - DR_LOW_COST
    - 1
    - 0.2
    - 131.6
    - 1.75 / 32
    - 5.5
  * - DR_LOW_COST
    - 2
    - 0.2
    - 254.0
    - 3.04 / 32
    - 9.5
  * - DR_LOW_COST
    - 3
    - 0.2
    - 408.6
    - 5.60 / 32
    - 17.5
  * - DR_LOW_COST
    - 4
    - 0.2
    - 595.2
    - 7.90 / 32
    - 24.7
  * - AECNET1
    - 1
    - 14.2
    - 870.2
    - 14.30 / 64
    - 22.3
  * - AECNET1
    - 2
    - 28.3
    - 1699.4
    - 27.28 / 64
    - 42.6
  * - AECNET1
    - 3
    - 42.3
    - 2560.7
    - 41.26 / 64
    - 64.5
  * - AECNET1
    - 4
    - 56.3
    - 3454.1
    - 55.39 / 64
    - 86.5

.. note::

  - FD 为 ``AEC_MODE_FD_LOW_COST``，DR 为 ``AEC_MODE_DR_LOW_COST``，AECNET1 为 ``AEC_MODE_AECNET1``。
  - 16 kHz，``filter_length`` 为 4，一路参考信号。输出通道数等于麦克风数。``aec_process()`` 包含 NLP。
  - FD 和 DR 的帧长是 32 ms，AECNET1 的帧长是 64 ms。
  - 测试条件：ESP32-P4 v3.1 @ 400 MHz，``CONFIG_CACHE_L2_CACHE_256KB=y``，``CONFIG_CACHE_L2_CACHE_LINE_128B=y``，32 MB PSRAM @ 250 MHz。
  - 平均值丢掉前 8 帧，统计随后 48 帧满幅噪声。内存列不含 PCM 缓冲区。

下面的表保留早先的单通道 SR、VC 和 FD 数据。

.. list-table::
  :header-rows: 1
  :widths: 20 15 15 20 20

  * - 模式
    - 内部 RAM (KB)
    - PSRAM (KB)
    - 每帧耗时 (ms)
    - CPU 占用 (%)
  * - SR_LOW_COST
    - 18.8
    - 64.0
    - 2.66 / 32
    - 8.3
  * - SR_HIGH_PERF
    - 8.2
    - 100.1
    - 2.72 / 32
    - 8.5
  * - VOIP_LOW_COST
    - 26.9
    - 64.1
    - 2.34 / 16
    - 14.6
  * - VOIP_HIGH_PERF
    - 69.4
    - 66.6
    - 2.60 / 16
    - 16.3
  * - FD_LOW_COST
    - 18.9
    - 102.1
    - 3.69 / 32
    - 11.5
  * - FD_HIGH_PERF
    - 8.3
    - 138.2
    - 3.73 / 32
    - 11.7

.. note::

  - SR/FD 模式帧长为 32 ms，VOIP 模式帧长为 16 ms。
  - 测试条件：ESP32-P4 @ 400 MHz，CONFIG_CACHE_L2_CACHE_256KB=y，CONFIG_CACHE_L2_CACHE_LINE_128B=y。
  - 实际资源消耗可能因芯片型号、编译优化等级和具体配置略有差异。

ESP32-S31
^^^^^^^^^

ESP32-S31 v0.0。

.. list-table:: ESP32-S31，1 到 4 个麦克风
  :header-rows: 1
  :widths: 18 10 16 14 20 14

  * - 模式
    - 麦克风数
    - 内部 RAM (KB)
    - PSRAM (KB)
    - 每帧耗时 (ms)
    - CPU 占用 (%)
  * - FD_LOW_COST
    - 1
    - 12.4
    - 106.1
    - 4.14 / 32
    - 12.9
  * - FD_LOW_COST
    - 2
    - 12.4
    - 176.1
    - 8.45 / 32
    - 26.4
  * - FD_LOW_COST
    - 3
    - 12.4
    - 246.1
    - 12.64 / 32
    - 39.5
  * - FD_LOW_COST
    - 4
    - 12.4
    - 316.2
    - 17.14 / 32
    - 53.6
  * - DR_LOW_COST
    - 1
    - 0.2
    - 131.6
    - 2.88 / 32
    - 9.0
  * - DR_LOW_COST
    - 2
    - 0.2
    - 254.0
    - 5.14 / 32
    - 16.1
  * - DR_LOW_COST
    - 3
    - 0.2
    - 408.6
    - 7.69 / 32
    - 24.0
  * - DR_LOW_COST
    - 4
    - 0.2
    - 595.2
    - 10.83 / 32
    - 33.8
  * - AECNET1
    - 1
    - 14.1
    - 867.9
    - 21.23 / 64
    - 33.2
  * - AECNET1
    - 2
    - 28.3
    - 1695.0
    - 40.58 / 64
    - 63.4
  * - AECNET1
    - 3
    - 42.4
    - 2554.2
    - 60.90 / 64
    - 95.2
  * - AECNET1
    - 4
    - 56.3
    - 3445.3
    - 81.38 / 64
    - 127.2

.. note::

  - FD 为 ``AEC_MODE_FD_LOW_COST``，DR 为 ``AEC_MODE_DR_LOW_COST``，AECNET1 为 ``AEC_MODE_AECNET1``。
  - 16 kHz，``filter_length`` 为 4，一路参考信号。输出通道数等于麦克风数。``aec_process()`` 包含 NLP。
  - FD 和 DR 的帧长是 32 ms，AECNET1 的帧长是 64 ms。
  - 测试条件：ESP32-S31 v0.0 @ 320 MHz。该芯片没有 400 MHz 档，也没有 L2 cache。L1 指令 cache 为 16 KB，L1 数据 cache 为 64 KB。Octal PSRAM 16 MB @ 250 MHz。
  - 平均值丢掉前 8 帧，统计随后 48 帧满幅噪声。内存列不含 PCM 缓冲区。
  - 四麦 AECNET1 的 CPU 占用是 127.2%，单核不能在一帧时间内处理完。
