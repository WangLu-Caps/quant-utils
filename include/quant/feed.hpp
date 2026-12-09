#pragma once

#include <optional>

#include "quant/types.hpp"

namespace quant {

/// \brief Port: a source of market data (bars).
///
/// Domain code (the engine) depends only on this interface. Concrete sources
/// (simulated feed, CSV reader, exchange adapter) are adapters that implement
/// it — see docs/adr/ADR-0002 (ports and adapters).
class PriceFeed {
public:
    virtual ~PriceFeed() = default;

    /// \brief Produce the next bar, or \c std::nullopt when the stream ends.
    virtual std::optional<Bar> next() = 0;
};

} // namespace quant
