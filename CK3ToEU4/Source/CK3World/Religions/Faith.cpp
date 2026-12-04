#include "Faith.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

CK3::Faith::Faith(std::istream& theStream, long long theID): ID(theID)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void CK3::Faith::registerKeys()
{
	registerKeyword("tag", [this](const std::string& unused, std::istream& theStream) {
		tag = commonItems::singleString(theStream).getString();
	});
	registerKeyword("doctrine", [this](const std::string& unused, std::istream& theStream) {
		doctrines.emplace_back(commonItems::singleString(theStream).getString());
	});
	registerKeyword("tenet", [this](const std::string& unused, std::istream& theStream) {
		// CK3 1.20+ lists tenets separately, before the doctrines. Older saves had them as doctrines.
		doctrines.emplace_back(commonItems::singleString(theStream).getString());
	});
	registerKeyword("data", [this](const std::string& unused, std::istream& theStream) {
		// CK3 1.20+ rites keep their faith-like definition one level deeper.
		parseStream(theStream);
	});
	registerKeyword("faith", [this](const std::string& unused, std::istream& theStream) {
		// CK3 1.20+ rites point to the faith they belong to.
		parentFaith = std::make_pair(commonItems::singleLlong(theStream).getLlong(), nullptr);
	});
	registerKeyword("religion", [this](const std::string& unused, std::istream& theStream) {
		religion = std::make_pair(commonItems::singleLlong(theStream).getLlong(), nullptr);
	});
	registerKeyword("color", [this](const std::string& unused, std::istream& theStream) {
		try
		{
			color = laFabricaDeColor.getColor(theStream);
		}
		catch (std::exception& e)
		{
			Log(LogLevel::Warning) << "Faith " << ID << " has a broken color: " << e.what() << " - ignoring it.";
		}
	});
	registerRegex(R"(template|faith_type|rite_type)", [this](const std::string& unused, std::istream& theStream) {
		religionTemplate = commonItems::singleString(theStream).getString();
	});
	registerKeyword("name", [this](const std::string& unused, std::istream& theStream) {
		customName = commonItems::singleString(theStream).getString();
	});
	registerKeyword("adjective", [this](const std::string& unused, std::istream& theStream) {
		customAdjective = commonItems::singleString(theStream).getString();
	});
	registerKeyword("religious_head", [this](const std::string& unused, std::istream& theStream) {
		religiousHead = commonItems::singleString(theStream).getString();
	});
	registerKeyword("desc", [this](const std::string& unused, std::istream& theStream) {
		description = commonItems::singleString(theStream).getString();
	});
	registerKeyword("icon", [this](const std::string& unused, std::istream& theStream) {
		iconPath = commonItems::singleString(theStream).getString();
	});
	registerKeyword("variables", [this](const std::string& unused, std::istream& theStream) {
		if (commonItems::stringOfItem(theStream).getString().find("has_been_reformed") != std::string::npos)
			reformedFlag = true;
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void CK3::Faith::loadParentFaith(const std::pair<long long, std::shared_ptr<Faith>>& theFaith)
{
	// A rite is what characters and counties follow, but religion, religious head and reformation live on its faith.
	parentFaith = theFaith;
	if (!theFaith.second)
		return;
	religion = std::make_pair(theFaith.second->getReligion().first, nullptr);
	religiousHead = theFaith.second->getReligiousHead();
	if (theFaith.second->getReformedFlag())
		reformedFlag = true;
	if (religionTemplate.empty()) // dynamic rites have no rite_type.
		religionTemplate = theFaith.second->getTemplate();
	if (iconPath.empty()) // most rites have no icon of their own.
		iconPath = theFaith.second->getIconPath();
}
