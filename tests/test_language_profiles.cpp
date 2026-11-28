// Tests for src/Storage/LanguageProfileFile.* with the real profiles in data/ and test fixtures.
#include "Storage/LanguageProfileFile.h"
#include "test_support.h"

#include <fstream>
#include <sstream>

namespace {

const std::filesystem::path kRealData = VT_DATA_DIR;
const std::filesystem::path kFixtureData = std::filesystem::path(VT_FIXTURE_DIR) / "data";

std::string readFile(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    std::stringstream content;
    content << file.rdbuf();
    return content.str();
}

void writeProfile(const std::filesystem::path& dataRoot, const std::string& code, const std::string& body) {
    std::filesystem::create_directories(dataRoot / code);
    std::ofstream(languageProfilePath(dataRoot, code), std::ios::binary) << "key\tvalue\n" << body;
}

void testRealGermanProfile() {
    const ProfileLoadResult de = loadLanguageProfile(kRealData, "de");
    CHECK(de.ok);
    CHECK_EQ(de.profile.code, std::string("de"));
    CHECK_EQ(de.profile.name, std::string("German"));
    CHECK(de.profile.answerArticle == ArticleRule::Optional);
    CHECK_EQ(de.profile.articles.size(), 12u);
    CHECK_EQ(de.profile.spellings.size(), 4u);
    CHECK(de.profile.accents.empty());
}

void testRealSpanishProfile() {
    const ProfileLoadResult es = loadLanguageProfile(kRealData, "es");
    CHECK(es.ok);
    CHECK_EQ(es.profile.name, std::string("Spanish"));
    CHECK(es.profile.answerArticle == ArticleRule::Required);
    CHECK_EQ(es.profile.articles.size(), 8u);
    CHECK(es.profile.spellings.empty());
    CHECK_EQ(es.profile.accents.size(), 17u);  // 15 vowels with accents, ü, ñ
}

void testFixtureProfilesMatchRealOnes() {
    for (const std::string code : {"de", "es"}) {
        CHECK_EQ(readFile(languageProfilePath(kFixtureData, code)), readFile(languageProfilePath(kRealData, code)));
    }
}

void testInventedLanguageLoads() {
    const ProfileLoadResult xx = loadLanguageProfile(kFixtureData, "xx");
    CHECK(xx.ok);
    CHECK_EQ(xx.profile.name, std::string("Testish"));
    CHECK(xx.profile.articles == std::vector<std::string>({"ka", "lo"}));
    CHECK(xx.profile.spellings.at(0) == std::make_pair(std::string("q"), std::string("kw")));
    CHECK(xx.profile.accents.at(1) == std::make_pair(std::string("ŷ"), std::string("y")));
}

void testTargetLanguagesExcludeNative() {
    const TargetLanguagesLoad load = loadTargetLanguages(kFixtureData, "de");
    CHECK(load.errors.empty());
    CHECK_EQ(load.profiles.size(), 2u);
    CHECK_EQ(load.profiles.at(0).code, std::string("es"));
    CHECK_EQ(load.profiles.at(1).code, std::string("xx"));

    const TargetLanguagesLoad real = loadTargetLanguages(kRealData, "de");
    CHECK_EQ(real.profiles.size(), 1u);
    CHECK_EQ(real.profiles.at(0).code, std::string("es"));
}

void testInvalidProfilesAreReported() {
    const std::vector<std::string> bodies = {
        "answer_article\trequired\n",                                    // name missing
        "name\tA\nname\tB\nanswer_article\trequired\n",                  // name twice
        "name\tA\n",                                                     // answer_article missing
        "name\tA\nanswer_article\tsometimes\n",                          // bad rule
        "name\tA\nanswer_article\trequired\ncolour\tred\n",              // unknown key
        "name\tA\nanswer_article\trequired\narticle\tthe one\n",         // article with space
        "name\tA\nanswer_article\trequired\nspelling\tae\n",             // no '='
        "name\tA\nanswer_article\trequired\nspelling\tae=ä\n",           // source must be one char
        "name\tA\nanswer_article\trequired\nspelling\tä=\n",             // empty replacement
        "name\tA\nanswer_article\trequired\naccent\tá=ab\n",             // accent target must be one char
        "name\t\nanswer_article\trequired\n",                            // empty name
    };
    for (const std::string& body : bodies) {
        test_support::TempDir data;
        writeProfile(data.path(), "yy", body);
        const ProfileLoadResult result = loadLanguageProfile(data.path(), "yy");
        CHECK(!result.ok);
        CHECK(result.error.find("language.tsv") != std::string::npos);
    }
    test_support::TempDir empty;
    CHECK(!loadLanguageProfile(empty.path(), "es").ok);  // missing file
}

void testInvalidTargetIsNotOffered() {
    test_support::TempDir data;
    writeProfile(data.path(), "de", "name\tGerman\nanswer_article\toptional\n");
    writeProfile(data.path(), "es", "name\tSpanish\nanswer_article\trequired\n");
    writeProfile(data.path(), "zz", "name\tBroken\n");
    std::filesystem::create_directories(data.path() / "qq");  // folder without profile: ignored
    const TargetLanguagesLoad load = loadTargetLanguages(data.path(), "de");
    CHECK_EQ(load.profiles.size(), 1u);
    CHECK_EQ(load.errors.size(), 1u);
    CHECK(load.errors.at(0).find("zz") != std::string::npos);
}

} // namespace

int main() {
    testRealGermanProfile();
    testRealSpanishProfile();
    testFixtureProfilesMatchRealOnes();
    testInventedLanguageLoads();
    testTargetLanguagesExcludeNative();
    testInvalidProfilesAreReported();
    testInvalidTargetIsNotOffered();
    return test_support::summary();
}
