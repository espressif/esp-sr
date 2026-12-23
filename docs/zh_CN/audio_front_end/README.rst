AFE 声学前端算法框架
====================

:link_to_translation:`en:[English]`

概述
----

AFE（Audio Front End）处理多通道麦克风和播放参考信号，用于唤醒词检测、语音识别和语音通话。

按 ``afe_type`` 选择算法路径。推荐类型：

- ``AFE_TYPE_FD``：近场全双工（单麦或多麦，单通道输出）
- ``AFE_TYPE_FAR_FIELD``：多麦远场（MISO，单通道输出）
- ``AFE_TYPE_MIMO``：多麦 MIMO（可选单通道混音输出，同时提供多通道分离结果）

.. note::

   ``AFE_TYPE_SR``、``AFE_TYPE_VC``、``AFE_TYPE_VC_8K`` 在本版本仍可使用，但将在 V3.1 移除。
   选用它们会打印 warning，请迁移到 ``AFE_TYPE_FD``。


AFE 类型与算法 Pipeline
-----------------------

每种 ``afe_type`` 对应一条固定的算法 pipeline。下表先给出选型，再按类型展开模块顺序。

.. list-table::
   :widths: 22 14 18 28 18
   :header-rows: 1

   * - ``afe_type``
     - 麦克风
     - 实现路径
     - 输出
     - 状态
   * - ``AFE_TYPE_FD``
     - 1-4
     - 1-mic 或 MISO
     - ``result->data`` 单通道
     - 推荐（近场全双工）
   * - ``AFE_TYPE_FAR_FIELD``
     - 2-4
     - MISO
     - ``result->data`` 单通道
     - 推荐（远场）
   * - ``AFE_TYPE_MIMO``
     - 2-4
     - MIMO
     - ``result->data`` 单通道混音；``channels[]`` / ``raw_data`` 多通道
     - 可用
   * - ``AFE_TYPE_SR`` / ``VC`` / ``VC_8K``
     - —
     - 旧默认
     - —
     - V3.1 弃用


算法模块
^^^^^^^^

各模块通过 ``afe_config_t`` 打开或关闭；是否实际进入某条 pipeline，由 ``afe_type`` 决定。

.. list-table::
   :widths: 22 78
   :header-rows: 1

   * - 模块
     - 作用
   * - AEC / DR AEC
     - 用播放参考通道消除扬声器回声。DR AEC 同时做去混响，用于远场和 MIMO（MIMO 仅支持 DR AEC）。
   * - BSS
     - 把 2-4 麦的混合信号分离成更接近各声源的通道。
   * - DOA
     - 估计分离通道的方位。MIMO 默认启用；FAR_FIELD（MISO）不启用。
   * - NS
     - 抑制单通道里的残留噪声（NSNet 或 WebRTC NS）。
   * - VAD / VADNet
     - 检测语音活动。MIMO 中作为 Mixer 的输入，且必须配置 VADNet。
   * - AGC
     - 调整输出电平。
   * - WakeNet
     - 检测唤醒词。MIMO 还可按通道上报唤醒状态。
   * - Mixer
     - 按 VAD / WakeNet 规则把多通道混成一路输出。


AFE_TYPE_FD
^^^^^^^^^^^

面向 **近场全双工**，支持 **单麦或多麦**\ （1-4）。默认 AEC 为 FD 模式，并包含非线性处理。``result->data`` 始终是单通道。

**Pipeline：**

.. figure:: ../../_static/afe_fd_pipeline.svg
   :alt: AFE_TYPE_FD pipeline 数据流
   :align: center
   :width: 100%

   ``AFE_TYPE_FD`` 数据流。虚线 BSS 仅在 2-4 麦时运行。

适用场景：近场音箱、带扬声器回放的全双工通话 / 唤醒。说话人离阵列较远、混响明显时，改用 ``AFE_TYPE_FAR_FIELD``；需要多声源分离与按通道信息时，改用 ``AFE_TYPE_MIMO``。


AFE_TYPE_FAR_FIELD
^^^^^^^^^^^^^^^^^^

面向 **2-4 麦远场**，走 MISO pipeline。相对近场 FD，前端换成 DR AEC（回声消除 + 去混响），并启用 BSS。``result->data`` 始终是单通道。

**Pipeline：**

.. figure:: ../../_static/afe_far_field_pipeline.svg
   :alt: AFE_TYPE_FAR_FIELD pipeline 数据流
   :align: center
   :width: 100%

   ``AFE_TYPE_FAR_FIELD`` 数据流。BSS 在 2-4 麦时运行；WakeNet 不改写输出音频。

说话人离阵列较远、房间混响影响唤醒或命令识别时使用它。请用 ``afe_config_init_with_layout()`` 传入阵列几何，供波束等模块使用。该路径的 BSS **不** 填充 ``result->channels``。


AFE_TYPE_MIMO
^^^^^^^^^^^^^

面向 **2-4 麦**，计算量高于 FAR_FIELD。Feed 侧使用线性 DR AEC + BSS（带 DOA）。Fetch 侧为 WakeNet → VADNet → Mixer →（可选）NS → 输出。

必须配置 VADNet（``vad_init`` + ``vad_model_name``），否则创建失败。

.. note::

   ``AFE_TYPE_MIMO`` 仅支持 DR AEC（``AEC_MODE_DR_LOW_COST`` / ``AEC_MODE_DR_HIGH_PERF``），且 Feed 阶段始终执行线性 AEC（``aec_linear_process()``）。开启 ``aec_init`` 时若配置了其他 ``aec_mode``，初始化阶段会打印警告并自动切换为 DR AEC（``AFE_MODE_HIGH_PERF`` 对应 ``AEC_MODE_DR_HIGH_PERF``，其余对应 ``AEC_MODE_DR_LOW_COST``）。

**Pipeline：**

.. figure:: ../../_static/afe_mimo_pipeline.svg
   :alt: AFE_TYPE_MIMO pipeline 数据流
   :align: center
   :width: 100%

   ``AFE_TYPE_MIMO`` 数据流。Mixer 混出单通道；``channels[]`` 保留各分离声源。

Mixer 通过 ``afe_config->mixer`` 选择规则：

- ``AFE_MIXER_MODE_VAD``：仅使用 VAD，合并所有 VAD 为 speech 的通道。
- ``AFE_MIXER_MODE_WW_VAD``：使用 VAD + WakeNet 联合进行通道选择。

启用 WakeNet 时默认 ``AFE_MIXER_MODE_WW_VAD``；未启用时回退为 ``AFE_MIXER_MODE_VAD``。

多通道输出与 ``afe_channel_t``
""""""""""""""""""""""""""""""""""

MIMO 除单通道混音结果外，还提供 **每个分离声源** 的数据和信息（不是原始麦克风波形）， 用户可按需使用：

.. list-table::
   :widths: 32 68
   :header-rows: 1

   * - 字段
     - 含义
   * - ``result->data``
     - Mixer 混音后的单通道 PCM（主输出）
   * - ``result->raw_data``
     - 分离后的平面多通道 PCM：``ch0[N] | ch1[N] | ...``
   * - ``result->channel_num``
     - ``raw_data`` 的通道数（分离声源数）
   * - ``result->channels``
     - ``afe_channel_t`` 数组，与 ``raw_data`` 通道一一对应；非 MIMO 时为 ``NULL``

``afe_channel_t`` 每个元素描述一路分离声源：

.. list-table::
   :widths: 28 72
   :header-rows: 1

   * - 成员
     - 含义
   * - ``channel_data``
     - 该通道 PCM，只读，指向 ``raw_data`` 中对应平面
   * - ``doa_degrees`` / ``doa_conf``
     - 方位角 ``[0, 360)``，无效时为 ``-1.0f``。``doa_conf`` 为置信度，最大值为 ``1.0``
   * - ``vad_state``
     - 该通道的语音 / 静音状态
   * - ``wakeup_state``
     - 该通道的 WakeNet 状态
   * - ``selected``
     - 当前帧是否被 Mixer 混入 ``result->data``

示例：

.. code-block:: c

    afe_fetch_result_t *result = afe_handle->fetch(afe_data);

    /* 混音后的单通道，可直接送给 ASR */
    int16_t *mixed = result->data;

    /* 各分离声源：方向、VAD、唤醒、是否被选中 */
    if (result->channels && result->channel_num > 0) {
        for (int i = 0; i < result->channel_num; i++) {
            afe_channel_t *ch = &result->channels[i];
            /* ch->channel_data, ch->doa_degrees, ch->vad_state,
               ch->wakeup_state, ch->selected */
        }
    }


使用与配置
----------

在 ``menuconfig`` → ``ESP Speech Recognition`` 中选择需要的模型（WakeNet、VAD、NS 等），再按下面步骤调用。

参考实现：:project_file:`test_apps/esp-sr-afe/main/test_afe.cpp` 和 `esp-skainet/examples <https://github.com/espressif/esp-skainet/tree/master/examples>`__。


输入格式
^^^^^^^^

``input_format`` 描述交织输入的通道排列。每个字符对应一个槽位。

``X`` 和 ``N`` 的区别在于麦克风 **布局** 必须和物理阵列对齐：

- ``N`` 表示这个槽位 **没有麦克风**\ （未使用的 codec 通道或空硬件槽）。不占坐标。
- ``X`` 表示麦克风 **已经安装**，但 AFE 不使用它的音频。它仍然占一项 ``mic_coord``，顺序与 ``M`` 相同，这样后面的麦克风在波束和 DOA 使用的几何里不会错位。

.. list-table::
   :widths: 18 46 36
   :header-rows: 1

   * - 字符
     - 音频
     - ``mic_coord``
   * - ``M``
     - 有效麦克风，送入 AFE
     - 一项
   * - ``X``
     - 物理麦克风存在，音频跳过
     - 一项，保留布局
   * - ``R``
     - 播放参考
     - 无
   * - ``N``
     - 该槽位没有麦克风
     - 无

**示例：**

- ``"MR"``：1 个有效麦 + 参考。1 项坐标。
- ``"MMR"``：2 个有效麦 + 参考。2 项坐标。
- ``"MMNR"``：2 个有效麦、1 个非麦槽位、参考。``N`` 不占坐标，仍然是 2 项坐标。
- ``"MXMXR"``：4 麦板，第 2、第 4 个麦克风被屏蔽。``mic_coord`` 按 ``M``/``X`` 顺序有 **四** 项。AFE 只使用两个 ``M`` 及其坐标（第 0 项和第 2 项）。

.. note::

   输入必须是 **通道交织** 的 16-bit PCM（通常为 16 kHz）。


.. _microphone-layout:

麦克风布局
^^^^^^^^^^

新配置应通过 ``afe_config_init_with_layout()`` 同时传入通道字符串和阵列几何。该调用会把有效麦克风的坐标写入 AFE 配置。波束和 DOA 都需要这套几何；MIMO 会启用 BSS DOA。

``afe_config_init()`` 只解析 ``input_format``，``mic_coord`` 为空。只有不需要方向和波束时才使用它。``afe_set_input_layout()`` 可以把布局补到已有配置上。

坐标遵循 ``esp_mic_layout.h``：

- 右手笛卡尔坐标，单位为米。阵列中心放在原点。
- ``x``：从左到右。``+x`` 为 0 度。
- ``y``：从 ``+z`` 向下看，``+y`` 在 ``+x`` 逆时针 90 度。
- ``z``：从下到上。平面阵列的 ``z`` 为 0。
- 方位角从 ``+x`` 朝 ``+y`` 增加。0 度和 360 度是同一方向。DOA 的 ``doa_degrees`` 使用这个角度。
- 每个 ``M`` 和 ``X`` 对应一项 ``plane_coord_t``，按这个顺序排列。``R`` 和 ``N`` 跳过。
- ``mic_coord[i]`` 是产生第 ``i`` 路有效通道的麦克风。交换两路音频时，必须同时交换对应坐标。

从 ``+z`` 向下看：

.. code-block:: text

                         +y
                       90 deg
                         |
                         |
           180 deg  -x --+-- +x  0 deg
                         |
                         |
                      270 deg
                         -y

四麦十字阵，距原点 0.05 m。``"MXMXR"`` 屏蔽 ``+y`` 和 ``-y`` 上的麦克风，但这两项坐标仍要留在数组里：

.. code-block:: c

    /* +x 0 deg, +y 90 deg, -x 180 deg, -y 270 deg */
    static const plane_coord_t mic_coord[] = {
        { 0.05f,  0.00f, 0.0f}, /* M */
        { 0.00f,  0.05f, 0.0f}, /* X */
        {-0.05f,  0.00f, 0.0f}, /* M */
        { 0.00f, -0.05f, 0.0f}, /* X */
    };
    afe_input_layout_t layout = {
        .input_format = "MXMXR",
        .mic_coord = mic_coord,
    };
    afe_config_t *afe_config = afe_config_init_with_layout(&layout, models, AFE_TYPE_FAR_FIELD, AFE_MODE_HIGH_PERF);

AFE 保留两路有效麦克风。它们的坐标是第 0 项（``+x``）和第 2 项（``-x``）。


步骤 1：初始化配置
^^^^^^^^^^^^^^^^^^

优先使用 ``afe_config_init_with_layout()``，这样波束和 DOA 能拿到麦克风几何。``M`` / ``X`` 的坐标规则见 :ref:`麦克风布局 <microphone-layout>`。

.. code-block:: c

    srmodel_list_t *models = esp_srmodel_init("model");
    /* +x 0 deg, +y 90 deg, -x 180 deg, -y 270 deg */
    static const plane_coord_t mic_coord[] = {
        { 0.05f,  0.00f, 0.0f},
        { 0.00f,  0.05f, 0.0f},
        {-0.05f,  0.00f, 0.0f},
        { 0.00f, -0.05f, 0.0f},
    };
    afe_input_layout_t layout = {
        .input_format = "MMMMR",
        .mic_coord = mic_coord,
    };
    afe_config_t *afe_config = afe_config_init_with_layout(&layout, models, AFE_TYPE_FAR_FIELD, AFE_MODE_HIGH_PERF);

- ``input_format``：通道排列。每个 ``M`` 和 ``X`` 对应一项 ``mic_coord``。
- ``models``：模型分区 / Kconfig 中的模型列表。
- ``afe_type``：``AFE_TYPE_FD``、``AFE_TYPE_FAR_FIELD`` 或 ``AFE_TYPE_MIMO``。
- ``afe_mode``：``AFE_MODE_LOW_COST`` 或 ``AFE_MODE_HIGH_PERF``。

``afe_config_init()`` 只解析格式，不设置坐标：

.. code-block:: c

    afe_config_t *afe_config = afe_config_init("MR", models, AFE_TYPE_FD, AFE_MODE_HIGH_PERF);

MIMO 示例（需 VADNet；可按需改 ``mixer``）：

.. code-block:: c

    afe_config_t *afe_config = afe_config_init_with_layout(&layout, models, AFE_TYPE_MIMO, AFE_MODE_HIGH_PERF);
    /* 默认在启用 WakeNet 时为 AFE_MIXER_MODE_WW_VAD */
    afe_config->mixer = AFE_MIXER_MODE_WW_VAD;


步骤 2：创建实例
^^^^^^^^^^^^^^^^

.. code-block:: c

    const esp_afe_sr_iface_t *afe_handle = esp_afe_handle_from_config(afe_config);
    esp_afe_sr_data_t *afe_data = afe_handle->create_from_config(afe_config);

``esp_afe_handle_from_config()`` 按配置选择实现：

- ``AFE_TYPE_MIMO`` → MIMO
- 单麦 → 1-mic
- 其余多麦 → MISO（FAR_FIELD）


步骤 3：送入音频
^^^^^^^^^^^^^^^^

.. code-block:: c

    int feed_chunksize = afe_handle->get_feed_chunksize(afe_data);
    int feed_nch = afe_handle->get_feed_channel_num(afe_data);
    int16_t *feed_buff = (int16_t *) malloc(feed_chunksize * feed_nch * sizeof(int16_t));
    afe_handle->feed(afe_data, feed_buff);

- ``feed_chunksize``：每次 ``feed`` 时 **每个通道** 的采样点数。
- ``feed_nch``：与布局一致的交织通道总数。
- ``feed_buff``：通道交织的 int16 PCM。


步骤 4：取出结果
^^^^^^^^^^^^^^^^

.. code-block:: c

    afe_fetch_result_t *result = afe_handle->fetch(afe_data);
    int16_t *processed_audio = result->data;          /* 主输出（单通道） */
    vad_state_t vad_state = result->vad_state;
    wakenet_state_t wakeup_state = result->wakeup_state;

    if (result->vad_cache_size > 0) {
        int16_t *vad_cache = result->vad_cache;       /* 拼接语句时放到前面 */
    }

    /* MIMO：逐通道读取分离声源与方向等信息 */
    if (result->channels && result->channel_num > 0) {
        for (int i = 0; i < result->channel_num; i++) {
            afe_channel_t *ch = &result->channels[i];
            (void)ch;
        }
    }

限制等待时间：

.. code-block:: c

    afe_fetch_result_t *result = afe_handle->fetch_with_delay(afe_data, 100 / portTICK_PERIOD_MS);

应用常用的结果字段：

.. list-table::
   :widths: 30 70
   :header-rows: 1

   * - 字段
     - 含义
   * - ``data`` / ``data_size``
     - 主 PCM。各类型均为单通道（MIMO 为 Mixer 混音结果）。
   * - ``vad_state``
     - 输出路径上的语音 / 静音状态。
   * - ``vad_cache`` / ``vad_cache_size``
     - 语音起始被截断时，可拼到前面的音频。
   * - ``wakeup_state`` / ``wake_word_index``
     - WakeNet 检测状态。
   * - ``trigger_channel_id``
     - 与唤醒或输出决定相关的通道下标。
   * - ``raw_data`` / ``channel_num``
     - 分离后的多通道平面 PCM（多麦路径）。
   * - ``channels``
     - MIMO 的 ``afe_channel_t`` 数组；FD / FAR_FIELD 为 ``NULL``。


基本示例
^^^^^^^^

.. code-block:: c

   #include "esp_afe_sr_iface.h"
   #include "esp_afe_config.h"

   static const esp_afe_sr_iface_t *afe_handle = NULL;

   void feed_task(void *arg)
   {
       esp_afe_sr_data_t *afe_data = arg;
       int audio_chunksize = afe_handle->get_feed_chunksize(afe_data);
       int feed_channel = afe_handle->get_feed_channel_num(afe_data);
       int16_t *buff = malloc(audio_chunksize * sizeof(int16_t) * feed_channel);

       while (1) {
           read_data_from_i2s_or_file(buff, ...);
           afe_handle->feed(afe_data, buff);
       }

       free(buff);
       vTaskDelete(NULL);
   }

   void fetch_task(void *arg)
   {
       esp_afe_sr_data_t *afe_data = arg;

       while (1) {
           afe_fetch_result_t *res = afe_handle->fetch(afe_data);
           if (!res || res->ret_value == ESP_FAIL) {
               break;
           }
           /* res->data, res->channels, res->vad_state, res->wakeup_state, ... */
       }

       afe_handle->destroy(afe_data);
       vTaskDelete(NULL);
   }

   void create_afe_task(srmodel_list_t *models)
   {
       /* 两颗麦在 x 轴上：+x 为 0 度，-x 为 180 度。 */
       static const plane_coord_t mic_coord[] = {
           { 0.02f, 0.0f, 0.0f},
           {-0.02f, 0.0f, 0.0f},
       };
       afe_input_layout_t layout = {
           .input_format = "MMR",
           .mic_coord = mic_coord,
       };
       afe_config_t *afe_config = afe_config_init_with_layout(&layout, models, AFE_TYPE_FAR_FIELD, AFE_MODE_HIGH_PERF);
       afe_handle = esp_afe_handle_from_config(afe_config);
       esp_afe_sr_data_t *afe_data = afe_handle->create_from_config(afe_config);
       afe_config_free(afe_config);

       xTaskCreatePinnedToCore(&feed_task, "feed", 8 * 1024, (void *)afe_data, 5, NULL, 0);
       xTaskCreatePinnedToCore(&fetch_task, "detect", 4 * 1024, (void *)afe_data, 5, NULL, 1);
   }


资源消耗
--------

**测试方法与配置：**

- 模式为 ``AFE_MODE_HIGH_PERF``。其余开关保持 ``afe_config_init()`` 的默认值。
- 输入格式为 ``MR``、``MMR``、``MMMR``、``MMMMR``。麦克风排在 x 轴上，间距 0.035 m。
- 模型为 WakeNet10 ``hiesp`` 与 VADNet1 medium。
- ``AFE_TYPE_FD`` 和 ``AFE_TYPE_MIMO`` 默认打开 WakeNet，关闭 NS。
- ``AFE_TYPE_FAR_FIELD`` 默认关闭 WakeNet，打开 WebRTC NS。麦克风数大于 1 时打开 SE。
- 内存是 ``create_from_config()`` 占用的堆。内部 RAM 与其余堆分开，其余记为 PSRAM。数字取 3 次创建中的第一次。
- CPU 占用是处理耗时除以送入音频的时长。采样率 16 kHz，共 3 轮，每轮 8 帧。Feed 与 Fetch 分开计时，合计是两者相加。
- 合计超过 100% 时，单核无法在这段音频时间内处理完。
- 1 麦 ``AFE_TYPE_MIMO`` 创建失败。该类型要求 2 到 4 个麦克风。
- 1 麦 ``AFE_TYPE_FAR_FIELD`` 会关闭 SE，走单麦路径。

三块芯片使用同一套配置。ESP32-P4 为 400 MHz，ESP32-S31 为 320 MHz，ESP32-S3 为 240 MHz。

下图用同一把尺比较 12 种配置的单核 CPU 占用。虚线是 100%。线右侧的配置在这段音频时间内处理不完。

.. only:: html

   .. figure:: ../../_static/AFE_CPU_Usage_Comparison_EN.png
      :alt: ESP32-P4、ESP32-S31、ESP32-S3 在 FD、FAR_FIELD、MIMO 和 1 到 4 麦下的 CPU 占用
      :width: 100%

      CPU 占用是 feed 与 fetch 耗时之和除以送入音频的时长。

ESP32-P4
^^^^^^^^

ESP32-P4 v3.1，CPU 400 MHz。

.. list-table:: ESP32-P4，1 到 4 个麦克风
   :header-rows: 1
   :widths: 16 10 16 14 12 12 12

   * - 模式
     - 麦克风
     - 内部 RAM (KB)
     - PSRAM (KB)
     - Feed (%)
     - Fetch (%)
     - 合计 (%)
   * - FD
     - 1
     - 12.7
     - 967.0
     - 12.6
     - 12.4
     - 25.0
   * - FD
     - 2
     - 45.8
     - 1290.5
     - 28.6
     - 18.6
     - 47.1
   * - FD
     - 3
     - 45.9
     - 1548.5
     - 42.8
     - 21.8
     - 64.5
   * - FD
     - 4
     - 46.0
     - 1894.6
     - 61.8
     - 24.8
     - 86.6
   * - FAR_FIELD
     - 1
     - 21.4
     - 557.9
     - 5.3
     - 10.4
     - 15.6
   * - FAR_FIELD
     - 2
     - 21.5
     - 943.3
     - 20.1
     - 10.6
     - 30.7
   * - FAR_FIELD
     - 3
     - 21.5
     - 1317.0
     - 32.6
     - 10.6
     - 43.2
   * - FAR_FIELD
     - 4
     - 21.5
     - 1818.8
     - 50.6
     - 10.6
     - 61.2
   * - MIMO
     - 1
     - —
     - —
     - —
     - —
     - —
   * - MIMO
     - 2
     - 41.9
     - 1331.9
     - 19.2
     - 19.1
     - 38.3
   * - MIMO
     - 3
     - 46.6
     - 1725.8
     - 32.1
     - 25.6
     - 57.7
   * - MIMO
     - 4
     - 51.1
     - 2248.1
     - 50.8
     - 32.0
     - 82.8

ESP32-S31
^^^^^^^^^

ESP32-S31 v0.0，CPU 320 MHz。

.. list-table:: ESP32-S31，1 到 4 个麦克风
   :header-rows: 1
   :widths: 16 10 16 14 12 12 12

   * - 模式
     - 麦克风
     - 内部 RAM (KB)
     - PSRAM (KB)
     - Feed (%)
     - Fetch (%)
     - 合计 (%)
   * - FD
     - 1
     - 12.9
     - 964.7
     - 18.4
     - 17.4
     - 35.8
   * - FD
     - 2
     - 45.7
     - 1288.2
     - 41.6
     - 25.6
     - 67.1
   * - FD
     - 3
     - 45.8
     - 1546.2
     - 61.8
     - 29.6
     - 91.4
   * - FD
     - 4
     - 45.9
     - 1892.3
     - 88.8
     - 34.0
     - 122.8
   * - FAR_FIELD
     - 1
     - 21.4
     - 557.9
     - 9.7
     - 15.3
     - 25.0
   * - FAR_FIELD
     - 2
     - 21.5
     - 943.3
     - 27.2
     - 15.7
     - 42.9
   * - FAR_FIELD
     - 3
     - 21.5
     - 1317.0
     - 45.3
     - 15.8
     - 61.1
   * - FAR_FIELD
     - 4
     - 21.5
     - 1818.8
     - 71.4
     - 16.3
     - 87.7
   * - MIMO
     - 1
     - —
     - —
     - —
     - —
     - —
   * - MIMO
     - 2
     - 41.9
     - 1329.6
     - 26.2
     - 25.8
     - 52.0
   * - MIMO
     - 3
     - 46.6
     - 1723.5
     - 44.9
     - 34.1
     - 78.9
   * - MIMO
     - 4
     - 51.1
     - 2245.8
     - 71.8
     - 42.4
     - 114.2

ESP32-S3
^^^^^^^^

ESP32-S3 v0.1，CPU 240 MHz。

.. list-table:: ESP32-S3，1 到 4 个麦克风
   :header-rows: 1
   :widths: 16 10 16 14 12 12 12

   * - 模式
     - 麦克风
     - 内部 RAM (KB)
     - PSRAM (KB)
     - Feed (%)
     - Fetch (%)
     - 合计 (%)
   * - FD
     - 1
     - 46.0
     - 935.8
     - 27.5
     - 20.1
     - 47.6
   * - FD
     - 2
     - 45.8
     - 1259.3
     - 59.2
     - 30.2
     - 89.4
   * - FD
     - 3
     - 45.8
     - 1517.3
     - 89.8
     - 35.6
     - 125.5
   * - FD
     - 4
     - 46.0
     - 1863.4
     - 133.1
     - 41.3
     - 174.4
   * - FAR_FIELD
     - 1
     - 21.4
     - 557.9
     - 18.1
     - 21.7
     - 39.9
   * - FAR_FIELD
     - 2
     - 21.5
     - 943.3
     - 47.2
     - 22.9
     - 70.0
   * - FAR_FIELD
     - 3
     - 21.5
     - 1317.0
     - 77.8
     - 23.0
     - 100.8
   * - FAR_FIELD
     - 4
     - 21.5
     - 1818.8
     - 124.8
     - 23.1
     - 147.9
   * - MIMO
     - 1
     - —
     - —
     - —
     - —
     - —
   * - MIMO
     - 2
     - 41.9
     - 1300.7
     - 45.4
     - 29.4
     - 74.8
   * - MIMO
     - 3
     - 46.5
     - 1694.6
     - 77.0
     - 38.9
     - 115.9
   * - MIMO
     - 4
     - 51.1
     - 2216.9
     - 125.8
     - 48.2
     - 174.1

典型应用
^^^^^^^^

- **近场全双工（单麦或多麦）** → ``AFE_TYPE_FD``，打开 WakeNet，读取 ``result->data``。
- **远场多麦语音界面** → ``AFE_TYPE_FAR_FIELD``，通过 layout API 传入坐标，读取 ``result->data``。
- **需要分离多声源或按方向处理** → ``AFE_TYPE_MIMO``\ （必须配置 VADNet）。读取 ``result->data`` 做主识别；用 ``result->channels`` / ``raw_data`` 拿各声源 PCM、DOA、VAD 与唤醒信息。用 ``mixer`` 选择仅 VAD 或 VAD + WakeNet。


性能测试
--------

**测试方法与配置：**

- **测试平台与模式：** ESP32-P4（400 MHz，``AFE_MODE_HIGH_PERF``），通过 ``emu_test`` 仿真生成 AFE 输出。
- **麦克风输入格式：** 4 麦使用 ``MMMMR``，2 麦使用 ``MMXXR``（基于 4 麦环形阵列坐标，``MMXXR`` 自动选取前 2 路有效麦克风）。
- **AFE 配置：**

  - ``FAR_FIELD (AECNET1, NS off)``：``AFE_TYPE_FAR_FIELD`` 配合 ``AEC_MODE_AECNET1``\ （``aecnet1``），开启 ``wakenet_init = true``\ （WakeNet10 ``xiaoduxiaodu``）、``vad_init = true``\ （VADNet1 medium），关闭 ``ns_init = false``。
  - ``FAR_FIELD (AECNET1 + NSNet4)``：同上，保持默认 ``ns_init = true`` 并启用 ``nsnet4``。
  - ``MIMO (NS off)``：``AFE_TYPE_MIMO`` 默认配置（``AEC_MODE_DR_HIGH_PERF``、WakeNet10 ``xiaoduxiaodu``、VADNet1 medium、``ns_init = false``、``mixer = AFE_MIXER_MODE_WW_VAD``）。

- **测试场景（每场景含 100 句唤醒 + ASR 语料）：**

  - **无噪声（Silence）：** 安静环境（动态切换说话人方位）。
  - **单平稳噪声（Pink Noise）：** 单路平稳粉红噪声干扰。
  - **单语音噪声（News ZH）：** 单路中文新闻人声干扰。
  - **双噪声（Pink + News ZH）：** 平稳粉红噪声 + 中文新闻人声双干扰（0 dB SNR）。

.. only:: html

   .. figure:: ../../_static/AFE_Performance_Comparison_EN.png
      :alt: ESP32-P4 上 FAR_FIELD (AECNET1) 与 MIMO (NS off) 在 2 麦和 4 麦、四种噪声场景下的唤醒率与 ASR WER 对比
      :width: 100%

      ESP32-P4 在四种噪声场景下的唤醒率（左）与唤醒后 ASR WER（右）对比。标注为 ``N/A`` 的项表示输出仍含两个声源，无法有效评测单说话人 ASR WER。

唤醒词测试
^^^^^^^^^^

每个场景统计 100 句唤醒语料的唤醒率（``wakeup_state == 1``），存在误唤醒（FA）时在括号中注明。

.. list-table:: ESP32-P4 唤醒词测试结果（每场景 100 句）
   :header-rows: 1
   :widths: 30 14 14 14 14 14

   * - 模式
     - 麦克风（格式）
     - 无噪声
     - 单平稳噪声
     - 单语音噪声
     - 双噪声
   * - FAR_FIELD (AECNET1, NS off)
     - 4 (``MMMMR``)
     - 97.0%
     - 96.0% (1 FA)
     - 96.0%
     - 95.0%
   * - FAR_FIELD (AECNET1, NS off)
     - 2 (``MMXXR``)
     - 97.0%
     - 95.0%
     - 96.0%
     - 84.0%
   * - FAR_FIELD (AECNET1 + NSNet4)
     - 4 (``MMMMR``)
     - 97.0%
     - 96.0%
     - 97.0%
     - 96.0%
   * - FAR_FIELD (AECNET1 + NSNet4)
     - 2 (``MMXXR``)
     - 97.0%
     - 96.0%
     - 96.0%
     - 81.0%
   * - MIMO (NS off)
     - 4 (``MMMMR``)
     - 97.0%
     - 96.0% (1 FA)
     - 96.0%
     - 95.0%
   * - MIMO (NS off)
     - 2 (``MMXXR``)
     - 97.0%
     - 96.0%
     - 97.0%
     - 79.0%

ASR 测试
^^^^^^^^

当检测到唤醒词（``wakeup_state == 1``）后触发 ASR 识别；当连续 VAD 静音（``vad_state == 0``）超过 2 s 或触发下一次唤醒词时结束当前轮次。识别模型使用 ``Qwen3-ASR-1.7B``，统计已唤醒句的字错误率（WER / CER）。

.. note::

   表中标注为 **N/A** 的测试项已做遮蔽：此类情况下 AFE 输出中仍同时包含目标说话人与干扰人声两个声源，无法有效测试单说话人 ASR WER。

.. list-table:: ESP32-P4 唤醒后 ASR WER 测试结果（Qwen3-ASR-1.7B，越低越好）
   :header-rows: 1
   :widths: 30 14 14 14 14 14

   * - 模式
     - 麦克风（格式）
     - 无噪声
     - 单平稳噪声
     - 单语音噪声
     - 双噪声
   * - FAR_FIELD (AECNET1, NS off)
     - 4 (``MMMMR``)
     - 7.43%
     - 54.26%
     - N/A
     - N/A
   * - FAR_FIELD (AECNET1, NS off)
     - 2 (``MMXXR``)
     - 7.54%
     - 52.73%
     - N/A
     - N/A
   * - FAR_FIELD (AECNET1 + NSNet4)
     - 4 (``MMMMR``)
     - 6.22%
     - 59.05%
     - N/A
     - N/A
   * - FAR_FIELD (AECNET1 + NSNet4)
     - 2 (``MMXXR``)
     - 6.22%
     - 58.21%
     - N/A
     - N/A
   * - MIMO (NS off)
     - 4 (``MMMMR``)
     - 6.66%
     - 8.97%
     - 6.57%
     - 8.95%
   * - MIMO (NS off)
     - 2 (``MMXXR``)
     - 6.66%
     - 8.51%
     - 44.11%
     - N/A

**测试结论：**

- **4 麦 MIMO (NS off)** 在全部四种场景下均保持高唤醒率（95%–97%）与低 ASR WER（**6.57%–8.97%**）；即便在中文人声干扰与 0 dB 双噪声下仍能有效分离目标说话人。
- **2 麦 MIMO (NS off)** 在无噪声（6.66%）和单平稳噪声（8.51%）下表现良好；在动态中文人声干扰下退化至 44.11%，在双噪声（3 个同时发声源 > 2 麦）欠定条件下无法分离双声源。
- **FAR_FIELD (AECNET1)** 的 WakeNet 运行在全部 BSS 通道上，4 麦唤醒率可达 95%–97%；但其 ASR 输出（``result->data``）来自单通道 NLP 旁路而非 BSS 分离通道，因此无论是否开启 ``NSNet4``，竞争人声仍会残留在输出中导致无法有效评测 ASR WER。