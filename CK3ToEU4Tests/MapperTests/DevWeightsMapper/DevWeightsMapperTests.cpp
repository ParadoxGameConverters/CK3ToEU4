#include "../CK3ToEU4/Source/Mappers/DevWeightsMapper/DevWeightsMapper.h"
#include "gtest/gtest.h"
#include <sstream>

TEST(Mappers_DevWeightsMapperTests, devFromBuildingDefaultsToZero)
{
	std::stringstream input;

	const mappers::DevWeightsMapper theMapper(input);

	ASSERT_NEAR(0, theMapper.getDevFromBuilding(), 0.001);
}

TEST(Mappers_DevWeightsMapperTests, devFromBuildingCanBeSet)
{
	std::stringstream input;
	input << "dev_from_building = 0.3\n";

	const mappers::DevWeightsMapper theMapper(input);

	ASSERT_NEAR(0.3, theMapper.getDevFromBuilding(), 0.001);
}

TEST(Mappers_DevWeightsMapperTests, devFromHoldingDefaultsToZero)
{
	std::stringstream input;

	const mappers::DevWeightsMapper theMapper(input);

	ASSERT_NEAR(0, theMapper.getDevFromHolding(), 0.001);
}

TEST(Mappers_DevWeightsMapperTests, devFromHoldingCanBeSet)
{
	std::stringstream input;
	input << "dev_from_holding = 0.7\n";

	const mappers::DevWeightsMapper theMapper(input);

	ASSERT_NEAR(0.7, theMapper.getDevFromHolding(), 0.001);
}

TEST(Mappers_DevWeightsMapperTests, devFromSizeDefaultsToZero)
{
	std::stringstream input;

	const mappers::DevWeightsMapper theMapper(input);

	EXPECT_NEAR(0, theMapper.getDevFromSize(), 0.001);
}

TEST(Mappers_DevWeightsMapperTests, devFromSizeCanBeSet)
{
	std::stringstream input;
	input << "dev_from_size = 0.7\n";

	const mappers::DevWeightsMapper theMapper(input);

	EXPECT_NEAR(0.7, theMapper.getDevFromSize(), 0.001);
}

TEST(Mappers_DevWeightsMapperTests, oldDevelopmentSettingsAreIgnored)
{
	std::stringstream input;
	input << "dev_from_development = 0.15\n";
	input << "dev_treshold = 70.0\n";
	input << "dev_from_holding = 1\n";

	const mappers::DevWeightsMapper theMapper(input);

	EXPECT_NEAR(0, theMapper.getDevFromSize(), 0.001);
	EXPECT_NEAR(1, theMapper.getDevFromHolding(), 0.001);
}
