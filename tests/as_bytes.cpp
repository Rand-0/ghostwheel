#include "as_bytes.hpp"
#include <gtest/gtest.h>
#include <cstddef>
#include <array>

class AsBytesTest : public ::testing::Test
{
protected:
    using byte = std::byte;
    static constexpr byte TRUE{0xff};
    static constexpr byte FALSE{0};
};

TEST_F(AsBytesTest, BoolTest)
{
    std::array<byte, 1> b;

    b = asBytes(true);
    EXPECT_EQ(b[0], TRUE);

    b = asBytes(false);
    EXPECT_EQ(b[0], FALSE);

    b = asBytes(bool(17));
    EXPECT_EQ(b[0], TRUE);
}

TEST_F(AsBytesTest, BoolPairTest)
{
    std::array<byte, 2> b;

    b = asBytes(false, false);
    EXPECT_EQ(b[0], FALSE);
    EXPECT_EQ(b[1], FALSE);

    b = asBytes(true, false);
    EXPECT_EQ(b[0], TRUE);
    EXPECT_EQ(b[1], FALSE);

    b = asBytes(false, true);
    EXPECT_EQ(b[0], FALSE);
    EXPECT_EQ(b[1], TRUE);

    b = asBytes(true, true);
    EXPECT_EQ(b[0], TRUE);
    EXPECT_EQ(b[1], TRUE);
}

TEST_F(AsBytesTest, IntegersTest)
{
    auto b = asBytes(int64_t(1), int32_t(1), int16_t(1), int8_t(1));

    EXPECT_EQ(b[0], byte(1));
    EXPECT_EQ(b[1], byte(0));
    EXPECT_EQ(b[2], byte(0));
    EXPECT_EQ(b[3], byte(0));
    EXPECT_EQ(b[4], byte(0));
    EXPECT_EQ(b[5], byte(0));
    EXPECT_EQ(b[6], byte(0));
    EXPECT_EQ(b[7], byte(0));

    EXPECT_EQ(b[8],  byte(1));
    EXPECT_EQ(b[9],  byte(0));
    EXPECT_EQ(b[10], byte(0));
    EXPECT_EQ(b[11], byte(0));

    EXPECT_EQ(b[12], byte(1));
    EXPECT_EQ(b[13], byte(0));

    EXPECT_EQ(b[14], byte(1));
}

TEST_F(AsBytesTest, MixedSizeTest)
{
    auto b = asBytes(int8_t(1), int64_t(1), int8_t(1), int16_t(1));

    EXPECT_EQ(b[0], byte(1));

    EXPECT_EQ(b[1], byte(1));
    EXPECT_EQ(b[2], byte(0));
    EXPECT_EQ(b[3], byte(0));
    EXPECT_EQ(b[4], byte(0));
    EXPECT_EQ(b[5], byte(0));
    EXPECT_EQ(b[6], byte(0));
    EXPECT_EQ(b[7], byte(0));
    EXPECT_EQ(b[8], byte(0));

    EXPECT_EQ(b[9], byte(1));

    EXPECT_EQ(b[10], byte(1));
    EXPECT_EQ(b[11], byte(0));
}

TEST_F(AsBytesTest, BytePositionTest)
{
    auto b = asBytes(int64_t(0), int64_t(0xFF) << 16);

    EXPECT_EQ(b[0], byte(0));
    EXPECT_EQ(b[1], byte(0));
    EXPECT_EQ(b[2], byte(0));
    EXPECT_EQ(b[3], byte(0));
    EXPECT_EQ(b[4], byte(0));
    EXPECT_EQ(b[5], byte(0));
    EXPECT_EQ(b[6], byte(0));
    EXPECT_EQ(b[7], byte(0));

    EXPECT_EQ(b[8],  byte(0));
    EXPECT_EQ(b[9],  byte(0));
    EXPECT_EQ(b[10], byte(0xFF));
    EXPECT_EQ(b[11], byte(0));
    EXPECT_EQ(b[12], byte(0));
    EXPECT_EQ(b[13], byte(0));
    EXPECT_EQ(b[14], byte(0));
    EXPECT_EQ(b[15], byte(0));
}

TEST_F(AsBytesTest, ExactValueTest)
{
    auto b = asBytes(int32_t(0xff1c64ec), int32_t(0x1bc5f1ba));

    EXPECT_EQ(b[0], byte(0xec));
    EXPECT_EQ(b[1], byte(0x64));
    EXPECT_EQ(b[2], byte(0x1c));
    EXPECT_EQ(b[3], byte(0xff));

    EXPECT_EQ(b[4], byte(0xba));
    EXPECT_EQ(b[5], byte(0xf1));
    EXPECT_EQ(b[6], byte(0xc5));
    EXPECT_EQ(b[7], byte(0x1b));
}
