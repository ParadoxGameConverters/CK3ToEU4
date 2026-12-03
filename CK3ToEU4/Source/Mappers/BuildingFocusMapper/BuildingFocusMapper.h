#ifndef BUILDING_FOCUS_MAPPER
#define BUILDING_FOCUS_MAPPER

#include "Parser.h"
#include <optional>

namespace mappers
{
enum class DEV_FOCUS
{
	ADM,
	DIP,
	MIL
};

// Which EU4 development (tax, production, manpower) a CK3 building feeds. Buildings without a focus follow their holding.
class BuildingFocusMapper: commonItems::parser
{
  public:
	BuildingFocusMapper();
	explicit BuildingFocusMapper(std::istream& theStream);

	[[nodiscard]] std::optional<DEV_FOCUS> getFocus(const std::string& building) const;

  private:
	void registerKeys();

	// Patterns in file order, first match wins. nullopt means "follow the holding".
	std::vector<std::pair<std::string, std::optional<DEV_FOCUS>>> patterns;
	mutable std::map<std::string, std::optional<DEV_FOCUS>> familyCache;
};
} // namespace mappers

#endif // BUILDING_FOCUS_MAPPER
