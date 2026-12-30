#include "../../CK3ToEU4/Source/EU4World/Province/ProvinceHistoryEntry.h"
#include "gtest/gtest.h"
#include <sstream>

TEST(EU4World_ProvinceHistoryEntryTests, ownerDefaultsToBlank)
{
	std::stringstream input("= { unrest = 5 }");
	const EU4::ProvinceHistoryEntry entry(input);

	EXPECT_TRUE(entry.getOwner().empty());
}

TEST(EU4World_ProvinceHistoryEntryTests, ownerCanBeLoaded)
{
	std::stringstream input("= { owner = ADA controller = ADA add_core = ADA }");
	const EU4::ProvinceHistoryEntry entry(input);

	EXPECT_EQ("ADA", entry.getOwner());
}
