/**
 ******************************************************************************
 * @file    BleCoprocessorVersion.hpp
 * @brief   BlueNRG coprocessor firmware/stack version.
 ******************************************************************************
 *
 * The BLE coprocessor is an ST BlueNRG-234N running ST's network-coprocessor
 * ("DTM application") image with a BLE stack library linked in. ST names that
 * image by its firmware version and by the stack version separately, e.g.
 * "BlueNRG-2 FW v2.1f DTM SPI v3.4.0": firmware 3.4.0, stack 2.1f.
 *
 * Why this is surfaced at all: the firmware version is not cosmetic. On the
 * older images the controller starts, connects and scans, but passes NO HCI
 * data to the host -- a scan session starts, the radio is on, and no sighting
 * ever arrives. ST firmware 3.4.0 (stack 2.1f) is the first version where data
 * flows; see the third-party Zephyr port github.com/ast/una. A developer who
 * sees an empty scan is otherwise left guessing which image the part carries.
 *
 * This struct and its helpers are pure: no vendor headers, no radio access, so
 * the decoding/formatting is host-tested (Tests/Host/kernel/
 * BleCoprocessorVersion_test.cpp).
 ******************************************************************************
 */

#ifndef __BLE_COPROCESSOR_VERSION_HPP
#define __BLE_COPROCESSOR_VERSION_HPP

#include <cstddef>
#include <cstdint>
#include <cstdio>

namespace Ble
{

/**
 * @brief   Coprocessor firmware and BLE stack versions.
 *
 * Filled from una_ble_hal_get_firmware_details (ACI 0xFC01). Field names match
 * that API's DTM/BTLE-stack split rather than reusing one "version", because
 * the two numbers answer different questions: the firmware version (3.4.0) is
 * what the data-flow threshold is about, the stack version (2.1f) identifies
 * the BLE library inside it.
 */
struct CoprocessorVersion {
    // Network-coprocessor (DTM application) firmware. ST's release name is
    // major.minor.patch, e.g. "3.4.0".
    uint8_t  firmwareMajor = 0;
    uint8_t  firmwareMinor = 0;
    uint8_t  firmwarePatch = 0;
    uint8_t  firmwareVariant = 0;
    uint16_t firmwareBuild = 0;

    // BLE stack library linked into that firmware. ST prints the patch as a
    // letter, e.g. "2.1f" for patch 5.
    uint8_t  stackMajor = 0;
    uint8_t  stackMinor = 0;
    uint8_t  stackPatch = 0;
    uint8_t  stackDevelopment = 0;
    uint16_t stackVariant = 0;
    uint16_t stackBuild = 0;

    /// false until a successful una_ble_hal_get_firmware_details() fills this.
    /// An unread version is never treated as "new enough".
    bool valid = false;

    /// First firmware release whose controller passes HCI data to the host.
    /// Older images scan and connect but deliver nothing.
    static constexpr uint8_t kHciDataFirmwareMajor = 3;
    static constexpr uint8_t kHciDataFirmwareMinor = 4;
    static constexpr uint8_t kHciDataFirmwarePatch = 0;

    /**
     * @brief   Whether this firmware version can deliver HCI data at all.
     * @retval  'true' if the version was read and is >= 3.4.0.
     * @note    The version must have been read; an unknown image is not
     *          assumed to work.
     */
    constexpr bool providesHciData() const
    {
        if (!valid) {
            return false;
        }
        if (firmwareMajor != kHciDataFirmwareMajor) {
            return firmwareMajor > kHciDataFirmwareMajor;
        }
        if (firmwareMinor != kHciDataFirmwareMinor) {
            return firmwareMinor > kHciDataFirmwareMinor;
        }
        return firmwarePatch >= kHciDataFirmwarePatch;
    }

    /**
     * @brief   Format as "3.4.0 (stack 2.1f)", or "unknown" if not read.
     * @param   out: destination buffer.
     * @param   len: size of 'out' in bytes.
     * @retval  Characters written excluding the terminator, or -1 on bad args.
     * @note    Truncates safely like snprintf: a short buffer yields a prefix,
     *          never an overrun.
     */
    int format(char *out, size_t len) const
    {
        if (out == nullptr || len == 0u) {
            return -1;
        }
        if (!valid) {
            return std::snprintf(out, len, "unknown");
        }
        // ST's stack patch is a letter: 0 = 'a', 5 = 'f' ("2.1f").
        const char stackPatchLetter = (stackPatch < 26u)
                ? static_cast<char>('a' + stackPatch) : '?';
        return std::snprintf(out, len, "%u.%u.%u (stack %u.%u%c)",
                static_cast<unsigned>(firmwareMajor),
                static_cast<unsigned>(firmwareMinor),
                static_cast<unsigned>(firmwarePatch),
                static_cast<unsigned>(stackMajor),
                static_cast<unsigned>(stackMinor),
                stackPatchLetter);
    }
};

} // namespace Ble

#endif // __BLE_COPROCESSOR_VERSION_HPP
