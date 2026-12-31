#pragma once
#include "core/session.hpp"
#include <chrono>
#include <stdexcept>
#include <vector>
#define CHECK(x)                                                                                   \
    do {                                                                                           \
        if (!(x))                                                                                  \
            throw std::runtime_error(#x);                                                          \
    } while (false)
struct Fixture {
    sa::Session session;
    std::vector<sa::Snapshot> events;
    std::chrono::milliseconds now{};
    bool publish(sa::Phase p) {
        auto event = session.state();
        event.sequence++;
        event.phase = p;
        events.push_back(event);
        return session.accept(event);
    }
};
