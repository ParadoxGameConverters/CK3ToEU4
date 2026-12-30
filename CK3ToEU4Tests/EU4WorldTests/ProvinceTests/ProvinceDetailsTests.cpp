#include "../../CK3ToEU4/Source/EU4World/Province/ProvinceDetails.h"
#include "gtest/gtest.h"
#include <sstream>

TEST(EU4World_ProvinceDetailsTests, uncolonizedProvinceHasNoStartingOwner)
{
	std::stringstream input;
	input << "culture = kongolese\n";
	input << "1520.1.1 = { owner = POR }\n";
	const EU4::ProvinceDetails details(input);

	EXPECT_TRUE(details.owner.empty());
	EXPECT_TRUE(details.startingOwner.empty());
}

TEST(EU4World_ProvinceDetailsTests, ownerIsTheStartingOwner)
{
	std::stringstream input;
	input << "owner = MAL\n";
	const EU4::ProvinceDetails details(input);

	EXPECT_EQ("MAL", details.owner);
	EXPECT_EQ("MAL", details.startingOwner);
}

TEST(EU4World_ProvinceDetailsTests, startingOwnerFollowsHistoryUpToGameStart)
{
	std::stringstream input; // This is Dawaro.
	input << "owner = ETH\n";
	input << "1443.1.1 = { owner = ADA controller = ADA add_core = ADA }\n";
	input << "1445.1.1 = { owner = ETH controller = ETH }\n";
	const EU4::ProvinceDetails details(input);

	EXPECT_EQ("ETH", details.owner);
	EXPECT_EQ("ADA", details.startingOwner);
}
