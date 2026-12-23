ESP-SR 用户指南
=================

:link_to_translation:`en:[English]`

.. only:: html

    **本文档包含 ESP32、ESP32-S3、ESP32-P4 和 ESP32-S31 的 ESP-SR 使用说明。**

.. only:: latex

    **本文档包含 ESP32、ESP32-S3、ESP32-P4 和 ESP32-S31 的 ESP-SR 使用说明。**

概述
----

**ESP-SR**\ （Espressif Speech Recognition Framework）是乐鑫面向端侧设备打造的 AI 语音前端与语音交互框架，以模块化 ESP-IDF 组件形式提供声学前端处理、离线语音唤醒、离线命令词识别、语音活动检测、波束形成与语音合成等能力。

**ESP-SR V3.0** 核心特性：

- **统一的 1–4 麦克风 AFE 流水线**：按场景提供 ``AFE_TYPE_FD``\ （近场全双工）、``AFE_TYPE_FAR_FIELD``\ （远场去混响 MISO）和 ``AFE_TYPE_MIMO``\ （多声源分离与定向）三种推荐架构。
- **神经网络残留回声消除**：新增 ``AECNET1``\ （``AEC_MODE_AECNET1``），在 DRAEC 线性消除基础上结合神经网络掩码，兼具强回声抑制与降噪能力。
- **高效端侧语音模型**：支持多语种 ``WakeNet10``\ （含适用于无 SIMD 芯片的轻量 ``WakeNet10s``）、``VADNet1``、``NSNet`` 以及免重训自定义 ``MultiNet`` 离线命令词识别。

首次使用请先阅读 :doc:`getting_started/readme`；从 V2.x 升级可参考 :doc:`audio_front_end/migration_guide_v3`。

核心模块
--------

声学前端与信号处理
^^^^^^^^^^^^^^^^^^

.. list-table::
   :header-rows: 1
   :widths: 32 68

   * - 模块
     - 说明
   * - :doc:`声学前端 (AFE) <audio_front_end/index>`
     - 集成 1–4 麦克风前端流水线（``FD``、``FAR_FIELD``、``MIMO``），统一调度 AEC、BSS、NS、VAD、DOA、AGC 与 WakeNet。
   * - :doc:`声学回声消除 (AEC) <acoustic_echo_cancellation/README>`
     - 回声消除与去混响模块，支持 ``FD``、``DRAEC`` 与神经网络 ``AECNET1`` 模式，附音频试听与频谱对比。
   * - :doc:`噪声抑制 (NSNet) <nsnet/README>`
     - 基于深度神经网络（``NSNet``）或 WebRTC NS 的单通道语音降噪。
   * - :doc:`语音活动检测 (VADNet) <vadnet/README>`
     - 基于神经网络的语音端点检测，支持语段切分与多通道触发选择。
   * - :doc:`声源定向 (DOA) <direction_of_arrival/README>`
     - 多麦克风阵列声源方位角估计。
   * - :doc:`广义旁瓣抵消 (GSC) <gsc_beamforming/README>`
     - 自适应多麦克风波束形成，抑制非目标方向干扰。
   * - :doc:`固定波束形成 (FixBeam) <fixbeam_beamforming/README>`
     - 低资源占用的固定方向麦克风阵列波束形成。
   * - :doc:`深度学习波束形成 (NN Beamforming) <nn_beamforming/README>`
     - 神经网络掩码引导的 2–8 麦多通道空间滤波增强。

语音识别与合成
^^^^^^^^^^^^^^

.. list-table::
   :header-rows: 1
   :widths: 32 68

   * - 模块
     - 说明
   * - :doc:`语音唤醒 (WakeNet) <wake_word_engine/index>`
     - 低功耗离线语音唤醒引擎（``WakeNet9`` / ``WakeNet9s`` / ``WakeNet10`` / ``WakeNet10s``）与唤醒词定制流程。
   * - :doc:`命令词识别 (MultiNet) <speech_command_recognition/README>`
     - 离线命令词识别引擎，免重新训练即可自定义最多 300 条中文或英文命令词。
   * - :doc:`语音合成 (TTS) <speech_synthesis/readme>`
     - 轻量化端侧中文文本转语音合成引擎。

开发指南与参考
^^^^^^^^^^^^^^

.. list-table::
   :header-rows: 1
   :widths: 32 68

   * - 文档
     - 说明
   * - :doc:`入门指南 <getting_started/readme>`
     - 开发环境配置、组件集成与快速上手示例。
   * - :doc:`AFE V2 至 V3 迁移指南 <audio_front_end/migration_guide_v3>`
     - 从 ESP-SR V2.x 迁移到 V3.0 AFE 接口与流水线的说明。
   * - :doc:`模型选择和加载 <flash_model/README>`
     - 通过 menuconfig 选择模型、打包 ``srmodels.bin`` 及烧录 ``model`` 分区的方法。
   * - :doc:`测试方法与测试报告 <test_report/README>`
     - 语音性能评测方法、测试条件与实测报告。
   * - :doc:`术语表 <glossary/glossary>`
     - ESP-SR 文档中常见声学、信号处理与语音识别术语说明。

.. toctree::
    :hidden:

    入门指南 <getting_started/readme>
    声学前端 (AFE) <audio_front_end/index>
    声学回声消除 (AEC) <acoustic_echo_cancellation/README>
    语音唤醒 (WakeNet) <wake_word_engine/index>
    声源定向 (DOA) <direction_of_arrival/README>
    广义旁瓣抵消 (GSC) <gsc_beamforming/README>
    固定波束形成 (FixBeam) <fixbeam_beamforming/README>
    深度学习波束形成 (NN Beamforming) <nn_beamforming/README>
    语音活动检测 (VADNet) <vadnet/README>
    噪声抑制 (NSNet) <nsnet/README>
    命令词识别 (MultiNet) <speech_command_recognition/README>
    语音合成 (TTS) <speech_synthesis/readme>
    模型选择和加载 <flash_model/README>
    测试方法与测试报告 <test_report/README>
    术语表 <glossary/glossary>
