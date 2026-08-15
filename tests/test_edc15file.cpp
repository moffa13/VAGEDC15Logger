#include <gtest/gtest.h>
#include "EDC15/EDC15File.h"
#include <map>

class EDC15FileTest : public ::testing::TestWithParam<const char*> {
protected:
	std::string path() const {
		return std::string(TEST_DATA_DIR) + "/" + GetParam();
	}
};

TEST_P(EDC15FileTest, TableCoherente)
{
    if (!std::filesystem::exists(path())) GTEST_SKIP();

    EDC15File f{ path() };
    auto map = f.getMessageToRamAddrFromMap();

    ASSERT_FALSE(map.empty());
    EXPECT_GE(map.size(), 100u);
    EXPECT_LE(map.size(), 400u);
    for (auto& [key, addr] : map)
        EXPECT_TRUE(addr >= 0xC000 || addr == 0xFF1C) << std::hex << key;
}

TEST(EDC15FileTest, CheckMessageToRamAddrFound019NJ)
{

    EDC15File f{ std::string{TEST_DATA_DIR } + "/" + "binaries/038906019NJ.bin" };
    auto map = f.getMessageToRamAddrFromMap();

    EXPECT_EQ(map.size(), 266u);
    EXPECT_EQ(map.at(0x0F10), 0xF94A);
}


TEST(EDC15FileTest, CheckMessageToRamAddrFound012FK)
{

    EDC15File f{ std::string{TEST_DATA_DIR } + "/" + "binaries/012fk.bin" };
    auto map = f.getMessageToRamAddrFromMap();

    EXPECT_EQ(map.size(), 208);
    EXPECT_EQ(map.at(0x0F10), 0xF948);
}



INSTANTIATE_TEST_SUITE_P(Dumps, EDC15FileTest,
	::testing::Values("binaries/038906019NJ.bin", "binaries/012fk.bin"));