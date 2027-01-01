#pragma once
#include "core/session.hpp"
#include <atomic>
#include <functional>
namespace sa {
using Publish = std::function<void(Snapshot)>;
struct Request {
    Command command;
    uint64_t attempt;
    std::function<bool()> claimLaunch;
    std::function<void(bool)> lookupFinished;
    std::shared_ptr<const Home> home;
    Choice choice;
};
using Work = std::function<void(Request, Publish, const std::atomic_bool &)>;
} // namespace sa
