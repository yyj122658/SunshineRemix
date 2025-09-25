#include "encoder_amf.h"
#include "platform/common.h"
#include "config.h"

// This function was originally in video.cpp, but it's a dependency for the amdvce encoder.
namespace platf::dxgi {
    void do_nothing(void *) {}

    util::Either<video::avcodec_buffer_t, int> dxgi_init_avcodec_hardware_input_buffer(platf::avcodec_encode_device_t *encode_device) {
        video::avcodec_buffer_t ctx_buf {av_hwdevice_ctx_alloc(AV_HWDEVICE_TYPE_D3D11VA)};
        auto ctx = (AVD3D11VADeviceContext *) ((AVHWDeviceContext *) ctx_buf->data)->hwctx;

        std::fill_n((std::uint8_t *) ctx, sizeof(AVD3D11VADeviceContext), 0);

        auto device = (ID3D11Device *) encode_device->data;

        device->AddRef();
        ctx->device = device;

        ctx->lock_ctx = (void *) 1;
        ctx->lock = do_nothing;
        ctx->unlock = do_nothing;

        auto err = av_hwdevice_ctx_init(ctx_buf.get());
        if (err) {
          char err_str[AV_ERROR_MAX_STRING_SIZE] {0};
          BOOST_LOG(error) << "Failed to create FFMpeg hardware device context: "sv << av_make_error_string(err_str, AV_ERROR_MAX_STRING_SIZE, err);
          return err;
        }

        return ctx_buf;
    }
}

namespace video {

AmfEncoder::AmfEncoder() {
    encoder_info_ = {
        "amdvce"sv,
        std::make_unique<encoder_platform_formats_avcodec>(
          AV_HWDEVICE_TYPE_D3D11VA,
          AV_HWDEVICE_TYPE_NONE,
          AV_PIX_FMT_D3D11,
          AV_PIX_FMT_NV12,
          AV_PIX_FMT_P010,
          AV_PIX_FMT_NONE,
          AV_PIX_FMT_NONE,
          platf::dxgi::dxgi_init_avcodec_hardware_input_buffer
        ),
        {
          {{"filler_data"s, false}, {"forced_idr"s, 1}, {"latency"s, "lowest_latency"s}, {"async_depth"s, 1}, {"skip_frame"s, 0}, {"log_to_dbg"s, []() { return config::sunshine.min_log_level < 2 ? 1 : 0; }}, {"preencode"s, &config::video.amd.amd_preanalysis}, {"quality"s, &config::video.amd.amd_quality_av1}, {"rc"s, &config::video.amd.amd_rc_av1}, {"usage"s, &config::video.amd.amd_usage_av1}, {"enforce_hrd"s, &config::video.amd.amd_enforce_hrd}},
          {},{},{},{},{}, "av1_amf"s,
        },
        {
          {{"filler_data"s, false}, {"forced_idr"s, 1}, {"latency"s, 1}, {"async_depth"s, 1}, {"skip_frame"s, 0}, {"log_to_dbg"s, []() { return config::sunshine.min_log_level < 2 ? 1 : 0; }}, {"gops_per_idr"s, 1}, {"header_insertion_mode"s, "idr"s}, {"preencode"s, &config::video.amd.amd_preanalysis}, {"quality"s, &config::video.amd.amd_quality_hevc}, {"rc"s, &config::video.amd.amd_rc_hevc}, {"usage"s, &config::video.amd.amd_usage_hevc}, {"vbaq"s, &config::video.amd.amd_vbaq}, {"enforce_hrd"s, &config::video.amd.amd_enforce_hrd}, {"level"s, [](const config_t &cfg) { auto size = cfg.width * cfg.height; if (size <= 8912896) { if (size * cfg.framerate <= 534773760) { return "5.1"s; } else if (size * cfg.framerate <= 1069547520) { return "5.2"s; } } return "auto"s; }}},
          {},{},{},{},{}, "hevc_amf"s,
        },
        {
          {{"filler_data"s, false}, {"forced_idr"s, 1}, {"latency"s, 1}, {"async_depth"s, 1}, {"frame_skipping"s, 0}, {"log_to_dbg"s, []() { return config::sunshine.min_log_level < 2 ? 1 : 0; }}, {"preencode"s, &config::video.amd.amd_preanalysis}, {"quality"s, &config::video.amd.amd_quality_h264}, {"rc"s, &config::video.amd.amd_rc_h264}, {"usage"s, &config::video.amd.amd_usage_h264}, {"vbaq"s, &config::video.amd.amd_vbaq}, {"enforce_hrd"s, &config::video.amd.amd_enforce_hrd}},
          {},{},{},{},{{"usage"s, 2}}, "h264_amf"s,
        },
        PARALLEL_ENCODING
    };
}

const encoder_t& AmfEncoder::get_encoder_info() const {
    return encoder_info_;
}

} // namespace video