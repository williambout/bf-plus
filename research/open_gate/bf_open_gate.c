#include "bf_open_gate.h"

/* First BF prototype mode, based on FP II's documented 3:2 H.265 output. */
static const struct bf_og_size visible = {6016, 4012};
static const struct bf_og_rate rate = {24000, 1001};
static const uint32_t bitrate_bps = 200000000;

static bool same_size(struct bf_og_size a, struct bf_og_size b)
{
    return a.width == b.width && a.height == b.height;
}

static bool same_rate(struct bf_og_rate a, struct bf_og_rate b)
{
    return a.den != 0 && b.den != 0 &&
           (uint64_t)a.num * b.den == (uint64_t)b.num * a.den;
}

static bool same_window(struct bf_og_window a, struct bf_og_window b)
{
    return a.x == b.x && a.y == b.y && same_size(a.size, b.size);
}

static bool valid_coded_size(struct bf_og_size coded, uint32_t min_cb)
{
    /* HEVC Level 6.0 luma picture limit. At this mode's frame rate,
     * the corresponding luma sample-rate limit is not more restrictive. */
    const uint32_t max_luma_picture = 35651584;

    return (min_cb == 8 || min_cb == 16 || min_cb == 32 || min_cb == 64) &&
           coded.width >= visible.width && coded.height >= visible.height &&
           coded.width % min_cb == 0 && coded.height % min_cb == 0 &&
           (uint64_t)coded.width * coded.height <= max_luma_picture;
}

enum bf_og_result bf_og_build_plan(const struct bf_og_request *request,
                                  const struct bf_og_capabilities *caps,
                                  struct bf_og_plan *plan)
{
    if (!request || !caps || !plan) {
        return BF_OG_INVALID_ARGUMENT;
    }
    if (request->format != BF_OG_HEVC_MAIN10_420 || !request->internal_storage ||
        request->electronic_stabilization || request->dc_crop || !same_rate(request->fps, rate)) {
        return BF_OG_UNSUPPORTED_REQUEST;
    }
    if (!caps->continuous_one_to_one || !same_size(caps->active_image.size, visible) ||
        caps->active_image.x > UINT32_MAX - visible.width ||
        caps->active_image.y > UINT32_MAX - visible.height ||
        !same_window(caps->continuous_window, caps->active_image) ||
        !same_rate(caps->continuous_rate, rate)) {
        return BF_OG_SENSOR_UNAVAILABLE;
    }
    if (!caps->isp_preserves_full_window) {
        return BF_OG_ISP_UNAVAILABLE;
    }
    if (!caps->hevc_main10_420_supports_mode ||
        !valid_coded_size(caps->hevc_coded, caps->hevc_min_coding_block)) {
        return BF_OG_ENCODER_UNAVAILABLE;
    }
    if (!caps->mov_internal_supports_mode) {
        return BF_OG_RECORDER_UNAVAILABLE;
    }

    /* Only alignment padding is allowed here, not a crop of active pixels.
     * HEVC 4:2:0 conformance-window units are two luma samples in each axis. */
    *plan = (struct bf_og_plan){
        .sensor_window = caps->continuous_window,
        .visible = visible,
        .hevc_coded = caps->hevc_coded,
        .hevc_conf_win_right_offset = (caps->hevc_coded.width - visible.width) / 2,
        .hevc_conf_win_bottom_offset = (caps->hevc_coded.height - visible.height) / 2,
        .fps = rate,
        .bitrate_bps = bitrate_bps,
    };
    return BF_OG_OK;
}
