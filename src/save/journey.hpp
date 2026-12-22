#pragma once
#include "run/race.hpp"

namespace hmh::ui {
// Stage numbers are one-based on disk. Zero means there is no failed
// stage. Only an uninterrupted Journey can advance the arrival list.
struct Journey {
    unsigned reached{1}, failed{};
    bool skip{};
    std::array<unsigned,run::Race::stages> records{};

    bool valid() const {
        return reached && reached<=records.size() && failed<=records.size();
    }
    bool open(unsigned place,unsigned last,bool review) const {
        // Re-entry is a retry point inside the finale, never a new start.
        return place>0 && place<=run::Race::places && place<=last &&
               last<=records.size() && (review || place<=reached);
    }
    bool canPractice(unsigned last,bool) const {
        // A player may lose beyond the end of their earned map on a
        // chapter run. Allow just that retry without granting a start.
        return failed && failed<=last && last<=records.size();
    }
    bool observe(const run::Race& race,unsigned place) {
        const auto& s=race.now;
        bool change=false;
        if (!race.practice) {
            if (race.origin==run::Route::paris && place>reached && place<=records.size()) {
                reached=place;
                change=true;
            }
            auto& best=records.at(unsigned(race.origin));
            if (s.score>best) {
                best=s.score;
                change=true;
            }
        }
        if (s.finish==run::Finish::lost && failed!=place) {
            failed=place;
            change=true;
        } else if (s.finish==run::Finish::won && failed &&
                   failed>unsigned(race.origin) && failed<=unsigned(race.end())+1) {
            failed=0;
            change=true;
        }
        return change;
    }
};
} // namespace hmh::ui
