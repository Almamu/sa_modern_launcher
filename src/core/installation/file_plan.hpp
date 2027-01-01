#pragma once
#include <string>
namespace sa {
struct BaseSource;
bool sameSource(const BaseSource &, const BaseSource &);
enum class Action { Skip, Block, Create, Replace };
Action fileAction(const std::string &actual, const std::string &trusted, const std::string &target);
} // namespace sa
