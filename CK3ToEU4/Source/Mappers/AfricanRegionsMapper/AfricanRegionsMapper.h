#ifndef AFRICAN_REGIONS_MAPPER
#define AFRICAN_REGIONS_MAPPER
#include "../RegionMapper/RegionMapper.h"
#include "Parser.h"
#include <memory>
#include <string>
#include <vector>

namespace mappers
{
class AfricanRegionsMapper: commonItems::parser
{
  public:
	AfricanRegionsMapper();
	explicit AfricanRegionsMapper(std::istream& theStream);
	void loadRegionMapper(const std::shared_ptr<RegionMapper>& theRegionMapper);

	[[nodiscard]] bool isDecolonized(int province) const { return isInAnyRegion(province, decolonizedRegions); }
	[[nodiscard]] bool isVanillized(int province) const { return isInAnyRegion(province, vanillizedRegions); }

  private:
	void registerKeys();
	[[nodiscard]] bool isInAnyRegion(int province, const std::vector<std::string>& regions) const;

	std::shared_ptr<RegionMapper> regionMapper;
	std::vector<std::string> decolonizedRegions;
	std::vector<std::string> vanillizedRegions;
};
} // namespace mappers

#endif // AFRICAN_REGIONS_MAPPER
