#include "../CK3ToEU4/Source/Configuration/Configuration.h"
#include "gtest/gtest.h"
#include <sstream>

TEST(CK3ToEU4_ConfigurationTests, EU4PathDefaultsBlank)
{
	std::stringstream input("");
	const Configuration testConfiguration(input);

	EXPECT_TRUE(testConfiguration.getEU4Path().empty());
}

TEST(CK3ToEU4_ConfigurationTests, EU4PathCanBeSet)
{
	std::stringstream input;
	input << "EU4directory = \"C:/EU4Path\"";
	const Configuration testConfiguration(input);

	ASSERT_EQ(testConfiguration.getEU4Path(), "C:/EU4Path");
}

TEST(CK3ToEU4_ConfigurationTests, CK3PathDefaultsBlank)
{
	std::stringstream input("");
	const Configuration testConfiguration(input);

	EXPECT_TRUE(testConfiguration.getCK3Path().empty());
}

TEST(CK3ToEU4_ConfigurationTests, CK3PathCanBeSet)
{
	std::stringstream input;
	input << "CK3directory = \"C:/CK3Path\"";
	const Configuration testConfiguration(input);

	ASSERT_EQ(testConfiguration.getCK3Path(), "C:/CK3Path");
}

TEST(CK3ToEU4_ConfigurationTests, CK3DocPathDefaultsBlank)
{
	std::stringstream input("");
	const Configuration testConfiguration(input);

	EXPECT_TRUE(testConfiguration.getCK3DocPath().empty());
}

TEST(CK3ToEU4_ConfigurationTests, CK3DocPathCanBeSet)
{
	std::stringstream input;
	input << "CK3DocDirectory = \"C:/CK3Path/Documents\"";
	const Configuration testConfiguration(input);

	ASSERT_EQ(testConfiguration.getCK3DocPath(), "C:/CK3Path/Documents");
}

TEST(CK3ToEU4_ConfigurationTests, SaveGamePathDefaultsBlank)
{
	std::stringstream input("");
	const Configuration testConfiguration(input);

	EXPECT_TRUE(testConfiguration.getSaveGamePath().empty());
}

TEST(CK3ToEU4_ConfigurationTests, SaveGamePathCanBeSet)
{
	std::stringstream input;
	input << "SaveGame = \"C:/CK3Path/save games/autosave.ck3\"";
	const Configuration testConfiguration(input);

	ASSERT_EQ(testConfiguration.getSaveGamePath(), "C:/CK3Path/save games/autosave.ck3");
}

TEST(CK3ToEU4_ConfigurationTests, SaveGamePathWithCyrillicIsReadAsUTF8)
{
	std::stringstream input;
	input << "SaveGame = \"C:/Users/\xD0\xA4\xD1\x91\xD0\xB4\xD0\xBE\xD1\x80/save games/autosave.ck3\""; // Фёдор
	const Configuration testConfiguration(input);

	ASSERT_EQ(testConfiguration.getSaveGamePath(), std::filesystem::path(u8"C:/Users/\u0424\u0451\u0434\u043E\u0440/save games/autosave.ck3"));
}

TEST(CK3ToEU4_ConfigurationTests, OutputNameDefaultsToSaveGameWithNoOutputName)
{
	std::stringstream input;
	input << "SaveGame = \"C:/CK3Path/save games/autosave.ck3\"";

	const Configuration testConfiguration(input);

	ASSERT_EQ(testConfiguration.getOutputName().string(), "autosave");
}

TEST(CK3ToEU4_ConfigurationTests, OutputNameResistantToMixedSlashes)
{
	std::stringstream input;
	input << "SaveGame = \"C:\\CK3Path/save games/autosave.ck3\"";
	const Configuration testConfiguration(input);

	ASSERT_EQ(testConfiguration.getOutputName().string(), "autosave");
}

TEST(CK3ToEU4_ConfigurationTests, OutputNameReplacesSpacesAndMinuses)
{
	std::stringstream input;
	input << "SaveGame = \"C:/CK3Path/save games/autosav - - . second e.ck3\"";

	const Configuration testConfiguration(input);

	ASSERT_EQ(testConfiguration.getOutputName().string(), "autosav_____._second_e");
}

TEST(CK3ToEU4_ConfigurationTests, OutputNameDefaultsToSaveGame)
{
	std::stringstream input;
	input << "output_name = \"\"\n";
	input << "SaveGame = \"C:/CK3Path/save games/autosave.ck3\"";

	const Configuration testConfiguration(input);

	ASSERT_EQ(testConfiguration.getOutputName().string(), "autosave");
}

TEST(CK3ToEU4_ConfigurationTests, OutputNameCanBeSet)
{
	std::stringstream input;
	input << "output_name = \"override\"\n";
	input << "SaveGame = \"C:\\CK3Path\\save games\\autosave.ck3\"";

	const Configuration testConfiguration(input);

	ASSERT_EQ(testConfiguration.getOutputName().string(), "override");
}

TEST(CK3ToEU4_ConfigurationTests, AfricaIsLeftAloneByDefault)
{
	std::stringstream input("");
	const Configuration testConfiguration(input);

	EXPECT_EQ(Configuration::AFRICA::LEAVE_AFRICA, testConfiguration.getAfrica());
}

TEST(CK3ToEU4_ConfigurationTests, AfricaCanBeSet)
{
	std::stringstream input;
	input << "africa = \"3\"";
	const Configuration testConfiguration(input);

	EXPECT_EQ(Configuration::AFRICA::VANILLIZE, testConfiguration.getAfrica());
}

TEST(CK3ToEU4_ConfigurationTests, CelestialEmperorDefaultsToBeijing)
{
	std::stringstream input("");
	const Configuration testConfiguration(input);

	EXPECT_EQ(Configuration::CELESTIAL::BEIJING, testConfiguration.getCelestial());
}

TEST(CK3ToEU4_ConfigurationTests, CelestialEmperorCanBeSet)
{
	std::stringstream input;
	input << "celestial_emperor = \"3\"";
	const Configuration testConfiguration(input);

	EXPECT_EQ(Configuration::CELESTIAL::CANTON, testConfiguration.getCelestial());
}
