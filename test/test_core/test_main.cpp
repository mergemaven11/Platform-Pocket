#include <unity.h>
#include <PlatformPocketCore.h>
#include <CrossplaneSnapshot.h>
#include <UiLayout.h>
#include <string>
#include <cstring>

using namespace PocketCrossplane;
void setUp() {}
void tearDown() {}
void test_strong_signal() { TEST_ASSERT_EQUAL_STRING("STRONG", getSignalLabel(-40)); }

static const char *healthy = R"({"schema":1,"environment":"development","state":"ready","crossplane":{"synced":"True","ready":"True","desired":1},"services":{"frontend":{"state":"ready","ready":1,"desired":1},"api":{"state":"ready","ready":1,"desired":1},"professor":{"state":"ready","ready":1,"desired":1},"database":{"state":"ready","ready":1,"desired":1}}})";
static std::string altered(const char *from, const char *to) {
    std::string s(healthy);
    const auto pos = s.find(from);
    if (pos != std::string::npos) s.replace(pos, strlen(from), to);
    return s;
}
static bool parse(const std::string &data, Snapshot &out) { return parseSnapshot(data.data(), data.size(), out); }
void test_ready_snapshot() {
    Snapshot s;
    TEST_ASSERT_TRUE(parse(healthy, s));
    TEST_ASSERT_TRUE(s.ready);
    TEST_ASSERT_EQUAL_INT(1, s.professorDesired);
    TEST_ASSERT_EQUAL_STRING("READY", workloadLabel(s.professor.state));
    TEST_ASSERT_EQUAL_STRING("YES", conditionLabel(s.synced));
}
void test_degraded_snapshot() {
    Snapshot s;
    std::string data = altered("\"state\":\"ready\"", "\"state\":\"degraded\"");
    data.replace(data.find("\"synced\":\"True\""), strlen("\"synced\":\"True\""), "\"synced\":\"False\"");
    const std::string original = "\"professor\":{\"state\":\"ready\",\"ready\":1,\"desired\":1}";
    data.replace(data.find(original), original.size(), "\"professor\":{\"state\":\"unknown\",\"ready\":null,\"desired\":null}");
    TEST_ASSERT_TRUE(parse(data, s));
    TEST_ASSERT_FALSE(s.ready);
    TEST_ASSERT_EQUAL_INT(-1, s.professor.ready);
    TEST_ASSERT_EQUAL_STRING("NO", conditionLabel(s.synced));
}
void test_reject_non_development() {
    Snapshot s;
    TEST_ASSERT_FALSE(parse(altered("development", "production"), s));
    TEST_ASSERT_FALSE(parse(altered("\"schema\":1", "\"schema\":2"), s));
}
void test_reject_contradictory_readiness() {
    Snapshot s;
    TEST_ASSERT_FALSE(parse(altered("\"synced\":\"True\"", "\"synced\":\"False\""), s));
    TEST_ASSERT_FALSE(parse(altered("\"ready\":1,\"desired\":1", "\"ready\":0,\"desired\":1"), s));
    TEST_ASSERT_FALSE(parse(altered("\"desired\":1", "\"desired\":2"), s));
}
void test_reject_missing_and_invalid_counts() {
    Snapshot s;
    TEST_ASSERT_FALSE(parse(altered(",\"desired\":1", ""), s));
    TEST_ASSERT_FALSE(parse(altered("\"desired\":1", "\"desired\":-1"), s));
    TEST_ASSERT_FALSE(parse(altered("\"desired\":1", "\"desired\":1001"), s));
}
void test_reject_invalid_response_and_clear_previous() {
    Snapshot s;
    TEST_ASSERT_TRUE(parse(healthy, s));
    TEST_ASSERT_FALSE(parse("{\"error\":\"unauthorized\"}", s));
    TEST_ASSERT_FALSE(s.ready);
    TEST_ASSERT_FALSE(parse("{", s));
    TEST_ASSERT_FALSE(parse(std::string(MaxResponseBytes + 1, 'x'), s));
    TEST_ASSERT_FALSE(parse(std::string(healthy) + '\0', s));
}
// A fake display models both possible rotation parities and a panel with
// an unsupported size. Tests run with the same helpers used by the firmware.
struct MockDisplay {
    int rotation, landscapeParity;
    bool supported;
    int getRotation() const { return rotation; }
    int width() const { return !supported ? 128 : rotation % 2 == landscapeParity ? 240 : 135; }
    int height() const { return !supported ? 64 : rotation % 2 == landscapeParity ? 135 : 240; }
    void setRotation(int next) { rotation = next; }
};
void test_landscape_rotation_uses_real_dimensions() {
    MockDisplay portrait{1, 0, true};
    TEST_ASSERT_TRUE(PocketUi::ensureLandscape(portrait));
    TEST_ASSERT_EQUAL_INT(0, portrait.rotation);
    TEST_ASSERT_TRUE(PocketUi::flipLandscape(portrait));
    TEST_ASSERT_EQUAL_INT(2, portrait.rotation);
    MockDisplay other{0, 1, true};
    TEST_ASSERT_TRUE(PocketUi::ensureLandscape(other));
    TEST_ASSERT_EQUAL_INT(1, other.rotation);
    MockDisplay native{3, 1, true};
    TEST_ASSERT_TRUE(PocketUi::ensureLandscape(native));
    TEST_ASSERT_EQUAL_INT(3, native.rotation);
    MockDisplay unsupported{0, 0, false};
    TEST_ASSERT_FALSE(PocketUi::ensureLandscape(unsupported));
    TEST_ASSERT_FALSE(PocketUi::flipLandscape(unsupported));
}
void test_home_grid_fits_all_eight_tiles() {
    for (int i = 0; i < PocketUi::MainItems; ++i) {
        const auto a = PocketUi::mainTile(i);
        TEST_ASSERT_TRUE(PocketUi::inBody(a));
        for (int j = i + 1; j < PocketUi::MainItems; ++j)
            TEST_ASSERT_FALSE(PocketUi::overlaps(a, PocketUi::mainTile(j)));
    }
    for (int i = 0; i < 5; ++i) {
        TEST_ASSERT_TRUE(PocketUi::inBody(PocketUi::sectionRow(i)));
        for (int j = i + 1; j < 5; ++j)
            TEST_ASSERT_FALSE(PocketUi::overlaps(PocketUi::sectionRow(i), PocketUi::sectionRow(j)));
    }
}
void test_grid_navigation_keeps_all_items_reachable() {
    int item = 0;
    for (int i = 0; i < PocketUi::MainItems; ++i) {
        TEST_ASSERT_EQUAL_INT(i, item);
        TEST_ASSERT_EQUAL_INT(i, PocketUi::moveMain(PocketUi::moveMain(i, -1), 1));
        int other = PocketUi::otherColumn(i);
        TEST_ASSERT_EQUAL_INT(i % PocketUi::MainRows, other % PocketUi::MainRows);
        TEST_ASSERT_EQUAL_INT(i, PocketUi::otherColumn(other));
        item = PocketUi::moveMain(item, 1);
    }
    TEST_ASSERT_EQUAL_INT(0, item);
    TEST_ASSERT_EQUAL_INT(7, PocketUi::moveMain(0, -1));
}
int main() {
    UNITY_BEGIN();
    RUN_TEST(test_strong_signal);
    RUN_TEST(test_ready_snapshot);
    RUN_TEST(test_degraded_snapshot);
    RUN_TEST(test_reject_non_development);
    RUN_TEST(test_reject_contradictory_readiness);
    RUN_TEST(test_reject_missing_and_invalid_counts);
    RUN_TEST(test_reject_invalid_response_and_clear_previous);
    RUN_TEST(test_landscape_rotation_uses_real_dimensions);
    RUN_TEST(test_home_grid_fits_all_eight_tiles);
    RUN_TEST(test_grid_navigation_keeps_all_items_reachable);
    return UNITY_END();
}
