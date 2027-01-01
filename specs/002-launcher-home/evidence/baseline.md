# Launcher home baseline

On 2027-01-01, branch feature/002-launcher-home, a clean archive of 30206d9 on Linux x86-64 passed 7/7 core-only and 33/33 desktop tests. CMake 4.5.0, GCC 16.2.0, Ninja, Qt 6.12.0 and libarchive 3.8.10. Release installation succeeded. The separate build directories under build/h-before isolated the original sources while the new tests were added.

The old session, timeout and offline tests allowed startup to reach Starting, install or repair. The new flow requires explicit Play. The original archive integrity, protected file, rollback, migration, launch environment and storage tests remain regression checks.
