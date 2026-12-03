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
	[[nodiscard]] int countBuildings() const;

	void addDistrictBuilding(const std::string& building);

  private:
	void registerKeys();

	std::string holdingType;
	std::multiset<std::string> buildings;
	std::string specialBuilding;
	std::vector<long long> districts; // CK3 1.21+, buildings live in districts.
};
} // namespace CK3

#endif // CK3_PROVINCEHOLDING_H
