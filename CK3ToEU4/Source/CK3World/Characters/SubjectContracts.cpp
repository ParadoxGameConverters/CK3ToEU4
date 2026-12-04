#include "SubjectContracts.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

// Since CK3 1.16 all tributaries live in the vassal_contracts database next to regular vassals. Tributary contracts are the ones whose contract_group
// is one of the tributary_* groups (tributary_merchant, tributary_mandala, tributary_nomadic, ...). The suzerain's landed_data lists them as
// tributary_contracts. We only care for tributaries, regular vassals are read from titles.

CK3::SubjectContracts::SubjectContracts(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	databaseParser.clearRegisteredKeywords();
	contractParser.clearRegisteredKeywords();
}

void CK3::SubjectContracts::parseContract(std::istream& theStream)
{
	vassal = 0;
	liege = 0;
	contractGroup.clear();
	contractParser.parseStream(theStream);
}

void CK3::SubjectContracts::registerKeys()
{
	contractParser.registerKeyword("vassal", [this](std::istream& theStream) {
		vassal = commonItems::getLlong(theStream);
	});
	contractParser.registerKeyword("liege", [this](std::istream& theStream) {
		liege = commonItems::getLlong(theStream);
	});
	contractParser.registerKeyword("contract_group", [this](std::istream& theStream) {
		contractGroup = commonItems::getString(theStream);
	});
	contractParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	databaseParser.registerRegex(R"(\d+)", [this](const std::string& contractID, std::istream& theStream) {
		const auto questionableItem = commonItems::stringOfItem(theStream).getString();
		if (questionableItem.find('{') == std::string::npos)
			return; // 123=none
		auto tempStream = std::stringstream(questionableItem);
		parseContract(tempStream);
		if (!contractGroup.starts_with("tributary"))
			return;
		if (vassal <= 0 || liege <= 0 || vassal == liege)
		{
			Log(LogLevel::Warning) << "Tributary contract " << contractID << " has broken parties (tributary " << vassal << ", suzerain " << liege
										  << "), skipping.";
			return;
		}
		if (const auto& [itr, inserted] = tributaries.emplace(vassal, liege); !inserted && itr->second != liege)
			Log(LogLevel::Warning) << "Character " << vassal << " is a tributary of both " << itr->second << " and " << liege << ", keeping the first.";
	});
	databaseParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	registerKeyword("database", [this](std::istream& theStream) {
		databaseParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
