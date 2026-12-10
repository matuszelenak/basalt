// include/basalt/core/ram_hold.hpp - a block of RAM held back for a later capture.
#pragma once

#include <cstddef>
#include <cstring>
#include <memory>
#include <new>

namespace basalt::core {

/// RAM taken from the system and kept, its pages written so they are resident, until release() gives it back for
/// the capture it was held for. Large blocks come from the OS directly, so a release returns them to it at once.
class RamHold {
public:
    bool held() const { return static_cast<bool>(block_); }
    size_t bytes() const { return block_ ? bytes_ : 0; }
    /// Takes `bytes` now; false when they cannot be allocated (nothing is held then).
    bool hold(size_t bytes) {
        release();
        if (bytes == 0) return false;
        std::unique_ptr<unsigned char[]> b(new (std::nothrow) unsigned char[bytes]);
        if (!b) return false;
        constexpr size_t kPage = 4096;
        volatile unsigned char* touch = b.get();   // volatile: the writes that make the pages resident must stay
        for (size_t at = 0; at < bytes; at += kPage) touch[at] = 0;
        touch[bytes - 1] = 0;
        block_ = std::move(b);
        bytes_ = bytes;
        return true;
    }
    void release() {
        block_.reset();
        bytes_ = 0;
    }

private:
    std::unique_ptr<unsigned char[]> block_;
    size_t bytes_ = 0;
};

} // namespace basalt::core
