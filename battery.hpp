#pragma once
#include <vector>
#include <string>
#include <fstream>
#include <cmath>

struct Trace {
    std::vector<double> t;
    std::vector<double> i;
};

static inline std::vector<std::string> split_line(const std::string& line, char sep = ',') {
    std::vector<std::string> parts;
    std::string cur;
    for (char c : line) {
        if (c == sep) {
            parts.push_back(cur);
            cur.clear();
        } else {
            cur.push_back(c);
        }
    }
    parts.push_back(cur);
    return parts;
}

static inline bool parse_double(const std::string& s, double& out) {
    try {
        size_t pos = 0;
        out = std::stod(s, &pos);
        return true;
    } catch (...) {
        return false;
    }
}

Trace load_trace(const std::string& path) {
    Trace tr;
    std::ifstream f(path);
    if (!f) return tr;
    std::string line;
    while (std::getline(f, line)) {
        if (line.empty()) continue;
        auto parts = split_line(line);
        if (parts.size() < 2) continue;
        double a, b;
        if (!parse_double(parts[0], a) || !parse_double(parts[1], b)) continue;
        tr.t.push_back(a);
        tr.i.push_back(b);
    }
    return tr;
}

Trace built_in_trace() {
    Trace tr;
    const double tt[] = {0, 1800, 3600, 5400, 7200};
    const double ii[] = {1.0, 1.0, 1.0, 1.0, 1.0};
    for (int k = 0; k < 5; ++k) {
        tr.t.push_back(tt[k]);
        tr.i.push_back(ii[k]);
    }
    return tr;
}

double trapz_ah(const Trace& tr) {
    double sum = 0.0;
    for (size_t k = 1; k < tr.t.size(); ++k) {
        double dt = tr.t[k] - tr.t[k - 1];
        double avg_i = 0.5 * (tr.i[k] + tr.i[k - 1]);
        sum += avg_i * dt;
    }
    return sum / 3600.0;
}

class Battery {
public:
    double rated = 2.0;
    double ah = 0.0;
    double soh = 0.0;
    double soc = 1.0;

    void load_csv(const std::string& path) {
        update(load_trace(path));
    }

    void use_built_in() {
        update(built_in_trace());
    }

    void update(const Trace& tr) {
        ah = trapz_ah(tr);
        soh = ah / rated;
        if (soh > 1.0) soh = 1.0;
        if (soh < 0.0) soh = 0.0;
        soc = soh;
    }
};
