#pragma once

#include <cstdint>
#include <cstring>
#ifndef MACLOCK_UPDATE_TEST_DOUBLES
#include "update_signature.h"
#endif

// Ordered multipart stream. UF2 addresses are checked offsets, never flash pointers.
class SignedUf2
{
public:
    void begin()
    {
        used_ = number_ = count_ = 0;
        hash_.begin();
    }

    template<class Write>
    bool append(const uint8_t *data, size_t size, size_t limit, Write write)
    {
        while (size)
        {
            if (count_ && number_ == count_) return false;
            const size_t room = sizeof block_ - used_;
            const size_t n = size < room ? size : room;
            memcpy(block_ + used_, data, n);
            used_ += n;
            data += n;
            size -= n;
            if (used_ != sizeof block_) continue;
            used_ = 0;
            if (!number_) count_ = word(24);
            if (count_ < 2 || count_ > (limit + 255) / 256 + 1 ||
                word(0) != 0x0a324655 || word(4) != 0x9e5d5157 ||
                word(508) != 0x0ab16f30 || word(28) != 0xc47e5767 ||
                word(20) != number_ || word(24) != count_) return false;
            const bool last = number_ + 1 == count_;
            const size_t length = word(16);
            const size_t offset = last ? 0 : number_ * 256;
            if (word(8) != (last ? 0x2001u : 0x2000u) || word(12) != offset ||
                !length || length > 256 || (last && length != 64) ||
                (!last && (offset + length > limit ||
                           (number_ + 2 < count_ && length != 256)))) return false;
            // Do not accept unsigned bytes hidden in unused UF2 padding.
            for (size_t i = 32 + length; i < 508; ++i)
                if (block_[i]) return false;
            if (!last)
            {
                hash_.add(block_ + 32, length);
                if (!write(block_ + 32, length)) return false;
            }
            ++number_;
        }
        return true;
    }

    bool finish()
    {
        return !used_ && count_ && number_ == count_ && verify_uf2(hash_, block_ + 32);
    }

private:
    uint32_t word(size_t pos) const
    {
        const uint8_t *p = block_ + pos;
        return uint32_t(p[0]) | uint32_t(p[1]) << 8 |
               uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24;
    }

    SHA256Builder hash_;
    uint8_t block_[512];
    size_t used_ = 0;
    uint32_t number_ = 0, count_ = 0;
};
