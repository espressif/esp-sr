WakeNet Wake Word Model
=======================

:link_to_translation:`zh_CN:[中文]`

WakeNet is a wake word engine built upon neural network for low-power embedded MCUs. Currently, WakeNet supports up to 5 wake words.

Overview
--------

Please see the flow diagram of WakeNet below:

.. figure:: ../../_static/wakenet_workflow.png
    :alt: overview

.. raw:: html

    <center>

.. raw:: html

    </center>

-  Speech Feature
    We use `MFCC <https://en.wikipedia.org/wiki/Mel-frequency_cepstrum>`__ method to extract the speech spectrum features. The input audio file has a sample rate of 16KHz, mono, and is encoded as signed 16-bit. Each frame has a window width and step size of 30ms.

.. only:: latex

    .. figure:: ../../_static/QR_MFCC.png
        :alt: overview

-  Neural Network
    The neural network structure is now WakeNet10:

    -  WakeNet1, WakeNet2, WakeNet3, WakeNet4, WakeNet5, WakeNet6, WakeNet7, and WakeNet8 are no longer in use.
    -  WakeNet10 is the current model. It supports ESP32-C5, ESP32-C3, ESP32-C6, ESP32, ESP32-S3, ESP32-S31, and ESP32-P4.
    -  WakeNet9 and WakeNet9l support ESP32, ESP32-S3, and ESP32-P4. They use the `Dilated Convolution <https://arxiv.org/pdf/1609.03499.pdf>`__ structure. WakeNet9l further improves the recognition rate of wake words spoken at very fast speeds based on WakeNet9.
    -  WakeNet9s supports ESP32-C3, ESP32-C5, and ESP32-C6. It uses the `Depthwise Separable Convolution <https://arxiv.org/abs/1704.04861>`__ structure. 

.. only:: latex

    .. figure:: ../../_static/QR_Dilated_Convolution.png
        :alt: overview

    The network structure of WakeNet5, WakeNet5X2 and WakeNet5X3 is the same, but WakeNetX2 and WakeNetX3 have more parameters than WakeNet5.

-  Keyword Triggering Method:
    For continuous audio stream, we calculate the average recognition results (M) for several frames and generate a smoothing prediction result, to improve the accuracy of keyword triggering. Only when the M value is larger than the set threshold, a triggering command is sent.

Use WakeNet
-----------

-  Select WakeNet model

    To select WakeNet model, please refer to Section :doc:`Flashing Models <../flash_model/README>` .

    To customize wake words, please refer to Section :doc:`Espressif Speech Wake-up Solution Customization Process <ESP_Wake_Words_Customization>`.

    The custom wake word service supports Chinese, English, French, Japanese, German, Spanish, Portuguese, and Russian.

-  Run WakeNet

    WakeNet is currently included in the :doc:`AFE <../audio_front_end/README>`, which is enabled by default, and returns the detection results through the AFE fetch interface.

    If users do not need WakeNet, please use:

    ::

        afe_config->wakeNet_init = False.

    If users want to enable/disable WakeNet temporarily, please use:

    ::

        afe_handle->disable_wakenet(afe_data)
        afe_handle->enable_wakenet(afe_data)

Resource Occupancy
------------------

The tables below are measured with ``wn10_hiesp`` in ``examples/wakenet``. Each channel count is one ``create()`` call, using ``DET_MODE_90``, ``DET_MODE_2CH_90``, ``DET_MODE_3CH_90``, ``DET_MODE_4CH_90``, and ``DET_MODE_5CH_90``. Memory is the heap taken by ``create()`` and does not include the PCM buffer used by ``detect()``. CPU usage is the average ``detect()`` time divided by the frame length. The frame is 32 ms (512 samples at 16 kHz). The first 8 calls are dropped, and the next 48 calls are averaged.

The figure compares single-core CPU usage on ESP32-P4, ESP32-S31, and ESP32-S3 for 1 to 5 channels.

.. only:: html

   .. figure:: ../../_static/WakeNet_CPU_Usage_Comparison_EN.png
      :alt: CPU usage of wn10_hiesp with 1 to 5 channels on ESP32-P4, ESP32-S31, and ESP32-S3
      :width: 100%

      CPU usage is the average ``detect()`` time divided by the 32 ms frame length.

ESP32-S3, wn10_hiesp
~~~~~~~~~~~~~~~~~~~~

.. list-table:: ESP32-S3, wn10_hiesp, 1 to 5 channels
   :header-rows: 1
   :widths: 12 18 16 18 14

   * - Channels
     - Internal RAM (KB)
     - PSRAM (KB)
     - Time per Frame (ms)
     - CPU Usage (%)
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

   Test conditions: ESP32-S3 v0.1 @ 240 MHz, 32 KB instruction cache, 64 KB data cache, 64 B data-cache line. Octal PSRAM 8 MB @ 80 MHz.

ESP32-P4, wn10_hiesp
~~~~~~~~~~~~~~~~~~~~

.. list-table:: ESP32-P4, wn10_hiesp, 1 to 5 channels
   :header-rows: 1
   :widths: 12 18 16 18 14

   * - Channels
     - Internal RAM (KB)
     - PSRAM (KB)
     - Time per Frame (ms)
     - CPU Usage (%)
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

   Test conditions: ESP32-P4 v3.1 @ 400 MHz, ``CONFIG_CACHE_L2_CACHE_256KB=y``, ``CONFIG_CACHE_L2_CACHE_LINE_128B=y``, HEX PSRAM @ 250 MHz.

ESP32-S31, wn10_hiesp
~~~~~~~~~~~~~~~~~~~~~

.. list-table:: ESP32-S31, wn10_hiesp, 1 to 5 channels
   :header-rows: 1
   :widths: 12 18 16 18 14

   * - Channels
     - Internal RAM (KB)
     - PSRAM (KB)
     - Time per Frame (ms)
     - CPU Usage (%)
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

   Test conditions: ESP32-S31 v0.0 @ 320 MHz. This chip has no L2 cache. The L1 instruction cache is 16 KB, the L1 data cache is 64 KB, and the cache line is 64 B. Octal PSRAM 16 MB @ 250 MHz.