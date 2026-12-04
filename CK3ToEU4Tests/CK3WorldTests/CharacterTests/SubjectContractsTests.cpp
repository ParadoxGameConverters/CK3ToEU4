#include "../../CK3ToEU4/Source/CK3World/Characters/Character.h"
#include "../../CK3ToEU4/Source/CK3World/Characters/Characters.h"
#include "../../CK3ToEU4/Source/CK3World/Characters/SubjectContracts.h"
#include "gtest/gtest.h"
#include <sstream>

TEST(CK3World_SubjectContractsTests, SubjectContractsDefaultToEmpty)
{
	std::stringstream input;
	const CK3::SubjectContracts subjectContracts(input);

	EXPECT_TRUE(subjectContracts.getTributaries().empty());
}

TEST(CK3World_SubjectContractsTests, OnlyTributaryContractsAreLoaded)
{
	std::stringstream input;
	input << "database={\n";
	input << "	301989888={\n"; // regular vassal, ignored
	input << "		vassal=17010551\n";
	input << "		liege=17003485\n";
	input << "		date=1320.5.6\n";
	input << "		levels={ 12 0=2 1=2 }\n";
	input << "		contract_group=feudal_vassal\n";
	input << "	}\n";
	input << "	335553889={\n";
	input << "		vassal=17001713\n";
	input << "		liege=84070924\n";
	input << "		date=1.1.1\n";
	input << "		levels={ 4 0=1 }\n";
	input << "		contract_group=tributary_merchant\n";
	input << "	}\n";
	input << "	335553890={\n";
	input << "		vassal=500\n";
	input << "		liege=600\n";
	input << "		contract_group=tributary_mandala\n";
	input << "	}\n";
	input << "	335553891=none\n";
	input << "}\n";
	const CK3::SubjectContracts subjectContracts(input);

	const std::map<long long, long long> expectedTributaries = {{17001713, 84070924}, {500, 600}};
	EXPECT_EQ(expectedTributaries, subjectContracts.getTributaries());
}

TEST(CK3World_SubjectContractsTests, BrokenTributaryContractsAreSkipped)
{
	std::stringstream input;
	input << "database={\n";
	input << "	1={ liege=600 contract_group=tributary_nomadic }\n";				 // no tributary
	input << "	2={ vassal=500 contract_group=tributary_nomadic }\n";				 // no suzerain
	input << "	3={ vassal=500 liege=500 contract_group=tributary_nomadic }\n"; // own suzerain
	input << "	4={ vassal=700 liege=800 contract_group=tributary_nomadic }\n";
	input << "	5={ vassal=700 liege=900 contract_group=tributary_settled }\n"; // second suzerain, first one stays
	input << "}\n";
	const CK3::SubjectContracts subjectContracts(input);

	const std::map<long long, long long> expectedTributaries = {{700, 800}};
	EXPECT_EQ(expectedTributaries, subjectContracts.getTributaries());
}

TEST(CK3World_SubjectContractsTests, TributariesAreLinkedToTheirSuzerains)
{
	std::stringstream charactersInput;
	charactersInput << "1={first_name=\"tributary\"}\n";
	charactersInput << "2={first_name=\"suzerain\"}\n";
	charactersInput << "3={first_name=\"bystander\"}\n";
	CK3::Characters characters;
	characters.loadCharacters(charactersInput);

	std::stringstream contractsInput;
	contractsInput << "database={\n";
	contractsInput << "	10={ vassal=1 liege=2 contract_group=tributary_merchant }\n";
	contractsInput << "	11={ vassal=99 liege=2 contract_group=tributary_merchant }\n"; // tributary without a character
	contractsInput << "}\n";
	const CK3::SubjectContracts subjectContracts(contractsInput);

	characters.importTributaries(subjectContracts);
	characters.linkCharacters();

	const auto& tributary = characters.getCharacters().at(1);
	ASSERT_TRUE(tributary->getSuzerain());
	EXPECT_EQ(2, tributary->getSuzerain()->first);
	EXPECT_EQ("suzerain", tributary->getSuzerain()->second->getName());
	EXPECT_FALSE(characters.getCharacters().at(2)->getSuzerain());
	EXPECT_FALSE(characters.getCharacters().at(3)->getSuzerain());
}

TEST(CK3World_SubjectContractsTests, ObedienceTargetIsNotATributaryContract)
{
	std::stringstream input;
	input << "1={first_name=\"nomad\" alive_data={ obedience_target=2 } obedience_target=2}\n";
	input << "2={first_name=\"khan\"}\n";
	CK3::Characters characters;
	characters.loadCharacters(input);
	characters.linkCharacters();

	EXPECT_FALSE(characters.getCharacters().at(1)->getSuzerain());
}
