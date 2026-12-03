#ifndef CK3_PROVINCEHOLDING_H
#define CK3_PROVINCEHOLDING_H
#include "Parser.h"
#include <set>
#include <vector>

namespace CK3
{
class ProvinceHolding: commonItems::parser
{
  public:
	ProvinceHolding() = default;
	ProvinceHolding(std::istream& theStream);

	[[nodiscard]] const auto& getHoldingType() const { return holdingType; }
	[[nodiscard]] const auto& getBuildings() const { return buildings; }
	[[nodiscard]] const auto& getSpecialBuilding() const { return specialBuilding; }
	[[nodiscard]] const auto& getDistricts() const { return districts; }
	[[nodiscard]] const auto& getProvinceSize() const { return provinceSize; }
	[[nodiscard]] int countBuildings() const;
	[[nodiscard]] static int getBuildingLevel(const std::string& building);

	void addDistrictBuilding(const std::string& building);

  private:
	void registerKeys();

	std::string holdingType;
	std::multiset<std::string> buildings;
	std::string specialBuilding;
	std::vector<long long> districts; // CK3 1.21+, buildings live in districts.
	int provinceSize = 0;				 // CK3 1.21+ province_size_level, 1 is the default, 0 means the save didn't say.
};
} // namespace CK3

#endif // CK3_PROVINCEHOLDING_H
