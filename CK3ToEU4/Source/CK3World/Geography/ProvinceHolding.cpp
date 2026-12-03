#include "ProvinceHolding.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

CK3::ProvinceHolding::ProvinceHolding(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void CK3::ProvinceHolding::registerKeys()
{
	registerKeyword("holding", [this](const std::string& unused, std::istream& theStream) {
		// A bit of recursion is good for sanity.
		const auto& holdingDetails = ProvinceHolding(theStream);
		holdingType = holdingDetails.getHoldingType();
		buildings = holdingDetails.getBuildings();
		specialBuilding = holdingDetails.getSpecialBuilding();
		districts = holdingDetails.getDistricts();
	});
	registerKeyword("districts", [this](const std::string& unused, std::istream& theStream) {
		for (const auto districtID: commonItems::llongList(theStream).getLlongs())
			if (districtID != 4294967295) // empty district slot
				districts.emplace_back(districtID);
	});
	// The holding itself and the specialized districts sit outside the regular districts={} list.
	registerRegex(R"(holding_district|resource_district|special_district|great_district|entrepot_district|trade_post_district|duchy_capital_district)",
		 [this](const std::string& unused, std::istream& theStream) {
			 const auto districtID = commonItems::singleLlong(theStream).getLlong();
			 if (districtID != 4294967295)
				 districts.emplace_back(districtID);
		 });
	registerKeyword("province_size_level", [this](std::istream& theStream) {
		provinceSize = commonItems::getInt(theStream);
	});
	registerKeyword("type", [this](const std::string& unused, std::istream& theStream) {
		holdingType = commonItems::singleString(theStream).getString();
	});
	registerKeyword("special_building_type", [this](const std::string& unused, std::istream& theStream) {
		specialBuilding = commonItems::singleString(theStream).getString();
	});
	registerKeyword("buildings", [this](const std::string& unused, std::istream& theStream) {
		// We'll get blobs, streamify them, and then again recursively parse them.
		const auto buildingBlobs = commonItems::blobList(theStream).getBlobs();
		for (const auto& blob: buildingBlobs)
		{
			auto blobStream = std::stringstream(blob);
			const auto newBuilding = ProvinceHolding(blobStream).getHoldingType();
			if (!newBuilding.empty())
				buildings.insert(newBuilding);
		}
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void CK3::ProvinceHolding::addDistrictBuilding(const std::string& building)
{
	// Leveled buildings end with their level (castle_01, local_bailiffs_2). Unique ones (generic_university, saint_catherine) don't, and count like the
	// old special building did.
	const auto pos = building.find_last_of('_');
	if (pos != std::string::npos && pos + 1 < building.size() && std::isdigit(static_cast<unsigned char>(building[pos + 1])))
		buildings.insert(building);
	else if (specialBuilding.empty())
		specialBuilding = building;
}

int CK3::ProvinceHolding::getBuildingLevel(const std::string& building)
{
	const auto pos = building.find_last_of('_');
	if (pos == std::string::npos)
		return 0;
	const auto buildingString = building.substr(pos + 1, building.size());
	try
	{
		return std::stoi(buildingString);
	}
	catch (std::exception&)
	{
		Log(LogLevel::Warning) << "Province building stoi fail: " << buildingString << " from " << building;
		return 1;
	}
}

int CK3::ProvinceHolding::countBuildings() const
{
	int totalBuildings = 0;
	for (const auto& building: buildings)
		totalBuildings += getBuildingLevel(building);

	if (specialBuilding.empty())
		return totalBuildings;
	else
		return totalBuildings + 1;
}
