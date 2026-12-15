#include "scalesight/Version.h"

namespace scalesight
{
    std::optional<Version> Version::parse (std::string_view text)
    {
        // Trim surrounding spaces and a leading 'v'/'V'.
        while (! text.empty() && (text.front() == ' ' || text.front() == '\t')) text.remove_prefix (1);
        while (! text.empty() && (text.back()  == ' ' || text.back()  == '\t' || text.back() == '\n' || text.back() == '\r'))
            text.remove_suffix (1);
        if (! text.empty() && (text.front() == 'v' || text.front() == 'V'))
            text.remove_prefix (1);

        // Drop pre-release / build suffixes.
        if (const auto cut = text.find_first_of ("-+"); cut != std::string_view::npos)
            text = text.substr (0, cut);

        int parts[3] { 0, 0, 0 };
        int numParts = 0;
        bool inNumber = false;

        for (const char c : text)
        {
            if (c >= '0' && c <= '9')
            {
                if (numParts >= 3)
                    return std::nullopt;
                if (parts[numParts] > 100000)
                    return std::nullopt;   // absurdly long number
                parts[numParts] = parts[numParts] * 10 + (c - '0');
                inNumber = true;
            }
            else if (c == '.' && inNumber)
            {
                ++numParts;
                inNumber = false;
            }
            else
            {
                return std::nullopt;
            }
        }

        if (! inNumber)
            return std::nullopt;   // empty, or ends with '.'

        ++numParts;
        if (numParts < 2)
            return std::nullopt;   // need at least MAJOR.MINOR

        return Version { parts[0], parts[1], parts[2] };
    }

    std::string Version::toString() const
    {
        return std::to_string (major) + "." + std::to_string (minor) + "." + std::to_string (patch);
    }

    bool isNewerVersion (std::string_view latest, std::string_view current)
    {
        const auto l = Version::parse (latest);
        const auto c = Version::parse (current);
        return l && c && *l > *c;
    }
}
