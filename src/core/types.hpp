#pragma once
#include <cstdint>
#include <string>
#include <chrono>

namespace cpp_final_project {
    using Timestamp = std :: chrono :: system_clock :: time_point;
    using Price = double;
    using Quantity = double;
    using Volume = uint64_t;
    using Symbol = std :: string;
} // namespace cpp_final_project
