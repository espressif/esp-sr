AFE 声学前端算法框架
====================

:link_to_translation:`en:[English]`

概述
----

AFE（Audio Front End）处理多通道麦克风和播放参考信号，用于唤醒词检测、语音识别和语音通话。

按 **麦克风数量** 和 **输出形态** 选择路径：

- **MISO pipeline**（推荐）：1-4 个麦克风，**单通道** 输出。NS/AGC 读取 AEC 之后的第 0 通道。BSS 和 WakeNet 走多通道路径。
- **MIMO pipeline**（实验）：VADnet 选出通道后相加，NS 和输出都是单通道。仍在验证中。

AEC、BSS、WakeNet、NS、AGC 和 VAD 是这两条 pipeline 里的处理级。下面的图只表示模块顺序。

.. note::

   创建配置时优先使用 ``AFE_TYPE_FD``（全双工）或 ``AFE_TYPE_FAR_FIELD``（多麦远场）。
   ``AFE_TYPE_SR``、``AFE_TYPE_VC``、``AFE_TYPE_VC_8K`` 在本版本仍可使用，但将在 V3.1 移除。
   选用它们会打印 warning，请迁移到 ``AFE_TYPE_FD``。


选择 Pipeline
-------------

.. list-table::
   :widths: 18 18 22 22 20
   :header-rows: 1

   * - Pipeline
     - 麦克风数
     - 输出
     - 常用 ``afe_type``
     - 状态
   * - MISO
     - 1-4
     - 1 通道
     - ``AFE_TYPE_FD`` 或 ``AFE_TYPE_FAR_FIELD``
     - 稳定（默认）
   * - MIMO
     - 2-4
     - VADnet 相加后的 1 通道
     - 待定 / 实验接口
     - 实验


远场模式
--------

``AFE_TYPE_FAR_FIELD`` 是面向两个及以上麦克风的远场模式。它保持 FD pipeline，并改动这条路径的前端：

- FD 的 AEC 换成 DR AEC，同时做回声消除和去混响。
- 该路径上启用去混响级。

说话人离阵列较远、房间混响影响唤醒或命令识别时使用它。请用 ``afe_config_init_with_layout()`` 创建配置，让波束和 DOA 拿到阵列几何。近场和一般全双工产品继续使用 ``AFE_TYPE_FD``。


算法模块
--------

各模块通过 ``afe_config_t`` 打开或关闭。

.. list-table::
   :widths: 22 78
   :header-rows: 1

   * - 模块
     - 作用
   * - AEC
     - 用播放参考通道消除扬声器回声。
   * - BSS
     - 把 2-4 麦的混合信号分离成更接近各声源的通道。
   * - NS
     - 抑制单通道里的残留噪声（NSNet 或 WebRTC NS）。
   * - VAD / VADnet
     - 检测语音活动。MIMO 里还用来选择通道。
   * - AGC
     - 调整输出电平（常与 WebRTC 一起使用）。
   * - WakeNet
     - 在 fetch 侧音频上检测唤醒词。
   * - DOA（可选）
     - 提供麦克风坐标后估计声源方向。


Pipeline 数据流
---------------

箭头上的标注表示单通道或多通道。色块范围分别是 feed task 和 fetch task。

MISO Pipeline
^^^^^^^^^^^^^

.. figure:: ../../_static/afe_miso_pipeline.svg
   :alt: MISO pipeline 数据流
   :align: center
   :width: 100%

   MISO 数据流。NS/AGC 读取 AEC 之后的第 0 通道。

MISO 是默认路径，``result->data`` 始终是一路。
只有 2-4 个麦克风时才运行 BSS。WakeNet 只上报唤醒状态，不进入输出音频。

MIMO Pipeline
^^^^^^^^^^^^^

.. figure:: ../../_static/afe_mimo_pipeline.svg
   :alt: MIMO pipeline 数据流
   :align: center
   :width: 100%

   MIMO 数据流。选出的通道在 NS 之前相加。

.. warning::

   MIMO 仍是实验功能。选路规则可能变化。在该路径验证完成之前，请使用 MISO。

VADnet 选出有效通道，这些通道相加后，NS 和 ``result->data`` 都是单通道。


输入格式
--------

``input_format`` 描述交织输入的通道排列。每个字符对应一个槽位。

``X`` 和 ``N`` 的区别在于麦克风 **布局** 必须和物理阵列对齐：

- ``N`` 表示这个槽位 **没有麦克风**（未使用的 codec 通道或空硬件槽）。不占坐标。
- ``X`` 表示麦克风 **已经安装**，但 AFE 不使用它的音频。它仍然占一项 ``mic_coord``，顺序与 ``M`` 相同，这样后面的麦克风在波束和 DOA 使用的几何里不会错位。

+-----------+---------------------------+------------------+
| 字符      | 音频                      | ``mic_coord``    |
+===========+===========================+==================+
| ``M``     | 有效麦克风，送入 AFE     | 一项             |
+-----------+---------------------------+------------------+
| ``X``     | 物理麦克风存在，音频跳过 | 一项，保留布局   |
+-----------+---------------------------+------------------+
| ``R``     | 播放参考                  | 无               |
+-----------+---------------------------+------------------+
| ``N``     | 该槽位没有麦克风         | 无               |
+-----------+---------------------------+------------------+

**示例：**

- ``"MR"``：1 个有效麦 + 参考。1 项坐标。
- ``"MMR"``：2 个有效麦 + 参考。2 项坐标。
- ``"MMNR"``：2 个有效麦、1 个非麦槽位、参考。``N`` 不占坐标，仍然是 2 项坐标。
- ``"MXMXR"``：4 麦板，第 2、第 4 个麦克风被屏蔽。``mic_coord`` 按 ``M``/``X`` 顺序有 **四** 项。AFE 只使用两个 ``M`` 及其坐标（第 0 项和第 2 项）。

.. note::

   输入必须是 **通道交织** 的 16-bit PCM（通常为 16 kHz）。


.. _microphone-layout:

麦克风布局
----------

新配置应通过 ``afe_config_init_with_layout()`` 同时传入通道字符串和阵列几何。该调用会把有效麦克风的坐标写入 AFE 配置；多麦语音增强打开时，还会启用 DOA（``AFE_SE_BSS_WITH_DOA``）。波束和 DOA 都需要这套几何。

``afe_config_init()`` 只解析 ``input_format``，``mic_coord`` 为空。只有不需要方向和波束时才使用它。``afe_set_input_layout()`` 可以把布局补到已有配置上。

坐标遵循 ``esp_mic_layout.h``：

- 右手笛卡尔坐标，单位为米。阵列中心放在原点。
- ``x``：从左到右。``+x`` 为 0 度。
- ``y``：从 ``+z`` 向下看，``+y`` 在 ``+x`` 逆时针 90 度。
- ``z``：从下到上。平面阵列的 ``z`` 为 0。
- 方位角从 ``+x`` 朝 ``+y`` 增加。0 度和 360 度是同一方向。DOA 和波束的 ``loc_phi`` 使用这个角度。
- 每个 ``M`` 和 ``X`` 对应一项 ``PlaneCoord``，按这个顺序排列。``R`` 和 ``N`` 跳过。
- ``mic_coord[i]`` 是产生第 ``i`` 路有效通道的麦克风。交换两路音频时，必须同时交换对应坐标。DOA 和波束必须使用同一阵列、同一通道顺序。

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
    static const PlaneCoord mic_coord[] = {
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


AFE 类型
--------

.. list-table::
   :widths: 28 52 20
   :header-rows: 1

   * - 类型
     - 用途
     - 状态
   * - ``AFE_TYPE_FD``
     - 单麦或多麦全双工，按配置做非线性处理
     - 推荐
   * - ``AFE_TYPE_FAR_FIELD``
     - 在 FD 上使用 DR AEC 和去混响，用于远场识别
     - 推荐用于 2 麦及以上
   * - ``AFE_TYPE_SR``
     - 旧的语音识别默认值
     - V3.1 弃用
   * - ``AFE_TYPE_VC``
     - 旧的 16 kHz 语音通话默认值
     - V3.1 弃用
   * - ``AFE_TYPE_VC_8K``
     - 旧的 8 kHz 语音通话默认值
     - V3.1 弃用


AFE API
-------

在 ``menuconfig`` → ``ESP Speech Recognition`` 中选择需要的模型（WakeNet、VAD、NS 等），然后按下面的步骤调用。

参考实现：:project_file:`test_apps/esp-sr-afe/main/test_afe.cpp` 和 `esp-skainet/examples <https://github.com/espressif/esp-skainet/tree/master/examples>`__。

步骤 1：初始化配置
^^^^^^^^^^^^^^^^^^

优先使用 ``afe_config_init_with_layout()``，这样波束和 DOA 能拿到麦克风几何。``M`` / ``X`` 的坐标规则见 :ref:`麦克风布局 <microphone-layout>`。

.. code-block:: c

    srmodel_list_t *models = esp_srmodel_init("model");
    /* +x 0 deg, +y 90 deg, -x 180 deg, -y 270 deg */
    static const PlaneCoord mic_coord[] = {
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
- ``afe_type``：优先 ``AFE_TYPE_FD`` 或 ``AFE_TYPE_FAR_FIELD``。
- ``afe_mode``：``AFE_MODE_LOW_COST`` 或 ``AFE_MODE_HIGH_PERF``。

``afe_config_init()`` 只解析格式，不设置坐标：

.. code-block:: c

    afe_config_t *afe_config = afe_config_init("MMR", models, AFE_TYPE_FD, AFE_MODE_HIGH_PERF);

步骤 2：创建实例
^^^^^^^^^^^^^^^^

.. code-block:: c

    const esp_afe_sr_iface_t *afe_handle = esp_afe_handle_from_config(afe_config);
    esp_afe_sr_data_t *afe_data = afe_handle->create_from_config(afe_config);

``esp_afe_handle_from_config()`` 根据 ``afe_config`` 选择具体的 MISO 实现（单麦或多麦内部路径）。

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
    int16_t *processed_audio = result->data;          /* 主输出 */
    vad_state_t vad_state = result->vad_state;
    wakenet_state_t wakeup_state = result->wakeup_state;

    if (result->vad_cache_size > 0) {
        int16_t *vad_cache = result->vad_cache;       /* 拼接语句时放到前面 */
    }

    /* 实验 / 高级：pipeline 提供多通道原始输出时使用 */
    if (result->raw_data && result->raw_data_channels > 0) {
        int16_t *raw = result->raw_data;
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
     - 主 PCM。MISO 为单通道。
   * - ``vad_state``
     - 输出路径上的语音 / 静音状态。
   * - ``vad_cache`` / ``vad_cache_size``
     - 语音起始被截断时，可拼到前面的音频。
   * - ``wakeup_state`` / ``wake_word_index``
     - WakeNet 检测状态。
   * - ``trigger_channel_id``
     - 与唤醒或输出决定相关的通道下标。
   * - ``doa``
     - 可选的声源方向。
   * - ``raw_data`` / ``raw_data_channels``
     - pipeline 提供多通道原始输出时使用（面向 MIMO）。


基本示例
--------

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
           /* res->data, res->data_size, res->vad_state, res->wakeup_state, ... */
       }

       afe_handle->destroy(afe_data);
       vTaskDelete(NULL);
   }

   void create_afe_task(srmodel_list_t *models)
   {
       /* 两颗麦在 x 轴上：+x 为 0 度，-x 为 180 度。 */
       static const PlaneCoord mic_coord[] = {
           { 0.02f, 0.0f, 0.0f},
           {-0.02f, 0.0f, 0.0f},
       };
       afe_input_layout_t layout = {
           .input_format = "MMR",
           .mic_coord = mic_coord,
       };
       afe_config_t *afe_config = afe_config_init_with_layout(&layout, models, AFE_TYPE_FD, AFE_MODE_HIGH_PERF);
       afe_handle = esp_afe_handle_from_config(afe_config);
       esp_afe_sr_data_t *afe_data = afe_handle->create_from_config(afe_config);
       afe_config_free(afe_config);

       xTaskCreatePinnedToCore(&feed_task, "feed", 8 * 1024, (void *)afe_data, 5, NULL, 0);
       xTaskCreatePinnedToCore(&fetch_task, "detect", 4 * 1024, (void *)afe_data, 5, NULL, 1);
   }


典型应用
--------

原有的语音识别和语音通话示意图仍可作为产品示例，对应到上面的 pipeline：

- **音箱上的唤醒 + 命令 / ASR** → MISO（1-4 麦），``AFE_TYPE_FD``，打开 WakeNet，读取 ``result->data``。
- **远场多麦语音界面** → MISO，使用 ``AFE_TYPE_FAR_FIELD`` 默认值，通过 layout API 传入坐标。
- **保留分离后的说话人 / 调试多声源** → 实验中的 MIMO，不要当作量产默认路径。

.. figure:: ../../_static/AFE_SR_overview.png
   :alt: 语音识别类产品流程

.. figure:: ../../_static/AFE_VOIP_overview.png
   :alt: 语音通话类产品流程


