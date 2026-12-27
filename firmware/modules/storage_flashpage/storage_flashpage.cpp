/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Settings record in two pages of the MCU's internal flash
 *
 * The pages are written alternately: save() erases the older one and writes
 * the record there with a higher sequence number. A power cut during save()
 * leaves the other page intact, so load() still finds the previous record.
 *
 * Page layout: Header, then the record, padded to the flash write block.
 *
 * Which pages: storage_flashpage_params.hpp of the target if it has one
 * (defining `kPages`), else the last two flash pages. On the ESP32 family
 * those belong to a separate flashpage region (CONFIG_ESP_FLASHPAGE_CAPACITY_*)
 * that reflashing the firmware doesn't touch, so calibration survives
 * firmware updates there.
 */

#include <cerrno>
#include <cstdint>
#include <cstring>

#include "checksum/crc32.h"
#include "periph/flashpage.h"

#include "mixeer/storage.hpp"

#if __has_include("storage_flashpage_params.hpp")
#  include "storage_flashpage_params.hpp"
#else
namespace mixeer::storage_flashpage {
inline constexpr unsigned kPages[2] = { FLASHPAGE_NUMOF - 2, FLASHPAGE_NUMOF - 1 };
}
#endif

#if defined(CPU_CORE_CORTEX_M0) || defined(CPU_CORE_CORTEX_M0PLUS) || \
    defined(CPU_CORE_CORTEX_M3) || defined(CPU_CORE_CORTEX_M4) || \
    defined(CPU_CORE_CORTEX_M4F) || defined(CPU_CORE_CORTEX_M7) || \
    defined(CPU_CORE_CORTEX_M23) || defined(CPU_CORE_CORTEX_M33)
#  define MIXEER_STORAGE_CORTEXM 1
/* cortexm_base.ld: end of code, and the initialized data copied behind it */
extern "C" uint8_t _etext[], _srelocate[], _erelocate[];
#else
#  define MIXEER_STORAGE_CORTEXM 0
#endif

namespace mixeer::storage {

namespace {

using storage_flashpage::kPages;

constexpr uint32_t kMagic = 0x5453584d;     /* "MXST" */

struct Header {
    uint32_t magic;
    uint32_t seq;
    uint32_t len;
    uint32_t crc;       /**< over the record */
};

constexpr size_t kBlock = FLASHPAGE_WRITE_BLOCK_SIZE > 4 ? FLASHPAGE_WRITE_BLOCK_SIZE : 4;
constexpr size_t round_up(size_t n) { return (n + kBlock - 1) / kBlock * kBlock; }

static_assert(sizeof(Header) % 4 == 0);
static_assert(round_up(sizeof(Header) + kMaxRecord) <= FLASHPAGE_SIZE);

const uint8_t *page_ptr(unsigned i)
{
    return static_cast<const uint8_t *>(flashpage_addr(kPages[i]));
}

/** Header of page @p i if it holds an intact record of @p len bytes */
bool intact(unsigned i, size_t len, Header &h)
{
    memcpy(&h, page_ptr(i), sizeof(h));
    return h.magic == kMagic && h.len == len &&
           h.crc == crc32(page_ptr(i) + sizeof(h), len);
}

/** Index of the page with the newest intact record, or -1 */
int newest(size_t len, Header &h)
{
    Header a, b;
    bool ok_a = intact(0, len, a);
    bool ok_b = intact(1, len, b);
    if (ok_a && (!ok_b || int32_t(a.seq - b.seq) > 0)) {
        h = a;
        return 0;
    }
    if (ok_b) {
        h = b;
        return 1;
    }
    return -1;
}

} // namespace

const char *name() { return "flashpage"; }

int init()
{
#if MIXEER_STORAGE_CORTEXM
    /* the pages share the flash with the firmware: they must lie behind it */
    uintptr_t fw_end = uintptr_t(_etext) + (_erelocate - _srelocate);
    if (uintptr_t(flashpage_addr(kPages[0])) < fw_end ||
        uintptr_t(flashpage_addr(kPages[1])) < fw_end) {
        return -ENOSPC;
    }
#endif
    return 0;
}

int load(void *data, size_t len)
{
    Header h;
    int i = newest(len, h);
    if (i < 0) {
        /* tell "nothing" from "a record of another size" (older firmware) */
        Header any;
        memcpy(&any, page_ptr(0), sizeof(any));
        bool other = any.magic == kMagic;
        memcpy(&any, page_ptr(1), sizeof(any));
        other |= any.magic == kMagic;
        return other ? -EINVAL : -ENOENT;
    }
    memcpy(data, page_ptr(i) + sizeof(Header), len);
    return 0;
}

int save(const void *data, size_t len)
{
    if (len > kMaxRecord) {
        return -EINVAL;
    }

    Header h;
    int cur = newest(len, h);
    unsigned next = cur == 0 ? 1 : 0;
    uint32_t seq = cur < 0 ? 1 : h.seq + 1;

    alignas(4) uint8_t buf[round_up(sizeof(Header) + kMaxRecord)];
    size_t total = round_up(sizeof(Header) + len);
    memset(buf, 0xff, total);
    Header nh = { kMagic, seq, uint32_t(len), crc32(data, len) };
    memcpy(buf, &nh, sizeof(nh));
    memcpy(buf + sizeof(nh), data, len);

    flashpage_erase(kPages[next]);
    flashpage_write(flashpage_addr(kPages[next]), buf, total);

    Header check;
    return intact(next, len, check) && check.seq == seq ? 0 : -EIO;
}

int erase()
{
    flashpage_erase(kPages[0]);
    flashpage_erase(kPages[1]);
    return 0;
}

} // namespace mixeer::storage
