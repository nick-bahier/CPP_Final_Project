#pragma once

#include "core/types.hpp"
#include "portfolio/portfolio.hpp"
#include "strategy/signal.hpp"
#include <cmath>
#include <concepts>
#include <ostream>

namespace cpp_final_project {

struct KellySize {
    explicit KellySize(double win_rate       = 0.55,
                       double win_loss_ratio = 1.5,
                       double max_pct        = 0.25)
        : win_rate_(win_rate)
        , win_loss_ratio_(win_loss_ratio)
        , max_pct_(max_pct)
    {}

    double operator()(const Signal& sig,
                      const Portfolio& p,
                      double price) const {
        if (price <= 0.0) return 0.0;
        double q       = 1.0 - win_rate_;
        double kelly_f = (win_rate_ * win_loss_ratio_ - q)
                       / win_loss_ratio_;
        kelly_f = std::min(kelly_f, max_pct_);
        kelly_f *= sig.strength;
        if (kelly_f <= 0.0) return 0.0;
        return std::floor(p.cash() * kelly_f / price);
    }

private:
    double win_rate_;
    double win_loss_ratio_;
    double max_pct_;
};

template<typename SizingPolicy = KellySize>
requires std::invocable<SizingPolicy,
                        const Signal&,
                        const Portfolio&,
                        double>
struct PositionSizer {

    explicit PositionSizer(SizingPolicy policy = SizingPolicy{})
        : policy_(policy) {}

    double size_for(const Signal&    signal,
                    const Portfolio& portfolio,
                    double           price) const {
        return policy_(signal, portfolio, price);
    }

    friend std::ostream& operator<<(std::ostream& os,
                                    const PositionSizer&) {
        os << "[PositionSizer]";
        return os;
    }

private:
    SizingPolicy policy_;
};

using KellySizer = PositionSizer<KellySize>;

} // namespace cpp_final_project
