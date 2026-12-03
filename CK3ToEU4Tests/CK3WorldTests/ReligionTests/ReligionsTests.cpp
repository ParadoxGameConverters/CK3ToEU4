#include "../../CK3ToEU4/Source/CK3World/Religions/Faith.h"
#include "../../CK3ToEU4/Source/CK3World/Religions/Religion.h"
#include "../../CK3ToEU4/Source/CK3World/Religions/Religions.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>
#include <sstream>

TEST(CK3World_ReligionsTests, ReligionsDefaultToEmpty)
{
	std::stringstream input;
	const CK3::Religions religions(input);

	ASSERT_TRUE(religions.getReligions().empty());
}

TEST(CK3World_ReligionsTests, BundledReligionsCanBeLoaded)
{
	std::stringstream input;
	input << "religions={\n";
	input << "\t13={tag=\"bon_religion\"}\n";
	input << "\t15={tag=\"buddhism_religion\"}\n";
	input << "}";

	const CK3::Religions religions(input);
	const auto& d1 = religions.getReligions().find(13);
	const auto& d2 = religions.getReligions().find(15);

	ASSERT_EQ(2, religions.getReligions().size());
	ASSERT_EQ("bon_religion", d1->second->getName());
	ASSERT_EQ("buddhism_religion", d2->second->getName());
}

TEST(CK3World_ReligionsTests, UnBundledReligionsCanBeLoaded)
{
	std::stringstream input;
	input << "13={tag=\"bon_religion\"}\n";
	input << "15={tag=\"buddhism_religion\"}\n";

	const CK3::Religions religions(input);
	const auto& d1 = religions.getReligions().find(13);
	const auto& d2 = religions.getReligions().find(15);

	ASSERT_EQ(2, religions.getReligions().size());
	ASSERT_EQ("bon_religion", d1->second->getName());
	ASSERT_EQ("buddhism_religion", d2->second->getName());
}

TEST(CK3World_ReligionsTests, faithsCanBeLinked)
{
	std::stringstream input;
	input << "13={tag=\"old_bon\"}\n";
	input << "15={tag=\"theravada\"}\n";
	const CK3::Faiths faiths(input);

	std::stringstream input2;
	input2 << "1 = { tag=\"bon_religion\"\n faiths = { 15 } }\n";
	input2 << "2 = { tag=\"buddhism_religion\"\n faiths = { 13 15 } }\n";
	CK3::Religions religions(input2);
	religions.linkFaiths(faiths);

	const auto& r1 = religions.getReligions().find(1);
	const auto& r2 = religions.getReligions().find(2);

	const auto& r1Faiths = r1->second->getFaiths();
	const auto& r2Faiths = r2->second->getFaiths();

	ASSERT_EQ(1, r1Faiths.size());
	ASSERT_EQ("theravada", r1Faiths.find(15)->second->getName());
	ASSERT_EQ(2, r2Faiths.size());
	ASSERT_EQ("theravada", r2Faiths.find(15)->second->getName());
	ASSERT_EQ("old_bon", r2Faiths.find(13)->second->getName());
}

TEST(CK3World_ReligionsTests, linkingMissingFaithWarnsAndDropsFaith)
{
	std::stringstream input;
	input << "13={tag=\"old_bon\"}\n";
	const CK3::Faiths faiths(input);

	std::stringstream input2;
	input2 << "1 = { tag=\"bon_religion\"\n faiths = { 13 } }\n";
	input2 << "2 = { tag=\"buddhism_religion\"\n faiths = { 13 15 } }\n"; // faith 15 does not exist
	CK3::Religions religions(input2);

	std::stringstream log;
	auto* const stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	religions.linkFaiths(faiths);
	std::cout.rdbuf(stdOutBuf);

	const auto& r2Faiths = religions.getReligions().find(2)->second->getFaiths();
	EXPECT_EQ(1, r2Faiths.size());
	EXPECT_EQ("old_bon", r2Faiths.find(13)->second->getName());
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Religion buddhism_religion has faith 15 which has no definition! Dropping it."));
}
