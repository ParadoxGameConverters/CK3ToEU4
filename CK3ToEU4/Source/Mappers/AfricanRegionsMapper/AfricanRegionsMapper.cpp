#include "AfricanRegionsMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <algorithm>

mappers::AfricanRegionsMapper::AfricanRegionsMapper()
{
	Log(LogLevel::Info) << "-> Parsing African Regions.";
	registerKeys();
	parseFile("configurables/african_regions.txt");
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> Loaded " << decolonizedRegions.size() << " regions to decolonize and " << vanillizedRegions.size() << " to vanillize.";
}

mappers::AfricanRegionsMapper::AfricanRegionsMapper(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::AfricanRegionsMapper::registerKeys()
{
	registerKeyword("decolonize", [this](std::istream& theStream) {
		decolonizedRegions = commonItems::getStrings(theStream);
	});
	registerKeyword("vanillize", [this](std::istream& theStream) {
		vanillizedRegions = commonItems::getStrings(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void mappers::AfricanRegionsMapper::loadRegionMapper(const std::shared_ptr<RegionMapper>& theRegionMapper)
{
	regionMapper = theRegionMapper;
	for (const auto& regions: {decolonizedRegions, vanillizedRegions})
		for (const auto& region: regions)
			if (!regionMapper->regionNameIsValid(region))
				Log(LogLevel::Warning) << "african_regions.txt: " << region << " is not an EU4 area, region or superregion!";
}

bool mappers::AfricanRegionsMapper::isInAnyRegion(const int province, const std::vector<std::string>& regions) const
{
	return regionMapper && std::ranges::any_of(regions, [this, province](const std::string& region) {
		return regionMapper->provinceIsInRegion(province, region);
	});
}
