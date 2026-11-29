#include "Presentation/App.h"

#include <iostream>

// Usage: vocabulary_trainer [project folder]
// The project folder holds data/, user/ and progress/. Default: the source folder of this build.
int main(int argc, char* argv[]) {
    const std::filesystem::path root = argc > 1 ? std::filesystem::path(argv[1]) : std::filesystem::path(VT_DEFAULT_ROOT);
    SessionStart start = startSession(root);
    for (const std::string& warning : start.warnings) {
        std::cout << "[Warning] Language not available: " << warning << "\n";
    }
    if (!start.ok) {
        for (const std::string& error : start.errors) {
            std::cout << "[Error] " << error << "\n";
        }
        return 1;
    }
    runApp(start.session, std::cin, std::cout);
    return 0;
}
