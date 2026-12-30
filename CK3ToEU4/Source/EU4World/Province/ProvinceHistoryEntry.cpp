#include "ProvinceHistoryEntry.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

EU4::ProvinceHistoryEntry::ProvinceHistoryEntry(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU4::ProvinceHistoryEntry::registerKeys()
{
	registerSetter("owner", owner);
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
