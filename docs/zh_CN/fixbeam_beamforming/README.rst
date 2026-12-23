FixBeam 波束形成
================

:link_to_translation:`en:[English]`

概述
----

FixBeam 接收 16 kHz 三麦克风或四麦克风音频并输出一路 PCM16 音频，支持
ESP32-P4、ESP32-S31 和 ESP32-S3。算法实例和工作内存要求使用支持 8-bit 访问的
PSRAM；没有合适的 PSRAM 时，创建会失败，不会回退到内部 RAM。

公共 API
--------

包含 ``esp_fixbeam.h``。公共生命周期和流式处理 API 如下：

- ``esp_fixbeam_create()``
- ``esp_fixbeam_process()``
- ``esp_fixbeam_set_output_beam()``
- ``esp_fixbeam_reset()`` 和 ``esp_fixbeam_flush()``
- ``esp_fixbeam_destroy()``

接口风格与 ``esp_gsc`` 一致：创建函数返回句柄或 ``NULL``，其他函数返回
``void``。应用必须先检查创建结果，并保证传入的指针、麦克风数量和波束值
有效。

坐标与通道顺序
--------------

坐标单位为米，采用右手笛卡尔坐标系。从阵列上方观察，0 度指向 +x，
角度按逆时针增加：90 度为 +y，180 度为 -x，270 度为 -y。坐标数组
第 ``i`` 项必须对应音频第 ``i`` 通道。

``esp_fixbeam_create()`` 要求显式传入与 ``mic_num`` 相同数量的坐标。
四麦 UCA4 R5 cm 阵列的校准坐标为：

.. list-table::
   :header-rows: 1

   * - 通道
     - x (m)
     - y (m)
     - z (m)
   * - 0
     - 0.0493235491
     - 0
     - 0
   * - 1
     - 0.0010605989
     - 0.0493121449
     - 0
   * - 2
     - -0.0493235491
     - 0
     - 0
   * - 3
     - -0.0010605989
     - -0.0493121449
     - 0

.. note::

   上述四麦坐标适用于 ``ESP32-A1_4Mic_Sub V1.0 20260812``。

三麦采用相邻间距为 60 mm 的环形等边三角形阵列。坐标原点位于三个麦克风的
质心，Mic0 位于 +x 轴并标记为阵列 0 度位置，Mic1 和 Mic2 按逆时针依次位于
120 度和 240 度。外接圆半径为 ``0.060 / sqrt(3) = 0.0346410162`` 米：

.. list-table::
   :header-rows: 1

   * - 通道
     - 麦克风方位
     - x (m)
     - y (m)
     - z (m)
   * - 0
     - 0 度
     - 0.0346410162
     - 0
     - 0
   * - 1
     - 120 度
     - -0.0173205081
     - 0.0300000000
     - 0
   * - 2
     - 240 度
     - -0.0173205081
     - -0.0300000000
     - 0

Mic0 的阵列位置角度与输出波束角度是两个概念。输出波束仍以 +x 为 0 度，
并按逆时针增加。

输入与流式处理
--------------

分析帧长为 1024 个采样点，流式 hop 为 512 个采样点。每次调用
``esp_fixbeam_process()`` 必须传入 ``mic_num x 512`` 个 PCM16 采样点，其中
``mic_num`` 是创建时传入的 3 或 4。输入采用 planar（按通道连续）排布，三麦为
``[ch0(512), ch1(512), ch2(512)]``，四麦为
``[ch0(512), ch1(512), ch2(512), ch3(512)]``。每次输出 512 个单通道
PCM16 采样点，process 调用不会分配内存。

可在创建时选择固定的 0、90、180 或 270 度波束，也可随后通过
``esp_fixbeam_set_output_beam()`` 切换。这些数值是标称观察方向；实际波束
宽度由阵列坐标、频率和自适应权重共同决定，三麦与四麦配置应分别测量。

流末尾有 512 个采样点的 overlap 尾部。首次调用前的历史输入按零处理。
最后一个输入块处理完后，如需完整尾部，应调用一次
``esp_fixbeam_flush()`` 取出待输出的 512 个采样点。没有新的 process
调用时再次 flush，有效采样数为零。固定长度应用也可按自身延迟策略忽略
尾部，并将补零后的分块输出裁剪到所需长度。

最小示例
--------

.. code-block:: c

   #include "esp_fixbeam.h"

   plane_coord_t mic_coord[ESP_FIXBEAM_MIC_NUM] = {
       { 0.0493235491f,  0.0f,          0.0f},
       { 0.0010605989f,  0.0493121449f, 0.0f},
       {-0.0493235491f,  0.0f,          0.0f},
       {-0.0010605989f, -0.0493121449f, 0.0f},
   };

   fixbeam_handle_t *fixbeam =
       esp_fixbeam_create(mic_coord, ESP_FIXBEAM_MIC_NUM,
                          ESP_FIXBEAM_BEAM_90_DEG);
   if (fixbeam == NULL) {
       /* 参数无效或 PSRAM 不足。 */
       return;
   }

   int16_t input[ESP_FIXBEAM_MIC_NUM * ESP_FIXBEAM_HOP_SIZE] = {0};
   int16_t output[ESP_FIXBEAM_HOP_SIZE];
   esp_fixbeam_process(fixbeam, input, output);

   size_t valid_samples = 0;
   esp_fixbeam_flush(fixbeam, output, &valid_samples);
   esp_fixbeam_destroy(fixbeam);

三麦应用使用三项坐标、``mic_num = 3`` 和三通道输入缓冲：

.. code-block:: c

   plane_coord_t mic3_coord[3] = {
       { 0.0346410162f,  0.0f,  0.0f},
       {-0.0173205081f,  0.03f, 0.0f},
       {-0.0173205081f, -0.03f, 0.0f},
   };
   fixbeam_handle_t *fixbeam3 =
       esp_fixbeam_create(mic3_coord, 3, ESP_FIXBEAM_BEAM_0_DEG);
   if (fixbeam3 == NULL) {
       return;
   }
   int16_t input3[3 * ESP_FIXBEAM_HOP_SIZE] = {0};
   int16_t output3[ESP_FIXBEAM_HOP_SIZE];
   esp_fixbeam_process(fixbeam3, input3, output3);
   esp_fixbeam_destroy(fixbeam3);

性能与内存
----------

以下四麦数据使用 ESP-IDF ``v6.1-beta1-685-g6a9c44fe7e7``、512 点（32 ms）
hop 及各芯片配置的最高 CPU/PSRAM 频率测得：

- ESP32-P4：CPU 400 MHz，PSRAM 250 MHz
- ESP32-S31：CPU 320 MHz，PSRAM 250 MHz
- ESP32-S3：CPU 240 MHz，PSRAM 80 MHz

固定选择 270 度波束处理 10 秒测试音频，并排除前 20 个预热 hop 后：

.. list-table::
   :header-rows: 1

   * - 芯片
     - 平均处理时间
     - p95
     - 最大处理时间
     - CPU 占用
   * - ESP32-P4
     - 7.848 ms
     - 8.000 ms
     - 8.054 ms
     - 24.52%
   * - ESP32-S31
     - 11.182 ms
     - 11.354 ms
     - 11.443 ms
     - 34.94%
   * - ESP32-S3
     - 16.609 ms
     - 16.862 ms
     - 16.998 ms
     - 51.90%

在 0、90、180 和 270 度四个波束中，ESP32-P4、ESP32-S31 和 ESP32-S3
的最坏平均 CPU 占用分别为 25.01%、35.55% 和 52.79%；最坏单帧时间分别为
8.198 ms、11.563 ms 和 17.167 ms，均低于 32 ms 实时预算。

上述配置的四麦单实例使用 699,240 字节 PSRAM。句柄、算法状态、音频缓冲和
工作区均位于 PSRAM；FFT 库另外使用 96 字节共享内部 RAM 元数据。首次 process 不会继续
分配内存，销毁实例后内部 RAM 和 PSRAM 的堆变化量均恢复为零。

错误处理
--------

坐标为空、麦克风数量不是 3 或 4、波束无效或内存不足时，create 返回
``NULL``。其他接口遇到无效句柄、指针或波束时直接返回，不修改输出或状态。
``esp_fixbeam_destroy(NULL)`` 是安全的。开始一段相互独立的新音频流前，
可调用 ``esp_fixbeam_reset()`` 清除当前流状态。同一句柄不支持并发调用。
