#ifndef REFORM_MAPPING_H
#define REFORM_MAPPING_H

#include "Parser.h"
#include <functional>
#include <optional>
#include <set>

namespace mappers
{
// Everything a reform rule may ask about a country. Filled by EU4::Country before matching.
struct ReformContext
{
	std::string tag;
	std::string title;
	std::string government;			// EU4 government: monarchy, republic, tribal, theocracy
	std::string sourceGovernment; // CK3 government of the holder
	int rank = 1;
	std::string authority; // absolute, despotic or aristocratic

	std::set<std::string> religions;			  // EU4 religion, plus the EU4 parent of a converted CK3 faith
	std::string religionGroup;					  // EU4 religion group
	bool reformedReligion = false;			  // a reformed pagan faith
	std::set<std::string> majorityReligions; // religion followed by most development, and its parent
	std::string majorityReligionGroup;
	std::string culture;
	std::string cultureGroup;
	std::string technologyGroup;

	std::set<std::string> laws;
	std::set<std::string> traits;
	std::set<std::string> doctrines;
	std::set<std::string> reforms; // reform held right now
	int provinceCount = 0;
	int centerOfTradeLevel = 0; // highest center of trade level in the country
	bool hreEmperor = false;
	std::function<bool(const std::string&)> capitalIsIn; // region, area or superregion name
};

class ReformMapping: commonItems::parser
{
  public:
	ReformMapping() = default;
	explicit ReformMapping(std::istream& theStream);

	[[nodiscard]] bool matches(const ReformContext& context) const;

	[[nodiscard]] const auto& getReform() const { return reform; }
	[[nodiscard]] const auto& getGovernment() const { return government; }
	[[nodiscard]] const auto& getMercantilism() const { return mercantilism; }
	[[nodiscard]] const auto& getAcceptedCultures() const { return acceptedCultures; }

  private:
	void registerKeys();

	[[nodiscard]] bool matchesFaith(const std::set<std::string>& theReligions, const std::string& theGroup) const;
	[[nodiscard]] bool matchesMajorityFaith(const std::set<std::string>& theReligions, const std::string& theGroup) const;
	[[nodiscard]] bool matchesCulture(const std::string& theCulture, const std::string& theGroup) const;
	[[nodiscard]] bool matchesCountry(const ReformContext& context) const;
	[[nodiscard]] bool matchesRuler(const ReformContext& context) const;
	[[nodiscard]] bool matchesLand(const ReformContext& context) const;

	// results
	std::string reform;
	std::optional<std::string> government;
	std::optional<int> mercantilism;
	std::set<std::string> acceptedCultures;

	// conditions; a repeated key means "any of these"
	std::set<std::string> governments;
	std::set<std::string> tags;
	std::set<std::string> notTags;
	std::set<std::string> titles;
	std::set<int> ranks;
	std::set<std::string> sourceGovernments;
	std::set<std::string> authorities;
	std::set<std::string> religions;
	std::set<std::string> religionGroups;
	std::set<std::string> notReligions;
	std::optional<bool> reformedReligion;
	std::set<std::string> majorityReligions;
	std::set<std::string> majorityReligionGroups;
	std::set<std::string> cultures;
	std::set<std::string> cultureGroups;
	std::set<std::string> notCultures;
	std::set<std::string> technologyGroups;
	std::set<std::string> laws;
	std::set<std::string> successionLaws;
	std::set<std::string> notLaws;
	std::set<std::string> traits;
	std::set<std::string> doctrines;
	std::set<std::string> currentReforms;
	std::set<std::string> notCurrentReforms;
	std::optional<int> maxProvinces;
	std::optional<int> centerOfTrade;
	std::optional<bool> hreEmperor;
	std::set<std::string> capitals;
};
} // namespace mappers

#endif // REFORM_MAPPING_H
