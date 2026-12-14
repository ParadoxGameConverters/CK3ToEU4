#include "../../CK3ToEU4/Source/Mappers/ReformMapper/ReformMapper.h"
#include "gtest/gtest.h"
#include <sstream>

namespace
{
mappers::ReformContext monarchy(const std::string& authority)
{
	mappers::ReformContext context;
	context.tag = "ABC";
	context.government = "monarchy";
	context.authority = authority;
	context.religions = {"catholic"};
	context.religionGroup = "christian";
	context.technologyGroup = "western";
	context.rank = 1;
	return context;
}

std::stringstream sampleMap()
{
	std::stringstream input;
	input << "base = {\n";
	input << "	link = { reform = feudalism_reform gov = monarchy authority = despotic }\n";
	input << "	link = { reform = english_monarchy gov = monarchy authority = aristocratic }\n";
	input << "	link = { reform = autocracy_reform gov = monarchy }\n";
	input << "	link = { reform = noble_elite_reform gov = republic }\n";
	input << "}\n";
	input << "specific = {\n";
	input << "	link = { reform = grand_duchy_reform has_reform = feudalism_reform has_reform = autocracy_reform rank = 1 tag = LIT }\n";
	input << "	link = { reform = mamluk_government set_gov = monarchy accepted_culture = circassian religion_group = muslim gov = republic }\n";
	input << "	link = { reform = signoria_reform mercantilism = 15 gov = republic culture_group = latin }\n";
	input << "}\n";
	return input;
}
} // namespace

TEST(Mappers_ReformMapperTests, linksAreSortedIntoTheirBlocks)
{
	auto input = sampleMap();
	const mappers::ReformMapper mapper(input);

	EXPECT_EQ(4, mapper.getBaseMappings().size());
	EXPECT_EQ(3, mapper.getSpecificMappings().size());
}

TEST(Mappers_ReformMapperTests, firstMatchingBaseLinkWins)
{
	auto input = sampleMap();
	const mappers::ReformMapper mapper(input);

	EXPECT_EQ("feudalism_reform", mapper.matchReform(monarchy("despotic"))->reform);
	EXPECT_EQ("english_monarchy", mapper.matchReform(monarchy("aristocratic"))->reform);
	EXPECT_EQ("autocracy_reform", mapper.matchReform(monarchy("absolute"))->reform);
}

TEST(Mappers_ReformMapperTests, specificLinkReplacesTheBaseReformItAsksFor)
{
	auto input = sampleMap();
	const mappers::ReformMapper mapper(input);

	auto lithuania = monarchy("despotic");
	lithuania.tag = "LIT";
	EXPECT_EQ("grand_duchy_reform", mapper.matchReform(lithuania)->reform);

	lithuania.authority = "aristocratic"; // english_monarchy is not on the grand duchy's list
	EXPECT_EQ("english_monarchy", mapper.matchReform(lithuania)->reform);
}

TEST(Mappers_ReformMapperTests, specificLinkCarriesItsOwnResults)
{
	auto input = sampleMap();
	const mappers::ReformMapper mapper(input);

	auto republic = monarchy("despotic");
	republic.government = "republic";
	republic.religions = {"sunni"};
	republic.religionGroup = "muslim";

	const auto& match = mapper.matchReform(republic);
	ASSERT_TRUE(match);
	EXPECT_EQ("mamluk_government", match->reform);
	EXPECT_EQ("monarchy", match->government);
	EXPECT_TRUE(match->acceptedCultures.contains("circassian"));
	EXPECT_FALSE(match->mercantilism);

	republic.religions = {"catholic"};
	republic.religionGroup = "christian";
	republic.cultureGroup = "latin";
	const auto& signoria = mapper.matchReform(republic);
	EXPECT_EQ("signoria_reform", signoria->reform);
	EXPECT_EQ(15, signoria->mercantilism);
	EXPECT_FALSE(signoria->government);
}

TEST(Mappers_ReformMapperTests, noMatchGivesNothing)
{
	auto input = sampleMap();
	const mappers::ReformMapper mapper(input);

	auto tribe = monarchy("despotic");
	tribe.government = "tribal";
	EXPECT_FALSE(mapper.matchReform(tribe));
}

TEST(Mappers_ReformMapperTests, authorityComesFromCrownOrTribalAuthority)
{
	EXPECT_EQ("absolute", mappers::determineAuthority({"crown_authority_3"}));
	EXPECT_EQ("absolute", mappers::determineAuthority({"tribal_authority_3"}));
	EXPECT_EQ("aristocratic", mappers::determineAuthority({"crown_authority_0"}));
	EXPECT_EQ("aristocratic", mappers::determineAuthority({"tribal_authority_0"}));
	EXPECT_EQ("despotic", mappers::determineAuthority({"crown_authority_2"}));
	EXPECT_EQ("despotic", mappers::determineAuthority({}));
}
