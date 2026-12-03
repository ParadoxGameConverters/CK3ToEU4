#ifndef CK3_FAITHS_H
#define CK3_FAITHS_H
#include "../Titles/LandedTitles.h"
#include "../Titles/Title.h"
#include "../Titles/Titles.h"
#include "Parser.h"

namespace CK3
{
class Faith;
class Religions;
class Faiths: commonItems::parser
{
  public:
	Faiths() = default;
	explicit Faiths(std::istream& theStream);

	[[nodiscard]] const auto& getFaiths() const { return faiths; }

	void linkReligions(const Religions& religions, const Titles& titles);
	void linkParentFaiths(const Faiths& parentFaiths);

  private:
	void registerKeys();

	std::map<long long, std::shared_ptr<Faith>> faiths;
};
} // namespace CK3

#endif // CK3_FAITHS_H
