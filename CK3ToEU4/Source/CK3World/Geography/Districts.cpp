#include "Districts.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

namespace
{
constexpr long long emptySlot = 4294967295; // CK3 marks empty district and building slots with -1 as unsigned.
}

void CK3::Districts::loadDistricts(std::istream& theStream)
{
	// districts = { database = { 12 = { buildings = { 3 4294967295 } type = castle_holding_district } } }
	registerKeyword("database", [this](std::istream& databaseStream) {
		commonItems::parser databaseParser;
		databaseParser.registerRegex(R"(\d+)", [this](const std::string& districtID, std::istream& districtStream) {
			std::vector<long long> buildingIDs;
			commonItems::parser districtParser;
			districtParser.registerKeyword("buildings", [&buildingIDs](std::istream& buildingStream) {
				for (const auto buildingID: commonItems::llongList(buildingStream).getLlongs())
					if (buildingID != emptySlot)
						buildingIDs.emplace_back(buildingID);
			});
			districtParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
			districtParser.parseStream(districtStream);
			districtBuildingIDs[std::stoll(districtID)] = buildingIDs;
		});
		databaseParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
		databaseParser.parseStream(databaseStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
	parseStream(theStream);
	clearRegisteredKeywords();
}

void CK3::Districts::loadBuildings(std::istream& theStream)
{
	// buildings = { database = { 3 = { type = castle_01 fulfilled_trade_good_needs = { ... } } } }
	registerKeyword("database", [this](std::istream& databaseStream) {
		commonItems::parser databaseParser;
		databaseParser.registerRegex(R"(\d+)", [this](const std::string& buildingID, std::istream& buildingStream) {
			std::string type;
			commonItems::parser buildingParser;
			buildingParser.registerKeyword("type", [&type](std::istream& typeStream) {
				type = commonItems::singleString(typeStream).getString();
			});
			buildingParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
			buildingParser.parseStream(buildingStream);
			if (!type.empty())
				buildingTypes[std::stoll(buildingID)] = type;
		});
		databaseParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
		databaseParser.parseStream(databaseStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
	parseStream(theStream);
	clearRegisteredKeywords();
}

std::vector<std::string> CK3::Districts::getBuildingsInDistrict(const long long districtID) const
{
	std::vector<std::string> types;
	const auto& districtItr = districtBuildingIDs.find(districtID);
	if (districtItr == districtBuildingIDs.end())
		return types;
	for (const auto buildingID: districtItr->second)
		if (const auto& buildingItr = buildingTypes.find(buildingID); buildingItr != buildingTypes.end())
			types.emplace_back(buildingItr->second);
	return types;
}
