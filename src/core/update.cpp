#include "validation/installation.hpp"
#include "installation/file_plan.hpp"
namespace sa {
bool sameSource(const BaseSource &saved, const BaseSource &current) {
    return saved.path == current.path && saved.identity == current.identity && eligible(current);
}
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
