#pragma once

#include <string>

namespace quant {

/// \brief Port: destination for computed indicator values.
///
/// The engine writes text rows; concrete destinations (console, file, socket)
/// are adapters. Kept as a port so the engine never depends on a particular
/// output — see docs/adr/ADR-0002.
class IndicatorSink {
public:
    virtual ~IndicatorSink() = default;

    /// \brief Emit one line/row of output.
    virtual void write(const std::string& line) = 0;
};

} // namespace quant
