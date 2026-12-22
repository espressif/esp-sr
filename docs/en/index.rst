ESP-SR User Guide
=================
:link_to_translation:`zh_CN:[中文]`

.. only:: html

    **This document covers ESP-SR usage for ESP32, ESP32-S3, ESP32-P4, and ESP32-S31.**

.. only:: latex

    **This document covers ESP-SR usage for ESP32, ESP32-S3, ESP32-P4, and ESP32-S31.**

Overview
--------

**ESP-SR** (Espressif Speech Recognition Framework) is an on-device AI speech front-end and voice interaction framework designed for Espressif SoCs. It integrates acoustic front-end processing, wake-word detection, offline speech command recognition, voice activity detection, beamforming, and speech synthesis into a modular ESP-IDF component.

Key highlights in **ESP-SR V3.0**:

- **Unified 1-4 microphone AFE pipelines**: Choose ``AFE_TYPE_FD`` (near-field full duplex), ``AFE_TYPE_FAR_FIELD`` (far-field MISO with dereverberation), or ``AFE_TYPE_MIMO`` (multi-source separation with DOA).
- **Neural residual echo cancellation**: ``AECNET1`` (``AEC_MODE_AECNET1``) combines linear DRAEC with a neural mask network for strong echo suppression and built-in noise reduction.
- **High-accuracy edge models**: Multi-language ``WakeNet10`` (plus lightweight ``WakeNet10s`` for SIMD-less chips), ``VADNet1``, ``NSNet``, and customizable ``MultiNet`` offline command recognition.

New to ESP-SR? Start with :doc:`getting_started/readme`, or see :doc:`audio_front_end/migration_guide_v3` when upgrading from V2.x.

Modules
-------

Audio Front End & Signal Processing
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

.. list-table::
   :header-rows: 1
   :widths: 32 68

   * - Module
     - Description
   * - :doc:`Audio Front End (AFE) <audio_front_end/index>`
     - Integrated 1-4 microphone front-end framework (``FD``, ``FAR_FIELD``, ``MIMO``) combining AEC, BSS, NS, VAD, DOA, AGC, and WakeNet.
   * - :doc:`Acoustic Echo Cancellation (AEC) <acoustic_echo_cancellation/README>`
     - Echo cancellation and dereverberation supporting ``FD``, ``DRAEC``, and neural ``AECNET1`` modes, with audio samples and spectrograms.
   * - :doc:`Noise Suppression (NSNet) <nsnet/README>`
     - Single-channel noise suppression based on deep neural networks (``NSNet``) or WebRTC NS.
   * - :doc:`Voice Activity Detection (VADNet) <vadnet/README>`
     - Neural voice activity detection for speech segmentation and multi-channel trigger selection.
   * - :doc:`Direction of Arrival (DOA) <direction_of_arrival/README>`
     - Multi-microphone sound source azimuth estimation.
   * - :doc:`Generalized Sidelobe Canceller (GSC) <gsc_beamforming/README>`
     - Adaptive multi-microphone beamforming for directional interference suppression.
   * - :doc:`Fixed Beamforming (FixBeam) <fixbeam_beamforming/README>`
     - Lightweight fixed directional beamforming for microphone arrays.
   * - :doc:`Neural Network Beamforming (NN Beamforming) <nn_beamforming/README>`
     - Neural mask-guided multi-channel spatial filtering for 2-8 microphone arrays.

Speech Recognition & Synthesis
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

.. list-table::
   :header-rows: 1
   :widths: 32 68

   * - Module
     - Description
   * - :doc:`Wake Word Detection (WakeNet) <wake_word_engine/index>`
     - Always-listening offline wake-word engine (``WakeNet9`` / ``WakeNet9s`` / ``WakeNet10`` / ``WakeNet10s``) and customization process.
   * - :doc:`Speech Command Recognition (MultiNet) <speech_command_recognition/README>`
     - Offline speech command recognition supporting up to 300 customizable Chinese or English commands without retraining.
   * - :doc:`Speech Synthesis (TTS) <speech_synthesis/readme>`
     - Lightweight on-device Chinese text-to-speech engine.

Guides, Models & Reference
^^^^^^^^^^^^^^^^^^^^^^^^^^

.. list-table::
   :header-rows: 1
   :widths: 32 68

   * - Guide
     - Description
   * - :doc:`Getting Started <getting_started/readme>`
     - Installation, component dependencies, and quick-start guide.
   * - :doc:`AFE V2 to V3 Migration Guide <audio_front_end/migration_guide_v3>`
     - API and pipeline migration instructions from ESP-SR V2.x to V3.0.
   * - :doc:`Model Selection and Loading <flash_model/README>`
     - Selecting models in menuconfig, packing ``srmodels.bin``, and flashing the ``model`` partition.
   * - :doc:`Test Method and Test Report <test_report/README>`
     - Evaluation methodology, test setup, and benchmark reports.
   * - :doc:`Glossary <glossary/glossary>`
     - Definitions of acoustic, DSP, and speech-recognition terms used in ESP-SR.

.. toctree::
    :hidden:

    Getting Started <getting_started/readme>
    Audio Front End (AFE) <audio_front_end/index>
    Wake Word Detection (WakeNet) <wake_word_engine/index>
    Voice Activity Detection (VADNet) <vadnet/README>
    Noise Suppression (NSNet) <nsnet/README>
    Acoustic Echo Cancellation (AEC) <acoustic_echo_cancellation/README>
    Direction of Arrival (DOA) <direction_of_arrival/README>
    Generalized Sidelobe Canceller (GSC) <gsc_beamforming/README>
    Fixed Beamforming (FixBeam) <fixbeam_beamforming/README>
    Neural Network Beamforming (NN Beamforming) <nn_beamforming/README>
    Speech Command Recognition (MultiNet) <speech_command_recognition/README>
    Speech Synthesis (TTS) <speech_synthesis/readme>
    Model Selection and Loading <flash_model/README>
    Test Method and Test Report <test_report/README>
    Glossary <glossary/glossary>
