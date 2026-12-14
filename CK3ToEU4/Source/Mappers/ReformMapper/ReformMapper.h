#ifndef REFORM_MAPPER_H
#define REFORM_MAPPER_H

#include "Parser.h"
#include "ReformMapping.h"

namespace mappers
{
struct ReformMatch
{
	std::string reform;
	std::optional<std::string> government;
	std::optional<int> mercantilism;
	std::set<std::string> acceptedCultures;
};

// absolute with crown or tribal authority 3, aristocratic with authority 0, despotic otherwise.
[[nodiscard]] std::string determineAuthority(const std::set<std::string>& laws);

// Assigns the tier 1 government reform. The base = { } block gives every country a reform for its government,
// and the specific = { } block may then replace it. In each block the first matching link wins.
class ReformMapper: commonItems::parser
{
  public:
	ReformMapper();
	explicit ReformMapper(std::istream& theStream);

	[[nodiscard]] std::optional<ReformMatch> matchReform(ReformContext context) const;

	[[nodiscard]] const auto& getBaseMappings() const { return baseMappings; }
	[[nodiscard]] const auto& getSpecificMappings() const { return specificMappings; }

  private:
	void registerKeys();

	std::vector<ReformMapping> baseMappings;
	std::vector<ReformMapping> specificMappings;
};
} // namespace mappers

#endif // REFORM_MAPPER_H
