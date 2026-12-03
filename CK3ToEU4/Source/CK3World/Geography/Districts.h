#ifndef CK3_DISTRICTS_H
#define CK3_DISTRICTS_H
#include "Parser.h"

namespace CK3
{
// CK3 1.21+ keeps buildings in districts={ database={ ID={ buildings={ buildingIDs } } } } and buildings={ database={ ID={ type=castle_01 } } },
// while provinces only list their district IDs. This scrapes both into district ID -> building types.
class Districts: commonItems::parser
{
  public:
	Districts() = default;

	void loadDistricts(std::istream& theStream);
	void loadBuildings(std::istream& theStream);

	[[nodiscard]] std::vector<std::string> getBuildingsInDistrict(long long districtID) const;
	[[nodiscard]] bool hasDistrict(long long districtID) const { return districtBuildingIDs.contains(districtID); }
	[[nodiscard]] auto getDistrictCount() const { return districtBuildingIDs.size(); }
	[[nodiscard]] auto getBuildingCount() const { return buildingTypes.size(); }

  private:
	std::map<long long, std::vector<long long>> districtBuildingIDs;
	std::map<long long, std::string> buildingTypes;
};
} // namespace CK3

#endif // CK3_DISTRICTS_H
