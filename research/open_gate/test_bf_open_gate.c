#include "bf_open_gate.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static const struct bf_og_request request = {
    .fps = {24000, 1001},
    .format = BF_OG_HEVC_MAIN10_420,
    .internal_storage = true,
};

/* Synthetic BF adapter result; not a report of actual hardware support. */
static const struct bf_og_capabilities verified = {
    .active_image = {16, 12, {6016, 4012}},
    .continuous_window = {16, 12, {6016, 4012}},
    .continuous_rate = {24000, 1001},
    .continuous_one_to_one = true,
    .isp_preserves_full_window = true,
    .hevc_main10_420_supports_mode = true,
    .hevc_coded = {6016, 4016},
    .hevc_min_coding_block = 8,
    .mov_internal_supports_mode = true,
};

static void reject(const struct bf_og_request *req, const struct bf_og_capabilities *caps,
                   enum bf_og_result expected)
{
    struct bf_og_plan plan;
    unsigned char original[sizeof(plan)];
    memset(&plan, 0xA5, sizeof(plan));
    memcpy(original, &plan, sizeof(plan));
    assert(bf_og_build_plan(req, caps, &plan) == expected);
    assert(memcmp(original, &plan, sizeof(plan)) == 0);
}

static void test_valid_config(void)
{
    struct bf_og_plan plan;
    assert(bf_og_build_plan(&request, &verified, &plan) == BF_OG_OK);
    assert(plan.sensor_window.x == 16 && plan.sensor_window.y == 12);
    assert(plan.sensor_window.size.width == 6016 && plan.sensor_window.size.height == 4012);
    assert(plan.visible.width == 6016 && plan.visible.height == 4012);
    assert(plan.hevc_coded.width == 6016 && plan.hevc_coded.height == 4016);
    assert(plan.hevc_conf_win_right_offset == 0 && plan.hevc_conf_win_bottom_offset == 2);
    assert(plan.fps.num == 24000 && plan.fps.den == 1001 && plan.bitrate_bps == 200000000);

    struct bf_og_request equivalent = request;
    struct bf_og_capabilities caps = verified;
    equivalent.fps = (struct bf_og_rate){48000, 2002};
    caps.continuous_rate = equivalent.fps;
    caps.hevc_coded = (struct bf_og_size){6048, 4032};
    caps.hevc_min_coding_block = 32;
    assert(bf_og_build_plan(&equivalent, &caps, &plan) == BF_OG_OK);
    assert(plan.visible.width == 6016 && plan.visible.height == 4012);
    assert(plan.hevc_conf_win_right_offset == 16 && plan.hevc_conf_win_bottom_offset == 10);
}

static void test_unsupported_requests(void)
{
    struct bf_og_request req = request;
    req.fps = (struct bf_og_rate){30000, 1001};
    reject(&req, &verified, BF_OG_UNSUPPORTED_REQUEST);
    req.fps = (struct bf_og_rate){24, 1};
    reject(&req, &verified, BF_OG_UNSUPPORTED_REQUEST);
    req.fps.den = 0;
    reject(&req, &verified, BF_OG_UNSUPPORTED_REQUEST);
    req = request;
    req.format = BF_OG_H264;
    reject(&req, &verified, BF_OG_UNSUPPORTED_REQUEST);
    req.format = BF_OG_L_LOG;
    reject(&req, &verified, BF_OG_UNSUPPORTED_REQUEST);
    req = request;
    req.internal_storage = false;
    reject(&req, &verified, BF_OG_UNSUPPORTED_REQUEST);
    req = request;
    req.electronic_stabilization = true;
    reject(&req, &verified, BF_OG_UNSUPPORTED_REQUEST);
    req = request;
    req.dc_crop = true;
    reject(&req, &verified, BF_OG_UNSUPPORTED_REQUEST);
}

static void test_unavailable_pipeline(void)
{
    struct bf_og_capabilities caps = {0};
    reject(&request, &caps, BF_OG_SENSOR_UNAVAILABLE);
    caps = verified;
    caps.continuous_window = (struct bf_og_window){16, 326, {6016, 3384}};
    reject(&request, &caps, BF_OG_SENSOR_UNAVAILABLE);
    caps = verified;
    caps.continuous_window.y++;
    reject(&request, &caps, BF_OG_SENSOR_UNAVAILABLE);
    caps = verified;
    caps.active_image.x = caps.continuous_window.x = UINT32_MAX;
    reject(&request, &caps, BF_OG_SENSOR_UNAVAILABLE);
    caps = verified;
    caps.continuous_rate = (struct bf_og_rate){25, 1};
    reject(&request, &caps, BF_OG_SENSOR_UNAVAILABLE);
    caps = verified;
    caps.continuous_one_to_one = false;
    reject(&request, &caps, BF_OG_SENSOR_UNAVAILABLE);
    caps = verified;
    caps.isp_preserves_full_window = false;
    reject(&request, &caps, BF_OG_ISP_UNAVAILABLE);
    caps = verified;
    caps.hevc_main10_420_supports_mode = false;
    reject(&request, &caps, BF_OG_ENCODER_UNAVAILABLE);
    caps = verified;
    caps.hevc_coded.height = 3384;
    reject(&request, &caps, BF_OG_ENCODER_UNAVAILABLE);
    caps = verified;
    caps.hevc_coded.height = 4012;
    reject(&request, &caps, BF_OG_ENCODER_UNAVAILABLE);
    caps = verified;
    caps.hevc_min_coding_block = 0;
    reject(&request, &caps, BF_OG_ENCODER_UNAVAILABLE);
    caps = verified;
    caps.hevc_coded = (struct bf_og_size){UINT32_MAX - 7, UINT32_MAX - 7};
    reject(&request, &caps, BF_OG_ENCODER_UNAVAILABLE);
    caps = verified;
    caps.mov_internal_supports_mode = false;
    reject(&request, &caps, BF_OG_RECORDER_UNAVAILABLE);
}

int main(void)
{
    reject(NULL, &verified, BF_OG_INVALID_ARGUMENT);
    reject(&request, NULL, BF_OG_INVALID_ARGUMENT);
    assert(bf_og_build_plan(&request, &verified, NULL) == BF_OG_INVALID_ARGUMENT);
    test_valid_config();
    test_unsupported_requests();
    test_unavailable_pipeline();
    puts("BF open-gate tests passed (synthetic hardware capabilities only)");
    return 0;
}
