噪声抑制模型 (NSNet)
====================

:link_to_translation:`en:[English]`

NSNet 是一个基于深度学习的噪声抑制模型，面向低功耗嵌入式 MCU。

概述
----

NSNet 目前提供三个模型：**追求极致的人工智能语音降噪效果建议使用 nsnet2，降噪与语音失真达到平衡建议使用 nsnet3，需要由 PIE 协处理器或 ESP32-S3 Xtensa SIMD 加速 int16 推理时建议使用 nsnet4。**

``nsnet2`` 是一个量化后的神经网络降噪模型，具有以下特点：

- 采样率：16 kHz，16-bit PCM
- 帧长：1024 个采样点（64 ms），帧移：512 个采样点（32 ms）
- 基于 ERB 的频谱掩码：网络估计时频掩码并应用于带噪频谱
- 支持单通道处理，并支持多通道共享掩码模式（见下文 **多通道共享掩码处理**）
- 支持芯片：ESP32-S3、ESP32-S31 和 ESP32-P4

``nsnet3`` 是一个 float32 的降噪模型，具有以下特点：

- 采样率：16 kHz，16-bit PCM
- 帧长：512 个采样点（32 ms），帧移：256 个采样点（16 ms），端到端延迟更低
- 基于 ERB 的复数比掩码（CRM）：float32 推理，无量化损失，网络仅 48.2K 参数（权重约 100 KB）
- 支持单通道处理，并支持多通道共享掩码模式（与 nsnet2 相同的 ``create_mc()`` / ``process_mc()`` 语义）
- 支持芯片：ESP32-P4 和 ESP32-S31。暂不支持 ESP32-S3
- 单核 CPU 占用约 20%（ESP32-P4 @ 400 MHz 实测）

``nsnet4`` 是一个 int16 量化的降噪模型（GTCRN 架构），具有以下特点：

- 采样率：16 kHz，16-bit PCM
- 帧长：512 个采样点（32 ms），帧移：256 个采样点（16 ms），与 nsnet3 相同
- 基于 ERB 的复数比掩码（CRM）：int16 定点推理，在 ESP32-P4/S31 上由 PIE 协处理器加速，在 ESP32-S3 上由 Xtensa SIMD 加速
- 权重（约 194 KB）从 model 分区加载并在实例间共享。ESP32-P4/S31/S3 默认将权重和每实例状态放在 PSRAM；可通过 ``SR_NSN_NSNET4_WEIGHTS_INTERNAL`` 将共享权重块移到内部 SRAM
- 仅支持单通道处理：无多通道共享掩码后端（``create_mc()`` / ``process_mc()`` 为 ``NULL``）
- 支持芯片：ESP32-P4、ESP32-S31 和 ESP32-S3
- ESP32-P4 @ 400 MHz 单核 CPU 占用约 16%；ESP32-S3 的配置与 CPU 占用见下文实测数据

.. note::

   通过 ``idf.py menuconfig`` -> ``ESP Speech Recognition`` -> ``Select noise suppression model`` -> ``Deep noise suppression v2 (nsnet2)``、``Deep noise suppression v3 (nsnet3)`` 或 ``Deep noise suppression v4 (nsnet4)`` 选择模型。

使用 NSNet
----------

接口定义在 ``esp_nsn_iface.h`` 中。所有操作都通过 ``esp_nsn_iface_t`` 函数表完成，函数表由模型名获取。nsnet2 与 nsnet3 实现**完全相同**的接口，应用层无需区分模型。

**基本流程（单通道）：**

1. **获取模型接口并创建实例**

   .. code-block:: c

      #include "esp_nsn_iface.h"
      #include "esp_nsn_models.h"
      #include "model_path.h"

      srmodel_list_t *models = esp_srmodel_init("model");
      char *model_name = esp_srmodel_filter(models, ESP_NSNET_PREFIX, NULL);
      const esp_nsn_iface_t *nsnet = esp_nsnet_handle_from_name(model_name);
      esp_nsn_data_t *nsnet_data = nsnet->create(model_name);

2. **处理音频帧**

   每次调用 ``process()`` 消耗并返回 ``get_samp_chunksize()`` 个采样点——帧移取决于所选模型（nsnet2 为 512 个采样点即 32 ms，nsnet3 为 256 个采样点即 16 ms），缓冲区大小请按返回值分配：

   .. code-block:: c

      int chunk = nsnet->get_samp_chunksize(nsnet_data);  // nsnet2: 512, nsnet3: 256
      int16_t in[chunk], out[chunk];
      nsnet->process(nsnet_data, in, out);

3. **释放资源**

   .. code-block:: c

      nsnet->destroy(nsnet_data);

多通道共享掩码处理
------------------

对于多通道输入（例如麦克风阵列），``esp_nsn_iface_t`` 提供 ``create_mc()`` / ``process_mc()``：ERB 掩码只从参考通道估计**一次**，并应用于所有通道，因此每增加一路通道只需付出加窗/FFT/掩码施加/IFFT/重叠相加的开销，而无需再跑一次完整的网络。nsnet2 与 nsnet3 均支持该模式，语义完全一致。

.. code-block:: c

   /* 4 通道，以通道 0 作为掩码估计的参考通道 */
   esp_nsn_data_t *nsnet_data = nsnet->create_mc(model_name, 4, 0);

   int16_t *in[4]  = {ch0_in, ch1_in, ch2_in, ch3_in};   /* 每个指针指向 chunk 个采样点 */
   int16_t *out[4] = {ch0_out, ch1_out, ch2_out, ch3_out};
   nsnet->process_mc(nsnet_data, in, out);

约束与兼容性说明：

- ``channel_num`` 取值范围为 1 至 8；``ref_channel`` 必须小于 ``channel_num``。
- ``create_mc()`` / ``process_mc()`` 追加在 ``esp_nsn_iface_t`` 末尾，不支持多通道处理的模型中这两个指针为 ``NULL``，使用前请先检查（``examples/nsnet`` 应用中即是如此）。nsnet4 无多通道后端，请使用单通道 ``create()`` / ``process()`` （如有需要可逐通道调用）。
- 单通道 ``create()`` 等价于 ``create_mc(model_name, 1, 0)``；单通道行为与之前版本保持 bit 级一致，多通道运行的通道 0 输出与相同输入的单通道运行结果 bit 级一致。

nsnet3 权重加载
---------------

nsnet3 的权重以私有二进制形式存放在 ``model`` 分区（``nsnet3_data`` / ``nsnet3_index``，由 Kconfig 选项 ``SR_NSN_NSNET3`` 触发打包烧录）。第一个实例 ``create()`` 时动态分配一整块内存并将权重逐张量拷入（拷贝时按名字与长度逐条校验），最后一个实例 ``destroy()`` 后该块被释放——从不使用 nsnet3 的程序不占用这部分内存。权重、流式状态与激活缓冲全部位于 PSRAM（约 240 KB），几乎不占用内部 SRAM；无 PSRAM 的目标自动使用内部 SRAM。

nsnet4 权重加载与内存放置
-------------------------

nsnet4 的 int16 权重以私有二进制形式存放在 ``model`` 分区（ESP32-P4/S31/S3 由 Kconfig 选项 ``SR_NSN_NSNET4`` 触发打包烧录）。第一个实例 ``create()`` 时解析权重块（约 184 KB，含由模型文件导出的激活查找表），逐条记录校验后放入一个共享堆块，跨实例引用计数，最后一个实例 ``destroy()`` 后释放。每实例状态（流式历史与帧工作区）另需约 170 KB。

ESP32-P4/S31/S3 默认全部位于 PSRAM。ESP32-S3 优化后的默认配置单实例实测占用 360052 字节 PSRAM 和 64 字节内部堆。开启 ``SR_NSN_NSNET4_WEIGHTS_INTERNAL`` 可将 188736 字节共享权重块移入内部 SRAM。该选项属于库构建配置，使用预编译库的应用不能通过自己的 Kconfig 改变分配位置。ESP32-P4/S31 单实例约使用 350 KB PSRAM，内部 SRAM 占用几乎为零；在 nn_beamforming_v2 这类多实例管线中，内部权重也可提高推理速度。

示例
----

``examples/nsnet`` 应用演示了两种接口的用法：

- **SD 卡测试**：从 SD 卡读取 16 kHz 16-bit WAV 文件，处理**所有**输入通道（当输入多于一个通道时使用 ``create_mc()`` / ``process_mc()``，以通道 0 为参考通道），将降噪后的多通道 WAV 写回，并报告 CPU 占用、实时率和内存使用情况（同时写入 SD 卡上的性能日志文件）。
- **USB_SERIAL_JTAG 流式测试**：通过 USB 串口在 PC 主机与芯片之间流式传输音频。在主机侧运行：

  .. code-block:: bash

     python3 stream_host.py --port /dev/ttyACM1 --in test_4ch_in.wav --out out.wav

  主机发送交织排布的 16 kHz 16-bit 音频帧（每帧每通道 ``get_samp_chunksize()`` 个采样点），并读回降噪后的帧；输出 WAV 保留处理后的通道数。

资源消耗
--------

``nsnet3`` 暂不支持 ESP32-S3。以下 ESP32-S3 数据包含 ``nsnet2`` 和 ``nsnet4``。

在 ESP32-S3 v0.1 @ 240 MHz、Octal PSRAM 8 MB @ 80 MHz 上实测（flash @ 80 MHz）：

.. list-table::
   :header-rows: 1
   :widths: 18 16 18 16 22 16

   * - 模型（帧移）
     - 通道数
     - 内部 RAM (KB)
     - PSRAM (KB)
     - 每帧耗时 (us)
     - CPU 占用 (%)
   * - nsnet2（32 ms）
     - 1
     - 8.4
     - 386.5
     - 8167
     - 25.52
   * - nsnet2（32 ms）
     - 4（共享掩码）
     - 8.4
     - 423.7
     - 11412
     - 35.66
   * - nsnet4（16 ms，默认 PSRAM 权重）
     - 1
     - 0.1
     - 351.6
     - 10758
     - 67.24
   * - nsnet4（16 ms，内部权重，PSRAM @80 MHz）
     - 1
     - 184.8
     - 167.3
     - 9519
     - 59.5
   * - nsnet4（16 ms，内部权重，PSRAM @120 MHz）
     - 1
     - 184.8
     - 167.3
     - 9257
     - 57.9

.. note::

   - 测试条件：ESP32-S3 v0.1 @ 240 MHz，指令 cache 32 KB，数据 cache 64 KB，数据 cache 行 64 B。Octal PSRAM 8 MB @ 80 MHz。
   - 内存是 ``create()`` 或 ``create_mc()`` 占用的堆，不含检测用的 PCM 缓冲区。CPU 占用是 ``process()`` 平均耗时除以所选模型的帧移。统计前丢掉 20 帧，再平均随后的帧。
   - 默认 PSRAM 配置占用 360052 字节 PSRAM 和 64 字节内部堆。流式示例的音频缓冲也使用 PSRAM，实际加载 ``nsnet4`` 模型。
   - 数据来自完整处理 27.92 秒 ``Pub.wav`` 的全部 1746 帧，两次最终输出逐位一致。优化后 Unity CPU 为 65.8%，优化前为 80.7%；完整音频 CPU 从 82.41% 降至 67.24%，处理耗时降低约 18.4%。
   - 两行内部权重数据使用 Unity 3 秒静音测试（187 帧）。PSRAM @120 MHz 将 CPU 从 59.5% 降至 57.9%，内存占用不变。该配置同时启用 120 MHz Flash 和 Flash 高性能模式。启动日志确认 PSRAM @120 MHz；当前板的 Flash 型号提示不支持 HPM，但 16 项 nsnet4 测试均通过。Octal PSRAM @120 MHz 属于对温度敏感的实验特性。

在 ESP32-P4 @ 400 MHz 上实测（OCT PSRAM @ 250 MHz，flash @ 80 MHz）：

.. list-table::
   :header-rows: 1
   :widths: 20 16 18 22 24

   * - 模型（帧移）
     - 通道数
     - 内存位置
     - 每帧耗时 (us)
     - CPU 占用 (%)
   * - nsnet2（32 ms）
     - 1
     - 内部 SRAM
     - 4534
     - 14.2
   * - nsnet2（32 ms）
     - 4（共享掩码）
     - 内部 SRAM
     - 6476
     - 20.2
   * - nsnet3（16 ms）
     - 1
     - PSRAM
     - 3418
     - 21.37
   * - nsnet3（16 ms）
     - 1
     - 内部 SRAM
     - 3206
     - 20.04
   * - nsnet3（16 ms）
     - 4（共享掩码）
     - PSRAM
     - 4318
     - 26.99
   * - nsnet3（16 ms）
     - 4（共享掩码）
     - 内部 SRAM
     - 4018
     - 25.11
   * - nsnet4（16 ms）
     - 1
     - PSRAM
     - 2623
     - 16.39

.. note::

   - 采用共享掩码模式时，每增加一路通道的开销远小于运行一个独立实例（nsnet3 每通道约 +1.7 个百分点 CPU）。
   - nsnet3 对官方金标准音频的逐样本信噪比为 44.55 dB（与离线参考流式输出比对）。
   - nsnet4（int16，PIE 加速）单实例运行占用约 350 KB PSRAM，内部 SRAM 占用几乎为零；其流式输出在 ESP32-P4 与 ESP32-S31 之间逐位一致。
   - DNSMOS 见 :ref:`nsnet-dnsmos`。

在 ESP32-S31 @ 320 MHz、OCT PSRAM @ 250 MHz 上实测（nsnet3，16 ms 帧移，flash @ 80 MHz）：

.. list-table::
   :header-rows: 1
   :widths: 20 16 18 22 24

   * - 模型（帧移）
     - 通道数
     - 内存位置
     - 每帧耗时 (us)
     - CPU 占用 (%)
   * - nsnet3（16 ms）
     - 1
     - PSRAM
     - 5680
     - 35.50
   * - nsnet3（16 ms）
     - 1
     - 内部 SRAM
     - 4353
     - 27.21
   * - nsnet3（16 ms）
     - 4（共享掩码）
     - PSRAM
     - 6815
     - 42.59
   * - nsnet3（16 ms）
     - 4（共享掩码）
     - 内部 SRAM
     - 5387
     - 33.67
   * - nsnet4（16 ms）
     - 1
     - PSRAM
     - 4370
     - 27.32

.. note::

   - nsnet3 在 ESP32-S31 上的逐样本信噪比同样为 44.55 dB（与离线参考流式输出比对，与 ESP32-P4 一致）。
   - nsnet3 运行时占用 PSRAM 约 240 KB（权重约 100 KB 于第一个实例 ``create()`` 时从 model 分区动态拷入，最后一个实例 ``destroy()`` 后释放）、内部 SRAM 几乎为 0，CPU 占用如上表。
   - nsnet4 在 ESP32-S31 上的内存布局与 ESP32-P4 相同（约 350 KB PSRAM，内部 SRAM 几乎为 0），输出逐位一致。

.. _nsnet-dnsmos:

DNSMOS
------

ESP32-S3 与 ESP32-P4 分别处理同一段 16 kHz 单通道 ``Pub.wav`` （446797 个采样点，27.92 秒）。两次 S3 运行输出逐位一致。以 P4 输出为参考的 DNSMOS 分数和相对差异如下：

.. list-table::
   :header-rows: 1
   :widths: 16 18 18 24

   * - 指标
     - ESP32-P4
     - ESP32-S3
     - 相对差异
   * - SIG
     - 1.7653
     - 1.7677
     - 0.136%
   * - BAK
     - 3.5185
     - 3.5758
     - 1.628%
   * - OVL
     - 1.4087
     - 1.4172
     - 0.604%

三项相对差异的算术平均为 **0.789%**，且 S3 的三项分数均不低于 P4。测试使用 ESP32-S3 v0.1 @ 240 MHz、Octal PSRAM @ 80 MHz，以及 ESP32-P4 v3.1 @ 400 MHz、PSRAM @ 250 MHz；DNSMOS 使用官方 ``dnsmos_sig_bak_ovr.onnx`` 模型。

以下数据集为 ``array_onemic_nnoise_20230608``，按亚马逊声学认证标准录制。

.. list-table::
   :header-rows: 1
   :widths: 16 16

   * - 模型
     - DNSMOS
   * - nsnet1
     - 2.4
   * - nsnet2
     - 2.71

