#pragma once

#include "types.hpp"
#include <ostream>

namespace cpp_final_project {

    struct Bar {
        Symbol symbol;
        Timestamp timestamp;
        Price open;
        Price high;
        Price low;
        Price close;
        Volume volume;

        // helper functions
        Price mid() const { return (high + low) / 2.0; }

        Price spread() const { return high - low; }

        bool is_bullish() const { return close > open; }

        bool is_bearish() const { return close < open; }


        //Custom ouput
        friend std::ostream &operator<<(std::ostream &os, const Bar& b) {
            os << "[" << b.symbol << "] "
               << "Open:" << b.open << " "
               << "High:" << b.high << " "
               << "Low:" << b.low << " "
               << "Close:" << b.close << " "
               << "Volume:" << b.volume;
            return os;
        }
    };
}