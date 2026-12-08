WakeNet 唤醒词模型
===================

:link_to_translation:`en:[English]`

WakeNet 是一个基于神经网络，为低功耗嵌入式 MCU 设计的唤醒词模型，目前支持 5 个以内的唤醒词识别。

概述
----

WakeNet 的流程图如下：

.. figure:: ../../_static/wakenet_workflow.png
    :alt: overview

.. raw:: html

    <center>

.. raw:: html

    </center>

-  语音特征 (Speech Feature)
    我们使用 `MFCC <https://en.wikipedia.org/wiki/Mel-frequency_cepstrum>`__ 方法提取语音频谱特征。输入的音频文件采样率为 16 KHz，单声道，编码方式为 signed 16-bit。每帧窗宽和步长均为 30 ms。

.. only:: latex

    .. figure:: ../../_static/QR_MFCC.png
        :alt: overview

-  神经网络 (Neural Network)
    神经网络结构目前是 WakeNet10：

    -  WakeNet1、WakeNet2、WakeNet3、WakeNet4、WakeNet5、WakeNet6、WakeNet7 和 WakeNet8 已经停止使用。
    -  WakeNet10 是当前模型，支持 ESP32-C5、ESP32-C3、ESP32-C6、ESP32、ESP32-S3、ESP32-S31 和 ESP32-P4。
    -  WakeNet9 和 WakeNet9l 应用于 ESP32、ESP32-S3 和 ESP32-P4，模型基于 `Dilated Convolution <https://arxiv.org/pdf/1609.03499.pdf>`__ 结构。
    -  WakeNet9s 应用于 ESP32-C3、ESP32-C5 和 ESP32-C6，模型基于 `Dilated Convolution <https://arxiv.org/pdf/1609.03499.pdf>`__ 结构。

.. only:: latex

    .. figure:: ../../_static/QR_Dilated_Convolution.png
        :alt: overview

    注意，WakeNet5、WakeNet5X2 和 WakeNet5X3 的网络结构一致，但是 WakeNet5X2 和 WakeNet5X3 的参数比 WakeNet5 要多。

-  Keyword Trigger Method
    对连续的音频流，为准确判断关键词的触发，我们通过计算若干帧内识别结果的平均值 M，来判断是否触发。当 M 大于指定阈值，则发出触发的命令。

下表是较早的 WakeNet5、WakeNet8 和 WakeNet9 在 ESP32 与 ESP32-S3 上的唤醒词。当前模型是 WakeNet10。

.. _esp-open-wake-word:

+-----------------+-----------+-------------+-------------+-----------+-----------+-----------+-----------+
| Chip            | ESP32                                 | ESP32S3                                       |
+=================+===========+=============+=============+===========+===========+===========+===========+
| model           | WakeNet 5                             | WakeNet 8             | WakeNet 9             |
|                 +-----------+-------------+-------------+-----------+-----------+-----------+-----------+
|                 | WakeNet 5 | WakeNet 5X2 | WakeNet 5X3 | Q16       | Q8        | Q16       | Q8        |
+-----------------+-----------+-------------+-------------+-----------+-----------+-----------+-----------+
| Hi,Lexin        | √         | √           | √           |           |           |           | √         |
+-----------------+-----------+-------------+-------------+-----------+-----------+-----------+-----------+
| nihaoxiaozhi    | √         |             | √           |           |           |           | √         |
+-----------------+-----------+-------------+-------------+-----------+-----------+-----------+-----------+
| nihaoxiaoxin    |           |             | √           |           |           |           |           |
+-----------------+-----------+-------------+-------------+-----------+-----------+-----------+-----------+
| xiaoaitongxue   |           |             |             |           |           |           | √         |
+-----------------+-----------+-------------+-------------+-----------+-----------+-----------+-----------+
| Alexa           |           |             |             | √         |           |           | √         |
+-----------------+-----------+-------------+-------------+-----------+-----------+-----------+-----------+
| Hi,ESP          |           |             |             |           |           |           | √         |
+-----------------+-----------+-------------+-------------+-----------+-----------+-----------+-----------+
| Customized word |           |             |             |           |           |           | √         |
+-----------------+-----------+-------------+-------------+-----------+-----------+-----------+-----------+

WakeNet 的使用
---------------

-  WakeNet 模型选择

    WakeNet 模型选择请参考 :doc:`flash model 介绍 <../flash_model/README>` 。

    自定义的唤醒词，请参考 :doc:`乐鑫语音唤醒词定制流程 <ESP_Wake_Words_Customization>` 。

    自定义唤醒词服务目前支持中文、英语、法语、日语、德语、西班牙语、葡萄牙语和俄语。

-  WakeNet 模型运行

    WakeNet 目前包含在语音前端算法 :doc:`AFE <../audio_front_end/README>` 中，默认为运行状态，并将识别结果通过 AFE fetch 接口返回。

    如果用户无需使用 WakeNet 唤醒，请在 AFE 配置时选择：

    ::

        afe_config.wakenet_init = False.

    如果用户想临时关闭/打开 WakeNet, 请在运行过程中调用：

    ::

        afe_handle->disable_wakenet(afe_data)
        afe_handle->enable_wakenet(afe_data)

资源消耗
--------

下表是 ``examples/wakenet`` 上 ``wn10_hiesp`` 的实测。每个通道数调用一次 ``create()``，模式依次为 ``DET_MODE_90``、``DET_MODE_2CH_90``、``DET_MODE_3CH_90``、``DET_MODE_4CH_90``、``DET_MODE_5CH_90``。内存是 ``create()`` 占用的堆，不含检测用的 PCM 缓冲区。CPU 占用是 ``detect()`` 平均耗时除以帧长。帧长是 32 ms（512 个采样，16 kHz）。统计前丢掉 8 次调用，再平均随后 48 次。

下图比较 ESP32-P4、ESP32-S31 和 ESP32-S3 在 1 到 5 通道下的单核 CPU 占用。

.. only:: html

   .. figure:: ../../_static/WakeNet_CPU_Usage_Comparison_EN.png
      :alt: wn10_hiesp 在 ESP32-P4、ESP32-S31、ESP32-S3 上 1 到 5 通道的 CPU 占用
      :width: 100%

      CPU 占用是 ``detect()`` 平均耗时除以 32 ms 帧长。

ESP32-S3，wn10_hiesp
~~~~~~~~~~~~~~~~~~~~

.. list-table:: ESP32-S3，wn10_hiesp，1 到 5 通道
   :header-rows: 1
   :widths: 12 18 16 18 14

   * - 通道数
     - 内部 RAM (KB)
     - PSRAM (KB)
     - 每帧耗时 (ms)
     - CPU 占用 (%)
   * - 1
     - 15.7
     - 434.4
     - 3.27 / 32
     - 10.2
   * - 2
     - 15.8
     - 447.4
     - 4.92 / 32
     - 15.4
   * - 3
     - 15.9
     - 460.4
     - 6.59 / 32
     - 20.6
   * - 4
     - 16.0
     - 473.4
     - 8.27 / 32
     - 25.9
   * - 5
     - 16.0
     - 486.4
     - 10.11 / 32
     - 31.6

.. note::

   测试条件：ESP32-S3 v0.1 @ 240 MHz，指令 cache 32 KB，数据 cache 64 KB，数据 cache 行 64 B。Octal PSRAM 8 MB @ 80 MHz。

ESP32-P4，wn10_hiesp
~~~~~~~~~~~~~~~~~~~~

.. list-table:: ESP32-P4，wn10_hiesp，1 到 5 通道
   :header-rows: 1
   :widths: 12 18 16 18 14

   * - 通道数
     - 内部 RAM (KB)
     - PSRAM (KB)
     - 每帧耗时 (ms)
     - CPU 占用 (%)
   * - 1
     - 15.8
     - 465.6
     - 1.73 / 32
     - 5.4
   * - 2
     - 15.9
     - 478.6
     - 2.71 / 32
     - 8.5
   * - 3
     - 16.0
     - 491.6
     - 3.68 / 32
     - 11.5
   * - 4
     - 16.1
     - 504.6
     - 4.68 / 32
     - 14.6
   * - 5
     - 16.1
     - 517.6
     - 5.71 / 32
     - 17.8

.. note::

   测试条件：ESP32-P4 v3.1 @ 400 MHz，``CONFIG_CACHE_L2_CACHE_256KB=y``，``CONFIG_CACHE_L2_CACHE_LINE_128B=y``，HEX PSRAM @ 250 MHz。

ESP32-S31，wn10_hiesp
~~~~~~~~~~~~~~~~~~~~~

.. list-table:: ESP32-S31，wn10_hiesp，1 到 5 通道
   :header-rows: 1
   :widths: 12 18 16 18 14

   * - 通道数
     - 内部 RAM (KB)
     - PSRAM (KB)
     - 每帧耗时 (ms)
     - CPU 占用 (%)
   * - 1
     - 15.8
     - 463.3
     - 2.91 / 32
     - 9.1
   * - 2
     - 15.9
     - 476.3
     - 4.23 / 32
     - 13.2
   * - 3
     - 15.9
     - 489.3
     - 5.54 / 32
     - 17.3
   * - 4
     - 16.0
     - 502.3
     - 6.91 / 32
     - 21.6
   * - 5
     - 16.1
     - 515.3
     - 8.24 / 32
     - 25.8

.. note::

   测试条件：ESP32-S31 v0.0 @ 320 MHz。该芯片没有 L2 cache。L1 指令 cache 为 16 KB，L1 数据 cache 为 64 KB，cache 行 64 B。Octal PSRAM 16 MB @ 250 MHz。