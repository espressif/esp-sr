从 V2.* 迁移到 V3.*
====================

:link_to_translation:`en:[English]`

``feed`` / ``fetch`` 和 ``esp_afe_handle_from_config()`` 保持不变。
V3 改变的是 AFE 类型的选择、多麦音频的走向，以及麦克风阵列的描述方式。

替换即将弃用的 AFE 类型
---------------------------

``AFE_TYPE_SR``、``AFE_TYPE_VC``、``AFE_TYPE_VC_8K`` 在本版本仍可运行。
选用时会打印 warning，并将在 V3.1 移除。

+----------------------+------------------------------------------+
| V2 类型              | V3 替换                                  |
+======================+==========================================+
| ``AFE_TYPE_SR``      | ``AFE_TYPE_FD``                          |
+----------------------+------------------------------------------+
| ``AFE_TYPE_VC``      | ``AFE_TYPE_FD``                          |
+----------------------+------------------------------------------+
| ``AFE_TYPE_VC_8K``   | ``AFE_TYPE_FD``\ （输入仍是 8 kHz 时保持 |
|                      | 8 kHz PCM）                              |
+----------------------+------------------------------------------+
| 多麦远场             | ``AFE_TYPE_FAR_FIELD``                   |
+----------------------+------------------------------------------+

``AFE_TYPE_FAR_FIELD`` 保持 FD pipeline。它把 FD 的 AEC 换成 DR AEC，并启用去混响，用于说话人离阵列较远时的识别。近场产品继续使用 ``AFE_TYPE_FD``。

.. code-block:: c

   /* V2 */
   afe_config_t *afe_config = afe_config_init("MMR", models, AFE_TYPE_SR, AFE_MODE_HIGH_PERF);

   /* V3 */
   afe_config_t *afe_config = afe_config_init("MMR", models, AFE_TYPE_FD, AFE_MODE_HIGH_PERF);


选择 pipeline
-------------

V2 按 ``afe_type`` 在语音识别和语音通话之间选择。
V3 按麦克风数量和所需输出来选择。

.. list-table::
   :widths: 32 68
   :header-rows: 1

   * - Pipeline
     - 输出
   * - MISO（默认，1-4 麦）
     - ``result->data`` 为单通道，计算量较低
   * - MIMO（2-4 麦）
     - WakeNet → VADNet → Mixer → ``result->data`` 单通道。计算量更高，增强强于 MISO

MISO 的音频顺序：

- Feed：输入、AEC；2-4 麦时，多通道路径再进入 BSS。
- Fetch：WakeNet 读取多通道路径，只上报唤醒状态。NS/AGC 读取 **AEC 之后的第 0 通道**，然后是 VAD 和单通道输出。

单麦跳过 BSS。应用仍然把 ``result->data`` 当作一路音频读取。

需要更强多麦增强和通道选择时，用 ``AFE_TYPE_MIMO`` 选择 MIMO（``mixer``：仅 VAD，或 VAD + WakeNet）。必须配置 VADNet，且 AEC 仅支持 DR AEC（初始化时其他 ``aec_mode`` 会自动切换为 DR AEC，Feed 阶段始终执行线性 AEC）。未启用 WakeNet 时混音器回退为 VAD。数据流图见 :doc:`AFE <README>`。


传入麦克风布局
--------------

V3 的波束和 DOA 使用阵列几何。``afe_config_init()`` 不会填写坐标。新的多麦产品请使用 ``afe_config_init_with_layout()``。

``input_format`` 增加了 ``X``，它和 ``N`` 不同：

.. list-table::
   :widths: 16 84
   :header-rows: 1

   * - 字符
     - 含义
   * - ``M``
     - 有效麦克风。占一项 ``mic_coord``，送入 AFE。
   * - ``X``
     - 麦克风已安装但不使用。仍占一项 ``mic_coord``，避免后续坐标错位。
   * - ``R``
     - 播放参考。不占坐标。
   * - ``N``
     - 该槽位没有麦克风。不占坐标。

坐标遵循 ``esp_mic_layout.h``：单位为米，阵列中心在原点，``+x`` 为 0 度，方位角朝 ``+y`` 逆时针增加。``mic_coord[i]`` 对应该路有效麦克风。DOA 和波束必须使用同一套坐标和同一通道顺序。

.. code-block:: c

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
   afe_config_t *afe_config = afe_config_init_with_layout(
       &layout, models, AFE_TYPE_FAR_FIELD, AFE_MODE_HIGH_PERF);

``"MXMXR"`` 仍然需要四项坐标。AFE 只保留两个 ``M``\ （下标 0 和下标 2）。

三麦及以上在 DOA 模式下必须提供 ``mic_coord``。两麦在省略坐标时，可以退回到 x 轴上的默认一对坐标。


检查清单
--------

- 把 ``AFE_TYPE_SR`` / ``AFE_TYPE_VC`` / ``AFE_TYPE_VC_8K`` 换成 ``AFE_TYPE_FD`` 或 ``AFE_TYPE_FAR_FIELD``。
- MISO 路径继续从 ``result->data`` 读取单通道。
- 已安装但不用的麦克风写成 ``X``，不要写成 ``N``，并保留其坐标。
- 多麦配置使用 ``afe_config_init_with_layout()`` 创建。

Pipeline 图、坐标示意和 feed/fetch 示例见 :doc:`AFE <README>`。
