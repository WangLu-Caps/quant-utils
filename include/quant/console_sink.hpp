#pragma once

#include <iosfwd>
#include <string>

#include "quant/sink.hpp"

namespace quant {

/// \brief Adapter: writes indicator rows to an output stream (stdout by default).
class ConsoleSink : public IndicatorSink {
public:
    explicit ConsoleSink(std::ostream& out);

    void write(const std::string& line) override;

private:
    std::ostream& out_;
};

} // namespace quant
