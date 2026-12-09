#include "quant/console_sink.hpp"

#include <ostream>

namespace quant {

ConsoleSink::ConsoleSink(std::ostream& out) : out_(out) {}

void ConsoleSink::write(const std::string& line) { out_ << line << '\n'; }

} // namespace quant
