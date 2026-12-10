#include "../../CK3ToEU4/Source/EU4World/Country/MonarchNames.h"
#include "gtest/gtest.h"

TEST(EU4World_MonarchNamesTests, namesAndRegnalsCanBeLoaded)
{
	std::stringstream input;
	input << "\"Louis #0\" = 10\n";
	input << "\"Jeanne #1\" = -1\n";
	const EU4::MonarchNames names(input);

	EXPECT_EQ(std::pair(0, 10), names.getMonarchNames().at("Louis"));
	EXPECT_EQ(std::pair(1, -1), names.getMonarchNames().at("Jeanne"));
}

TEST(EU4World_MonarchNamesTests, win1252NamesAreConvertedToUTF8)
{
	std::stringstream input;
	input << "\"R\xFC" << "diger #0\" = 0\n"; // Rüdiger as vanilla eu4 has it, in win1252
	const EU4::MonarchNames names(input);

	EXPECT_TRUE(
		 names.getMonarchNames().contains("R\xC3\xBC"
													 "diger"));
}

TEST(EU4World_MonarchNamesTests, utf8NamesAreLeftAlone)
{
	std::stringstream input;
	input << "\"R\xC3\xBC" << "diger #0\" = 0\n"; // Rüdiger as our blankMod has it, in utf8
	const EU4::MonarchNames names(input);

	EXPECT_TRUE(
		 names.getMonarchNames().contains("R\xC3\xBC"
													 "diger"));
}
