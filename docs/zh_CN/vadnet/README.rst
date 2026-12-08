语音活动检测模型
==============================

:link_to_translation:`en:[English]`

VADNet 是一个基于神经网络的语音活动检测模型，专为低功耗嵌入式MCU设计。

概述
--------

VADNet 采用了与 WakeNet 相似的模型结构和数据处理流程，更多实现细节可参考 :doc:`WakeNet <../wake_word_engine/README>` 中的说明。

VADNet 训练数据包括了大约5000小时中文数据， 5000 小时英文数据，还有5000小时的多语言数据。

使用VADNet
-----------

-  选择VADNet模型

    ::
        
        idf.py menuconfig
        ESP Speech Recognition -> Select voice activity detection -> voice activity detection (vadnet1 medium).

-  运行VADNet

    VADNet 当前集成在 :doc:`音频前端处理模块 <../audio_front_end/README>` 中，默认处于启用状态，通过AFE的fetch接口返回检测结果。

    常用VAD参数配置如下：

    ::
        
        afe_config->vad_init = true           // 是否在AFE流水线中初始化VAD，默认启用
        afe_config->vad_min_noise_ms = 1000;  // 噪声/静音段的最短持续时间（毫秒）
        afe_config->vad_min_speech_ms = 128;  // 语音段的最短持续时间（毫秒）
        afe_config->vad_delay_ms = 128;       // VAD首帧触发到语音首帧数据的延迟量
        afe_config->vad_mode = VAD_MODE_1;    // 模式值越大，语音触发概率越高
    
    如需临时启用/禁用/重置VADNet，可使用以下接口：

    ::

        afe_handle->disable_vad(afe_data);  // 禁用VAD
        afe_handle->enable_vad(afe_data);    // 启用VAD
        afe_handle->reset_vad(afe_data);    // 重置VAD状态

- VAD缓存与检测

    VAD配置中的两个特性可能导致语音首帧触发延迟：

    1. VAD算法固有延迟：VAD无法在首帧精准触发，可能有1-3帧延迟
    2. 防误触机制：需持续触发时间达到配置参数`vad_min_speech_ms`才会正式触发

    为避免上述原因导致语音首字截断，AFE V2.0新增了VAD缓存机制。可通过检查vad_cache_size判断是否需要保存VAD缓存：

    ::
       
        afe_fetch_result_t* result = afe_handle->fetch(afe_data); 
        if (result->vad_cache_size > 0) {
            printf("vad cache size: %d\n", result->vad_cache_size);
            fwrite(result->vad_cache, 1, result->vad_cache_size, fp);
        }

        printf("vad state: %s\n", res->vad_state==VAD_SILENCE ? "noise" : "speech");

资源消耗
--------

下表是 ``examples/vadnet`` 上 ``vadnet1_medium``、1 到 5 通道的实测。每个通道数单独调用一次 ``create()``，模式为 ``VAD_MODE_0``，最短语音 128 ms，最短噪声 1000 ms。同一段单声道音频复制到每个通道。内存是 ``create()`` 占用的堆，不含检测用的 PCM 缓冲区。CPU 占用是 ``detect()`` 平均耗时除以 32 ms 帧长（512 个采样，16 kHz）。``detect()`` 分 3 步完成一次推理，统计前丢掉 9 次调用，再平均随后 111 次。能量门限设为 -100 dBFS，耗时仍包含完整模型推理。

下图比较 ESP32-P4、ESP32-S31 和 ESP32-S3 在 1 到 5 通道下的单核 CPU 占用。

.. only:: html

   .. figure:: ../../_static/VADNet_CPU_Usage_Comparison_EN.png
      :alt: vadnet1_medium 在 ESP32-P4、ESP32-S31、ESP32-S3 上 1 到 5 通道的 CPU 占用
      :width: 100%

      CPU 占用是 ``detect()`` 平均耗时除以 32 ms 帧长。

ESP32-S3
~~~~~~~~

.. list-table:: ESP32-S3，vadnet1_medium，1 到 5 通道
   :header-rows: 1
   :widths: 12 18 16 18 16

   * - 通道数
     - 内部 RAM (KB)
     - PSRAM (KB)
     - 每帧耗时 (us)
     - CPU 占用 (%)
   * - 1
     - 20.1
     - 299.2
     - 2264
     - 7.08
   * - 2
     - 24.3
     - 305.6
     - 3485
     - 10.89
   * - 3
     - 28.9
     - 311.9
     - 4712
     - 14.73
   * - 4
     - 33.3
     - 318.4
     - 5937
     - 18.55
   * - 5
     - 37.7
     - 324.7
     - 7160
     - 22.37

.. note::

   测试条件：ESP32-S3 v0.1 @ 240 MHz，指令 cache 32 KB，数据 cache 64 KB，数据 cache 行 64 B。Octal PSRAM 8 MB @ 80 MHz。

ESP32-S31
~~~~~~~~~

.. list-table:: ESP32-S31，vadnet1_medium，1 到 5 通道
   :header-rows: 1
   :widths: 12 18 16 18 16

   * - 通道数
     - 内部 RAM (KB)
     - PSRAM (KB)
     - 每帧耗时 (us)
     - CPU 占用 (%)
   * - 1
     - 19.8
     - 299.2
     - 1986
     - 6.21
   * - 2
     - 24.3
     - 305.6
     - 3240
     - 10.12
   * - 3
     - 28.8
     - 311.9
     - 4492
     - 14.04
   * - 4
     - 33.3
     - 318.4
     - 5739
     - 17.93
   * - 5
     - 37.7
     - 324.7
     - 6979
     - 21.81

.. note::

   测试条件：ESP32-S31 v0.0 @ 320 MHz，L1 指令 cache 16 KB，L1 数据 cache 64 KB，cache 行 64 B。Octal PSRAM 16 MB @ 250 MHz。

ESP32-P4
~~~~~~~~

.. list-table:: ESP32-P4，vadnet1_medium，1 到 5 通道
   :header-rows: 1
   :widths: 12 18 16 18 16

   * - 通道数
     - 内部 RAM (KB)
     - PSRAM (KB)
     - 每帧耗时 (us)
     - CPU 占用 (%)
   * - 1
     - 20.1
     - 299.2
     - 1321
     - 4.13
   * - 2
     - 24.3
     - 305.6
     - 2340
     - 7.31
   * - 3
     - 28.9
     - 311.9
     - 3351
     - 10.47
   * - 4
     - 33.3
     - 318.4
     - 4378
     - 13.68
   * - 5
     - 37.7
     - 324.7
     - 5378
     - 16.81

.. note::

   测试条件：ESP32-P4 v3.1 @ 400 MHz，L2 cache 256 KB，行 128 B。HEX PSRAM 32 MB @ 250 MHz。

