#include "../../CK3ToEU4/Source/Mappers/AfricanRegionsMapper/AfricanRegionsMapper.h"
#include "gtest/gtest.h"
#include <sstream>

namespace
{
std::shared_ptr<mappers::RegionMapper> loadAfrica()
{
	std::stringstream areas;
	areas << "cairo_area = { 361 } nubia_area = { 1234 } mali_area = { 1120 1121 } kongo_area = { 1170 }";
	std::stringstream regions;
	regions << "egypt_region = { areas = { cairo_area nubia_area } } niger_region = { areas = { mali_area } } kongo_region = { areas = { kongo_area } }";
	std::stringstream superRegions;
	superRegions << "southern_africa_superregion = { kongo_region }";

	const auto regionMapper = std::make_shared<mappers::RegionMapper>();
	regionMapper->loadRegions(areas, regions, superRegions);
	return regionMapper;
}
} // namespace

TEST(Mappers_AfricanRegionsMapperTests, nothingIsAffectedByDefault)
{
	std::stringstream input;
	mappers::AfricanRegionsMapper mapper(input);
	mapper.loadRegionMapper(loadAfrica());

	EXPECT_FALSE(mapper.isDecolonized(361));
	EXPECT_FALSE(mapper.isVanillized(361));
}

TEST(Mappers_AfricanRegionsMapperTests, areasRegionsAndSuperregionsCanBeListed)
{
	std::stringstream input;
	input << "vanillize = { nubia_area niger_region southern_africa_superregion }";
	mappers::AfricanRegionsMapper mapper(input);
	mapper.loadRegionMapper(loadAfrica());

	EXPECT_TRUE(mapper.isVanillized(1234)); // nubia_area
	EXPECT_TRUE(mapper.isVanillized(1121)); // niger_region
	EXPECT_TRUE(mapper.isVanillized(1170)); // southern_africa_superregion
	EXPECT_FALSE(mapper.isVanillized(361)); // Cairo is not listed.
}

TEST(Mappers_AfricanRegionsMapperTests, decolonizedAndVanillizedRegionsAreIndependent)
{
	std::stringstream input;
	input << "decolonize = { egypt_region } vanillize = { niger_region }";
	mappers::AfricanRegionsMapper mapper(input);
	mapper.loadRegionMapper(loadAfrica());

	EXPECT_TRUE(mapper.isDecolonized(361));
	EXPECT_FALSE(mapper.isVanillized(361));
	EXPECT_FALSE(mapper.isDecolonized(1120));
	EXPECT_TRUE(mapper.isVanillized(1120));
}

TEST(Mappers_AfricanRegionsMapperTests, unknownRegionsAreReported)
{
	std::stringstream input;
	input << "decolonize = { atlantis_region }";
	mappers::AfricanRegionsMapper mapper(input);

	const std::stringstream log;
	auto* stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	mapper.loadRegionMapper(loadAfrica());
	std::cout.rdbuf(stdOutBuf);

	EXPECT_TRUE(log.str().find("atlantis_region is not an EU4 area, region or superregion!") != std::string::npos);
}
