#ifndef DEV_WEIGHTS_MAPPER
#define DEV_WEIGHTS_MAPPER

#include "Parser.h"

namespace mappers
{
class DevWeightsMapper: commonItems::parser
{
  public:
	DevWeightsMapper();
	explicit DevWeightsMapper(std::istream& theStream);

	[[nodiscard]] const auto& getDevFromBuilding() const { return devFromBuilding; }
	[[nodiscard]] const auto& getDevFromHolding() const { return devFromHolding; }
	[[nodiscard]] const auto& getDevFromSize() const { return devFromSize; }

  private:
	void registerKeys();

	double devFromBuilding = 0;
	double devFromHolding = 0;
	double devFromSize = 0; // per CK3 province size level above 1
};
} // namespace mappers

#endif // DEV_WEIGHTS_MAPPER