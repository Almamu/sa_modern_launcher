#include "adapters/inspect.hpp"
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    if (argc != 3)
        return 2;
    auto r = sa::inspect(QFileInfo(app.arguments()[1]).canonicalFilePath(), false);
    fprintf(stderr, "version=%s issue=%s owned=%lld protected=%lld\n", r.game.tag.c_str(),
            r.game.problem.c_str(), (long long)r.owned.size(), (long long)r.protectedPaths.size());
    return !r.game.playable() || r.game.tag != argv[2];
}
