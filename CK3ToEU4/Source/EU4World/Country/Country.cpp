#include "Country.h"
#include "../../CK3World/Characters/Character.h"
#include "../../CK3World/Characters/CharacterDomain.h"
#include "../../CK3World/Confederations/Confederation.h"
#include "../../CK3World/Cultures/Culture.h"
#include "../../CK3World/Dynasties/Dynasty.h"
#include "../../CK3World/Dynasties/House.h"
#include "../../CK3World/Geography/CountyDetail.h"
#include "../../CK3World/Religions/Faith.h"
#include "../../CK3World/Titles/LandedTitles.h"
#include "../../CK3World/Titles/Title.h"
#include "../../Mappers/CultureDefinitionsMapper/CultureDefinitionsMapper.h"
#include "../../Mappers/CultureDefinitionsMapper/CultureGroupDefinition.h"
#include "../../Mappers/CultureMapper/CultureMapper.h"
#include "../../Mappers/GovernmentsMapper/GovernmentsMapper.h"
#include "../../Mappers/LocDegraderMapper/LocDegraderMapper.h"
#include "../../Mappers/ProvinceMapper/ProvinceMapper.h"
#include "../../Mappers/ReformMapper/ReformMapper.h"
#include "../../Mappers/RegionMapper/RegionMapper.h"
#include "../../Mappers/ReligionGroupScraper/ReligionGroupScraper.h"
#include "../../Mappers/ReligionMapper/ReligionMapper.h"
#include "../../Mappers/RulerPersonalitiesMapper/RulerPersonalitiesMapper.h"
#include "../Province/EU4Province.h"
#include "CommonFunctions.h"
#include "Log.h"
#include <cmath>
#include <ranges>

EU4::Country::Country(std::string theTag, const std::filesystem::path& filePath): tag(std::move(theTag))
{
	// Load from a country file, if one exists. Otherwise rely on defaults.
	if (!commonItems::DoesFileExist(filePath))
		throw std::runtime_error("Cannot create country from: " + filePath.string());
	commonCountryFile = filePath.filename();
	details = CountryDetails(filePath);

	// We also must set a dummy history filepath for those countries that don't actually have a history file.
	historyCountryFile = tag + " - " + filePath.filename().string();
}

void EU4::Country::loadHistory(const std::filesystem::path& filePath)
{
	historyCountryFile = filePath.filename();
	details.parseHistory(filePath);
}

void EU4::Country::initializeFromTitle(const std::string& theTag,
	 const std::pair<std::string, std::shared_ptr<CK3::Title>>& theTitle,
	 const mappers::GovernmentsMapper& governmentsMapper,
	 const mappers::ReligionMapper& religionMapper,
	 const mappers::CultureMapper& cultureMapper,
	 const mappers::ProvinceMapper& provinceMapper,
	 const mappers::LocalizationMapper& localizationMapper,
	 const mappers::RulerPersonalitiesMapper& rulerPersonalitiesMapper,
	 date theConversionDate,
	 date startDate,
	 Configuration::STARTDATE startDateOption,
	 bool dynasticNames)
{
	tag = theTag;
	if (startDateOption == Configuration::STARTDATE::CK)
		conversionDate = theConversionDate;
	else if (startDateOption == Configuration::STARTDATE::MANUAL)
		conversionDate = startDate;
	else
		conversionDate = date(1444, 11, 11);
	title = theTitle;
	if (commonCountryFile.empty())
		commonCountryFile = title->first + ".txt";
	if (historyCountryFile.empty())
		historyCountryFile = tag + " - " + title->first + ".txt";

	details.holder = title->second->getHolder()->second;
	if (details.holder->getHouse().first)
		details.house = details.holder->getHouse().second;

	populateHistory(governmentsMapper, religionMapper, provinceMapper, cultureMapper);
	populateCommons(cultureMapper, localizationMapper);
	populateMisc();
	populateLocs(localizationMapper, dynasticNames);
	populateRulers(religionMapper, cultureMapper, rulerPersonalitiesMapper, localizationMapper, startDateOption, theConversionDate, startDate);
}

void EU4::Country::setGovernment(const mappers::GovernmentsMapper& governmentsMapper)
{
	details.government.clear();
	details.reforms.clear();
	const auto& ck3Government = details.holder->getCharacterDomain()->getGovernment();
	if (const auto& newGovernment = governmentsMapper.matchGovernment(ck3Government, title->first); newGovernment)
	{
		details.government = newGovernment->first;
		if (!newGovernment->second.empty())
			details.reforms.insert(newGovernment->second);
	}
	else
	{
		Log(LogLevel::Warning) << "No government match for " << ck3Government << " for title: " << title->first << ", defaulting to monarchy.";
		details.government = "monarchy";
	}
	// Reforms from reform_map.txt are set later, once all other aspects of a country are in place.

	if (title->second->getLevel() == CK3::LEVEL::EMPIRE || title->second->getLevel() == CK3::LEVEL::HEGEMONY)
		details.governmentRank = 3;
	else if (title->second->getLevel() == CK3::LEVEL::KINGDOM)
		details.governmentRank = 2;
	else
		details.governmentRank = 1;
}

void EU4::Country::setReligionFromHolder(const mappers::ReligionMapper& religionMapper)
{
	std::string baseReligion;
	std::string baseReligiousHead;
	if (details.holder->getFaith())
	{
		baseReligion = details.holder->getFaith()->second->getName();
		baseReligiousHead = details.holder->getFaith()->second->getReligiousHead();
	}
	if (baseReligion.empty())
		Log(LogLevel::Warning) << tag << " base faith has no name!";

	// religious_school we imported needs to be cleared before we try setting it along with religion.
	details.religiousSchool.clear();
	details.religion.clear();
	if (const auto& religionMatch = religionMapper.getEU4ReligionForCK3Religion(baseReligion, baseReligiousHead); religionMatch)
	{
		details.religion = *religionMatch;
		if (const auto& schoolMatch = religionMapper.getEU4SchoolForCK3Religion(baseReligion); schoolMatch)
			details.religiousSchool = *schoolMatch;
	}
	else
	{
		// Not an issue. We'll set it later from the majority of owned provinces.
		Log(LogLevel::Warning) << tag << " has no match for base faith: " << baseReligion;
	}
}

void EU4::Country::setCapitalFromHolder(const mappers::ProvinceMapper& provinceMapper)
{
	// Aztecs and c_nf_ (or c_merchant_) titles keep their capital.
	if (tag == "AZT" || CK3::isVirtualCounty(title->first))
		return;

	details.capital = 0;
	const auto& realmCapital = details.holder->getCharacterDomain()->getRealmCapital().second;
	if (realmCapital && realmCapital->getDFLiege() && realmCapital->getDFLiege()->second)
		if (const auto& capitalMatch = provinceMapper.getEU4ProvinceNumbers(realmCapital->getDFLiege()->second->getName()); !capitalMatch.empty())
		{
			details.capital = *capitalMatch.begin();
			return;
		}
	Log(LogLevel::Warning) << "No match for capital or missing capital for: " << tag;
}

std::string EU4::Country::findPopeCulture() const
{
	// Every link in this chain can be missing in a broken/modded save, or with a landless pope.
	const auto& domain = details.holder->getCharacterDomain();
	std::shared_ptr<CK3::Title> capitalLiege;
	if (domain && domain->getRealmCapital().second && domain->getRealmCapital().second->getDJLiege())
		capitalLiege = domain->getRealmCapital().second->getDJLiege()->second;
	std::shared_ptr<CK3::CountyDetail> capitalCounty;
	if (capitalLiege && capitalLiege->getClay() && capitalLiege->getClay()->getCounty())
		capitalCounty = capitalLiege->getClay()->getCounty()->second;
	if (capitalCounty && capitalCounty->getCulture().second)
		return capitalCounty->getCulture().second->getName();

	Log(LogLevel::Warning) << tag << " pope has no usable capital county culture, falling back to holder's culture.";
	return {};
}

void EU4::Country::setCultureFromHolder(const mappers::CultureMapper& cultureMapper)
{
	// Pope is special as always: he takes the culture of his capital.
	std::string baseCulture;
	if (title->second->isThePope())
		baseCulture = findPopeCulture();
	if (baseCulture.empty() && details.holder->getCulture())
		baseCulture = details.holder->getCulture()->second->getName();

	if (baseCulture.empty())
		Log(LogLevel::Warning) << tag << " has no ck3 culture! Will substitute with something.";
	else if (const auto& cultureMatch = cultureMapper.cultureMatch(baseCulture, details.religion, details.capital, tag); cultureMatch)
		details.primaryCulture = *cultureMatch;
	else
	{
		// Not an issue. We'll set it later from the majority of owned provinces.
		Log(LogLevel::Warning) << "Failed to map ck3 culture: " << baseCulture << " into an EU4 culture. Check mappings!";
		details.primaryCulture.clear();
	}

	// We will set the tech group later if primary culture is unavailable at this stage.
	if (details.primaryCulture.empty())
		return;
	if (const auto& techMatch = cultureMapper.getTechGroup(details.primaryCulture); techMatch)
		details.technologyGroup = *techMatch;
	else
		Log(LogLevel::Warning) << details.primaryCulture << " has no tech group!  Check the mappings!";
}

void EU4::Country::resetHistoryDetails()
{
	details.fixedCapital = title->second->getLevel() == CK3::LEVEL::COUNTY;
	// simulates merchant power of merchant republics.
	details.mercantilism = details.reforms.contains("merchants_reform") ? 25 : 0;
	details.armyProfessionalism = details.reforms.contains("monastic_order_reform") ? 0.05 : 0;

	// Unit type should automatically match tech group. Ditto for cults.
	details.unitType.clear();
	details.cults.clear();
	// We fill accepted cultures later, manually, once we can do a provincial census
	details.acceptedCultures.clear();
	// We don't do historical rivalries, friendships or national focus at this stage.
	details.historicalRivals.clear();
	details.historicalFriends.clear();
	details.nationalFocus.clear();
	// Piety is related to religious_school, which we don't set.
	details.piety = 0;
	// HRE Electorate is set later, once we can do a province/dev check.
	details.elector = false;
	if (title->second->isHREEmperor())
	{
		details.holyRomanEmperor = true;
		Log(LogLevel::Info) << ">> HREmperor " << title->second->getName() << " imported into " << tag;
	}
	if (title->second->isInHRE())
		details.inHRE = true;
	// ditto for secondary_religion and harmonized religions.
	details.secondaryReligion.clear();
	details.harmonizedReligions.clear();
	details.historicalScore = 0; // Not sure about this.
}

void EU4::Country::populateHistory(const mappers::GovernmentsMapper& governmentsMapper,
	 const mappers::ReligionMapper& religionMapper,
	 const mappers::ProvinceMapper& provinceMapper,
	 const mappers::CultureMapper& cultureMapper)
{
	// Are we sane?
	if (!details.holder->getCharacterDomain())
	{
		Log(LogLevel::Warning) << tag << "'s holder has no domain. Breaking history init.";
		return;
	}

	setGovernment(governmentsMapper);
	setReligionFromHolder(religionMapper);
	setCapitalFromHolder(provinceMapper);
	setCultureFromHolder(cultureMapper);
	resetHistoryDetails();
}

void EU4::Country::populateCommons(const mappers::CultureMapper& cultureMapper, const mappers::LocalizationMapper& localizationMapper)
{
	// --------------  Common section
	if (!details.primaryCulture.empty())
	{
		const auto& gfxmatch = cultureMapper.getGFX(details.primaryCulture);
		if (gfxmatch)
			details.graphicalCulture = *gfxmatch;
		else
		{
			Log(LogLevel::Warning) << tag << ": No gfx match for: " << details.primaryCulture << "! Substituting westerngfx!";
			details.graphicalCulture = "westerngfx";
		}
	} // We will set it later if primaryCulture/gfx is unavailable at this stage.
	if (!details.color)
	{
		if (title->second->getColor())
			details.color = title->second->getColor();
		else
			Log(LogLevel::Warning) << tag << ": No color defined for title " << title->first << "!";
	}

	// If we imported some revolutionary colors we'll keep them, otherwise we're ignoring this.
	// If we imported historical idea groups, keeping them, otherwise blank.
	details.randomChance = false; // random chance related to RNW, wo it has no effect here.

	// If we imported historical units, keeping them, otherwise blank.

	details.monarchNames.clear();
	if (!title->second->getPreviousHolders().empty())
	{
		for (const auto& previousHolder: title->second->getPreviousHolders())
		{
			auto actualName = previousHolder.second->getName();
			auto name = localizationMapper.getLocBlockForKey(previousHolder.second->getName());
			if (name)
				actualName = name->english;
			const auto& blockItr = details.monarchNames.find(actualName);
			if (blockItr != details.monarchNames.end())
				blockItr->second.first++;
			else
			{
				const auto female = previousHolder.second->isFemale();
				auto chance = 10;
				if (female)
					chance = -1;
				std::pair<int, int> newBlock = std::pair(1, chance);
				details.monarchNames.insert(std::pair(actualName, newBlock));
			}
		}
	}
	if (!title->second->getHolder()->second->getCourtierNames().empty())
	{
		for (const auto& courtier: title->second->getHolder()->second->getCourtierNames())
		{
			auto actualName = courtier.first;
			auto name = localizationMapper.getLocBlockForKey(actualName);
			if (name)
				actualName = name->english;
			const auto& blockItr = details.monarchNames.find(actualName);
			if (blockItr == details.monarchNames.end())
			{
				const auto female = !courtier.second;
				auto chance = 0;
				if (female)
					chance = -1;
				std::pair<int, int> newBlock = std::pair(0, chance);
				details.monarchNames.insert(std::pair(actualName, newBlock));
			}
		}
	}

	// If we imported leader_names, keeping them, otherwise blank.
	// If we imported ship_names, keeping them, otherwise blank.
	// If we imported army_names, keeping them, otherwise blank.
	// If we imported fleet_names, keeping them, otherwise blank.
	// If we imported preferred_religion, keeping it, otherwise blank.
	// If we imported colonial_parent, keeping it, otherwise blank.
	// If we imported special_unit_culture, keeping it, otherwise blank.
	// If we imported all_your_core_are_belong_to_us, keeping it, otherwise blank.
	// If we imported right_to_bear_arms, keeping it, otherwise blank.
}

void EU4::Country::populateMisc()
{

	if (details.holder->getGold() > 0)
		details.addTreasury = lround(7 * log2(details.holder->getGold()));
	// log2 needs prestige above 100; below that the formula is at its floor of -100 anyway.
	if (details.holder->getPrestige() > 101)
		details.addPrestige = -50 + std::max(-50, static_cast<int>(lround(15 * log2(details.holder->getPrestige() - 100) - 50)));
	else if (details.holder->getPrestige() > 0)
		details.addPrestige = -100;
	if (details.holder->hasTrait("excommunicated"))
		details.excommunicated = true;
}

namespace
{
mappers::LocBlock locBlockFromText(const std::string& text)
{
	// Custom names from the save are in UTF8, usually english only. We copy them ad verbatim.
	mappers::LocBlock block;
	block.english = text;
	block.spanish = text;
	block.french = text;
	block.german = text;
	return block;
}

std::optional<mappers::LocBlock> findLocBlock(const mappers::LocalizationMapper& localizationMapper, const std::vector<std::string>& keys)
{
	for (const auto& key: keys)
		if (const auto& match = localizationMapper.getLocBlockForKey(key); match)
			return *match;
	return std::nullopt;
}

std::vector<std::string> withTierPrefixes(const std::string& titleName, const std::vector<std::string>& prefixes, const std::string& suffix)
{
	// d_bohemia -> b_bohemia, c_bohemia... Poke at similar titles blindly.
	std::vector<std::string> keys;
	for (const auto& prefix: prefixes)
		keys.emplace_back(prefix + titleName.substr(2) + suffix);
	return keys;
}

// These kingdoms and empires keep their own names under any dynasty.
const std::set<std::string> dynasticNameExclusions =
	 {"k_rum", "k_israel", "e_india", "e_ilkhanate", "e_persia", "e_mali", "k_mali", "k_ghana", "k_songhay", "e_hre", "e_roman_empire", "e_byzantium"};
} // namespace

bool EU4::Country::usesDynasticName(bool dynasticNames) const
{
	if (!dynasticNames || details.government != "monarchy" || dynasticNameExclusions.contains(title->first))
		return false;
	if (title->second->getLevel() != CK3::LEVEL::KINGDOM && title->second->getLevel() != CK3::LEVEL::EMPIRE)
		return false;
	if (!title->second->getClay() || !title->second->getClay()->canBeNamedAfterDynasty())
		return false;
	const auto& house = details.holder->getHouse();
	if (!house.first || !house.second || !house.second->getDynasty().second)
		return false;
	return house.second->getDynasty().second->isAppropriateRealmName();
}

bool EU4::Country::setNameLocalization(const mappers::LocalizationMapper& localizationMapper)
{
	// Pope is special, as always. We'll use vanilla PAP locs.
	if (title->second->isThePope() && tag == "PAP")
		return true;

	// Custom renamed names take priority.
	if (!title->second->getDisplayName().empty())
	{
		localizations.emplace(tag, locBlockFromText(title->second->getDisplayName()));
		return true;
	}

	// Then the canonical name of the title, and of its namesakes on other tiers.
	auto keys = withTierPrefixes(title->first, {"b_", "c_", "d_", "e_"}, "");
	keys.insert(keys.begin(), title->first);
	if (const auto& match = findLocBlock(localizationMapper, keys); match)
	{
		localizations.emplace(tag, *match);
		return true;
	}

	// Last, the name of the realm capital.
	const auto& domain = details.holder->getCharacterDomain();
	if (domain && domain->getRealmCapital().second)
		if (const auto& match = localizationMapper.getLocBlockForKey(domain->getRealmCapital().second->getName()); match)
		{
			localizations.emplace(tag, *match);
			return true;
		}

	return false;
}

bool EU4::Country::setDynasticNameLocalization(const mappers::LocalizationMapper& localizationMapper, bool nameSet)
{
	const auto& houseMatch = localizationMapper.getLocBlockForKey(details.holder->getHouse().second->getName());
	if (!houseMatch)
		return false;

	auto block = *houseMatch;
	if (!block.english.empty() && block.english.back() != 's')
		block.english += "s"; // Ottomans

	// Keep the canonical name for future reference (Ottoman Crimea).
	if (nameSet)
		localizations.emplace("canonical", localizations[tag]);
	localizations[tag] = block;
	details.hasDynastyName = true;
	return true;
}

bool EU4::Country::setAdjectiveLocalization(const mappers::LocalizationMapper& localizationMapper, bool dynasticName)
{
	const auto adjective = tag + "_ADJ";

	if (dynasticName)
		if (const auto& houseMatch = localizationMapper.getLocBlockForKey(details.holder->getHouse().second->getName()); houseMatch)
		{
			mappers::LocBlock block;
			block.english = houseMatch->english; // Ottoman Africa
			block.spanish = "de los " + houseMatch->spanish;
			block.french = "des " + houseMatch->french;
			block.german = houseMatch->german + "-";
			localizations[adjective] = block;
			return true;
		}

	// Custom adjectives are used directly.
	if (!title->second->getAdjective().empty())
	{
		localizations.emplace(adjective, locBlockFromText(title->second->getAdjective()));
		return true;
	}

	// Try with straight adj and cross fingers. Those usually work well.
	auto keys = withTierPrefixes(title->first, {"b_", "c_", "d_", "k_"}, "_adj");
	keys.insert(keys.begin(), title->first + "_adj");
	if (const auto& match = findLocBlock(localizationMapper, keys); match)
	{
		localizations.emplace(adjective, *match);
		return true;
	}

	// Can we use the custom name?
	if (!title->second->getDisplayName().empty())
	{
		const auto& name = title->second->getDisplayName();
		mappers::LocBlock block;
		block.english = name + "'s"; // singular Nordarike's Africa
		block.spanish = "de " + name;
		block.french = "de " + name;
		block.german = name + "s";
		localizations.emplace(adjective, block);
		return true;
	}

	return false;
}

void EU4::Country::setIdeaLocalizations()
{
	const auto& adjectiveItr = localizations.find(tag + "_ADJ");
	if (adjectiveItr == localizations.end() || adjectiveItr->second.english.empty())
		return;
	const auto adjective = adjectiveItr->second;

	mappers::LocBlock block;
	block.english = adjective.english + " Ideas"; // Roman Ideas
	block.spanish = "Ideas de " + adjective.spanish;
	block.french = "Doctrines " + adjective.french;
	block.german = adjective.german + " Ideen";
	localizations.emplace(tag + "_ideas", block);

	block.english = adjective.english + " Traditions"; // Roman Traditions
	block.spanish = "Tradiciones de " + adjective.spanish;
	block.french = "traditions " + adjective.french;
	block.german = adjective.german + " Traditionen";
	localizations.emplace(tag + "_ideas_start", block);

	block.english = adjective.english + " Ambition"; // Roman Ambition
	block.spanish = "Ambición de " + adjective.spanish;
	block.french = "ambitions " + adjective.french;
	block.german = adjective.german + " Ambitionen";
	localizations.emplace(tag + "_ideas_bonus", block);
}

void EU4::Country::populateLocs(const mappers::LocalizationMapper& localizationMapper, bool dynasticNames)
{
	auto nameSet = setNameLocalization(localizationMapper);

	// Kingdoms and empires may be named after their dynasty.
	const auto dynasticName = usesDynasticName(dynasticNames) && setDynasticNameLocalization(localizationMapper, nameSet);
	nameSet = nameSet || dynasticName;
	if (!nameSet)
		Log(LogLevel::Warning) << tag << " needs help with localization! " << title->first;

	// Pope is special, as always. We'll use vanilla PAP locs.
	if (title->second->isThePope())
		return;

	if (!setAdjectiveLocalization(localizationMapper, dynasticName))
	{
		// Out of ideas. Use the name if possible. No warning: there are billions of titles without an adjective.
		if (nameSet && localizations.contains(tag))
			localizations.emplace(tag + "_ADJ", localizations.at(tag));
		return; // idea names come only from a real adjective
	}

	setIdeaLocalizations();
}

void EU4::Country::populateRulers(const mappers::ReligionMapper& religionMapper,
	 const mappers::CultureMapper& cultureMapper,
	 const mappers::RulerPersonalitiesMapper& rulerPersonalitiesMapper,
	 const mappers::LocalizationMapper& localizationMapper,
	 Configuration::STARTDATE startDateOption,
	 const date& theConversionDate,
	 const date& startDate)
{
	// do we HAVE a ruler? Broken saves come to mind.
	if (!details.holder || details.holder->isDead())
	{
		Log(LogLevel::Warning) << tag << " has no holder. Congratulations.";
		return;
	}

	// Does the supposed ruler have a domain at all? Hello broken saves.
	if (!details.holder->getCharacterDomain() || details.holder->getCharacterDomain()->getDomain().empty())
	{
		Log(LogLevel::Warning) << tag << "' holder has an empty domain. We can't work with this fellow, skipping ruler init.";
		return;
	}

	// Are we the ruler's primary title? (if he has any)
	// Potential PU's don't get monarchs. (and those apply for monarchies only)
	if (!details.holder->getCharacterDomain()->getDomain()[0].second)
		return; // corruption
	if (details.holder->getCharacterDomain()->getDomain()[0].second->getName() != title->first && details.government == "monarchy")
		return;

	convertHolder(rulerPersonalitiesMapper, localizationMapper, startDateOption, theConversionDate, startDate);
	convertSpouse(religionMapper, cultureMapper, rulerPersonalitiesMapper, localizationMapper, startDateOption, theConversionDate, startDate);
	convertHeirs(religionMapper, cultureMapper, rulerPersonalitiesMapper, localizationMapper, startDateOption, theConversionDate, startDate);

	// this transformation is always true, heir or not.
	if (conversionDate.diffInYears(details.monarch.birthDate) < 16)
	{
		details.heir = details.monarch;
		details.heir.monarchName.clear();
		details.heir.deathDate = details.heir.birthDate;
		details.heir.deathDate.subtractYears(-65);
		details.heir.claim = 89; // good enough?
		details.heir.adm = std::min(details.heir.adm + 2, 6);
		details.heir.mil = std::min(details.heir.mil + 2, 6);
		details.heir.dip = std::min(details.heir.dip + 2, 6);
		details.heir.personalities.clear();

		details.monarch.name = "(Regency Council)";
		details.monarch.regency = true;
		details.monarch.birthDate = date("1.1.1");
		details.monarch.female = false;
		details.monarch.dynasty.clear();
		details.monarch.personalities.clear();
	}
}

void EU4::Country::convertHeirs(const mappers::ReligionMapper& religionMapper,
	 const mappers::CultureMapper& cultureMapper,
	 const mappers::RulerPersonalitiesMapper& rulerPersonalitiesMapper,
	 const mappers::LocalizationMapper& localizationMapper,
	 Configuration::STARTDATE startDateOption,
	 const date& theConversionDate,
	 const date& startDate)
{
	if (!title->second->getHeirs().empty())
	{
		for (const auto& heir: title->second->getHeirs())
		{
			if (!heir.second || heir.second == details.holder)
				continue; // Elected rulers may be listed as their own heirs.
			if (heir.second->isDead())
				continue; // This one is dead. Next, please.

			auto actualName = heir.second->getName();
			if (const auto& heirNameLoc = localizationMapper.getLocBlockForKey(actualName); heirNameLoc)
				actualName = heirNameLoc->english;
			details.heir.name = actualName;

			// We're setting future regnalness
			if (details.government != "republic" && !details.monarchNames.empty())
			{
				auto const& theName = heir.second->getName();
				std::string roman;
				if (details.monarchNames.contains(theName))
				{
					auto regnal = details.monarchNames.at(theName).first;
					if (regnal >= 1)
					{
						roman = " " + cardinalToRoman(regnal + 1);
					}
				}
				details.heir.monarchName = details.heir.name + roman;
			}

			if (heir.second->getHouse().second) // The lowborn have no dynasty.
			{
				std::string dynastyName;
				const auto& prefix = heir.second->getHouse().second->getPrefix();
				if (const auto& prefixLoc = localizationMapper.getLocBlockForKey(prefix); prefixLoc)
					dynastyName = prefixLoc->english;
				if (!heir.second->getHouse().second->getLocalizedName().empty())
				{
					dynastyName += heir.second->getHouse().second->getLocalizedName();
				}
				else
				{
					const auto& dynasty = heir.second->getHouse().second->getName();
					if (const auto& dynastyLoc = localizationMapper.getLocBlockForKey(dynasty); dynastyLoc)
						dynastyName += dynastyLoc->english;
					else
						dynastyName += dynasty; // There may be errors here with unresolved keys but it's not our fault.
				}
				details.heir.dynasty = dynastyName;
			}

			details.heir.adm = std::min((heir.second->getSkills().stewardship + heir.second->getSkills().learning) / 2, 6);
			details.heir.dip = std::min((heir.second->getSkills().diplomacy + heir.second->getSkills().intrigue) / 2, 6);
			details.heir.mil = std::min((heir.second->getSkills().martial + heir.second->getSkills().learning) / 2, 6);
			details.heir.birthDate = normalizeDate(heir.second->getBirthDate(), startDateOption, theConversionDate, startDate);
			details.heir.female = heir.second->isFemale();
			if (!heir.second->getFaith() || !heir.second->getFaith()->second)
			{
				details.heir.religion = details.monarch.religion; // taking a shortcut.
			}
			else
			{
				if (const auto& religionMatch = religionMapper.getEU4ReligionForCK3Religion(heir.second->getFaith()->second->getName(),
						  heir.second->getFaith()->second->getReligiousHead());
					 religionMatch)
				{
					details.heir.religion = *religionMatch;
				}
				else
				{
					Log(LogLevel::Warning) << "No religion match for heir " << details.heir.name << ": " << heir.second->getFaith()->second->getName();
					details.heir.religion = details.monarch.religion; // taking a shortcut.
				}
			}
			if (!heir.second->getCulture() || !heir.second->getCulture()->second)
			{
				details.heir.culture = details.monarch.culture; // taking a shortcut.
			}
			else
			{
				if (const auto& cultureMatch = cultureMapper.cultureMatch(heir.second->getCulture()->second->getName(), details.heir.religion, 0, tag);
					 cultureMatch)
				{
					details.heir.culture = *cultureMatch;
				}
				else
				{
					Log(LogLevel::Warning) << "No culture match for heir " << details.heir.name << ": " << heir.second->getCulture()->second->getName();
					details.heir.culture = details.monarch.culture; // taking a shortcut.
				}
			}
			details.heir.deathDate = details.heir.birthDate;
			details.heir.deathDate.subtractYears(-65);
			details.heir.claim = 89; // good enough?
			details.heir.personalities = rulerPersonalitiesMapper.evaluatePersonalities(heir.second);
			details.heir.isSet = true;
			break;
		}
	}
}

void EU4::Country::convertSpouse(const mappers::ReligionMapper& religionMapper,
	 const mappers::CultureMapper& cultureMapper,
	 const mappers::RulerPersonalitiesMapper& rulerPersonalitiesMapper,
	 const mappers::LocalizationMapper& localizationMapper,
	 Configuration::STARTDATE startDateOption,
	 const date& theConversionDate,
	 const date& startDate)
{
	if (details.holder->getSpouse() && details.holder->getSpouse()->second && !details.holder->isDead()) // making sure she's alive.
	{
		const auto spouse = details.holder->getSpouse()->second;

		auto actualName = spouse->getName();
		if (const auto& queenNameLoc = localizationMapper.getLocBlockForKey(actualName); queenNameLoc)
			actualName = queenNameLoc->english;
		details.queen.name = actualName;

		if (spouse->getHouse().second)
		{
			std::string dynastyName;
			const auto& prefix = spouse->getHouse().second->getPrefix();
			if (const auto& prefixLoc = localizationMapper.getLocBlockForKey(prefix); prefixLoc)
				dynastyName = prefixLoc->english;
			if (!spouse->getHouse().second->getLocalizedName().empty())
			{
				dynastyName += spouse->getHouse().second->getLocalizedName();
			}
			else
			{
				const auto& dynasty = spouse->getHouse().second->getName();
				if (const auto& dynastyLoc = localizationMapper.getLocBlockForKey(dynasty); dynastyLoc)
					dynastyName += dynastyLoc->english;
				else
					dynastyName += dynasty; // There may be errors here with unresolved keys but it's not our fault.
			}
			details.queen.dynasty = dynastyName;
		}

		details.queen.adm = std::min((spouse->getSkills().stewardship + spouse->getSkills().learning) / 3, 6);
		details.queen.dip = std::min((spouse->getSkills().diplomacy + spouse->getSkills().intrigue) / 3, 6);
		details.queen.mil = std::min((spouse->getSkills().martial + spouse->getSkills().learning) / 3, 6);
		details.queen.birthDate = normalizeDate(spouse->getBirthDate(), startDateOption, theConversionDate, startDate);
		details.queen.female = spouse->isFemale();
		if (spouse->getFaith() && spouse->getFaith()->second)
		{
			if (const auto& religionMatch =
					  religionMapper.getEU4ReligionForCK3Religion(spouse->getFaith()->second->getName(), spouse->getFaith()->second->getReligiousHead());
				 religionMatch)
			{
				details.queen.religion = *religionMatch;
			}
			else
			{
				Log(LogLevel::Warning) << "No religion match for queen " << details.queen.name << ": " << spouse->getFaith()->second->getName();
				details.queen.religion = details.monarch.religion; // taking a shortcut.
			}
		}
		else
		{
			details.queen.religion = details.monarch.religion; // taking a shortcut.
		}
		if (spouse->getCulture() && spouse->getCulture()->second)
		{
			if (const auto& cultureMatch = cultureMapper.cultureMatch(spouse->getCulture()->second->getName(), details.queen.religion, 0, tag); cultureMatch)
			{
				details.queen.culture = *cultureMatch;
			}
			else
			{
				Log(LogLevel::Warning) << "No culture match for queen " << details.queen.name << ": " << spouse->getCulture()->second->getName();
				details.queen.culture = details.monarch.culture; // taking a shortcut.
			}
		}
		else
		{
			details.queen.culture = details.monarch.culture; // taking a shortcut.
		}
		details.queen.originCountry = tag;
		details.queen.deathDate = details.queen.birthDate;
		details.queen.deathDate.subtractYears(-60);
		details.queen.personalities = rulerPersonalitiesMapper.evaluatePersonalities(spouse);
		details.queen.isSet = true;
	}
}

void EU4::Country::convertHolder(const mappers::RulerPersonalitiesMapper& rulerPersonalitiesMapper,
	 const mappers::LocalizationMapper& localizationMapper,
	 Configuration::STARTDATE startDateOption,
	 const date& theConversionDate,
	 const date& startDate)
{
	// Determine regnalness.
	std::string actualName = details.holder->getName();
	if (const auto nameLoc = localizationMapper.getLocBlockForKey(actualName); nameLoc)
		actualName = nameLoc->english;
	if (details.government != "republic" && !details.monarchNames.empty())
	{
		std::string roman;
		const auto& nameItr = details.monarchNames.find(actualName);
		if (nameItr != details.monarchNames.end())
		{
			const int regnal = nameItr->second.first;
			if (regnal > 1)
			{
				roman = cardinalToRoman(regnal);
				roman = " " + roman;
			}
		}
		details.monarch.name = actualName + roman;
	}
	else
	{
		details.monarch.name = actualName;
	}

	if (details.holder->getHouse().second)
	{
		std::string dynastyName;
		const auto& prefix = details.holder->getHouse().second->getPrefix();
		const auto& prefixLoc = localizationMapper.getLocBlockForKey(prefix);
		if (prefixLoc)
			dynastyName = prefixLoc->english;
		if (!details.holder->getHouse().second->getLocalizedName().empty())
		{
			dynastyName += details.holder->getHouse().second->getLocalizedName();
		}
		else
		{
			const auto& dynasty = details.holder->getHouse().second->getName();
			const auto& dynastyLoc = localizationMapper.getLocBlockForKey(dynasty);
			if (dynastyLoc)
				dynastyName += dynastyLoc->english;
			else
				dynastyName += dynasty; // There may be errors here with unresolved keys but it's not our fault.
		}
		details.monarch.dynasty = dynastyName;
	}

	details.monarch.adm = std::min((details.holder->getSkills().stewardship + details.holder->getSkills().learning) / 3, 6);
	details.monarch.dip = std::min((details.holder->getSkills().diplomacy + details.holder->getSkills().intrigue) / 3, 6);
	details.monarch.mil = std::min((details.holder->getSkills().martial + details.holder->getSkills().learning) / 3, 6);
	details.monarch.birthDate = normalizeDate(details.holder->getBirthDate(), startDateOption, theConversionDate, startDate);
	details.monarch.female = details.holder->isFemale();
	// religion and culture were already determining our country's primary culture and religion. If we set there, we'll copy here.
	if (!details.primaryCulture.empty())
		details.monarch.culture = details.primaryCulture;
	if (!details.religion.empty())
		details.monarch.religion = details.religion;
	details.monarch.personalities = rulerPersonalitiesMapper.evaluatePersonalities(details.holder);
	details.monarch.isSet = true;
}

int EU4::Country::getDevelopment() const
{
	auto dev = 0;
	for (const auto& province: provinces)
		dev += province.second->getDev();
	return dev;
}

bool EU4::Country::verifyCapital(const mappers::ProvinceMapper& provinceMapper)
{
	// We have set a provisionary capital earlier, but now we can check if it's valid.
	if (!title)
		return false;
	if (provinces.empty())
		return false;
	if (details.capital && provinces.count(details.capital))
		return false;

	// Embrace the brokenness.
	if (!details.holder->getCharacterDomain() || !details.holder->getCharacterDomain()->getRealmCapital().second ||
		 !details.holder->getCharacterDomain()->getRealmCapital().second->getDFLiege() ||
		 !details.holder->getCharacterDomain()->getRealmCapital().second->getDFLiege()->second)
	{
		Log(LogLevel::Warning) << tag << " has likely a broken capital due to save corruption. Remapping.";
		details.capital = provinces.begin()->second->getProvinceID();
		return true;
	}

	const auto& holderCapitalCounty = details.holder->getCharacterDomain()->getRealmCapital().second->getDFLiege()->second;
	const auto& capitalMatch = provinceMapper.getEU4ProvinceNumbers(holderCapitalCounty->getName());
	if (!capitalMatch.empty())
	{
		for (const auto& provinceID: capitalMatch)
		{
			if (provinces.count(provinceID))
			{
				details.capital = provinceID;
				return true;
			}
		}
	}
	// Use any other province.
	details.capital = provinces.begin()->second->getProvinceID();
	return true;
}

void EU4::Country::setPrimaryCulture(const std::string& culture)
{
	details.primaryCulture = culture;
	if (details.monarch.isSet && details.monarch.culture.empty())
		details.monarch.culture = culture;
	if (details.queen.isSet && details.queen.culture.empty())
		details.queen.culture = culture;
	if (details.heir.isSet && details.heir.culture.empty())
		details.heir.culture = culture;
}

// All cultures that make up more than 33% of a countries dev will start the game as accepted
void EU4::Country::setAcceptedCultures()
{
	std::map<std::string, int> cultureDevelopment; // culture, development
	int substantialDev = 0;
	for (const auto& province: provinces)
	{
		substantialDev += province.second->getDev();
		if (!province.second->getCulture().empty())
			cultureDevelopment[province.second->getCulture()] += province.second->getDev();
	}
	substantialDev /= 3;
	for (const auto& culture: cultureDevelopment)
	{
		if (culture.second >= substantialDev && culture.first != details.primaryCulture)
			details.acceptedCultures.insert(culture.first);
	}
}

void EU4::Country::setMajorityReligion(const std::string& religion)
{
	details.majorityReligion = religion;
}

void EU4::Country::setReligion(const std::string& religion)
{
	details.religion = religion;
	if (details.monarch.isSet && details.monarch.religion.empty())
		details.monarch.religion = religion;
	if (details.queen.isSet && details.queen.religion.empty())
		details.queen.religion = religion;
	if (details.heir.isSet && details.heir.religion.empty())
		details.heir.religion = religion;
}

std::string EU4::Country::findMajorityReligion() const
{
	// The religion most common in the country, not the religion of the country. Some reforms need it.
	std::map<std::string, int> religionDevelopment;
	int primeDev = -1;
	std::string primeReligion;
	for (const auto& province: provinces | std::views::values)
	{
		religionDevelopment[province->getReligion()] += province->getDev();
		if (religionDevelopment[province->getReligion()] > primeDev)
		{
			primeReligion = province->getReligion();
			primeDev = religionDevelopment[province->getReligion()];
		}
	}
	return primeReligion;
}

namespace
{
std::set<std::string> religionAndParent(const std::string& religion, const std::vector<EU4::GeneratedReligion>& generatedReligions)
{
	std::set<std::string> toReturn = {religion};
	for (const auto& generated: generatedReligions)
		if (generated.name == religion && !generated.parent.empty())
			toReturn.insert(generated.parent);
	return toReturn;
}

std::string religionGroup(const std::string& religion,
	 const std::vector<EU4::GeneratedReligion>& generatedReligions,
	 const mappers::ReligionGroupScraper& religionGroupScraper)
{
	if (const auto& group = religionGroupScraper.getReligionGroupForReligion(religion); group)
		return *group;
	for (const auto& generated: generatedReligions)
		if (generated.name == religion)
			return generated.religionGroup;
	return {};
}
} // namespace

mappers::ReformContext EU4::Country::buildReformContext(const std::shared_ptr<mappers::RegionMapper>& regionMapper,
	 const mappers::ReligionMapper& religionMapper,
	 const mappers::ReligionGroupScraper& religionGroupScraper,
	 const mappers::CultureDefinitionsMapper& cultureDefinitionMapper) const
{
	mappers::ReformContext context;
	context.tag = tag;
	context.government = details.government;
	context.rank = details.governmentRank;
	context.reforms = details.reforms;
	context.provinceCount = static_cast<int>(provinces.size());
	context.hreEmperor = isHREEmperor();
	context.technologyGroup = details.technologyGroup;

	const auto& domain = details.holder->getCharacterDomain();
	context.sourceGovernment = domain->getGovernment();
	context.laws = domain->getLaws();
	if (title)
	{
		context.title = title->first;
		context.laws.insert(title->second->getLaws().begin(), title->second->getLaws().end());
	}
	context.authority = mappers::determineAuthority(context.laws);
	for (const auto& trait: details.holder->getTraits() | std::views::values)
		context.traits.insert(trait);
	if (details.holder->getFaith() && details.holder->getFaith()->second)
		for (const auto& doctrine: details.holder->getFaith()->second->getDoctrines())
			context.doctrines.insert(doctrine);

	const auto& generatedReligions = religionMapper.getGeneratedReligions();
	context.religions = religionAndParent(details.religion, generatedReligions);
	context.religionGroup = religionGroup(details.religion, generatedReligions, religionGroupScraper);
	context.reformedReligion = std::ranges::find(religionMapper.getReformedReligions(), details.religion) != religionMapper.getReformedReligions().end();
	context.majorityReligions = religionAndParent(details.majorityReligion, generatedReligions);
	context.majorityReligionGroup = religionGroup(details.majorityReligion, generatedReligions, religionGroupScraper);

	context.culture = details.primaryCulture;
	if (const auto& group = cultureDefinitionMapper.getCultureGroupForCultureName(details.primaryCulture); group)
		context.cultureGroup = group->getName();

	for (const auto& province: provinces | std::views::values)
		context.centerOfTradeLevel = std::max(context.centerOfTradeLevel, province->getCenterOfTradeLevel());
	if (regionMapper)
		context.capitalIsIn = [regionMapper, capital = details.capital](const std::string& region) {
			return regionMapper->provinceIsInRegion(capital, region);
		};

	return context;
}

void EU4::Country::assignReforms(const mappers::ReformMapper& reformMapper,
	 const std::shared_ptr<mappers::RegionMapper>& regionMapper,
	 const mappers::ReligionMapper& religionMapper,
	 const mappers::ReligionGroupScraper& religionGroupScraper,
	 const mappers::CultureDefinitionsMapper& cultureDefinitionMapper)
{
	if (details.majorityReligion.empty())
		setMajorityReligion(findMajorityReligion());
	setAcceptedCultures();

	// government_map.txt or free city status already picked a reform.
	if (!details.reforms.empty())
		return;
	if (!details.holder || !details.holder->getCharacterDomain())
		return;

	const auto& match = reformMapper.matchReform(buildReformContext(regionMapper, religionMapper, religionGroupScraper, cultureDefinitionMapper));
	if (!match)
	{
		Log(LogLevel::Warning) << tag << " (" << details.government << ") matches no link in reform_map.txt and gets no government reform.";
		return;
	}

	details.reforms = {match->reform};
	if (match->government)
		details.government = *match->government;
	if (match->mercantilism)
		details.mercantilism = *match->mercantilism;
	for (const auto& culture: match->acceptedCultures)
		if (culture != details.primaryCulture)
			details.acceptedCultures.insert(culture);
}

void EU4::Country::initializeAdvisers(const mappers::LocalizationMapper& localizationMapper,
	 const mappers::ReligionMapper& religionMapper,
	 const mappers::CultureMapper& cultureMapper)
{
	// We're doing this one separate from initial country generation so that country's primary culture and religion may have had time to get
	// initialized.
	if (!title || !details.holder)
		return; // Vanilla and the dead do not get these.
	// Sanity check
	if (!details.holder->getCharacterDomain() || details.holder->getCharacterDomain()->getDomain().empty())
		return; // hello broken.
	if (!details.holder->getCharacterDomain()->getDomain()[0].second)
		return; // hello double broken
	if (details.holder->getCharacterDomain()->getDomain()[0].second->getName() != title->first)
		return; // PU's don't get advisors on secondary countries.

	for (const auto& adviser: details.holder->getCouncilors())
	{
		if (adviser.second->isSpent())
			continue;
		Character newAdviser;
		newAdviser.name = adviser.second->getName();
		auto localizedName = localizationMapper.getLocBlockForKey(newAdviser.name);
		if (localizedName)
			newAdviser.name = localizedName->english;
		if (adviser.second->getHouse().first)
		{
			newAdviser.prefix = adviser.second->getHouse().second->getPrefix();
			auto localizedPrefix = localizationMapper.getLocBlockForKey(newAdviser.prefix);
			if (localizedPrefix)
				newAdviser.prefix = localizedPrefix->english;
			newAdviser.surname = adviser.second->getHouse().second->getName();
			auto localizedSurname = localizationMapper.getLocBlockForKey(newAdviser.surname);
			if (localizedSurname)
				newAdviser.surname = localizedSurname->english;
		}
		if (details.capital)
			newAdviser.location = details.capital;
		// In CK3 advisors don't have jobs but specific tasks, which can but don't have to be listed in savegame.
		// We'll sidestep this and assign them jobs they're good at.

		const auto& skills = adviser.second->getSkills();
		std::vector<int> skillList = {skills.learning, skills.stewardship, skills.diplomacy, skills.intrigue, skills.martial};
		const auto& topSkillScore = std::max_element(skillList.begin(), skillList.end());

		if (skills.learning == *topSkillScore)
		{
			newAdviser.type = "theologian";
			newAdviser.skill = std::min(2, std::max(1, adviser.second->getSkills().learning / 4));
		}
		else if (skills.martial == *topSkillScore)
		{
			newAdviser.type = "army_organiser";
			newAdviser.skill = std::min(2, std::max(1, adviser.second->getSkills().martial / 4));
		}
		else if (skills.intrigue == *topSkillScore)
		{
			newAdviser.type = "spymaster";
			newAdviser.skill = std::min(2, std::max(1, adviser.second->getSkills().intrigue / 4));
		}
		else if (skills.stewardship == *topSkillScore)
		{
			newAdviser.type = "treasurer";
			newAdviser.skill = std::min(2, std::max(1, adviser.second->getSkills().stewardship / 4));
		}
		else if (skills.diplomacy == *topSkillScore)
		{
			newAdviser.type = "statesman";
			newAdviser.skill = std::min(2, std::max(1, adviser.second->getSkills().diplomacy / 4));
		}
		else
			continue;

		newAdviser.id = static_cast<int>(adviser.first); // heh.
		newAdviser.appearDate = adviser.second->getBirthDate();
		newAdviser.appearDate.subtractYears(-16);
		newAdviser.deathDate = adviser.second->getBirthDate();
		newAdviser.deathDate.subtractYears(-65);
		newAdviser.female = adviser.second->isFemale();
		if (!adviser.second->getFaith())
		{
			newAdviser.religion = details.monarch.religion; // taking a shortcut.
		}
		else
		{
			const auto& religionMatch =
				 religionMapper.getEU4ReligionForCK3Religion(adviser.second->getFaith()->second->getName(), adviser.second->getFaith()->second->getReligiousHead());
			if (religionMatch)
				newAdviser.religion = *religionMatch;
			else
				newAdviser.religion = details.monarch.religion; // taking a shortcut.
		}
		if (!adviser.second->getCulture())
		{
			newAdviser.culture = details.monarch.culture; // taking a shortcut.
		}
		else
		{
			const auto& cultureMatch = cultureMapper.cultureMatch(adviser.second->getCulture()->second->getName(), newAdviser.religion, 0, tag);
			if (cultureMatch)
				newAdviser.culture = *cultureMatch;
			else
				newAdviser.culture = details.monarch.culture; // taking a shortcut.
		}
		if (newAdviser.religion == "jewish")
			newAdviser.discount = true; // Tradeoff for not being promotable.
		details.advisers.emplace_back(newAdviser);
		adviser.second->setSpent();
	}
}

void EU4::Country::annexCountry(const std::pair<std::string, std::shared_ptr<Country>>& theCountry)
{
	// Provinces
	const auto& targetProvinces = theCountry.second->getProvinces();
	for (const auto& province: targetProvinces)
	{
		// Adding, not replacing. Unless the special snowflake.
		if (tag == "PAP")
			province.second->dropCores();
		province.second->addCore(tag);
		province.second->setOwner(tag);
		province.second->setController(tag);
		provinces.insert(province);
	}
	theCountry.second->clearProvinces();

	// relevant flags
	if (theCountry.second->isHREEmperor())
		details.holyRomanEmperor = true;
	if (theCountry.second->isHREElector())
		details.elector = true;

	// Vassals
	const auto& targetVassals = theCountry.second->getTitle()->second->getGeneratedVassals();
	for (const auto& vassal: targetVassals)
	{
		vassal.second->loadGeneratedLiege(*title);
		title->second->addGeneratedVassal(vassal);
	}
	theCountry.second->getTitle()->second->clearGeneratedVassals();

	// Bricking the title -> eu4tag is not necessary and not desirable. As soon as the country has 0 provinces, it's effectively dead.
}

void EU4::Country::subsumeCountry(const std::shared_ptr<Country>& theCountry)
{
	// Subsuming is the process of both annexing but also becoming the target country. We eat it but we install all of its details as ours.

	auto savedTag = theCountry->getTag();
	auto theDetails = theCountry->getEntireDetails();
	auto theTitle = theCountry->getTitle();
	auto locs = theCountry->getLocalizations();
	auto theConfederationCoa = theCountry->getConfederationCoA();

	annexCountry({savedTag, theCountry});

	// Now become it.

	details = theDetails;
	title = theTitle;
	localizations = locs;
	confederationCoA = theConfederationCoa;

	// Fix the locs.

	if (locs.contains(savedTag))
	{
		if (localizations.contains(tag))
			localizations.at(tag) = locs.at(savedTag);
		else
			localizations.emplace(tag, locs.at(savedTag));
	}

	if (locs.contains(savedTag + "_ADJ"))
	{
		if (localizations.contains(tag + "_ADJ"))
			localizations.at(tag + "_ADJ") = locs.at(savedTag + "_ADJ");
		else
			localizations.emplace(tag + "_ADJ", locs.at(savedTag + "_ADJ"));
	}
}

void EU4::Country::setLocalizations(const mappers::LocBlock& newBlock)
{
	// Setting the name
	localizations[tag] = newBlock;
}

void EU4::Country::correctRoyaltyToBuddhism()
{
	if (details.monarch.religion == "vajrayana")
		details.monarch.religion = "buddhism";
	if (details.queen.religion == "vajrayana")
		details.queen.religion = "buddhism";
	if (details.heir.religion == "vajrayana")
		details.heir.religion = "buddhism";
	for (auto& adviser: details.advisers)
		if (adviser.religion == "vajrayana")
			adviser.religion = "buddhism";
}

date EU4::Country::normalizeDate(const date& incomingDate, Configuration::STARTDATE startDateOption, const date& theConversionDate, const date& startDate) const
{
	if (startDateOption == Configuration::STARTDATE::CK)
		return incomingDate;

	// for 1444 or manual start date bookmark we need to adjust dates. Instead of being anal about days and months, we'll just fix the year so ages match
	// approximately.
	const auto incomingYear = incomingDate.getYear();

	int yearDelta;
	if (startDateOption == Configuration::STARTDATE::EU)
		yearDelta = 1444 - theConversionDate.getYear();
	else
		yearDelta = startDate.getYear() - theConversionDate.getYear();

	return date(incomingYear + yearDelta, incomingDate.getMonth(), incomingDate.getDay());
}

void EU4::Country::renameAndRemask(const CK3::Confederation& confederation)
{
	// Incoming Confederation identity takes over country name, CoA and color. Rest remains as is.
	// Since confederation name is in the save itself, single-language, we don't have an issue with splattering it all over the locs as-is.

	if (!confederation.getName().empty())
	{
		if (localizations.contains(tag))
		{
			localizations.at(tag).initializeAll(confederation.getName());
		}
		else
		{
			mappers::LocBlock name;
			name.initializeAll(confederation.getName());
			localizations.emplace(tag, name);
		}
	}

	// We can semi-create the adjective by stripping Confederation from name, but this works only for english.
	const auto& pos = confederation.getName().find(" Confederation");
	if (pos != std::string::npos && pos > 1)
	{
		const auto baseName = confederation.getName().substr(0, pos);
		if (localizations.contains(tag + "_ADJ"))
		{
			localizations.at(tag + "_ADJ").english = baseName;
		}
		else
		{
			mappers::LocBlock adj;
			adj.initializeAll(baseName);
			localizations.emplace(tag + "_ADJ", adj);
		}
	}

	// Copy over the color.
	if (confederation.getColor())
		details.color = confederation.getColor();

	// And copy over CoA.
	if (confederation.getCoat())
		confederationCoA = confederation.getCoat();
}

void EU4::Country::degradeCharacterNames(const mappers::LocDegraderMapper& locDegrader)
{
	// Names that are not in win1252 would otherwise be squished to 0s on output, so we reduce them same as we do for localizations.
	// Only ck3 imports carry ck3 names, vanilla ones are fine as they are, and degrading is slow.
	if (!title)
		return;

	for (auto* character: {&details.monarch, &details.queen, &details.heir})
	{
		character->name = locDegrader.degradeString(character->name);
		character->monarchName = locDegrader.degradeString(character->monarchName);
		character->dynasty = locDegrader.degradeString(character->dynasty);
	}
	for (auto& adviser: details.advisers)
		adviser.name = locDegrader.degradeString(adviser.name);

	std::map<std::string, std::pair<int, int>> degradedNames;
	for (const auto& [name, block]: details.monarchNames)
		degradedNames.emplace(locDegrader.degradeString(name), block);
	details.monarchNames = degradedNames;
}
