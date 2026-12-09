#include <algorithm>
#include <cctype>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <sstream>
#include <string>

#include "quant/console_sink.hpp"
#include "quant/csv_feed.hpp"
#include "quant/engine.hpp"
#include "quant/simulated_feed.hpp"

namespace {

constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();

double val(std::optional<double> o) { return o ? *o : kNaN; }

std::string fmt(double v) {
    std::ostringstream os;
    os << std::fixed << std::setprecision(6) << v;
    return os.str();
}

void print_usage(const char* argv0) {
    std::cerr << "usage: " << argv0 << " [--bars N] [--csv PATH]\n"
              << "  --bars N   run over N simulated bars (default 500)\n"
              << "  --csv PATH read bars from a CSV file "
                 "(timestamp,open,high,low,close,volume)\n";
}

} // namespace

/// \brief Composition root: wires a feed (simulated or CSV), the engine and
/// the console sink together. This is the only place where concrete adapters
/// are named (see ADR-0002).
int main(int argc, char** argv) {
    std::size_t num_bars = 500;
    std::string csv_path;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--bars" && i + 1 < argc) {
            num_bars = static_cast<std::size_t>(std::stoull(argv[++i]));
        } else if (arg == "--csv" && i + 1 < argc) {
            csv_path = argv[++i];
        } else if (arg == "--help" || arg == "-h") {
            print_usage(argv[0]);
            return 0;
        } else if (!arg.empty() && arg[0] != '-' &&
                   std::all_of(arg.begin(), arg.end(),
                               [](unsigned char c) { return std::isdigit(c); })) {
            // bare positional number = number of bars (backward compatible)
            num_bars = static_cast<std::size_t>(std::stoull(arg));
        } else {
            std::cerr << "unknown argument: " << arg << "\n";
            print_usage(argv[0]);
            return 2;
        }
    }

    std::unique_ptr<quant::PriceFeed> feed;
    if (!csv_path.empty()) {
        feed = std::make_unique<quant::CsvFeed>(csv_path);
    } else {
        feed = std::make_unique<quant::SimulatedFeed>(num_bars);
    }

    quant::ConsoleSink sink(std::cout);
    quant::IndicatorEngine engine;

    sink.write("timestamp,sma,ema,wma,rsi,macd,macd_signal,macd_hist,"
               "stoch_k,stoch_d,roc,momentum,williams_r,cci,true_range,atr,"
               "bb_middle,bb_upper,bb_lower,rolling_var,rolling_stddev,"
               "hist_vol,obv,vwap,simple_return,log_return");

    while (const auto bar = feed->next()) {
        engine.on_bar(*bar);

        const auto macd = engine.macd.value();
        const auto stoch = engine.stoch.value();
        const auto bb = engine.bollinger.value();

        std::ostringstream line;
        line << bar->timestamp << ','
             << fmt(val(engine.sma.value())) << ','
             << fmt(val(engine.ema.value())) << ','
             << fmt(val(engine.wma.value())) << ','
             << fmt(val(engine.rsi.value())) << ','
             << fmt(macd ? macd->macd : kNaN) << ','
             << fmt(macd ? macd->signal : kNaN) << ','
             << fmt(macd ? macd->histogram : kNaN) << ','
             << fmt(stoch ? stoch->k : kNaN) << ','
             << fmt(stoch ? stoch->d : kNaN) << ','
             << fmt(val(engine.roc.value())) << ','
             << fmt(val(engine.momentum.value())) << ','
             << fmt(val(engine.williams_r.value())) << ','
             << fmt(val(engine.cci.value())) << ','
             << fmt(val(engine.true_range.value())) << ','
             << fmt(val(engine.atr.value())) << ','
             << fmt(bb ? bb->middle : kNaN) << ','
             << fmt(bb ? bb->upper : kNaN) << ','
             << fmt(bb ? bb->lower : kNaN) << ','
             << fmt(val(engine.rolling_variance.value())) << ','
             << fmt(val(engine.rolling_stddev.value())) << ','
             << fmt(val(engine.hist_vol.value())) << ','
             << fmt(val(engine.obv.value())) << ','
             << fmt(val(engine.vwap.value())) << ','
             << fmt(val(engine.simple_returns.value())) << ','
             << fmt(val(engine.log_returns.value()));

        sink.write(line.str());
    }

    return 0;
}
