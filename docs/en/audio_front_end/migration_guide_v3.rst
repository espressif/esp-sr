Migration from V2.* to V3.*
===========================

:link_to_translation:`zh_CN:[中文]`

``feed`` / ``fetch`` and ``esp_afe_handle_from_config()`` stay the same.
V3 changes which AFE type to select, how multi-microphone audio is routed, and how the microphone array is described.

Replace deprecated AFE types
----------------------------

``AFE_TYPE_SR``, ``AFE_TYPE_VC``, and ``AFE_TYPE_VC_8K`` still run in this release.
Selecting one prints a warning. They will be removed in V3.1.

+----------------------+------------------------------------------+
| V2 type              | V3 replacement                           |
+======================+==========================================+
| ``AFE_TYPE_SR``      | ``AFE_TYPE_FD``                          |
+----------------------+------------------------------------------+
| ``AFE_TYPE_VC``      | ``AFE_TYPE_FD``                          |
+----------------------+------------------------------------------+
| ``AFE_TYPE_VC_8K``   | ``AFE_TYPE_FD`` (keep 8 kHz PCM if the   |
|                      | product input is 8 kHz)                  |
+----------------------+------------------------------------------+
| multi-mic far field  | ``AFE_TYPE_FAR_FIELD``                   |
+----------------------+------------------------------------------+

``AFE_TYPE_FAR_FIELD`` keeps the FD pipeline. It replaces the FD AEC with the DR AEC and enables dereverberation, which improves recognition when the talker is far from the array. Near-field products stay on ``AFE_TYPE_FD``.

.. code-block:: c

   /* V2 */
   afe_config_t *afe_config = afe_config_init("MMR", models, AFE_TYPE_SR, AFE_MODE_HIGH_PERF);

   /* V3 */
   afe_config_t *afe_config = afe_config_init("MMR", models, AFE_TYPE_FD, AFE_MODE_HIGH_PERF);


Choose a pipeline
-----------------

V2 picked a speech-recognition or voice-communication pipeline from ``afe_type``.
V3 picks a pipeline from the microphone count and the output you need.

+---------------------------+--------------------------------------------------+
| Pipeline                  | Output                                           |
+===========================+==================================================+
| MISO (default, 1-4 mics)  | One channel in ``result->data``                 |
+---------------------------+--------------------------------------------------+
| MIMO (experimental)       | VADnet selects channels, those channels are     |
|                           | summed, then NS and ``result->data`` are one    |
|                           | channel                                          |
+---------------------------+--------------------------------------------------+

MISO audio order:

- Feed: input, AEC, then BSS on the multi-channel path when there are 2-4 microphones.
- Fetch: WakeNet reads the multi-channel path and only reports wake state. NS/AGC reads **channel 0 after AEC**, then VAD, then the single-channel output.

One microphone skips BSS. Application code still reads ``result->data`` as one channel.

Prefer MISO until MIMO channel selection is validated. Data-flow figures are in :doc:`AFE <README>`.


Pass the microphone layout
--------------------------

V3 uses the array geometry for beamforming and DOA. ``afe_config_init()`` does not set coordinates. Use ``afe_config_init_with_layout()`` for a new multi-microphone product.

``input_format`` adds ``X``, which is not the same as ``N``:

+-----------+---------------------------------------------------------------+
| Character | Meaning                                                       |
+===========+===============================================================+
| ``M``     | Active microphone. One ``mic_coord`` entry. Fed into AFE.    |
+-----------+---------------------------------------------------------------+
| ``X``     | Microphone is mounted but unused. One ``mic_coord`` entry,   |
|           | so the remaining coordinates stay aligned.                   |
+-----------+---------------------------------------------------------------+
| ``R``     | Playback reference. No coordinate.                           |
+-----------+---------------------------------------------------------------+
| ``N``     | No microphone on this slot. No coordinate.                   |
+-----------+---------------------------------------------------------------+

Coordinates follow ``esp_mic_layout.h``: meters, array center at the origin, ``+x`` is 0 degrees, and azimuth increases counter-clockwise toward ``+y``. ``mic_coord[i]`` is the microphone of active channel ``i``. DOA and the beamformer must use the same array and the same channel order.

.. code-block:: c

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
   afe_config_t *afe_config = afe_config_init_with_layout(
       &layout, models, AFE_TYPE_FAR_FIELD, AFE_MODE_HIGH_PERF);

``"MXMXR"`` still needs four coordinates. AFE keeps the two ``M`` entries (index 0 and index 2).

With three or more microphones, DOA mode requires ``mic_coord``. Two microphones can fall back to a default pair on the x axis when coordinates are omitted.


Checklist
---------

- Replace ``AFE_TYPE_SR`` / ``AFE_TYPE_VC`` / ``AFE_TYPE_VC_8K`` with ``AFE_TYPE_FD`` or ``AFE_TYPE_FAR_FIELD``.
- Keep reading one channel from ``result->data`` on the MISO path.
- Describe disabled microphones with ``X``, not ``N``, and keep their coordinates.
- Create multi-microphone configs with ``afe_config_init_with_layout()``.

See :doc:`AFE <README>` for pipeline figures, the coordinate diagram, and the feed/fetch example.
