#include "ReformMapping.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

mappers::ReformMapping::ReformMapping(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::ReformMapping::registerKeys()
{
	const auto stringInto = [](std::set<std::string>& target) {
		return [&target](const std::string& unused, std::istream& theStream) {
			target.insert(commonItems::singleString(theStream).getString());
		};
	};
	const auto boolInto = [](std::optional<bool>& target) {
		return [&target](const std::string& unused, std::istream& theStream) {
			target = commonItems::singleString(theStream).getString() == "yes";
		};
	};

	registerKeyword("reform", [this](std::istream& theStream) {
		reform = commonItems::singleString(theStream).getString();
	});
	registerKeyword("set_gov", [this](std::istream& theStream) {
		government = commonItems::singleString(theStream).getString();
	});
	registerKeyword("mercantilism", [this](std::istream& theStream) {
		mercantilism = commonItems::singleInt(theStream).getInt();
	});
	registerKeyword("accepted_culture", stringInto(acceptedCultures));

	registerKeyword("gov", stringInto(governments));
	registerKeyword("tag", stringInto(tags));
	registerKeyword("not_tag", stringInto(notTags));
	registerKeyword("title", stringInto(titles));
	registerKeyword("rank", [this](std::istream& theStream) {
		ranks.insert(commonItems::singleInt(theStream).getInt());
	});
	registerKeyword("source_gov", stringInto(sourceGovernments));
	registerKeyword("authority", stringInto(authorities));
	registerKeyword("religion", stringInto(religions));
	registerKeyword("religion_group", stringInto(religionGroups));
	registerKeyword("not_religion", stringInto(notReligions));
	registerKeyword("reformed_religion", boolInto(reformedReligion));
	registerKeyword("majority_religion", stringInto(majorityReligions));
	registerKeyword("majority_religion_group", stringInto(majorityReligionGroups));
	registerKeyword("culture", stringInto(cultures));
	registerKeyword("culture_group", stringInto(cultureGroups));
	registerKeyword("not_culture", stringInto(notCultures));
	registerKeyword("tech_group", stringInto(technologyGroups));
	registerKeyword("law", stringInto(laws));
	registerKeyword("succession_law", stringInto(successionLaws));
	registerKeyword("not_law", stringInto(notLaws));
	registerKeyword("trait", stringInto(traits));
	registerKeyword("doctrine", stringInto(doctrines));
	registerKeyword("has_reform", stringInto(currentReforms));
	registerKeyword("not_reform", stringInto(notCurrentReforms));
	registerKeyword("max_provinces", [this](std::istream& theStream) {
		maxProvinces = commonItems::singleInt(theStream).getInt();
	});
	registerKeyword("center_of_trade", [this](std::istream& theStream) {
		centerOfTrade = commonItems::singleInt(theStream).getInt();
	});
	registerKeyword("hre_emperor", boolInto(hreEmperor));
	registerKeyword("capital", stringInto(capitals));
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

namespace
{
bool anyOf(const std::set<std::string>& wanted, const std::set<std::string>& present)
{
	for (const auto& item: wanted)
		if (present.contains(item))
			return true;
	return false;
}
} // namespace

bool mappers::ReformMapping::matchesFaith(const std::set<std::string>& theReligions, const std::string& theGroup) const
{
	// religion and religion_group together form one list: the faith has to be on it.
	if (religions.empty() && religionGroups.empty())
		return true;
	return anyOf(religions, theReligions) || religionGroups.contains(theGroup);
}

bool mappers::ReformMapping::matchesMajorityFaith(const std::set<std::string>& theReligions, const std::string& theGroup) const
{
	if (majorityReligions.empty() && majorityReligionGroups.empty())
		return true;
	return anyOf(majorityReligions, theReligions) || majorityReligionGroups.contains(theGroup);
}

bool mappers::ReformMapping::matchesCulture(const std::string& theCulture, const std::string& theGroup) const
{
	if (notCultures.contains(theCulture))
		return false;
	if (cultures.empty() && cultureGroups.empty())
		return true;
	return cultures.contains(theCulture) || cultureGroups.contains(theGroup);
}

bool mappers::ReformMapping::matchesCountry(const ReformContext& context) const
{
	if (!governments.empty() && !governments.contains(context.government))
		return false;
	// tag and title form one list as well, so either PAP or k_papal_state qualifies.
	if ((!tags.empty() || !titles.empty()) && !tags.contains(context.tag) && !titles.contains(context.title))
		return false;
	if (notTags.contains(context.tag))
		return false;
	if (!ranks.empty() && !ranks.contains(context.rank))
		return false;
	if (!technologyGroups.empty() && !technologyGroups.contains(context.technologyGroup))
		return false;
	if (!currentReforms.empty() && !anyOf(currentReforms, context.reforms))
		return false;
	if (anyOf(notCurrentReforms, context.reforms))
		return false;
	if (hreEmperor && *hreEmperor != context.hreEmperor)
		return false;
	return true;
}

bool mappers::ReformMapping::matchesRuler(const ReformContext& context) const
{
	if (!sourceGovernments.empty() && !sourceGovernments.contains(context.sourceGovernment))
		return false;
	if (!authorities.empty() && !authorities.contains(context.authority))
		return false;
	if (!laws.empty() && !anyOf(laws, context.laws))
		return false;
	if (!successionLaws.empty() && !anyOf(successionLaws, context.laws))
		return false;
	if (anyOf(notLaws, context.laws))
		return false;
	if (!traits.empty() && !anyOf(traits, context.traits))
		return false;
	if (!doctrines.empty() && !anyOf(doctrines, context.doctrines))
		return false;
	return true;
}

bool mappers::ReformMapping::matchesLand(const ReformContext& context) const
{
	if (maxProvinces && context.provinceCount > *maxProvinces)
		return false;
	if (centerOfTrade && context.centerOfTradeLevel < *centerOfTrade)
		return false;
	if (!capitals.empty())
	{
		if (!context.capitalIsIn)
			return false;
		bool found = false;
		for (const auto& capital: capitals)
			if (context.capitalIsIn(capital))
			{
				found = true;
				break;
			}
		if (!found)
			return false;
	}
	return true;
}

bool mappers::ReformMapping::matches(const ReformContext& context) const
{
	if (!matchesCountry(context) || !matchesRuler(context) || !matchesLand(context))
		return false;
	if (!matchesFaith(context.religions, context.religionGroup) || anyOf(notReligions, context.religions))
		return false;
	if (reformedReligion && *reformedReligion != context.reformedReligion)
		return false;
	if (!matchesMajorityFaith(context.majorityReligions, context.majorityReligionGroup))
		return false;
	return matchesCulture(context.culture, context.cultureGroup);
}
