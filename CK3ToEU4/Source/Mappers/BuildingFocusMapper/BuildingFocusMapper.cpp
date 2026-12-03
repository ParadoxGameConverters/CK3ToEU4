#include "BuildingFocusMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

namespace
{
// castle_training_grounds_3 -> castle_training_grounds, castle_01 -> castle. Unleveled names stay as they are.
std::string buildingFamily(const std::string& building)
{
	const auto pos = building.find_last_of('_');
	if (pos == std::string::npos || pos + 1 == building.size())
		return building;
	for (auto i = pos + 1; i < building.size(); ++i)
		if (!std::isdigit(static_cast<unsigned char>(building[i])))
			return building;
	return building.substr(0, pos);
}

// Plain glob: * matches any run of characters, everything else matches itself.
bool globMatch(const std::string& pattern, const std::string& text)
{
	size_t p = 0;
	size_t t = 0;
	auto star = std::string::npos;
	size_t starText = 0;
	while (t < text.size())
	{
		if (p < pattern.size() && pattern[p] == '*')
		{
			star = p++;
			starText = t;
		}
		else if (p < pattern.size() && pattern[p] == text[t])
		{
			++p;
			++t;
		}
		else if (star != std::string::npos)
		{
			p = star + 1;
			t = ++starText;
		}
		else
			return false;
	}
	while (p < pattern.size() && pattern[p] == '*')
		++p;
	return p == pattern.size();
}
} // namespace

mappers::BuildingFocusMapper::BuildingFocusMapper()
{
	registerKeys();
	parseFile("configurables/building_focus.txt");
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << patterns.size() << " building focus patterns loaded.";
}

mappers::BuildingFocusMapper::BuildingFocusMapper(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::BuildingFocusMapper::registerKeys()
{
	registerKeyword("adm", [this](std::istream& theStream) {
		for (const auto& pattern: commonItems::getStrings(theStream))
			patterns.emplace_back(pattern, DEV_FOCUS::ADM);
	});
	registerKeyword("dip", [this](std::istream& theStream) {
		for (const auto& pattern: commonItems::getStrings(theStream))
			patterns.emplace_back(pattern, DEV_FOCUS::DIP);
	});
	registerKeyword("mil", [this](std::istream& theStream) {
		for (const auto& pattern: commonItems::getStrings(theStream))
			patterns.emplace_back(pattern, DEV_FOCUS::MIL);
	});
	registerKeyword("holding", [this](std::istream& theStream) {
		for (const auto& pattern: commonItems::getStrings(theStream))
			patterns.emplace_back(pattern, std::nullopt);
	});
	registerRegex(commonItems::catchallRegex, [](const std::string& key, std::istream& theStream) {
		Log(LogLevel::Warning) << "Building focus " << key << " is not adm, dip, mil or holding. Ignoring it.";
		commonItems::ignoreItem(key, theStream);
	});
}

std::optional<mappers::DEV_FOCUS> mappers::BuildingFocusMapper::getFocus(const std::string& building) const
{
	const auto family = buildingFamily(building);
	if (const auto& cacheItr = familyCache.find(family); cacheItr != familyCache.end())
		return cacheItr->second;

	std::optional<DEV_FOCUS> focus;
	for (const auto& [pattern, patternFocus]: patterns)
		if (globMatch(pattern, family))
		{
			focus = patternFocus;
			break;
		}
	familyCache.emplace(family, focus);
	return focus;
}
