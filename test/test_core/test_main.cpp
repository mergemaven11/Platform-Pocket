#include <unity.h>
#include <PlatformPocketCore.h>
#include <CrossplaneSnapshot.h>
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
int main() {
    UNITY_BEGIN();
    RUN_TEST(test_strong_signal);
    RUN_TEST(test_ready_snapshot);
    RUN_TEST(test_degraded_snapshot);
    RUN_TEST(test_reject_non_development);
    RUN_TEST(test_reject_contradictory_readiness);
    RUN_TEST(test_reject_missing_and_invalid_counts);
    RUN_TEST(test_reject_invalid_response_and_clear_previous);
    return UNITY_END();
}
