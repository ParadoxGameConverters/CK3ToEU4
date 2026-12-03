#include "../CK3ToEU4/Source/Mappers/BuildingFocusMapper/BuildingFocusMapper.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>
#include <sstream>

TEST(Mappers_BuildingFocusMapperTests, unlistedBuildingsFollowTheirHolding)
{
	std::stringstream input;
	const mappers::BuildingFocusMapper theMapper(input);

	EXPECT_FALSE(theMapper.getFocus("castle_training_grounds_3"));
}

TEST(Mappers_BuildingFocusMapperTests, buildingsAreMatchedByFamilyWithoutLevel)
{
	std::stringstream input;
	input << "mil = { castle_training_grounds }\n";
	input << "adm = { local_bailiffs }\n";
	input << "dip = { roadside_inns }\n";
	const mappers::BuildingFocusMapper theMapper(input);

	EXPECT_EQ(mappers::DEV_FOCUS::MIL, theMapper.getFocus("castle_training_grounds_3"));
	EXPECT_EQ(mappers::DEV_FOCUS::ADM, theMapper.getFocus("local_bailiffs_1"));
	EXPECT_EQ(mappers::DEV_FOCUS::DIP, theMapper.getFocus("roadside_inns_02"));
	EXPECT_EQ(mappers::DEV_FOCUS::DIP, theMapper.getFocus("roadside_inns")); // no level at all
	EXPECT_FALSE(theMapper.getFocus("roadside_inns_extra_1"));
}

TEST(Mappers_BuildingFocusMapperTests, wildcardsMatchAnywhere)
{
	std::stringstream input;
	input << "dip = { *_resource_building textiles_* *market* }\n";
	const mappers::BuildingFocusMapper theMapper(input);

	EXPECT_EQ(mappers::DEV_FOCUS::DIP, theMapper.getFocus("wool_resource_building_2"));
	EXPECT_EQ(mappers::DEV_FOCUS::DIP, theMapper.getFocus("textiles_silk_building_1"));
	EXPECT_EQ(mappers::DEV_FOCUS::DIP, theMapper.getFocus("city_town_market_4"));
	EXPECT_FALSE(theMapper.getFocus("resource_building_1"));
}

TEST(Mappers_BuildingFocusMapperTests, firstMatchWinsAndHoldingKeepsTheHoldingSplit)
{
	std::stringstream input;
	input << "holding = { castle }\n";
	input << "mil = { millet_granaries castle_* }\n";
	input << "dip = { millet_* castle* }\n";
	const mappers::BuildingFocusMapper theMapper(input);

	EXPECT_FALSE(theMapper.getFocus("castle_01"));
	EXPECT_EQ(mappers::DEV_FOCUS::MIL, theMapper.getFocus("castle_garrison_2"));
	EXPECT_EQ(mappers::DEV_FOCUS::MIL, theMapper.getFocus("millet_granaries_1"));
	EXPECT_EQ(mappers::DEV_FOCUS::DIP, theMapper.getFocus("millet_brewery_1"));
}

TEST(Mappers_BuildingFocusMapperTests, unknownFocusIsWarnedAboutAndIgnored)
{
	std::stringstream input;
	input << "trade = { roadside_inns }\n";

	std::stringstream log;
	auto* const stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	const mappers::BuildingFocusMapper theMapper(input);
	std::cout.rdbuf(stdOutBuf);

	EXPECT_FALSE(theMapper.getFocus("roadside_inns_1"));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Building focus trade is not adm, dip, mil or holding. Ignoring it."));
}
