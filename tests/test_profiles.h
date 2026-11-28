// Helpers to use language profiles in tests: the shipped profiles in data/ and the test
// fixtures (tests/fixtures/data, including the invented language "xx").
#ifndef VOCABULARY_TRAINER_TEST_PROFILES_H
#define VOCABULARY_TRAINER_TEST_PROFILES_H

#include "Storage/LanguageProfileFile.h"

#include <cstdlib>
#include <filesystem>
#include <initializer_list>
#include <iostream>
#include <string>

namespace test_profiles {

inline std::filesystem::path fixtureData() {
    return std::filesystem::path(VT_FIXTURE_DIR) / "data";
}

// Loads a shipped profile from data/. Aborts the test if it is invalid.
inline LanguageProfile shipped(const std::string& code) {
    const ProfileLoadResult result = loadLanguageProfile(VT_DATA_DIR, code);
    if (!result.ok) {
        std::cerr << "cannot load profile: " << result.error << "\n";
        std::exit(2);
    }
    return result.profile;
}

inline LanguageProfiles shippedProfiles() {
    return {{"de", shipped("de")}, {"es", shipped("es")}};
}

// Copies fixture profiles into <root>/data/<code>/language.tsv.
inline void installFixtureProfiles(const std::filesystem::path& root, std::initializer_list<std::string> codes) {
    for (const std::string& code : codes) {
        std::filesystem::create_directories(root / "data" / code);
        std::filesystem::copy_file(languageProfilePath(fixtureData(), code), languageProfilePath(root / "data", code),
                                   std::filesystem::copy_options::overwrite_existing);
    }
}

} // namespace test_profiles

#endif // VOCABULARY_TRAINER_TEST_PROFILES_H
