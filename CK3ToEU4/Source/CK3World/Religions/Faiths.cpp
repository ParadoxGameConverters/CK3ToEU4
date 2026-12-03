#include "Faiths.h"
#include "CommonRegexes.h"
#include "Faith.h"
#include "Log.h"
#include "ParserHelpers.h"
#include "Religions.h"

CK3::Faiths::Faiths(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void CK3::Faiths::registerKeys()
{
	registerRegex(R"(\d+)", [this](const std::string& faithID, std::istream& theStream) {
		auto newFaith = std::make_shared<Faith>(theStream, std::stoll(faithID));
		faiths.insert(std::pair(newFaith->getID(), newFaith));
	});
	registerKeyword("database", [this](const std::string& unused, std::istream& theStream) {
		// CK3 1.20+ wraps both faiths and rites in a database block.
		faiths = Faiths(theStream).getFaiths();
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void CK3::Faiths::linkParentFaiths(const Faiths& parentFaiths)
{
	// Since CK3 1.20 characters and counties follow rites, which belong to faiths. We convert rites as faiths and pull the rest from their faith.
	auto counter = 0;
	const auto& parentData = parentFaiths.getFaiths();
	for (const auto& rite: faiths)
	{
		if (!rite.second->getParentFaith())
			continue;
		const auto& parentDataItr = parentData.find(rite.second->getParentFaith()->first);
		if (parentDataItr != parentData.end())
		{
			rite.second->loadParentFaith(*parentDataItr);
			++counter;
		}
		else
		{
			// Broken or modded save. The rite is still usable for mapping, it just has no religion.
			Log(LogLevel::Warning) << "Rite " << rite.second->getName() << " has faith " << rite.second->getParentFaith()->first << " which has no definition!";
		}
	}
	Log(LogLevel::Info) << "<> " << counter << " rites linked to faiths.";
}

void CK3::Faiths::linkReligions(const Religions& religions, const Titles& titles)
{
	auto counter = 0;
	const auto& religionData = religions.getReligions();
	std::map<std::string, std::string> religiousHeadList; // ID, Title
	for (const auto& title: titles.getTitles())
		if (title.second)
			religiousHeadList.emplace(std::to_string(title.second->getID()), title.first);
	for (const auto& faith: faiths)
	{
		const auto& religionDataItr = religionData.find(faith.second->getReligion().first);
		if (religionDataItr != religionData.end())
		{
			faith.second->loadReligion(*religionDataItr);
			if (religiousHeadList.contains(faith.second->getReligiousHead()))
				faith.second->setReligiousHead(religiousHeadList.at(faith.second->getReligiousHead()));
			++counter;
		}
		else
		{
			// Broken or modded save. The faith is still usable for mapping, it just has no parent religion.
			Log(LogLevel::Warning) << "Faith " << faith.second->getName() << " has religion " << faith.second->getReligion().first << " which has no definition!";
		}
	}
	Log(LogLevel::Info) << "<> " << counter << " faiths updated.";
}