#include "ReformMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

mappers::ReformMapper::ReformMapper()
{
	Log(LogLevel::Info) << "-> Parsing government reform mappings.";
	registerKeys();
	parseFile("configurables/reform_map.txt");
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> Loaded " << baseMappings.size() << " base and " << specificMappings.size() << " specific reform links.";
}

mappers::ReformMapper::ReformMapper(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

namespace
{
class ReformBlock: commonItems::parser
{
  public:
	explicit ReformBlock(std::istream& theStream)
	{
		registerKeyword("link", [this](std::istream& linkStream) {
			mappings.emplace_back(linkStream);
		});
		registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
		parseStream(theStream);
		clearRegisteredKeywords();
	}
	std::vector<mappers::ReformMapping> mappings;
};

void applyMatch(mappers::ReformMatch& match, const mappers::ReformMapping& mapping)
{
	match.reform = mapping.getReform();
	if (mapping.getGovernment())
		match.government = mapping.getGovernment();
	if (mapping.getMercantilism())
		match.mercantilism = mapping.getMercantilism();
	match.acceptedCultures.insert(mapping.getAcceptedCultures().begin(), mapping.getAcceptedCultures().end());
}
} // namespace

void mappers::ReformMapper::registerKeys()
{
	registerKeyword("base", [this](std::istream& theStream) {
		const ReformBlock block(theStream);
		baseMappings.insert(baseMappings.end(), block.mappings.begin(), block.mappings.end());
	});
	registerKeyword("specific", [this](std::istream& theStream) {
		const ReformBlock block(theStream);
		specificMappings.insert(specificMappings.end(), block.mappings.begin(), block.mappings.end());
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::optional<mappers::ReformMatch> mappers::ReformMapper::matchReform(ReformContext context) const
{
	std::optional<ReformMatch> toReturn;

	for (const auto& mapping: baseMappings)
		if (mapping.matches(context))
		{
			toReturn.emplace();
			applyMatch(*toReturn, mapping);
			// Specific links see the base reform, and a government the base link changed.
			context.reforms = {mapping.getReform()};
			if (mapping.getGovernment())
				context.government = *mapping.getGovernment();
			break;
		}

	for (const auto& mapping: specificMappings)
		if (mapping.matches(context))
		{
			if (!toReturn)
				toReturn.emplace();
			applyMatch(*toReturn, mapping);
			break;
		}

	return toReturn;
}

std::string mappers::determineAuthority(const std::set<std::string>& laws)
{
	if (laws.contains("crown_authority_3") || laws.contains("tribal_authority_3"))
		return "absolute";
	if (laws.contains("crown_authority_0") || laws.contains("tribal_authority_0"))
		return "aristocratic";
	return "despotic";
}
