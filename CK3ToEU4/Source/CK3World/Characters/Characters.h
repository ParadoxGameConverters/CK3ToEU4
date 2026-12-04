#ifndef CK3_CHARACTERS_H
#define CK3_CHARACTERS_H
#include "Parser.h"

namespace mappers
{
class TraitScraper;
}

namespace CK3
{
class Cultures;
class Faiths;
class Character;
class Houses;
class SubjectContracts;
class Titles;
class Characters: commonItems::parser
{
  public:
	Characters() = default;
	void loadCharacters(std::istream& theStream);

	[[nodiscard]] const auto& getCharacters() const { return characters; }

	void linkCultures(const Cultures& cultures);
	void linkFaiths(const Faiths& faiths);
	void linkHouses(const Houses& houses);
	void linkTitles(const Titles& titles);
	void importTributaries(const SubjectContracts& subjectContracts);
	void linkCharacters();
	void linkTraits(const mappers::TraitScraper& traitScraper);

  private:
	void registerKeys();

	std::map<long long, std::shared_ptr<Character>> characters;
};
} // namespace CK3

#endif // CK3_CHARACTERS_H
