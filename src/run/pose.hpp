#pragma once
#include "race.hpp"

namespace hmh::run {
// Absolute time in the source takes. Mix each successive sample into the
// accumulated pose. Share the exact same weights with the groom and lighting.
struct Layer {
    double frame{}, weight{};
};
struct Flight {
    double still{}, air{}, orbit{}, brake{}, settle{}, flare{}, dive{};
};
struct Pose {
    Flight flight;
    Layer gait, wrap, face, action;
    double course{}, her{}, his{}, gap{}, tension{}, impact{}, chaos{};
    Reaction reaction{Reaction::forward};
    Action move{};
    bool mirrored{};

    Pose(const Race&, double alpha);
    const Layer& dominant() const;
};
} // namespace hmh::run
