#include "../../CK3ToEU4/Source/EU4World/Diplomacy/Diplomacy.h"
#include "gtest/gtest.h"
#include <sstream>

TEST(EU4World_DiplomacyTests, vanillaAgreementsBetweenGivenTagsAreImported)
{
	std::stringstream input;
	input << "vassal = { first = ETH second = DAM start_date = 1444.1.1 end_date = 1670.1.1 }\n";
	input << "guarantee = { first = TUN second = FZA start_date = 1444.1.1 end_date = 1558.1.1 }\n";
	EU4::Diplomacy diplomacy;
	diplomacy.importVanillaAgreements(input, {"ETH", "DAM", "FZA"}, date(1444, 11, 11));

	ASSERT_EQ(1, diplomacy.getAgreements().size());
	EXPECT_EQ("vassal", diplomacy.getAgreements()[0]->getType());
	EXPECT_EQ("ETH", diplomacy.getAgreements()[0]->getFirst());
	EXPECT_EQ("DAM", diplomacy.getAgreements()[0]->getSecond());
}

TEST(EU4World_DiplomacyTests, vanillaAgreementsNotInForceAtGameStartAreSkipped)
{
	std::stringstream input;
	input << "vassal = { first = ETH second = DAM start_date = 1300.1.1 end_date = 1400.1.1 }\n";
	input << "vassal = { first = ETH second = BTI start_date = 1520.1.1 end_date = 1620.1.1 }\n";
	EU4::Diplomacy diplomacy;
	diplomacy.importVanillaAgreements(input, {"ETH", "DAM", "BTI"}, date(1444, 11, 11));

	EXPECT_TRUE(diplomacy.getAgreements().empty());
}

TEST(EU4World_DiplomacyTests, vanillaAgreementsHoldFromConversionDate)
{
	std::stringstream input;
	input << "vassal = { first = ETH second = DAM start_date = 1444.1.1 end_date = 1670.1.1 }\n";
	EU4::Diplomacy diplomacy;
	diplomacy.importVanillaAgreements(input, {"ETH", "DAM"}, date(1326, 1, 12));

	ASSERT_EQ(1, diplomacy.getAgreements().size());
	EXPECT_TRUE(diplomacy.getAgreements()[0]->getSubjectType().empty());
	EXPECT_EQ(date(1326, 1, 12), diplomacy.getAgreements()[0]->getStartDate());
}
