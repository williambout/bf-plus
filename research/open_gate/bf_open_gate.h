#ifndef BF_OPEN_GATE_H
#define BF_OPEN_GATE_H

#include <stdbool.h>
#include <stdint.h>

struct bf_og_rate {
    uint32_t num;
    uint32_t den;
};

struct bf_og_size {
    uint32_t width;
    uint32_t height;
};

struct bf_og_window {
    uint32_t x;
    uint32_t y;
    struct bf_og_size size;
};

enum bf_og_format {
    BF_OG_HEVC_MAIN10_420 = 1,
    BF_OG_L_LOG,
    BF_OG_H264,
};

struct bf_og_request {
    struct bf_og_rate fps;
    enum bf_og_format format;
    bool internal_storage;
    bool electronic_stabilization;
    bool dc_crop;
};

/* A BF adapter must confirm these capabilities for the exact candidate mode,
 * not infer them from stills, stock 16:9 video, or FP II sensor settings.
 * Unknown capabilities are reported as false or zero. */
struct bf_og_capabilities {
    struct bf_og_window active_image;       /* Sensor-native coordinates. */
    struct bf_og_window continuous_window; /* Same coordinate system. */
    struct bf_og_rate continuous_rate;
    bool continuous_one_to_one;            /* No binning/skipping/scaling. */
    bool isp_preserves_full_window;
    bool hevc_main10_420_supports_mode;
    struct bf_og_size hevc_coded;           /* Visible frame at top left. */
    uint32_t hevc_min_coding_block;         /* From encoder: 8, 16, 32 or 64. */
    bool mov_internal_supports_mode;       /* At the requested bitrate. */
};

struct bf_og_plan {
    struct bf_og_window sensor_window;
    struct bf_og_size visible;              /* ISP output, HEVC display and MOV track. */
    struct bf_og_size hevc_coded;
    uint32_t hevc_conf_win_right_offset;    /* In 4:2:0 chroma sample units. */
    uint32_t hevc_conf_win_bottom_offset;
    struct bf_og_rate fps;
    uint32_t bitrate_bps;
};

enum bf_og_result {
    BF_OG_OK,
    BF_OG_INVALID_ARGUMENT,
    BF_OG_UNSUPPORTED_REQUEST,
    BF_OG_SENSOR_UNAVAILABLE,
    BF_OG_ISP_UNAVAILABLE,
    BF_OG_ENCODER_UNAVAILABLE,
    BF_OG_RECORDER_UNAVAILABLE,
};

/* This only builds a plan. It does not probe or change hardware. On any
 * failure *plan is unchanged, so callers can preserve their stock mode. */
enum bf_og_result bf_og_build_plan(const struct bf_og_request *request,
                                  const struct bf_og_capabilities *caps,
                                  struct bf_og_plan *plan);

#endif
