#ifndef CK3_SUBJECT_CONTRACTS_H
#define CK3_SUBJECT_CONTRACTS_H
#include "Parser.h"

namespace CK3
{
class SubjectContracts: commonItems::parser
{
  public:
	SubjectContracts() = default;
	explicit SubjectContracts(std::istream& theStream);

	[[nodiscard]] const auto& getTributaries() const { return tributaries; } // tributary character ID -> suzerain character ID

  private:
	void registerKeys();
	void parseContract(std::istream& theStream);
	parser databaseParser;
	parser contractParser;

	long long vassal = 0;
	long long liege = 0;
	std::string contractGroup;

	std::map<long long, long long> tributaries;
};
} // namespace CK3

#endif // CK3_SUBJECT_CONTRACTS_H
