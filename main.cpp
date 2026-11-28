#include "Presentation/App.h"

#include <iostream>

// Usage: vocabulary_trainer [project folder]
// The project folder holds data/, user/ and progress/. Default: the source folder of this build.
int main(int argc, char* argv[]) {
    AppSession session;
    session.root = argc > 1 ? std::filesystem::path(argv[1]) : std::filesystem::path(VT_DEFAULT_ROOT);
    runApp(session, std::cin, std::cout);
    return 0;
}
