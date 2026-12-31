#include "installation/file_plan.hpp"
namespace sa {
Action fileAction(const std::string &actual, const std::string &trusted,
                  const std::string &target) {
    if (target.empty())
        return Action::Block;
    if (actual == target)
        return Action::Skip;
    if (actual.empty())
        return Action::Create;
    return trusted == actual ? Action::Replace : Action::Block;
}
} // namespace sa
