#include "../CK3ToEU4/Source/CK3World/CoatsOfArms/CoatOfArms.h"
#include "../CK3ToEU4/Source/EU4World/FlagFoundry/FlagCrafter.h"
#include "../CK3ToEU4/Source/EU4World/FlagFoundry/Warehouse.h"
#include "Magick++.h"
#include "gtest/gtest.h"
#include <cmath>
#include <fstream>

namespace
{
std::array<int, 3> pixelAt(const Magick::Image& image, const size_t x, const size_t y)
{
	const Magick::ColorRGB color = image.pixelColor(static_cast<ssize_t>(x), static_cast<ssize_t>(y));
	return {static_cast<int>(std::lround(color.red() * 255.0)),
		 static_cast<int>(std::lround(color.green() * 255.0)),
		 static_cast<int>(std::lround(color.blue() * 255.0))};
}
} // namespace

TEST(EU4World_FlagCrafterTests, emblemOverlayOnPattern)
{
	const auto warehouse = std::make_shared<EU4::Warehouse>();
	warehouse->loadImageFolders({"FlagFoundry"});
	EU4::FlagCrafter flagCrafter;
	flagCrafter.loadWarehouse(warehouse);

	std::stringstream input;
	input << "pattern = pattern_solid.dds\n";
	input << "color1 = { 94 193 11 }\n";
	input << "color2 = { 12 45 89 }\n"; // This is typical PDX erroneous input; color2 does not apply to solid patterns
	input << "colored_emblem = {\n";
	input << "texture = texture_solid.dds\n";
	input << "color1 = { 250 99 243 }\n";
	input << "}\n";
	const CK3::CoatOfArms coa(input, 79);

	auto flagCrafterTest = flagCrafter.craftFlagFromCoA(coa);
	flagCrafterTest.write("flagCrafterTest1.dds");

	const Magick::Image test("flagCrafterTest1.dds");
	const Magick::Image orig("FlagFoundry/flagtest1.dds");

	ASSERT_TRUE(orig.compare(test));
}

TEST(EU4World_FlagCrafterTests, bc7PatternIsReadLikeAnyOtherPattern)
{
	const auto warehouse = std::make_shared<EU4::Warehouse>();
	warehouse->loadImageFolders({"FlagFoundry"});
	EU4::FlagCrafter flagCrafter;
	flagCrafter.loadWarehouse(warehouse);

	// pattern_solid_bc7.dds is the same solid red as pattern_solid.dds, but BC7 compressed (DX10 header), as modern mods ship them.
	std::stringstream input;
	input << "pattern = pattern_solid_bc7.dds\n";
	input << "color1 = { 94 193 11 }\n";
	input << "color2 = { 12 45 89 }\n";
	input << "colored_emblem = {\n";
	input << "texture = texture_solid.dds\n";
	input << "color1 = { 250 99 243 }\n";
	input << "}\n";
	const CK3::CoatOfArms coa(input, 79);

	auto flagCrafterTest = flagCrafter.craftFlagFromCoA(coa);
	flagCrafterTest.write("flagCrafterTestBC7.dds");

	const Magick::Image test("flagCrafterTestBC7.dds");
	const Magick::Image orig("FlagFoundry/flagtest1.dds"); // Same flag as from the uncompressed pattern, not a black fallback.

	ASSERT_TRUE(orig.compare(test));
}

TEST(EU4World_FlagCrafterTests, multicolorEmblemsOverlayOnMulticolorPattern)
{
	const auto warehouse = std::make_shared<EU4::Warehouse>();
	warehouse->loadImageFolders({"FlagFoundry"});
	EU4::FlagCrafter flagCrafter;
	flagCrafter.loadWarehouse(warehouse);

	std::stringstream input;
	input << "pattern = pattern_tricolor.dds\n";
	input << "color1 = { 94 193 11 }\n";
	input << "color2 = { 12 45 89 }\n";
	input << "color3 = { 12 180 135 }\n";
	input << "colored_emblem = {\n";
	input << "texture = texture_tricolor.dds\n";
	input << "color1 = { 250 99 243 }\n";
	input << "color2 = { 0 199 245 }\n";
	input << "color3 = { 150 99 143 }\n";
	input << "}\n";
	const CK3::CoatOfArms coa(input, 79);

	auto flagCrafterTest = flagCrafter.craftFlagFromCoA(coa);
	flagCrafterTest.write("flagCrafterTest2.dds");

	const Magick::Image test("flagCrafterTest2.dds");
	const Magick::Image orig("FlagFoundry/flagtest2.dds");

	ASSERT_TRUE(orig.compare(test));
}

TEST(EU4World_FlagCrafterTests, emblemInstanceStretchingAndPositioning)
{
	laFabricaDeColor.clear();
	laFabricaDeColor.addNamedColor("white", commonItems::Color(std::array<int, 3>{255, 255, 255}));
	laFabricaDeColor.addNamedColor("red", commonItems::Color(std::array<int, 3>{255, 0, 0}));

	const auto warehouse = std::make_shared<EU4::Warehouse>();
	warehouse->loadImageFolders({"FlagFoundry"});
	EU4::FlagCrafter flagCrafter;
	flagCrafter.loadWarehouse(warehouse);

	std::ifstream input("FlagFoundry/magyar_flag.txt");
	const CK3::CoatOfArms coa(input, 79);

	auto flagCrafterTest = flagCrafter.craftFlagFromCoA(coa);
	flagCrafterTest.write("flagCrafterTest7.dds");

	const Magick::Image test("flagCrafterTest7.dds");
	const Magick::Image orig("FlagFoundry/flagtest7.dds");

	laFabricaDeColor.clear();
	ASSERT_TRUE(orig.compare(test));
}

TEST(EU4World_FlagCrafterTests, emblemInstancePositioningRotationAndScaling)
{
	const auto warehouse = std::make_shared<EU4::Warehouse>();
	warehouse->loadImageFolders({"FlagFoundry"});
	EU4::FlagCrafter flagCrafter;
	flagCrafter.loadWarehouse(warehouse);

	std::stringstream input;
	input << "pattern = pattern_tricolor.dds\n";
	input << "color1 = { 94 193 11 }\n";
	input << "color2 = { 12 45 89 }\n";
	input << "color3 = { 12 180 135 }\n";
	input << "colored_emblem = {\n";
	input << "texture = texture_tricolor.dds\n";
	input << "color1 = { 250 99 100 }\n";
	input << "color2 = { 100 199 245 }\n";
	input << "color3 = { 150 99 143 }\n";
	input << "instance = {\n";
	input << "position = { 0.25 0.25 }\n";
	input << "rotation = 0\n";
	input << "scale = { 0.5 0.5 }\n";
	input << "}\n";
	input << "instance = {\n";
	input << "position = { 0.75 0.25 }\n";
	input << "rotation = 0\n";
	input << "scale = { 0.5 0.5 }\n";
	input << "}\n";
	input << "instance = {\n";
	input << "position = { 0.25 0.75 }\n";
	input << "rotation = 0\n";
	input << "scale = { 0.5 0.5 }\n";
	input << "}\n";
	input << "instance = {\n";
	input << "position = { 0.75 0.75 }\n";
	input << "rotation = 45\n";
	input << "scale = { 0.5 0.5 }\n";
	input << "}\n";
	input << "}\n";
	const CK3::CoatOfArms coa(input, 79);

	auto flagCrafterTest = flagCrafter.craftFlagFromCoA(coa);
	flagCrafterTest.write("flagCrafterTest3.dds");

	const Magick::Image test("flagCrafterTest3.dds");
	const Magick::Image orig("FlagFoundry/flagtest3.dds");

	ASSERT_TRUE(orig.compare(test));
}

TEST(EU4World_FlagCrafterTests, subcoatPositioningRotationAndScaling)
{
	laFabricaDeColor.clear();
	laFabricaDeColor.addNamedColor("white", commonItems::Color(std::array<int, 3>{255, 255, 255}));
	laFabricaDeColor.addNamedColor("blue", commonItems::Color(std::array<int, 3>{0, 0, 255}));
	laFabricaDeColor.addNamedColor("red", commonItems::Color(std::array<int, 3>{255, 0, 0}));
	laFabricaDeColor.addNamedColor("yellow", commonItems::Color(std::array<int, 3>{255, 255, 0}));

	const auto warehouse = std::make_shared<EU4::Warehouse>();
	warehouse->loadImageFolders({"FlagFoundry"});
	EU4::FlagCrafter flagCrafter;
	flagCrafter.loadWarehouse(warehouse);

	std::ifstream input("FlagFoundry/flag.txt");
	const CK3::CoatOfArms coa(input, 79);

	auto flagCrafterTest = flagCrafter.craftFlagFromCoA(coa);
	flagCrafterTest.write("flagCrafterTest4.dds");

	const Magick::Image test("flagCrafterTest4.dds");
	const Magick::Image orig("FlagFoundry/flagtest4.dds");

	laFabricaDeColor.clear();
	ASSERT_TRUE(orig.compare(test));
}

TEST(EU4World_FlagCrafterTests, simpleMaskTest)
{
	const auto warehouse = std::make_shared<EU4::Warehouse>();
	warehouse->loadImageFolders({"FlagFoundry"});
	EU4::FlagCrafter flagCrafter;
	flagCrafter.loadWarehouse(warehouse);

	std::stringstream input;
	input << "pattern = pattern_split.dds\n";
	input << "color1 = { 200 100 100 }\n";
	input << "color2 = { 100 100 200 }\n";
	input << "colored_emblem = {\n";
	input << "texture = texture_solid.dds\n";
	input << "color1 = { 100 200 100 }\n";
	input << "mask = { 1 0 0 }\n";
	input << "}\n";
	const CK3::CoatOfArms coa(input, 79);

	auto flagCrafterTest = flagCrafter.craftFlagFromCoA(coa);
	flagCrafterTest.write("flagCrafterTest5.dds");

	const Magick::Image test("flagCrafterTest5.dds");
	const Magick::Image orig("FlagFoundry/flagtest5.dds");

	laFabricaDeColor.clear();
	ASSERT_TRUE(orig.compare(test));
}

TEST(EU4World_FlagCrafterTests, dodgeMaskTest)
{
	const auto warehouse = std::make_shared<EU4::Warehouse>();
	warehouse->loadImageFolders({"FlagFoundry"});
	EU4::FlagCrafter flagCrafter;
	flagCrafter.loadWarehouse(warehouse);

	std::stringstream input;
	input << "pattern = pattern_split.dds\n";
	input << "color1 = { 200 100 100 }\n";
	input << "color2 = { 100 100 200 }\n";
	input << "colored_emblem = {\n";
	input << "texture = texture_solid.dds\n";
	input << "color1 = { 100 200 100 }\n";
	input << "mask = { 0 2 0 }\n";
	input << "instance = {\n";
	input << "position = { 0.6 0.2 }\n";
	input << "rotation = -45\n";
	input << "scale = { 0.5 0.5 }\n";
	input << "}\n";
	input << "}\n";
	const CK3::CoatOfArms coa(input, 79);

	auto flagCrafterTest = flagCrafter.craftFlagFromCoA(coa);
	flagCrafterTest.write("flagCrafterTest6.dds");

	const Magick::Image test("flagCrafterTest6.dds");
	const Magick::Image orig("FlagFoundry/flagtest6.dds");

	laFabricaDeColor.clear();
	ASSERT_TRUE(orig.compare(test));
}

TEST(EU4World_FlagCrafterTests, almeriaTheFinalTestFromHell)
{
	laFabricaDeColor.clear();
	laFabricaDeColor.addNamedColor("white",
		 commonItems::Color(std::array<float, 3>{static_cast<float>(0.08), static_cast<float>(0.1), static_cast<float>(0.75)}));
	laFabricaDeColor.addNamedColor("blue", commonItems::Color(std::array<float, 3>{static_cast<float>(0.58), static_cast<float>(0.8), static_cast<float>(0.4)}));
	laFabricaDeColor.addNamedColor("red", commonItems::Color(std::array<float, 3>{static_cast<float>(0.02), static_cast<float>(0.8), static_cast<float>(0.45)}));
	laFabricaDeColor.addNamedColor("yellow",
		 commonItems::Color(std::array<float, 3>{static_cast<float>(0.1), static_cast<float>(0.75), static_cast<float>(0.75)}));
	laFabricaDeColor.addNamedColor("purple",
		 commonItems::Color(std::array<float, 3>{static_cast<float>(0.9), static_cast<float>(0.7), static_cast<float>(0.35)}));

	const auto warehouse = std::make_shared<EU4::Warehouse>();
	warehouse->loadImageFolders({"FlagFoundry"});
	EU4::FlagCrafter flagCrafter;
	flagCrafter.loadWarehouse(warehouse);

	std::ifstream input("FlagFoundry/almeriaTestFromHell.txt");
	const CK3::CoatOfArms coa(input, 79);

	auto flagCrafterTest = flagCrafter.craftFlagFromCoA(coa);
	flagCrafterTest.write("flagCrafterTest-almeria.dds");

	const Magick::Image test("flagCrafterTest-almeria.dds");
	const Magick::Image orig("FlagFoundry/flagtest-almeria.dds");

	laFabricaDeColor.clear();
	ASSERT_TRUE(orig.compare(test));
}


TEST(EU4World_FlagCrafterTests, deeperEmblemInstancesAreDrawnFirst)
{
	const auto warehouse = std::make_shared<EU4::Warehouse>();
	warehouse->loadImageFolders({"FlagFoundry"});
	EU4::FlagCrafter flagCrafter;
	flagCrafter.loadWarehouse(warehouse);

	// Green square is defined first, but it sits deeper, so CK3 draws it behind the magenta one.
	std::stringstream input;
	input << "pattern = pattern_solid.dds\n";
	input << "color1 = { 94 193 11 }\n";
	input << "colored_emblem = {\n";
	input << "texture = texture_solid2.dds\n";
	input << "color1 = { 0 200 0 }\n";
	input << "instance = { position = { 0.4 0.5 } scale = { 0.5 0.5 } depth = 1.01 }\n";
	input << "}\n";
	input << "colored_emblem = {\n";
	input << "texture = texture_solid2.dds\n";
	input << "color1 = { 200 0 200 }\n";
	input << "instance = { position = { 0.6 0.5 } scale = { 0.5 0.5 } }\n";
	input << "}\n";
	const CK3::CoatOfArms coa(input, 79);

	// This is the same flag with the magenta square simply defined last.
	std::stringstream input2;
	input2 << "pattern = pattern_solid.dds\n";
	input2 << "color1 = { 94 193 11 }\n";
	input2 << "colored_emblem = {\n";
	input2 << "texture = texture_solid2.dds\n";
	input2 << "color1 = { 0 200 0 }\n";
	input2 << "instance = { position = { 0.4 0.5 } scale = { 0.5 0.5 } }\n";
	input2 << "}\n";
	input2 << "colored_emblem = {\n";
	input2 << "texture = texture_solid2.dds\n";
	input2 << "color1 = { 200 0 200 }\n";
	input2 << "instance = { position = { 0.6 0.5 } scale = { 0.5 0.5 } }\n";
	input2 << "}\n";
	const CK3::CoatOfArms coa2(input2, 80);

	// And this one has the green square defined last, but deeper.
	std::stringstream input3;
	input3 << "pattern = pattern_solid.dds\n";
	input3 << "color1 = { 94 193 11 }\n";
	input3 << "colored_emblem = {\n";
	input3 << "texture = texture_solid2.dds\n";
	input3 << "color1 = { 200 0 200 }\n";
	input3 << "instance = { position = { 0.6 0.5 } scale = { 0.5 0.5 } }\n";
	input3 << "}\n";
	input3 << "colored_emblem = {\n";
	input3 << "texture = texture_solid2.dds\n";
	input3 << "color1 = { 0 200 0 }\n";
	input3 << "instance = { position = { 0.4 0.5 } scale = { 0.5 0.5 } depth = 1.01 }\n";
	input3 << "}\n";
	const CK3::CoatOfArms coa3(input3, 81);

	const auto deepGreenFirst = flagCrafter.craftFlagFromCoA(coa);
	const auto magentaLast = flagCrafter.craftFlagFromCoA(coa2);
	const auto deepGreenLast = flagCrafter.craftFlagFromCoA(coa3);

	ASSERT_TRUE(deepGreenFirst.compare(magentaLast));
	ASSERT_TRUE(deepGreenLast.compare(magentaLast));
	EXPECT_EQ(pixelAt(magentaLast, 64, 64), pixelAt(magentaLast, 90, 64)); // overlap is magenta
	EXPECT_NE(pixelAt(magentaLast, 64, 64), pixelAt(magentaLast, 38, 64)); // green shows only left of the overlap
}

TEST(EU4World_FlagCrafterTests, instancesOfOneEmblemAreDrawnInDepthOrder)
{
	const auto warehouse = std::make_shared<EU4::Warehouse>();
	warehouse->loadImageFolders({"FlagFoundry"});
	EU4::FlagCrafter flagCrafter;
	flagCrafter.loadWarehouse(warehouse);

	// The first, larger instance sits deeper, so the second, smaller one is drawn over it. In file order it would be hidden.
	std::stringstream input;
	input << "pattern = pattern_solid.dds\n";
	input << "color1 = { 94 193 11 }\n";
	input << "colored_emblem = {\n";
	input << "texture = texture_solid2.dds\n";
	input << "color1 = { 0 200 0 }\n";
	input << "instance = { position = { 0.5 0.5 } scale = { 0.8 0.8 } depth = 2.01 }\n";
	input << "instance = { position = { 0.5 0.5 } scale = { 0.2 0.2 } }\n";
	input << "}\n";
	input << "colored_emblem = {\n";
	input << "texture = texture_solid2.dds\n";
	input << "color1 = { 200 0 200 }\n";
	input << "instance = { position = { 0.5 0.5 } scale = { 0.5 0.5 } depth = 1.01 }\n";
	input << "}\n";
	const CK3::CoatOfArms coa(input, 79);

	const auto flag = flagCrafter.craftFlagFromCoA(coa);

	const auto green = pixelAt(flag, 64, 64);		// small green square on top
	const auto magenta = pixelAt(flag, 40, 64);	// magenta square in the middle
	const auto bigGreen = pixelAt(flag, 20, 64); // large green square at the back
	EXPECT_EQ(green, bigGreen);
	EXPECT_NE(green, magenta);
	EXPECT_GT(magenta[0], 150);
	EXPECT_GT(green[1], 150);
}

TEST(EU4World_FlagCrafterTests, deeperSubsAreDrawnFirst)
{
	const auto warehouse = std::make_shared<EU4::Warehouse>();
	warehouse->loadImageFolders({"FlagFoundry"});
	EU4::FlagCrafter flagCrafter;
	flagCrafter.loadWarehouse(warehouse);

	// The blue sub is defined second but sits deeper, so the red sub covers the overlap.
	std::stringstream input;
	input << "pattern = pattern_solid.dds\n";
	input << "color1 = { 94 193 11 }\n";
	input << "sub = {\n";
	input << "instance = { offset = { 0.0 0.0 } scale = { 0.6 0.6 } }\n";
	input << "pattern = pattern_solid.dds\n";
	input << "color1 = { 200 0 0 }\n";
	input << "}\n";
	input << "sub = {\n";
	input << "instance = { offset = { 0.4 0.4 } scale = { 0.6 0.6 } depth = 1.01 }\n";
	input << "pattern = pattern_solid.dds\n";
	input << "color1 = { 0 0 200 }\n";
	input << "}\n";
	const CK3::CoatOfArms coa(input, 79);

	const auto flag = flagCrafter.craftFlagFromCoA(coa);

	EXPECT_EQ(pixelAt(flag, 64, 64), pixelAt(flag, 20, 20)); // overlap is red
	EXPECT_EQ(pixelAt(flag, 110, 110), (std::array<int, 3>{0, 0, 200}));
}

TEST(EU4World_FlagCrafterTests, emblemsWithMissingTexturesAreNotDrawn)
{
	const auto warehouse = std::make_shared<EU4::Warehouse>();
	warehouse->loadImageFolders({"FlagFoundry"});
	EU4::FlagCrafter flagCrafter;
	flagCrafter.loadWarehouse(warehouse);

	std::stringstream input;
	input << "pattern = pattern_solid.dds\n";
	input << "color1 = { 94 193 11 }\n";
	input << "colored_emblem = {\n";
	input << "texture = nonexistent_texture.dds\n";
	input << "color1 = { 250 99 243 }\n";
	input << "}\n";
	input << "colored_emblem = {\n"; // no texture at all
	input << "color1 = { 250 99 243 }\n";
	input << "}\n";
	const CK3::CoatOfArms coa(input, 79);

	std::stringstream input2;
	input2 << "pattern = pattern_solid.dds\n";
	input2 << "color1 = { 94 193 11 }\n";
	const CK3::CoatOfArms plainCoa(input2, 80);

	const auto flag = flagCrafter.craftFlagFromCoA(coa);
	const auto plainFlag = flagCrafter.craftFlagFromCoA(plainCoa);

	ASSERT_TRUE(flag.compare(plainFlag)); // Just the green pattern, no black squares.
	EXPECT_EQ(pixelAt(flag, 64, 64), (std::array<int, 3>{94, 193, 11}));
}

TEST(EU4World_FlagCrafterTests, subsAreDrawnOverTheCoatsOwnEmblems)
{
	const auto warehouse = std::make_shared<EU4::Warehouse>();
	warehouse->loadImageFolders({"FlagFoundry"});
	EU4::FlagCrafter flagCrafter;
	flagCrafter.loadWarehouse(warehouse);

	// A full-size magenta emblem on the main coat, and a red sub in the upper left quarter. The sub is drawn last.
	std::stringstream input;
	input << "pattern = pattern_solid.dds\n";
	input << "color1 = { 94 193 11 }\n";
	input << "colored_emblem = {\n";
	input << "texture = texture_solid2.dds\n";
	input << "color1 = { 200 0 200 }\n";
	input << "}\n";
	input << "sub = {\n";
	input << "instance = { offset = { 0.0 0.0 } scale = { 0.5 0.5 } }\n";
	input << "pattern = pattern_solid.dds\n";
	input << "color1 = { 200 0 0 }\n";
	input << "}\n";
	const CK3::CoatOfArms coa(input, 79);

	const auto flag = flagCrafter.craftFlagFromCoA(coa);

	EXPECT_EQ(pixelAt(flag, 20, 20), (std::array<int, 3>{200, 0, 0}));	  // sub
	EXPECT_NE(pixelAt(flag, 100, 100), (std::array<int, 3>{94, 193, 11})); // emblem covers the pattern elsewhere
	EXPECT_GT(pixelAt(flag, 100, 100)[2], 150);
}

TEST(EU4World_FlagCrafterTests, texturedEmblemsAreDrawnWithTheirOwnColors)
{
	const auto warehouse = std::make_shared<EU4::Warehouse>();
	warehouse->loadImageFolders({"FlagFoundry"});
	EU4::FlagCrafter flagCrafter;
	flagCrafter.loadWarehouse(warehouse);

	// textured_emblems/texture_solid2.dds is a solid { 30 160 90 } square. Colors on a textured emblem do nothing.
	std::stringstream input;
	input << "pattern = pattern_solid.dds\n";
	input << "color1 = { 200 0 0 }\n";
	input << "textured_emblem = {\n";
	input << "texture = texture_solid2.dds\n";
	input << "color1 = { 250 99 243 }\n";
	input << "instance = { position = { 0.5 0.5 } scale = { 0.5 0.5 } }\n";
	input << "}\n";
	const CK3::CoatOfArms coa(input, 79);

	const auto flag = flagCrafter.craftFlagFromCoA(coa);

	EXPECT_EQ(pixelAt(flag, 64, 64), (std::array<int, 3>{30, 160, 90}));
	EXPECT_EQ(pixelAt(flag, 10, 10), (std::array<int, 3>{200, 0, 0}));
}

TEST(EU4World_FlagCrafterTests, maskShowsEmblemOnlyOverListedPatternColors)
{
	const auto warehouse = std::make_shared<EU4::Warehouse>();
	warehouse->loadImageFolders({"FlagFoundry"});
	EU4::FlagCrafter flagCrafter;
	flagCrafter.loadWarehouse(warehouse);

	// pattern_thirds.dds is color1 (red) on the left, color2 (yellow) in the middle and color3 (white) on the right.
	// A full-size emblem masked to color2 may show only in the middle third.
	std::stringstream input;
	input << "pattern = pattern_thirds.dds\n";
	input << "color1 = { 200 0 0 }\n";
	input << "color2 = { 0 200 0 }\n";
	input << "color3 = { 0 0 200 }\n";
	input << "colored_emblem = {\n";
	input << "texture = texture_solid2.dds\n";
	input << "color1 = { 200 200 200 }\n";
	input << "mask = { 2 }\n";
	input << "}\n";
	const CK3::CoatOfArms coa(input, 79);

	const auto flag = flagCrafter.craftFlagFromCoA(coa);

	EXPECT_EQ(pixelAt(flag, 21, 64), (std::array<int, 3>{200, 0, 0}));
	EXPECT_GT(pixelAt(flag, 64, 64)[0], 190); // emblem
	EXPECT_GT(pixelAt(flag, 64, 64)[2], 190);
	EXPECT_EQ(pixelAt(flag, 107, 64), (std::array<int, 3>{0, 0, 200})); // White pattern areas are not color2.
}

TEST(EU4World_FlagCrafterTests, maskCanListSeveralPatternColors)
{
	const auto warehouse = std::make_shared<EU4::Warehouse>();
	warehouse->loadImageFolders({"FlagFoundry"});
	EU4::FlagCrafter flagCrafter;
	flagCrafter.loadWarehouse(warehouse);

	std::stringstream input;
	input << "pattern = pattern_thirds.dds\n";
	input << "color1 = { 200 0 0 }\n";
	input << "color2 = { 0 200 0 }\n";
	input << "color3 = { 0 0 200 }\n";
	input << "colored_emblem = {\n";
	input << "texture = texture_solid2.dds\n";
	input << "color1 = { 200 200 200 }\n";
	input << "mask = { 1 3 }\n";
	input << "}\n";
	const CK3::CoatOfArms coa(input, 79);

	const auto flag = flagCrafter.craftFlagFromCoA(coa);

	EXPECT_GT(pixelAt(flag, 21, 64)[1], 190); // emblem
	EXPECT_EQ(pixelAt(flag, 64, 64), (std::array<int, 3>{0, 200, 0}));
	EXPECT_GT(pixelAt(flag, 107, 64)[0], 190); // emblem
}

TEST(EU4World_FlagCrafterTests, maskWithPlaceholderZeroesWorksTheSame)
{
	const auto warehouse = std::make_shared<EU4::Warehouse>();
	warehouse->loadImageFolders({"FlagFoundry"});
	EU4::FlagCrafter flagCrafter;
	flagCrafter.loadWarehouse(warehouse);

	std::stringstream input;
	input << "pattern = pattern_thirds.dds\n";
	input << "color1 = { 200 0 0 }\n";
	input << "color2 = { 0 200 0 }\n";
	input << "color3 = { 0 0 200 }\n";
	input << "colored_emblem = {\n";
	input << "texture = texture_solid2.dds\n";
	input << "color1 = { 200 200 200 }\n";
	input << "mask = { 2 }\n";
	input << "}\n";
	const CK3::CoatOfArms coa(input, 79);

	std::stringstream input2;
	input2 << "pattern = pattern_thirds.dds\n";
	input2 << "color1 = { 200 0 0 }\n";
	input2 << "color2 = { 0 200 0 }\n";
	input2 << "color3 = { 0 0 200 }\n";
	input2 << "colored_emblem = {\n";
	input2 << "texture = texture_solid2.dds\n";
	input2 << "color1 = { 200 200 200 }\n";
	input2 << "mask = { 0 2 0 }\n";
	input2 << "}\n";
	const CK3::CoatOfArms coa2(input2, 80);

	const auto flag = flagCrafter.craftFlagFromCoA(coa);
	const auto flag2 = flagCrafter.craftFlagFromCoA(coa2);

	ASSERT_TRUE(flag.compare(flag2));
}

TEST(EU4World_FlagCrafterTests, rotatedEmblemsAreStretchedAfterRotation)
{
	const auto warehouse = std::make_shared<EU4::Warehouse>();
	warehouse->loadImageFolders({"FlagFoundry"});
	EU4::FlagCrafter flagCrafter;
	flagCrafter.loadWarehouse(warehouse);

	// CK3 turns the square first and stretches it afterwards. A square stretched to 64x32 and turned by 90 degrees stays
	// 64 wide and 32 tall, it doesn't become 32 wide and 64 tall.
	std::stringstream input;
	input << "pattern = pattern_solid.dds\n";
	input << "color1 = { 200 0 0 }\n";
	input << "colored_emblem = {\n";
	input << "texture = texture_solid2.dds\n";
	input << "color1 = { 0 200 0 }\n";
	input << "instance = { position = { 0.5 0.5 } scale = { 0.5 0.25 } rotation = 90 }\n";
	input << "}\n";
	const CK3::CoatOfArms coa(input, 79);

	const auto flag = flagCrafter.craftFlagFromCoA(coa);

	EXPECT_GT(pixelAt(flag, 64, 64)[1], 190);											// center is emblem
	EXPECT_GT(pixelAt(flag, 64 + 26, 64)[1], 190);									// emblem reaches 32 pixels to the right
	EXPECT_GT(pixelAt(flag, 64 - 26, 64)[1], 190);									// and left
	EXPECT_EQ(pixelAt(flag, 64, 64 + 26), (std::array<int, 3>{200, 0, 0})); // but only 16 pixels down
	EXPECT_EQ(pixelAt(flag, 64, 64 - 26), (std::array<int, 3>{200, 0, 0})); // and up
}

TEST(EU4World_FlagCrafterTests, rotatedEmblemsWithUnevenScaleAreSheared)
{
	const auto warehouse = std::make_shared<EU4::Warehouse>();
	warehouse->loadImageFolders({"FlagFoundry"});
	EU4::FlagCrafter flagCrafter;
	flagCrafter.loadWarehouse(warehouse);

	// A square turned by 45 degrees is a diamond with its corners up, down, left and right. Stretched to 0.6 x 0.3 it is
	// a flat diamond: its left and right corners reach much further out than its top and bottom ones.
	std::stringstream input;
	input << "pattern = pattern_solid.dds\n";
	input << "color1 = { 200 0 0 }\n";
	input << "colored_emblem = {\n";
	input << "texture = texture_solid2.dds\n";
	input << "color1 = { 0 200 0 }\n";
	input << "instance = { position = { 0.5 0.5 } scale = { 0.6 0.3 } rotation = 45 }\n";
	input << "}\n";
	const CK3::CoatOfArms coa(input, 79);

	const auto flag = flagCrafter.craftFlagFromCoA(coa);

	// The diamond's corners are at 0.6 * 128 * 0.707 = 54 pixels left and right, and at 27 pixels up and down.
	EXPECT_GT(pixelAt(flag, 64 + 45, 64)[1], 190);
	EXPECT_GT(pixelAt(flag, 64 - 45, 64)[1], 190);
	EXPECT_GT(pixelAt(flag, 64, 64 + 20)[1], 190);
	EXPECT_EQ(pixelAt(flag, 64, 64 + 32), (std::array<int, 3>{200, 0, 0}));
	EXPECT_EQ(pixelAt(flag, 64, 64 - 32), (std::array<int, 3>{200, 0, 0}));
	EXPECT_EQ(pixelAt(flag, 64 + 30, 64 + 20), (std::array<int, 3>{200, 0, 0})); // diamond, not a rectangle
}

TEST(EU4World_FlagCrafterTests, emblemsHangingOffTheTopLeftEdgeAreDrawnInPart)
{
	const auto warehouse = std::make_shared<EU4::Warehouse>();
	warehouse->loadImageFolders({"FlagFoundry"});
	EU4::FlagCrafter flagCrafter;
	flagCrafter.loadWarehouse(warehouse);

	// A 64x64 square centered on the top left corner shows only its lower right quarter.
	std::stringstream input;
	input << "pattern = pattern_solid.dds\n";
	input << "color1 = { 200 0 0 }\n";
	input << "colored_emblem = {\n";
	input << "texture = texture_solid2.dds\n";
	input << "color1 = { 0 200 0 }\n";
	input << "instance = { position = { 0.0 0.0 } scale = { 0.5 0.5 } }\n";
	input << "}\n";
	input << "sub = {\n";
	input << "instance = { offset = { -0.25 0.75 } scale = { 0.5 0.5 } }\n";
	input << "pattern = pattern_solid.dds\n";
	input << "color1 = { 0 0 200 }\n";
	input << "}\n";
	const CK3::CoatOfArms coa(input, 79);

	const auto flag = flagCrafter.craftFlagFromCoA(coa);

	EXPECT_GT(pixelAt(flag, 10, 10)[1], 190);									  // emblem's quarter
	EXPECT_EQ(pixelAt(flag, 40, 40), (std::array<int, 3>{200, 0, 0}));  // pattern
	EXPECT_EQ(pixelAt(flag, 10, 110), (std::array<int, 3>{0, 0, 200})); // sub's right half
	EXPECT_EQ(pixelAt(flag, 40, 110), (std::array<int, 3>{200, 0, 0})); // pattern
}

TEST(EU4World_FlagCrafterTests, emblemsTooSmallToSeeAreSkipped)
{
	const auto warehouse = std::make_shared<EU4::Warehouse>();
	warehouse->loadImageFolders({"FlagFoundry"});
	EU4::FlagCrafter flagCrafter;
	flagCrafter.loadWarehouse(warehouse);

	// 0.001 of 128 pixels is no pixel at all.
	std::stringstream input;
	input << "pattern = pattern_solid.dds\n";
	input << "color1 = { 94 193 11 }\n";
	input << "colored_emblem = {\n";
	input << "texture = texture_solid2.dds\n";
	input << "color1 = { 250 99 243 }\n";
	input << "instance = { position = { 0.5 0.5 } scale = { 0.001 0.001 } rotation = 30 }\n";
	input << "instance = { position = { 0.5 0.5 } scale = { 0.5 0.001 } }\n";
	input << "}\n";
	const CK3::CoatOfArms coa(input, 79);

	std::stringstream input2;
	input2 << "pattern = pattern_solid.dds\n";
	input2 << "color1 = { 94 193 11 }\n";
	const CK3::CoatOfArms plainCoa(input2, 80);

	Magick::Image flag;
	ASSERT_NO_THROW(flag = flagCrafter.craftFlagFromCoA(coa));
	const auto plainFlag = flagCrafter.craftFlagFromCoA(plainCoa);

	ASSERT_TRUE(flag.compare(plainFlag));
}

TEST(EU4World_FlagCrafterTests, coloredAndTexturedEmblemsWithTheSameFileNameAreKeptApart)
{
	const auto warehouse = std::make_shared<EU4::Warehouse>();
	warehouse->loadImageFolders({"FlagFoundry"});
	EU4::FlagCrafter flagCrafter;
	flagCrafter.loadWarehouse(warehouse);

	// Both colored_emblems and textured_emblems have a texture_solid2.dds. The colored one is a mask we recolor,
	// the textured one is a solid { 30 160 90 } square.
	std::stringstream input;
	input << "pattern = pattern_solid.dds\n";
	input << "color1 = { 200 0 0 }\n";
	input << "colored_emblem = {\n";
	input << "texture = texture_solid2.dds\n";
	input << "color1 = { 200 200 200 }\n";
	input << "instance = { position = { 0.25 0.5 } scale = { 0.5 0.5 } }\n";
	input << "}\n";
	input << "textured_emblem = {\n";
	input << "texture = texture_solid2.dds\n";
	input << "instance = { position = { 0.75 0.5 } scale = { 0.5 0.5 } }\n";
	input << "}\n";
	const CK3::CoatOfArms coa(input, 79);

	const auto flag = flagCrafter.craftFlagFromCoA(coa);

	EXPECT_GT(pixelAt(flag, 32, 64)[0], 190); // recolored colored emblem
	EXPECT_GT(pixelAt(flag, 32, 64)[1], 190);
	EXPECT_EQ(pixelAt(flag, 96, 64), (std::array<int, 3>{30, 160, 90})); // textured emblem as it is
}
