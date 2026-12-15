#pragma once
#include <optional>
#include <string>
#include <string_view>

namespace scalesight
{
    /** A release version: MAJOR.MINOR.PATCH, e.g. "0.2.0" or a GitHub tag "v0.2.0".
        During the v1 build-up, MINOR is the stage number (0.1.x = stage 1, ... 0.5.x = stage 5);
        1.0.0 is the finished v1. */
    struct Version
    {
        int major = 0, minor = 0, patch = 0;

        /** Accepts "1.2.3", "v1.2.3", "1.2" (patch 0). Anything after a '-' or '+' is ignored
            ("1.2.3-beta" -> 1.2.3). Returns nothing for text that isn't a version. */
        static std::optional<Version> parse (std::string_view text);

        std::string toString() const;

        friend bool operator== (const Version& a, const Version& b) noexcept
        {
            return a.major == b.major && a.minor == b.minor && a.patch == b.patch;
        }
        friend bool operator!= (const Version& a, const Version& b) noexcept { return ! (a == b); }
        friend bool operator< (const Version& a, const Version& b) noexcept
        {
            if (a.major != b.major) return a.major < b.major;
            if (a.minor != b.minor) return a.minor < b.minor;
            return a.patch < b.patch;
        }
        friend bool operator> (const Version& a, const Version& b) noexcept  { return b < a; }
    };

    /** True when `latest` parses as a version newer than `current`. */
    bool isNewerVersion (std::string_view latest, std::string_view current);
}
