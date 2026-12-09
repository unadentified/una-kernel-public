/**
 * Host unit tests for the coprocessor version decoding/formatting.
 *
 * Filled from the vendor API on the watch, so the ACI call itself cannot run
 * here. What is pinned is the part a bug hides in: the "is this image new
 * enough to deliver data" comparison and the exact text a developer reads in
 * the log and in Settings -> Device.
 */

#include <cstring>

#include <gtest/gtest.h>

#include "BleCoprocessorVersion.hpp"

namespace {

Ble::CoprocessorVersion makeVersion(uint8_t fwMajor, uint8_t fwMinor, uint8_t fwPatch,
        uint8_t stackMajor, uint8_t stackMinor, uint8_t stackPatch)
{
    Ble::CoprocessorVersion v;
    v.valid = true;
    v.firmwareMajor = fwMajor;
    v.firmwareMinor = fwMinor;
    v.firmwarePatch = fwPatch;
    v.stackMajor = stackMajor;
    v.stackMinor = stackMinor;
    v.stackPatch = stackPatch;
    return v;
}

} // namespace

TEST(CoprocessorVersion, UnknownIsNeverAssumedCapable)
{
    Ble::CoprocessorVersion v;   // default: valid == false
    EXPECT_FALSE(v.valid);
    EXPECT_FALSE(v.providesHciData());
}

TEST(CoprocessorVersion, FormatsFirmwareAndStackAsStNamesThem)
{
    const Ble::CoprocessorVersion v = makeVersion(3, 4, 0, 2, 1, 5);  // 3.4.0, stack 2.1f
    char text[32] {};
    const int n = v.format(text, sizeof(text));

    EXPECT_STREQ(text, "3.4.0 (stack 2.1f)");
    EXPECT_EQ(n, static_cast<int>(strlen(text)));
}

TEST(CoprocessorVersion, UnknownFormatsAsUnknown)
{
    Ble::CoprocessorVersion v;
    char text[32] {};
    v.format(text, sizeof(text));
    EXPECT_STREQ(text, "unknown");
}

TEST(CoprocessorVersion, HciDataThresholdIsThreeFourZero)
{
    EXPECT_FALSE(makeVersion(3, 3, 9, 2, 1, 4).providesHciData());  // older image: no data
    EXPECT_TRUE(makeVersion(3, 4, 0, 2, 1, 5).providesHciData());   // first data-capable
    EXPECT_TRUE(makeVersion(3, 5, 0, 2, 1, 6).providesHciData());   // newer
    EXPECT_FALSE(makeVersion(2, 9, 9, 2, 1, 3).providesHciData());  // major older
    EXPECT_TRUE(makeVersion(4, 0, 0, 2, 1, 5).providesHciData());   // major newer
}

TEST(CoprocessorVersion, HciDataThresholdIgnoresUnreadVersion)
{
    Ble::CoprocessorVersion v = makeVersion(3, 4, 0, 2, 1, 5);
    v.valid = false;
    EXPECT_FALSE(v.providesHciData());
}

TEST(CoprocessorVersion, FormatTruncatesSafely)
{
    const Ble::CoprocessorVersion v = makeVersion(3, 4, 0, 2, 1, 5);
    char text[8] {};
    v.format(text, sizeof(text));

    EXPECT_EQ(text[sizeof(text) - 1], '\0');   // terminated
    EXPECT_EQ(strncmp(text, "3.4.0 (", sizeof(text) - 1), 0);
}

TEST(CoprocessorVersion, FormatRejectsBadArgs)
{
    const Ble::CoprocessorVersion v = makeVersion(3, 4, 0, 2, 1, 5);
    char text[8] {};
    EXPECT_EQ(v.format(nullptr, sizeof(text)), -1);
    EXPECT_EQ(v.format(text, 0), -1);
}

TEST(CoprocessorVersion, StackPatchBeyondZDoesNotOverrun)
{
    const Ble::CoprocessorVersion v = makeVersion(3, 4, 0, 2, 1, 40);
    char text[32] {};
    v.format(text, sizeof(text));
    EXPECT_STREQ(text, "3.4.0 (stack 2.1?)");
}
