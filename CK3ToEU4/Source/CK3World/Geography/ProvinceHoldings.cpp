#include "ProvinceHoldings.h"
#include "CommonRegexes.h"
#include "Districts.h"
#include "Log.h"
#include "ParserHelpers.h"
#include "ProvinceHolding.h"
#include <ranges>

CK3::ProvinceHoldings::ProvinceHoldings(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void CK3::ProvinceHoldings::registerKeys()
{
	registerRegex(R"(\d+)", [this](const std::string& baronyID, std::istream& theStream) {
		auto newBarony = std::make_shared<ProvinceHolding>(theStream);
		provinceHoldings.insert(std::pair(std::stoi(baronyID), newBarony));
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void CK3::ProvinceHoldings::linkDistricts(const Districts& districts) const
{
	// CK3 1.21+ holdings list district IDs, and their buildings sit in those districts.
	auto buildingCounter = 0;
	auto missingDistricts = 0;
	for (const auto& holding: provinceHoldings | std::views::values)
	{
		for (const auto districtID: holding->getDistricts())
		{
			if (!districts.hasDistrict(districtID))
			{
				++missingDistricts;
				continue;
			}
			for (const auto& building: districts.getBuildingsInDistrict(districtID))
			{
				holding->addDistrictBuilding(building);
				++buildingCounter;
			}
		}
	}
	if (missingDistricts)
		Log(LogLevel::Warning) << missingDistricts << " districts referenced by provinces have no definition in districts={} section of the save game!";
	Log(LogLevel::Info) << "<> " << buildingCounter << " district buildings loaded into provinces.";
}
