#ifndef EU4_PROVINCE_HISTORY_ENTRY_H
#define EU4_PROVINCE_HISTORY_ENTRY_H

#include "ConvenientParser.h"

namespace EU4
{
// A dated block in vanilla province history: 1443.1.1 = { owner = ADA controller = ADA add_core = ADA }
class ProvinceHistoryEntry: commonItems::convenientParser
{
  public:
	explicit ProvinceHistoryEntry(std::istream& theStream);

	[[nodiscard]] const auto& getOwner() const { return owner; }

  private:
	void registerKeys();

	std::string owner;
};
} // namespace EU4

#endif // EU4_PROVINCE_HISTORY_ENTRY_H
