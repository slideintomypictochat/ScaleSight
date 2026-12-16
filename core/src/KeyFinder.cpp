#include "scalesight/KeyFinder.h"
#include <algorithm>
#include <cmath>

namespace scalesight
{
    namespace
    {
        constexpr double heldWeightPerSecond = 0.4;
        constexpr double usedThreshold = 0.1;    // a note counts as "used" above 10% of the strongest
        constexpr double fitWeight = 0.60, coverageWeight = 0.15, tonicWeight = 0.22;   // + scale prior (max 0.03)
    }

    KeyFinder::KeyFinder (double halfLife) : halfLifeSeconds (halfLife > 0.0 ? halfLife : 8.0) {}

    void KeyFinder::noteOn (int pc, double w)
    {
        if (w > 0.0)
            weights[(size_t) wrapPitchClass (pc)] += w;
    }

    void KeyFinder::addHeldTime (int pc, double seconds)
    {
        if (seconds > 0.0)
            weights[(size_t) wrapPitchClass (pc)] += seconds * heldWeightPerSecond;
    }

    void KeyFinder::addTonicEvidence (int pc, double w)
    {
        if (w > 0.0)
            tonic[(size_t) wrapPitchClass (pc)] += w;
    }

    void KeyFinder::advance (double seconds)
    {
        if (seconds <= 0.0)
            return;

        const double factor = std::exp2 (-seconds / halfLifeSeconds);
        for (auto& w : weights) w *= factor;
        for (auto& t : tonic)   t *= factor;
    }

    void KeyFinder::reset()
    {
        weights.fill (0.0);
        tonic.fill (0.0);
    }

    bool KeyFinder::hasEnoughData() const
    {
        double total = 0.0, maxW = 0.0;
        for (double w : weights)
        {
            total += w;
            maxW = std::max (maxW, w);
        }

        if (total < 1.5)
            return false;

        int distinct = 0;
        for (double w : weights)
            if (w >= usedThreshold * maxW)
                ++distinct;

        return distinct >= 3;
    }

    double KeyFinder::score (int root, ScaleType type) const
    {
        root = wrapPitchClass (root);
        const auto notes = scaleNotes (root, type);

        double total = 0.0, inside = 0.0, maxW = 0.0, maxT = 0.0;
        for (int pc = 0; pc < 12; ++pc)
        {
            const double w = weights[(size_t) pc];
            total += w;
            maxW = std::max (maxW, w);
            maxT = std::max (maxT, tonic[(size_t) pc]);
            if (notes.contains (pc))
                inside += w;
        }

        if (total <= 0.0)
            return 0.0;

        const double fit = inside / total;

        int used = 0;
        for (int pc = 0; pc < 12; ++pc)
            if (notes.contains (pc) && weights[(size_t) pc] >= usedThreshold * maxW)
                ++used;
        const double coverage = (double) used / (double) notes.size();

        const double tonicPlayed = weights[(size_t) root] / maxW;
        const double tonicAsRoot = maxT > 0.0 ? tonic[(size_t) root] / maxT : tonicPlayed;
        const double tonicScore = 0.4 * tonicPlayed + 0.6 * tonicAsRoot;

        const double total01 = fitWeight * fit + coverageWeight * coverage + tonicWeight * tonicScore
                             + scaleInfo (type).prior;
        return std::clamp (total01, 0.0, 1.0);
    }

    std::vector<ScaleMatch> KeyFinder::topMatches (int count) const
    {
        std::vector<ScaleMatch> all;
        if (count <= 0 || ! hasEnoughData())
            return all;

        all.reserve (12 * numScaleTypes);
        for (int root = 0; root < 12; ++root)
            for (int t = 0; t < numScaleTypes; ++t)
            {
                const auto type = (ScaleType) t;
                const double s = score (root, type);
                all.push_back ({ root, type, s, (int) std::lround (s * 100.0) });
            }

        std::stable_sort (all.begin(), all.end(), [] (const ScaleMatch& a, const ScaleMatch& b)
        {
            if (std::abs (a.score - b.score) > 1e-9)
                return a.score > b.score;
            return scaleInfo (a.type).rank < scaleInfo (b.type).rank;   // ties: the more common scale
        });

        if ((int) all.size() > count)
            all.resize ((size_t) count);
        return all;
    }
}
