#include "../../CK3ToEU4/Source/CK3World/Geography/Districts.h"
#include "../../CK3ToEU4/Source/CK3World/Geography/ProvinceHolding.h"
#include "../../CK3ToEU4/Source/CK3World/Geography/ProvinceHoldings.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>
#include <sstream>

namespace
{
// A CK3 1.21 save: the barony lists its districts, districts list their buildings, buildings carry the type.
CK3::Districts loadSampleDistricts()
{
	std::stringstream districtInput;
	districtInput << "database={\n";
	districtInput << "\t0={ buildings={ 0 4294967295 } type=castle_holding_district owner=8289 }\n";
	districtInput << "\t1={ buildings={ 1 2 3 4294967295 } type=castle_resource_district }\n";
	districtInput << "\t2={ buildings={ 4294967295 } type=empty_district }\n";
	districtInput << "}\n";

	std::stringstream buildingInput;
	buildingInput << "database={\n";
	buildingInput << "\t0={ type=castle_02 fulfilled_trade_good_needs={ { fulfilled_trade_good_needs=unmet_building_need } } }\n";
	buildingInput << "\t1={ type=local_bailiffs_1 }\n";
	buildingInput << "\t2={ type=pb_villages_03 }\n";
	buildingInput << "\t3={ type=generic_university }\n";
	buildingInput << "}\n";

	CK3::Districts districts;
	districts.loadDistricts(districtInput);
	districts.loadBuildings(buildingInput);
	return districts;
}
} // namespace

TEST(CK3World_DistrictsTests, districtsAndBuildingsCanBeLoaded)
{
	const auto districts = loadSampleDistricts();

	EXPECT_EQ(3, districts.getDistrictCount());
	EXPECT_EQ(4, districts.getBuildingCount());
	EXPECT_THAT(districts.getBuildingsInDistrict(0), testing::ElementsAre("castle_02"));
	EXPECT_THAT(districts.getBuildingsInDistrict(1), testing::ElementsAre("local_bailiffs_1", "pb_villages_03", "generic_university"));
	EXPECT_TRUE(districts.getBuildingsInDistrict(2).empty());
	EXPECT_TRUE(districts.getBuildingsInDistrict(99).empty());
}

TEST(CK3World_DistrictsTests, holdingsGetBuildingsFromTheirDistricts)
{
	std::stringstream input;
	input << "15={ holding={ type=castle_holding districts={ 0 1 2 4294967295 } holding_district=0 } province_size_value=100 }\n";
	const CK3::ProvinceHoldings baronies(input);

	baronies.linkDistricts(loadSampleDistricts());
	const auto& barony = baronies.getProvinceHoldings().at(15);

	EXPECT_EQ("castle_holding", barony->getHoldingType());
	EXPECT_THAT(barony->getDistricts(), testing::ElementsAre(0, 1, 2));
	EXPECT_EQ(3, barony->getBuildings().size());
	EXPECT_EQ("generic_university", barony->getSpecialBuilding());
	// castle 2 + bailiffs 1 + villages 3 + university 1
	EXPECT_EQ(7, barony->countBuildings());
}

TEST(CK3World_DistrictsTests, missingDistrictsAreWarnedAboutAndSkipped)
{
	std::stringstream input;
	input << "15={ holding={ type=castle_holding districts={ 0 77 } } }\n";
	const CK3::ProvinceHoldings baronies(input);

	std::stringstream log;
	auto* const stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	baronies.linkDistricts(loadSampleDistricts());
	std::cout.rdbuf(stdOutBuf);

	EXPECT_EQ(2, baronies.getProvinceHoldings().at(15)->countBuildings());
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] 1 districts referenced by provinces have no definition in districts={} section of the save game!"));
}
