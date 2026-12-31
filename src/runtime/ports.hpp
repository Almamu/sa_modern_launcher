#pragma once
#include "core/session.hpp"
#include <atomic>
#include <functional>
namespace sa {
using Publish = std::function<void(Snapshot)>;
using Work = std::function<void(bool, Publish, const std::atomic_bool &)>;
} // namespace sa
