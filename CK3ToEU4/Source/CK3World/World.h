#ifndef CK3_WORLD_H
#define CK3_WORLD_H
#include "../Mappers/CultureMapper/CultureMapper.h"
#include "../Mappers/IAmHreMapper/IAmHreMapper.h"
#include "../Mappers/LocalizationMapper/LocalizationMapper.h"
#include "../Mappers/NamedColors/NamedColors.h"
#include "../Mappers/ShatterEmpiresMapper/ShatterEmpiresMapper.h"
#include "../Mappers/TraitScraper/TraitScraper.h"
#include "../Mappers/VassalSplitoffMapper/VassalSplitoffMapper.h"
#include "Characters/Characters.h"
#include "Characters/SubjectContracts.h"
#include "CoatsOfArms/CoatsOfArms.h"
#include "Confederations/Confederations.h"
#include "ConverterVersion.h"
#include "Cultures/Cultures.h"
#include "Dynasties/Dynasties.h"
#include "Dynasties/HouseNameScraper.h"
#include "Dynasties/Houses.h"
#include "Flags/Flags.h"
#include "GameVersion.h"
#include "Geography/CountyDetails.h"
#include "Geography/Districts.h"
#include "Geography/ProvinceHoldings.h"
#include "ModLoader/ModLoader.h"
#include "Parser.h"
#include "Religions/Faiths.h"
#include "Religions/Religions.h"
#include "Titles/LandedTitles.h"
#include "Titles/Titles.h"
#include <Date.h>

class Configuration;

namespace CK3
{
class World: commonItems::parser
{
  public:
	explicit World(const std::shared_ptr<Configuration>& theConfiguration, const commonItems::ConverterVersion& converterVersion);

	[[nodiscard]] const auto& getConversionDate() const { return endDate; }
	[[nodiscard]] const auto& getIndeps() const { return independentTitles; }
	[[nodiscard]] const auto& getMods() const { return mods; }
	[[nodiscard]] const auto& getTitles() const { return titles; }
	[[nodiscard]] const auto& getFaiths() const { return faiths; }
	[[nodiscard]] const auto& getHRETitle() const { return hreTitle; }
	[[nodiscard]] auto doesIslamExist() const { return islamExists; }
	[[nodiscard]] auto isCoADesignerEnabled() const { return coaDesigner; }
	[[nodiscard]] const auto& getPlayerTitle() const { return playerTitle; }
	[[nodiscard]] const auto& getLocalizationMapper() const { return localizationMapper; }
	[[nodiscard]] const auto& getCultureMapper() const { return cultureMapper; }
	[[nodiscard]] const auto& getCultures() const { return cultures; }
	[[nodiscard]] const auto& getConfederations() const { return confederations; }
	[[nodiscard]] const auto& getCelestialTitle() const { return celestialTitle; }

  private:
	void registerKeys(const std::shared_ptr<Configuration>& theConfiguration, const commonItems::ConverterVersion& converterVersion);

	parser metaParser;
	parser metaPreParser;

	// savegame processing
	void verifySave(const std::filesystem::path& saveGamePath) const;
	void processSave(const std::filesystem::path& saveGamePath);

	// pre-parsing prep
	void primeLaFabricaDeColor(const Configuration& theConfiguration);
	void loadLandedTitles(const Configuration& theConfiguration);
	void loadCharacterTraits(const Configuration& theConfiguration);
	void loadHouseNames(const Configuration& theConfiguration);

	// postparsing weave
	void crosslinkDatabases();

	// CK3World processing
	void flagHREProvinces(const Configuration& theConfiguration);
	void flagCelestialEmpire();
	void shatterHRE(const Configuration& theConfiguration) const;
	void shatterEmpires(const Configuration& theConfiguration) const;
	[[nodiscard]] int shatterEmpire(const Configuration& theConfiguration,
		 const std::pair<std::string, std::shared_ptr<Title>>& theEmpire,
		 bool shatterKingdoms) const;
	void filterIndependentTitles();
	void splitVassals(const Configuration& theConfiguration);
	void gatherCourtierNames();
	void congregateDFCounties();
	void congregateDJCounties();
	void filterLandlessTitles();
	void setElectors();
	void checkForIslam();
	void locatePlayerTitle(const std::shared_ptr<Configuration>& theConfiguration);

	date endDate = date("1444.11.11");
	date startDate = date("1.1.1");
	std::optional<long long> playerID;
	std::optional<std::string> playerTitle;
	bool coaDesigner = false;
	GameVersion CK3Version;
	Titles titles;
	ProvinceHoldings provinceHoldings;
	Districts districts;
	Characters characters;
	SubjectContracts subjectContracts;
	Dynasties dynasties;
	Houses houses;
	Religions religions;
	Faiths faiths;			// Before CK3 1.20 these are faiths, since then rites.
	Faiths parentFaiths; // CK3 1.20+ faiths the rites belong to.
	CoatsOfArms coats;
	LandedTitles landedTitles;
	Mods mods;
	Flags flags;
	CountyDetails countyDetails;
	Cultures cultures;
	HouseNameScraper houseNameScraper;
	Confederations confederations;
	mappers::NamedColors namedColors;
	mappers::IAmHreMapper iAmHreMapper;
	mappers::ShatterEmpiresMapper shatterEmpiresMapper;
	mappers::TraitScraper traitScraper;
	mappers::VassalSplitoffMapper vassalSplitoffMapper;
	mappers::LocalizationMapper localizationMapper;
	mappers::CultureMapper cultureMapper;

	std::optional<std::pair<std::string, std::shared_ptr<Title>>> hreTitle; // loaded by configuration option.
	std::optional<std::pair<std::string, std::shared_ptr<Title>>> celestialTitle;
	std::map<std::string, std::shared_ptr<Title>> independentTitles;

	bool islamExists = false;

	struct saveData
	{
		std::string gamestate;
		std::string metadata; // we use this to set up mods before main processing.
		bool parsedMeta = false;
	};
	saveData saveGame;
};
} // namespace CK3

#endif // CK3_WORLD_H
