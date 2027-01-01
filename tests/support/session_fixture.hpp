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
    void ready(bool offline = false) {
        auto event = session.state();
        event.phase = sa::Phase::Ready;
        ++event.sequence;
        auto h = std::make_shared<sa::Home>();
        h->target.release.tag = "v1.0.0";
        h->target.installed = true;
        h->offline = offline;
        event.home = h;
        CHECK(session.accept(event));
    }
    bool publish(sa::Phase p) {
        auto event = session.state();
        event.sequence++;
        event.phase = p;
        events.push_back(event);
        return session.accept(event);
    }
};
