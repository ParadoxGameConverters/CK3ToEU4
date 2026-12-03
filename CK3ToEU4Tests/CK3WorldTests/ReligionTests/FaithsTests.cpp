#include "../../CK3ToEU4/Source/CK3World/Religions/Faith.h"
#include "../../CK3ToEU4/Source/CK3World/Religions/Faiths.h"
#include "../../CK3ToEU4/Source/CK3World/Religions/Religion.h"
#include "../../CK3ToEU4/Source/CK3World/Religions/Religions.h"
#include "../../CK3ToEU4/Source/CK3World/Titles/Titles.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>
#include <sstream>

TEST(CK3World_FaithsTests, FaithsDefaultToEmpty)
{
	std::stringstream input;
	const CK3::Faiths faiths(input);

	ASSERT_TRUE(faiths.getFaiths().empty());
}

TEST(CK3World_FaithsTests, FaithsCanBeLoaded)
{
	std::stringstream input;
	input << "13={tag=\"old_bon\"}\n";
	input << "15={tag=\"theravada\"}\n";

	const CK3::Faiths faiths(input);
	const auto& h1 = faiths.getFaiths().find(13);
	const auto& h2 = faiths.getFaiths().find(15);

	ASSERT_EQ("old_bon", h1->second->getName());
	ASSERT_EQ("theravada", h2->second->getName());
}

TEST(CK3World_FaithsTests, religionCanBeLinked)
{
	std::stringstream input;
	input << "13={tag=\"old_bon\"\n religion = 1}\n";
	input << "15={tag=\"theravada\"\n religion = 2}\n";
	CK3::Faiths faiths(input);

	std::stringstream input2;
	input2 << "1 = { tag=\"bon_religion\"}\n";
	input2 << "2 = { tag=\"buddhism_religion\"}\n";
	const CK3::Religions religions(input2);
	const CK3::Titles titles;
	faiths.linkReligions(religions, titles);

	const auto& f13 = faiths.getFaiths().find(13);
	const auto& f15 = faiths.getFaiths().find(15);

	ASSERT_EQ("bon_religion", f13->second->getReligion().second->getName());
	ASSERT_EQ("buddhism_religion", f15->second->getReligion().second->getName());
}

TEST(CK3World_FaithsTests, linkingMissingReligionWarnsAndLeavesReligionUnlinked)
{
	std::stringstream input;
	input << "13={tag=\"old_bon\"\n religion = 1}\n";
	input << "15={tag=\"theravada\"\n religion = 2}\n"; // religion 2 does not exist
	CK3::Faiths faiths(input);

	std::stringstream input2;
	input2 << "1 = { tag=\"bon_religion\"}\n";
	const CK3::Religions religions(input2);
	const CK3::Titles titles;

	std::stringstream log;
	auto* const stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	faiths.linkReligions(religions, titles);
	std::cout.rdbuf(stdOutBuf);

	EXPECT_EQ("bon_religion", faiths.getFaiths().find(13)->second->getReligion().second->getName());
	EXPECT_FALSE(faiths.getFaiths().find(15)->second->getReligion().second);
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Faith theravada has religion 2 which has no definition!"));
}

TEST(CK3World_FaithsTests, ck3_120FaithDatabaseCanBeLoaded)
{
	std::stringstream input;
	input << "database = {\n";
	input << "  14 = { faith_type=catholic religion=8 main_rite=0 tag=\"catholic\" religious_head=7 }\n";
	input << "}\n";

	const CK3::Faiths faiths(input);
	const auto& faith = faiths.getFaiths().find(14);

	ASSERT_EQ(1, faiths.getFaiths().size());
	ASSERT_EQ("catholic", faith->second->getName());
	ASSERT_EQ("catholic", faith->second->getTemplate());
	ASSERT_EQ(8, faith->second->getReligion().first);
	ASSERT_EQ("7", faith->second->getReligiousHead());
	ASSERT_FALSE(faith->second->getParentFaith());
}

TEST(CK3World_FaithsTests, ck3_120RitesCanBeLoaded)
{
	std::stringstream input;
	input << "database = {\n";
	input << "  0 = {\n";
	input << "    rite_type=roman_rite faith=14\n";
	input << "    data = {\n";
	input << "      tag=\"roman_rite\"\n";
	input << "      adjective=\"Roman Rite\"\n";
	input << "      tenets={ { tenet=tenet_dulia status=permitted } }\n"; // tenet popularity, not ours
	input << "      tenet=tenet_communion\n";
	input << "      doctrine=doctrine_monogamy\n";
	input << "    }\n";
	input << "  }\n";
	input << "}\n";

	const CK3::Faiths rites(input);
	const auto& rite = rites.getFaiths().find(0);

	ASSERT_EQ("roman_rite", rite->second->getName());
	ASSERT_EQ("roman_rite", rite->second->getTemplate());
	ASSERT_EQ("Roman Rite", rite->second->getCustomAdj());
	ASSERT_EQ(14, rite->second->getParentFaith()->first);
	ASSERT_EQ(std::vector<std::string>({"tenet_communion", "doctrine_monogamy"}), rite->second->getDoctrines());
}

TEST(CK3World_FaithsTests, ck3_120RitesInheritFromTheirFaith)
{
	std::stringstream input;
	input << "database = {\n";
	input << "  14 = { faith_type=catholic religion=8 tag=\"catholic\" religious_head=7 }\n";
	input << "  41 = { faith_type=norse_pagan religion=14 tag=\"norse_pagan\" icon=\"norse\" variables={ data={ { flag=has_been_reformed } } } }\n";
	input << "}\n";
	const CK3::Faiths faiths(input);

	std::stringstream input2;
	input2 << "database = {\n";
	input2 << "  0 = { rite_type=roman_rite faith=14 data={ tag=\"roman_rite\" religious_head=4294967295 } }\n";
	input2 << "  100 = { rite_type=norse_pagan faith=41 data={ tag=\"norse_pagan\" } }\n";
	input2 << "  150 = { faith=14 data={ tag=\"dynamic_rite_151\" } }\n"; // dynamic rites have no rite_type
	input2 << "}\n";
	CK3::Faiths rites(input2);
	rites.linkParentFaiths(faiths);

	const auto& roman = rites.getFaiths().find(0)->second;
	const auto& norse = rites.getFaiths().find(100)->second;
	const auto& dynamic = rites.getFaiths().find(150)->second;

	ASSERT_EQ("catholic", roman->getParentFaith()->second->getName());
	ASSERT_EQ(8, roman->getReligion().first);
	ASSERT_EQ("7", roman->getReligiousHead());
	ASSERT_FALSE(roman->getReformedFlag());
	ASSERT_EQ(14, norse->getReligion().first);
	ASSERT_TRUE(norse->getReformedFlag());
	ASSERT_EQ("norse", norse->getIconPath());
	ASSERT_EQ("catholic", dynamic->getTemplate());
}

TEST(CK3World_FaithsTests, ck3_120RiteWithMissingFaithWarns)
{
	std::stringstream input;
	input << "database = { 14 = { faith_type=catholic religion=8 tag=\"catholic\" } }\n";
	const CK3::Faiths faiths(input);

	std::stringstream input2;
	input2 << "database = { 3 = { rite_type=modded_rite faith=99 data={ tag=\"modded_rite\" } } }\n"; // faith 99 does not exist
	CK3::Faiths rites(input2);

	std::stringstream log;
	auto* const stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	rites.linkParentFaiths(faiths);
	std::cout.rdbuf(stdOutBuf);

	EXPECT_EQ("modded_rite", rites.getFaiths().find(3)->second->getName());
	EXPECT_FALSE(rites.getFaiths().find(3)->second->getParentFaith()->second);
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Rite modded_rite has faith 99 which has no definition!"));
}
