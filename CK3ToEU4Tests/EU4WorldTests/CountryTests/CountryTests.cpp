#include "../../CK3ToEU4/Source/CK3World/Characters/Character.h"
#include "../../CK3ToEU4/Source/CK3World/Characters/Characters.h"
#include "../../CK3ToEU4/Source/CK3World/Dynasties/House.h"
#include "../../CK3ToEU4/Source/CK3World/Titles/Title.h"
#include "../../CK3ToEU4/Source/CK3World/Titles/Titles.h"
#include "../../CK3ToEU4/Source/EU4World/Country/Country.h"
#include "../../CK3ToEU4/Source/Mappers/CultureMapper/CultureMapper.h"
#include "../../CK3ToEU4/Source/Mappers/GovernmentsMapper/GovernmentsMapper.h"
#include "../../CK3ToEU4/Source/Mappers/LocalizationMapper/LocalizationMapper.h"
#include "../../CK3ToEU4/Source/Mappers/ProvinceMapper/ProvinceMapper.h"
#include "../../CK3ToEU4/Source/Mappers/ReligionMapper/ReligionMapper.h"
#include "../../CK3ToEU4/Source/Mappers/RulerPersonalitiesMapper/RulerPersonalitiesMapper.h"
#include "gtest/gtest.h"

namespace
{
// Duke Alfonso (1) of Castile, of a noble house, whose title lists these heirs: noble Fernando (2), lowborn Pedro (3), late Sancho (4).
// His wife is lowborn Leonor (5).
EU4::CountryDetails convertCastile(const std::string& heirs)
{
	std::stringstream titleInput("10 = { key = d_castile holder = 1 heir = { " + heirs + " } }\n");
	CK3::Titles titles(titleInput);
	std::stringstream input;
	input << "1 = { first_name = Alfonso birth = 1285.1.1 family_data = { primary_spouse = 5 } landed_data = { domain = { 10 } realm_capital = 10 government = "
				"feudal_government } }\n";
	input << "2 = { first_name = Fernando birth = 1310.1.1 }\n";
	input << "3 = { first_name = Pedro birth = 1300.1.1 }\n";
	input << "4 = { first_name = Sancho birth = 1290.1.1 dead_data = { date = 1320.1.1 } }\n";
	input << "5 = { first_name = Leonor birth = 1288.1.1 female = yes }\n";
	CK3::Characters characters;
	characters.loadCharacters(input);
	characters.linkCharacters();
	characters.linkTitles(titles);
	titles.linkCharacters(characters);
	std::stringstream houseInput("name = Jimena");
	const auto house = std::make_shared<CK3::House>(houseInput, 7);
	for (const auto noble: {1, 2, 4})
		characters.getCharacters().at(noble)->loadHouse(std::pair(7, house));

	std::stringstream governmentInput("link = { gov = monarchy ck3gov = feudal_government }");
	std::stringstream religionInput;
	std::stringstream personalitiesInput;
	EU4::Country castile;
	castile.initializeFromTitle("CAS",
		 std::pair("d_castile", titles.getTitles().at("d_castile")),
		 mappers::GovernmentsMapper(governmentInput),
		 mappers::ReligionMapper(religionInput),
		 mappers::CultureMapper(),
		 mappers::ProvinceMapper(),
		 mappers::LocalizationMapper(),
		 mappers::RulerPersonalitiesMapper(personalitiesInput),
		 date("1326.1.1"),
		 date("1444.11.11"),
		 Configuration::STARTDATE::CK,
		 false);
	return castile.getEntireDetails();
}
} // namespace

TEST(EU4World_CountryTests, theFirstLivingHeirInherits)
{
	const auto heir = convertCastile("4 2 3").heir;

	EXPECT_TRUE(heir.isSet);
	EXPECT_EQ("Fernando", heir.name);
	EXPECT_EQ("Jimena", heir.dynasty);
}

TEST(EU4World_CountryTests, aLowbornHeirIsNotPassedOver)
{
	const auto heir = convertCastile("3 2").heir;

	EXPECT_TRUE(heir.isSet);
	EXPECT_EQ("Pedro", heir.name);
	EXPECT_TRUE(heir.dynasty.empty());
}

TEST(EU4World_CountryTests, nobodyIsTheirOwnHeir)
{
	EXPECT_EQ("Fernando", convertCastile("1 2").heir.name);
	EXPECT_FALSE(convertCastile("1").heir.isSet);
}

TEST(EU4World_CountryTests, aLowbornSpouseHasNoDynasty)
{
	const auto queen = convertCastile("2").queen;

	EXPECT_TRUE(queen.isSet);
	EXPECT_EQ("Leonor", queen.name);
	EXPECT_TRUE(queen.dynasty.empty());
}
