#pragma once

#include "core/types.hpp"
#include <ostream>

namespace cpp_final_project {

// Direction of a trading signal
    enum class Direction {
        Long, //Buy
        Short, // Sell
        Flat // Do nothing / exit
    };

// A Signal is what a Strategy produces after looking at a Bar
// It tells the order manager what to do
    struct Signal {
        Symbol symbol;
        Direction direction;
        double strength; // 0.0 to 1.0 - how confident of the stratgey

        //Custom stream output
        friend std::ostream &operator<<(std::ostream &os, const Signal &s) {
            os << "[Signal]" << s.symbol << " | ";
            switch (s.direction) {
                case Direction::Long:
                    os << "LONG";
                    break;
                case Direction::Short:
                    os << "SHORT";
                    break;
                case Direction::Flat:
                    os << "FLAT";
                    break;
            }
            os << " | strength: " << s.strength;
            return os;
        }
    };

} // namespace cpp_final_project
