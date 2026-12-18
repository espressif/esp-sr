/*
 * SPDX-FileCopyrightText: 2025-2026 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef _ESP_MIC_LAYOUT_H_
#define _ESP_MIC_LAYOUT_H_

/**
 * @file esp_mic_layout.h
 * @brief Microphone Array Coordinate System and Integration Guide
 *
 * This guide explains how to configure microphone coordinates, organize
 * multi-channel audio, and interpret direction angles without inspecting
 * internal library implementations.
 *
 * 1. Required Conventions
 * -----------------------
 * - Microphone coordinates use a right-handed Cartesian coordinate system,
 *   with units in meters.
 * - The +x axis is the 0 deg direction, and the azimuth angle increases from
 *   the +x axis toward the +y axis.
 * - Viewed from the +z axis looking down at the x-y plane toward the origin,
 *   angles increase counter-clockwise.
 * - Audio channel `i` must come from the microphone described by `mic_coord[i]`.
 * - When DOA and GSC are cascaded, both modules must use the exact same
 *   microphone coordinates, array order, and audio channel order.
 * - Both modules expect 16 kHz, 16-bit PCM, planar (channel-contiguous) input,
 *   with 128 samples per channel per frame.
 *
 * 2. Coordinate System and Angles
 * -------------------------------
 * 2.1 Coordinate Axes
 * It is recommended to place the geometric center of the array at the origin
 * and define the axes as follows:
 * - `x`: Left to right on the device; +x is also the 0 deg direction for DOA/GSC.
 * - `y`: Perpendicular to +x; viewed from +z looking down, +y lies 90 deg
 *        counter-clockwise from +x.
 * - `z`: Bottom to top. For a coplanar microphone array, set `z` to 0 for all
 *        microphones.
 *
 * Top-down view from the +z axis toward the origin:
 *
 *                          +y
 *                        90 deg
 *                          |
 *                          |
 *            180 deg  -x --+-- +x  0 deg
 *                          |
 *                          |
 *                       270 deg
 *                          -y
 *
 *         Counter-clockwise: 0 deg -> 90 deg -> 180 deg -> 270 deg
 *
 * Both the DOA output angle and GSC `loc_phi` follow this definition,
 * independent of microphone indexing order. 0 deg and 360 deg represent the
 * same direction.
 *
 * 2.2 Microphone Coordinate Type
 * Each microphone position is described by a `plane_coord_t` entry (x, y, z in
 * meters). When creating a DOA or GSC instance, pass a `plane_coord_t` array to
 * the `mic_coord` parameter. Each array index maps directly to the audio
 * channel index:
 *
 *     mic_coord[0] <-> ch0
 *     mic_coord[1] <-> ch1
 *     mic_coord[2] <-> ch2
 *     mic_coord[3] <-> ch3
 *
 * Microphones may be placed in the array in any order, as long as audio
 * channels and coordinates are always adjusted in pairs. For example, if you
 * swap the audio data of ch1 and ch2, you must also swap `mic_coord[1]` and
 * `mic_coord[2]`.
 */

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    float x; /*!< Left to right, in meters (+x is 0 deg) */
    float y; /*!< Near to far, in meters (+y is 90 deg) */
    float z; /*!< Low to high, in meters (0 for coplanar arrays) */
} plane_coord_t;

typedef struct {
    float rho;   /*!< Distance, in meters */
    float phi;   /*!< Horizontal azimuth angle, in radians, range [0, 2*PI] */
    float theta; /*!< Vertical polar angle, in radians, range [0, PI] */
} PolarCoord;

#ifdef __cplusplus
}
#endif

#endif /* _ESP_MIC_LAYOUT_H_ */
