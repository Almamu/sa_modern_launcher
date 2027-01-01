#include "core/events.hpp"
#include <cstdio>
#include <cstdlib>
#include <exception>

// MSVC's default unhandled-exception dialog hides failures on headless runners.
namespace {
struct TestDiagnostics {
    TestDiagnostics() {
        std::set_terminate([] {
            try {
                if (auto failure = std::current_exception())
                    std::rethrow_exception(failure);
            } catch (const sa::Failure &error) {
                std::fprintf(stderr, "Unexpected launcher phase %d (%s)\n", int(error.phase),
                             error.detail.c_str());
            } catch (const std::exception &error) {
                std::fprintf(stderr, "Test failure: %s\n", error.what());
            } catch (...) {
                std::fprintf(stderr, "Unknown test exception\n");
            }
            std::fflush(stderr);
            std::_Exit(EXIT_FAILURE);
        });
    }
} diagnostics;
}
