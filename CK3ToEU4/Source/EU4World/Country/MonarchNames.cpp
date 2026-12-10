#include "MonarchNames.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "OSCompatibilityLayer.h"
#include "ParserHelpers.h"
#include "StringUtils.h"

namespace
{
bool isValidUTF8(const std::string& input)
{
	size_t pos = 0;
	while (pos < input.size())
	{
		const auto lead = static_cast<unsigned char>(input[pos]);
		size_t length = 0;
		if (lead < 0x80)
			length = 1;
		else if ((lead & 0xE0) == 0xC0 && lead >= 0xC2)
			length = 2;
		else if ((lead & 0xF0) == 0xE0)
			length = 3;
		else if ((lead & 0xF8) == 0xF0 && lead <= 0xF4)
			length = 4;
		else
			return false;
		if (pos + length > input.size())
			return false;
		for (size_t i = 1; i < length; ++i)
			if ((static_cast<unsigned char>(input[pos + i]) & 0xC0) != 0x80)
				return false;
		pos += length;
	}
	return true;
}
} // namespace

EU4::MonarchNames::MonarchNames(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU4::MonarchNames::registerKeys()
{
	registerRegex(commonItems::catchallRegex, [this](const std::string& nameBlock, std::istream& theStream) {
		auto chance = commonItems::singleInt(theStream).getInt();
		const auto nameData = parseName(nameBlock);
		if (nameData)
			monarchNames.insert(std::pair(nameData->first, std::pair(nameData->second, chance)));
	});
}

std::optional<std::pair<std::string, int>> EU4::MonarchNames::parseName(const std::string& nameBlock)
{
	// Vanilla eu4 files are in win1252, our blankMod ones in utf8. We work in utf8 and convert to win1252 on output.
	auto theBlock = nameBlock;
	if (!isValidUTF8(theBlock))
		theBlock = commonItems::convertWin1252ToUTF8(theBlock);
	if (theBlock.size() > 2 && theBlock[0] == '\"' && theBlock[theBlock.size() - 1] == '\"')
		theBlock = commonItems::remQuotes(theBlock);
	if (theBlock.find('#') != std::string::npos)
	{
		const auto hashpos = theBlock.find('#');
		const auto name = theBlock.substr(0, hashpos - 1);
		try
		{
			const auto regnal = std::stoi(theBlock.substr(hashpos + 1, theBlock.length()));
			return std::pair(name, regnal);
		}
		catch (std::exception& e)
		{
			Log(LogLevel::Warning) << "Broken Monarch regnal in name: " << theBlock << " : " << e.what();
			return std::nullopt;
		}
	}
	else
	{
		return std::pair(theBlock, 0);
	}
}
