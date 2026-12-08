声学回声消除 (AEC)
====================

:link_to_translation:`en:[English]`

概述
----

ESP-SR AEC（Acoustic Echo Cancellation）模块提供高性能声学回声消除功能，可有效消除扬声器播放声音在麦克风中的回声，广泛应用于语音唤醒、语音通话、全双工人机交互等场景。

``AEC_MODE_SR_*``（语音识别）和 ``AEC_MODE_VOIP_*``（语音通话，VC）在本版本仍可运行，并将在 V3.1 移除。新产品请使用 FD、DRAEC 或 AECNET。

.. list-table::
   :header-rows: 1
   :widths: 22 32 46

   * - 应用场景
     - 模式
     - 说明
   * - 语音识别 (SR)
     - ``AEC_MODE_SR_LOW_COST``, ``AEC_MODE_SR_HIGH_PERF``
     - 用于唤醒词识别的线性 AEC。V3.1 弃用，请改用 FD。
   * - 语音通话 (VC)
     - ``AEC_MODE_VOIP_LOW_COST``, ``AEC_MODE_VOIP_HIGH_PERF``
     - 8 kHz / 16 kHz 通话 AEC。V3.1 弃用，请改用 FD。
   * - 全双工对话 (FD)
     - ``AEC_MODE_FD_LOW_COST``, ``AEC_MODE_FD_HIGH_PERF``
     - 线性滤波加非线性残留回声抑制。全双工对话的默认选择。
   * - 远场 (DRAEC)
     - ``AEC_MODE_DR_LOW_COST``, ``AEC_MODE_DR_HIGH_PERF``
     - 单麦或多麦都可以，同时做回声消除和去混响。房间混响影响识别时使用，包括只有一个麦克风的产品。``AFE_TYPE_FAR_FIELD`` 选用这组 AEC。
   * - 残留回声，神经网络 (AECNET)
     - ``AEC_MODE_AECNET1``
     - 先由 DRAEC 做线性消除，再用神经网络抑制剩余回声。播放声较大、DRAEC 之后仍能听到回声时使用。

.. note::

   一般全双工产品使用 ``AEC_MODE_FD_LOW_COST``。
   单麦或多麦的远场识别使用 DRAEC。
   DRAEC 之后残留回声仍然明显时使用 AECNET。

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

下图用同一把尺比较 12 种配置的单核 CPU 占用。虚线是 100%。线右侧的配置在一帧时间内处理不完。

.. only:: html

   .. figure:: ../../_static/AEC_CPU_Usage_Comparison_EN.png
      :alt: ESP32-P4、ESP32-S31、ESP32-S3 在 FD、DR、AECNET1 和 1 到 4 麦下的 CPU 占用
      :width: 100%

      CPU 占用是 ``aec_process`` 平均耗时除以帧长。

ESP32-S3
^^^^^^^^

数据来自 ESP32-S3 v0.1 上的 ``examples/AEC``。AEC 参数与 ESP32-P4、ESP32-S31 表相同：``aec_create(16000, 4, mic_num, mode)``，再用 ``aec_process()`` 计时。内存是 ``aec_create`` 占用的堆。CPU 占用是 ``aec_process`` 平均耗时除以帧长。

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

数据来自 ESP32-P4 v3.1 上的 ``examples/AEC``。每一行调用 ``aec_create(16000, 4, mic_num, mode)``，再用 ``aec_process()`` 计时。内存是 ``aec_create`` 占用的堆。CPU 占用是 ``aec_process`` 平均耗时除以帧长。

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

数据来自 ESP32-S31 v0.0 上的 ``examples/AEC``。AEC 参数与 ESP32-P4 表相同：``aec_create(16000, 4, mic_num, mode)``，再用 ``aec_process()`` 计时。内存是 ``aec_create`` 占用的堆。CPU 占用是 ``aec_process`` 平均耗时除以帧长。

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


测试音频资源
------------

.. list-table::
   :header-rows: 1
   :widths: 30 70

   * - 文件名
     - 说明
   * - :download:`aec_in_far.wav <../../_static/aec_in_far.wav>`
     - 远端信号（扬声器播放参考信号）
   * - :download:`aec_in_near.wav <../../_static/aec_in_near.wav>`
     - 近端信号（麦克风采集含回声的信号）
   * - :download:`aec_test_sr.wav <../../_static/aec_test_sr.wav>`
     - SR 模式测试音频
   * - :download:`aec_test_voip.wav <../../_static/aec_test_voip.wav>`
     - VOIP 模式测试音频
   * - :download:`aec_test_fd.wav <../../_static/aec_test_fd.wav>`
     - FD 模式测试音频
