#include "../../CK3ToEU4/Source/Mappers/ReformMapper/ReformMapping.h"
#include "gtest/gtest.h"
#include <sstream>

namespace
{
mappers::ReformContext feudalKingdom()
{
	mappers::ReformContext context;
	context.tag = "FRA";
	context.title = "k_france";
	context.government = "monarchy";
	context.sourceGovernment = "feudal_government";
	context.rank = 2;
	context.authority = "despotic";
	context.religions = {"catholic"};
	context.religionGroup = "christian";
	context.culture = "francien";
	context.cultureGroup = "french";
	context.technologyGroup = "western";
	context.laws = {"crown_authority_1", "partition_succession_law"};
	context.provinceCount = 10;
	return context;
}
} // namespace

TEST(Mappers_ReformMappingTests, resultsDefaultToEmpty)
{
	std::stringstream input;
	input << "= {}";
	const mappers::ReformMapping mapping(input);

	EXPECT_TRUE(mapping.getReform().empty());
	EXPECT_FALSE(mapping.getGovernment());
	EXPECT_FALSE(mapping.getMercantilism());
	EXPECT_TRUE(mapping.getAcceptedCultures().empty());
}

TEST(Mappers_ReformMappingTests, resultsCanBeSet)
{
	std::stringstream input;
	input << "= { reform = mamluk_government set_gov = monarchy mercantilism = 15 accepted_culture = circassian }";
	const mappers::ReformMapping mapping(input);

	EXPECT_EQ("mamluk_government", mapping.getReform());
	EXPECT_EQ("monarchy", mapping.getGovernment());
	EXPECT_EQ(15, mapping.getMercantilism());
	EXPECT_TRUE(mapping.getAcceptedCultures().contains("circassian"));
}

TEST(Mappers_ReformMappingTests, linkWithoutConditionsMatchesEveryone)
{
	std::stringstream input;
	input << "= { reform = autocracy_reform }";
	const mappers::ReformMapping mapping(input);

	EXPECT_TRUE(mapping.matches(feudalKingdom()));
}

TEST(Mappers_ReformMappingTests, governmentMustMatch)
{
	std::stringstream input;
	input << "= { reform = noble_elite_reform gov = republic }";
	const mappers::ReformMapping mapping(input);

	auto context = feudalKingdom();
	EXPECT_FALSE(mapping.matches(context));
	context.government = "republic";
	EXPECT_TRUE(mapping.matches(context));
}

TEST(Mappers_ReformMappingTests, repeatedKeyMeansAnyOf)
{
	std::stringstream input;
	input << "= { reform = feudalism_reform authority = absolute authority = despotic }";
	const mappers::ReformMapping mapping(input);

	auto context = feudalKingdom();
	EXPECT_TRUE(mapping.matches(context));
	context.authority = "aristocratic";
	EXPECT_FALSE(mapping.matches(context));
}

TEST(Mappers_ReformMappingTests, religionAndReligionGroupAreOneList)
{
	std::stringstream input;
	input << "= { reform = feudal_theocracy religion_group = zoroastrian_group religion = manichean }";
	const mappers::ReformMapping mapping(input);

	auto context = feudalKingdom();
	EXPECT_FALSE(mapping.matches(context));

	context.religions = {"manichean"};
	context.religionGroup = "gnostic";
	EXPECT_TRUE(mapping.matches(context));

	context.religions = {"zoroastrian"};
	context.religionGroup = "zoroastrian_group";
	EXPECT_TRUE(mapping.matches(context));
}

TEST(Mappers_ReformMappingTests, convertedFaithMatchesItsParentReligion)
{
	std::stringstream input;
	input << "= { reform = tsardom religion = orthodox }";
	const mappers::ReformMapping mapping(input);

	auto context = feudalKingdom();
	context.religions = {"converted_my_orthodox_heresy", "orthodox"};
	EXPECT_TRUE(mapping.matches(context));
}

TEST(Mappers_ReformMappingTests, notReligionExcludes)
{
	std::stringstream input;
	input << "= { reform = uparaja_reform religion_group = eastern not_religion = confucianism }";
	const mappers::ReformMapping mapping(input);

	auto context = feudalKingdom();
	context.religionGroup = "eastern";
	context.religions = {"buddhism"};
	EXPECT_TRUE(mapping.matches(context));
	context.religions = {"confucianism"};
	EXPECT_FALSE(mapping.matches(context));
}

TEST(Mappers_ReformMappingTests, cultureAndCultureGroupAreOneListAndNotCultureExcludes)
{
	std::stringstream input;
	input << "= { reform = rajput_kingdom culture_group = western_aryan culture = vindhyan not_culture = marathi }";
	const mappers::ReformMapping mapping(input);

	auto context = feudalKingdom();
	EXPECT_FALSE(mapping.matches(context));

	context.culture = "vindhyan";
	context.cultureGroup = "central_indic";
	EXPECT_TRUE(mapping.matches(context));

	context.culture = "gujarati";
	context.cultureGroup = "western_aryan";
	EXPECT_TRUE(mapping.matches(context));

	context.culture = "marathi";
	EXPECT_FALSE(mapping.matches(context));
}

TEST(Mappers_ReformMappingTests, tagAndTitleAreOneList)
{
	std::stringstream input;
	input << "= { reform = papacy_reform tag = PAP title = k_papal_state }";
	const mappers::ReformMapping mapping(input);

	auto context = feudalKingdom();
	EXPECT_FALSE(mapping.matches(context));

	context.title = "k_papal_state";
	EXPECT_TRUE(mapping.matches(context));

	context.title = "k_france";
	context.tag = "PAP";
	EXPECT_TRUE(mapping.matches(context));
}

TEST(Mappers_ReformMappingTests, notTagExcludes)
{
	std::stringstream input;
	input << "= { reform = elective_monarchy not_tag = HLR }";
	const mappers::ReformMapping mapping(input);

	auto context = feudalKingdom();
	EXPECT_TRUE(mapping.matches(context));
	context.tag = "HLR";
	EXPECT_FALSE(mapping.matches(context));
}

TEST(Mappers_ReformMappingTests, lawAndSuccessionLawMustBothMatch)
{
	std::stringstream input;
	input << "= { reform = great_man succession_law = partition_succession_law succession_law = high_partition_succession_law law = tribal_authority_2 }";
	const mappers::ReformMapping mapping(input);

	auto context = feudalKingdom();
	EXPECT_FALSE(mapping.matches(context)); // partition, but no tribal authority 2

	context.laws.insert("tribal_authority_2");
	EXPECT_TRUE(mapping.matches(context));

	context.laws.erase("partition_succession_law");
	EXPECT_FALSE(mapping.matches(context)); // tribal authority 2, but no partition
}

TEST(Mappers_ReformMappingTests, notLawExcludes)
{
	std::stringstream input;
	input << "= { reform = tribal_confederacy not_law = tribal_organization_4 }";
	const mappers::ReformMapping mapping(input);

	auto context = feudalKingdom();
	EXPECT_TRUE(mapping.matches(context));
	context.laws.insert("tribal_organization_4");
	EXPECT_FALSE(mapping.matches(context));
}

TEST(Mappers_ReformMappingTests, rankTraitAndDoctrineMustMatch)
{
	std::stringstream input;
	input << "= { reform = sacred_kingdom rank = 3 trait = brave doctrine = doctrine_temporal_head }";
	const mappers::ReformMapping mapping(input);

	auto context = feudalKingdom();
	context.rank = 3;
	context.traits = {"brave"};
	EXPECT_FALSE(mapping.matches(context)); // no doctrine

	context.doctrines = {"doctrine_temporal_head"};
	EXPECT_TRUE(mapping.matches(context));

	context.rank = 2;
	EXPECT_FALSE(mapping.matches(context));
}

TEST(Mappers_ReformMappingTests, hasReformAndNotReformLookAtCurrentReform)
{
	std::stringstream input;
	input << "= { reform = mandala_reform has_reform = feudalism_reform has_reform = english_monarchy not_reform = iqta }";
	const mappers::ReformMapping mapping(input);

	auto context = feudalKingdom();
	EXPECT_FALSE(mapping.matches(context));
	context.reforms = {"english_monarchy"};
	EXPECT_TRUE(mapping.matches(context));
	context.reforms = {"iqta"};
	EXPECT_FALSE(mapping.matches(context));
}

TEST(Mappers_ReformMappingTests, maxProvincesAndCenterOfTrade)
{
	std::stringstream input;
	input << "= { reform = plutocratic_reform max_provinces = 3 center_of_trade = 2 }";
	const mappers::ReformMapping mapping(input);

	auto context = feudalKingdom();
	context.centerOfTradeLevel = 2;
	EXPECT_FALSE(mapping.matches(context)); // 10 provinces

	context.provinceCount = 3;
	EXPECT_TRUE(mapping.matches(context));

	context.centerOfTradeLevel = 1;
	EXPECT_FALSE(mapping.matches(context));
}

TEST(Mappers_ReformMappingTests, reformedReligionAndHreEmperor)
{
	std::stringstream input;
	input << "= { reform = stateless_society reformed_religion = no hre_emperor = no }";
	const mappers::ReformMapping mapping(input);

	auto context = feudalKingdom();
	EXPECT_TRUE(mapping.matches(context));
	context.reformedReligion = true;
	EXPECT_FALSE(mapping.matches(context));
	context.reformedReligion = false;
	context.hreEmperor = true;
	EXPECT_FALSE(mapping.matches(context));
}

TEST(Mappers_ReformMappingTests, majorityReligionIsCheckedSeparately)
{
	std::stringstream input;
	input << "= { reform = indian_sultanate_reform religion_group = muslim majority_religion_group = dharmic majority_religion = buddhism }";
	const mappers::ReformMapping mapping(input);

	auto context = feudalKingdom();
	context.religions = {"sunni"};
	context.religionGroup = "muslim";
	context.majorityReligions = {"sunni"};
	context.majorityReligionGroup = "muslim";
	EXPECT_FALSE(mapping.matches(context));

	context.majorityReligions = {"hinduism"};
	context.majorityReligionGroup = "dharmic";
	EXPECT_TRUE(mapping.matches(context));
}

TEST(Mappers_ReformMappingTests, capitalUsesTheRegionCheck)
{
	std::stringstream input;
	input << "= { reform = holy_horde_reform capital = ryazan_area capital = crimea_region }";
	const mappers::ReformMapping mapping(input);

	auto context = feudalKingdom();
	EXPECT_FALSE(mapping.matches(context)); // nobody can tell where the capital is

	context.capitalIsIn = [](const std::string& region) {
		return region == "crimea_region";
	};
	EXPECT_TRUE(mapping.matches(context));

	context.capitalIsIn = [](const std::string& region) {
		return region == "france_region";
	};
	EXPECT_FALSE(mapping.matches(context));
}
