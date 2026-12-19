#pragma once
#include <functional>
#include <tuple>
#include <utility>
#include <vector>

namespace hmh {
// Register listeners before stepping. Synchronous delivery preserves registration order.
template<class... Events> class EventBus {
    template<class T> using List = std::vector<std::function<void(const T&)>>;
    std::tuple<List<Events>...> listeners;

public:
    template<class T> void on(std::function<void(const T&)> listener) {
        std::get<List<T>>(listeners).push_back(std::move(listener));
    }
    template<class T> void emit(const T& event) const {
        for (const auto& listener : std::get<List<T>>(listeners)) listener(event);
    }
};
} // namespace hmh
