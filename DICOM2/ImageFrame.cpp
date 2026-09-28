#include "ImageFrame.h"

ImageFrame::ImageFrame(std::unique_ptr<char[]> buffer, int w, int h, int d, int idx) noexcept
    : w(w)
    , h(h)
    , _depth(d)
    , idx(idx)
{
    this->buffer = std::move(buffer);
}

