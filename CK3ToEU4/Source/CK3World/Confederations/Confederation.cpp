#include "Confederation.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

CK3::Confederation::Confederation(std::istream& theStream, long long theID): ID(theID)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void CK3::Confederation::registerKeys()
{
	registerKeyword("members", [this](std::istream& theStream) {
		const auto& memberIDs = commonItems::getLlongs(theStream);
		for (const auto& memberID: memberIDs)
			members.emplace(memberID, nullptr);
	});
	registerKeyword("name", [this](std::istream& theStream) {
		name = commonItems::getString(theStream);
	});
	registerKeyword("color", [this](std::istream& theStream) {
		try
		{
			color = laFabricaDeColor.getColor(theStream);
		}
		catch (std::exception& e)
		{
			Log(LogLevel::Warning) << "Confederation " << ID << " has a broken color: " << e.what() << " - ignoring it.";
		}
	});
	registerKeyword("coat_of_arms", [this](std::istream& theStream) {
		coat = std::pair(commonItems::singleLlong(theStream).getLlong(), nullptr);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
