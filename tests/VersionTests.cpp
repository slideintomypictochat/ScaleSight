#include <catch2/catch_test_macros.hpp>
#include "scalesight/Version.h"

using namespace scalesight;

TEST_CASE ("versions parse from plain numbers and GitHub tags")
{
    CHECK (Version::parse ("0.1.0") == Version { 0, 1, 0 });
    CHECK (Version::parse ("v0.2.3") == Version { 0, 2, 3 });
    CHECK (Version::parse ("V1.0") == Version { 1, 0, 0 });
    CHECK (Version::parse (" v1.2.3\n") == Version { 1, 2, 3 });
    CHECK (Version::parse ("1.2.3-beta.1") == Version { 1, 2, 3 });
    CHECK (Version::parse ("10.20.30") == Version { 10, 20, 30 });
}

TEST_CASE ("junk is not a version")
{
    CHECK_FALSE (Version::parse (""));
    CHECK_FALSE (Version::parse ("v"));
    CHECK_FALSE (Version::parse ("1"));
    CHECK_FALSE (Version::parse ("1."));
    CHECK_FALSE (Version::parse ("1..2"));
    CHECK_FALSE (Version::parse ("1.2.3.4"));
    CHECK_FALSE (Version::parse ("latest"));
    CHECK_FALSE (Version::parse ("1.2a"));
}

TEST_CASE ("version ordering")
{
    CHECK (Version { 0, 2, 0 } > Version { 0, 1, 9 });
    CHECK (Version { 1, 0, 0 } > Version { 0, 9, 9 });
    CHECK (Version { 0, 1, 1 } > Version { 0, 1, 0 });
    CHECK_FALSE (Version { 0, 1, 0 } > Version { 0, 1, 0 });
    CHECK (Version { 0, 10, 0 } > Version { 0, 9, 0 });   // numeric, not alphabetical
    CHECK (Version { 0, 1, 0 }.toString() == "0.1.0");
}

TEST_CASE ("isNewerVersion compares release tags with the running version")
{
    CHECK (isNewerVersion ("v0.2.0", "0.1.0"));
    CHECK_FALSE (isNewerVersion ("v0.1.0", "0.1.0"));
    CHECK_FALSE (isNewerVersion ("v0.1.0", "0.2.0"));
    CHECK_FALSE (isNewerVersion ("nightly", "0.1.0"));
    CHECK_FALSE (isNewerVersion ("v0.2.0", "garbage"));
}
