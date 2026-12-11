#include "../CK3ToEU4/Source/CK3World/CoatsOfArms/CoatOfArms.h"
#include "../CK3ToEU4/Source/EU4World/FlagFoundry/FlagCrafter.h"
#include "../CK3ToEU4/Source/EU4World/FlagFoundry/FlagFoundry.h"
#include "../CK3ToEU4/Source/EU4World/FlagFoundry/Warehouse.h"
#include "Magick++.h"
#include "gtest/gtest.h"
#include <filesystem>

TEST(EU4World_FlagFoundryTests, flagsFrom256PatternsAreResizedTo128)
{
	const auto warehouse = std::make_shared<EU4::Warehouse>();
	warehouse->loadImageFolders({"FlagFoundry"});
	EU4::FlagCrafter flagCrafter;
	flagCrafter.loadWarehouse(warehouse);

	std::stringstream input;
	input << "pattern = pattern_twocolor.dds\n"; // 256x256
	input << "color1 = { 94 193 11 }\n";
	input << "color2 = { 12 45 89 }\n";
	const CK3::CoatOfArms coa(input, 79);

	const auto flag = flagCrafter.craftFlagFromCoA(coa);
	ASSERT_EQ(256, flag.size().width());
	ASSERT_EQ(256, flag.size().height());

	const auto eu4Flag = EU4::FlagFoundry::resizeToEU4Flag(flag);

	EXPECT_EQ(128, eu4Flag.size().width());
	EXPECT_EQ(128, eu4Flag.size().height());
}

TEST(EU4World_FlagFoundryTests, flagsFrom128PatternsAreLeftAlone)
{
	const auto warehouse = std::make_shared<EU4::Warehouse>();
	warehouse->loadImageFolders({"FlagFoundry"});
	EU4::FlagCrafter flagCrafter;
	flagCrafter.loadWarehouse(warehouse);

	std::stringstream input;
	input << "pattern = pattern_solid.dds\n"; // 128x128
	input << "color1 = { 94 193 11 }\n";
	const CK3::CoatOfArms coa(input, 79);

	const auto flag = flagCrafter.craftFlagFromCoA(coa);
	const auto eu4Flag = EU4::FlagFoundry::resizeToEU4Flag(flag);

	EXPECT_EQ(128, eu4Flag.size().width());
	EXPECT_EQ(128, eu4Flag.size().height());
	EXPECT_TRUE(eu4Flag.compare(flag));
}

TEST(EU4World_FlagFoundryTests, dynastyFlagsAreCopiedIntoFlagsTmp)
{
	std::filesystem::create_directory("flags.tmp");
	std::filesystem::remove("flags.tmp/TST.tga");

	// configurables/dynastyflags/12345.tga exists.
	EXPECT_TRUE(EU4::FlagFoundry::copyDynastyFlag("TST", 12345));

	EXPECT_TRUE(std::filesystem::exists("flags.tmp/TST.tga"));
	EXPECT_FALSE(std::filesystem::exists("flags.tmpTST.tga"));
	std::filesystem::remove("flags.tmp/TST.tga");
}

TEST(EU4World_FlagFoundryTests, missingDynastyFlagsAreNotCopied)
{
	std::filesystem::create_directory("flags.tmp");

	EXPECT_FALSE(EU4::FlagFoundry::copyDynastyFlag("TST", 54321));

	EXPECT_FALSE(std::filesystem::exists("flags.tmp/TST.tga"));
}
