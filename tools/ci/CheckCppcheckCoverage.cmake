# Check that a clean analysis actually inspects the bodies of Catch2 tests.
# This intentionally invalid example lives only in the build tree.
set(probe "${PROBE_DIR}/catch2-probe.cpp")
file(WRITE "${probe}" [=[
#include "Platform/PlatformServices.hpp"
#include <catch2/catch_test_macros.hpp>
struct Sample {};
TEST_CASE("Check expression") {
    int a[2]{};
    CHECK(a[2] == 0);
}
TEST_CASE("Required expression") {
    int b[3]{};
    REQUIRE(b[3] == 0);
}
TEST_CASE_METHOD(Sample, "Section") {
    SECTION("Branch") {
        int c[4]{};
        c[4] = 0;
    }
}
TEST_CASE("Exception expression") {
    int d[5]{};
    REQUIRE_THROWS_AS(d[5], std::runtime_error);
}
]=])

execute_process(
	COMMAND "${CPPCHECK}" ${ANALYZER_ARGS} "--template={id} {line}" "${probe}"
	RESULT_VARIABLE status ERROR_VARIABLE issues OUTPUT_QUIET)
string(REGEX MATCHALL "arrayIndexOutOfBounds" findings "${issues}")
list(LENGTH findings count)
if(NOT status EQUAL 1 OR NOT count EQUAL 4)
	message(FATAL_ERROR
		"Expected Cppcheck to detect four bad array indices in the Catch2 coverage probe. "
		"Got ${count} (exit ${status}).\n${issues}")
endif()
