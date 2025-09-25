#pragma once

#include "video.h"
#include <memory>

namespace video {

class AmfEncoder {
public:
    AmfEncoder();
    const encoder_t& get_encoder_info() const;

private:
    encoder_t encoder_info_;
};

} // namespace video