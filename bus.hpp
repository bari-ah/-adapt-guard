#pragma once
#include <cmath>
#include <string>

enum class BusMode { NOMINAL, DEGRADED, SHED_LOAD, ISOLATE_BUS };

static inline const char* mode_name(BusMode m) {
    switch (m) {
        case BusMode::NOMINAL: return "NOMINAL";
        case BusMode::DEGRADED: return "DEGRADED";
        case BusMode::SHED_LOAD: return "SHED_LOAD";
        case BusMode::ISOLATE_BUS: return "ISOLATE_BUS";
    }
    return "UNKNOWN";
}

static inline double v_oc(double soc) {
    return 3.0 + 0.9 * soc;
}

class PowerBus {
public:
    double r_int_base = 0.05;
    double r_int = 0.05;
    double sensor_drift = 0.0;
    bool relay_stuck_open = false;
    bool r_int_jump = false;
    double v_nom = 0.0;
    double r_v = 0.0;
    BusMode mode = BusMode::NOMINAL;

    void inject_sensor_drift(double d) { sensor_drift = d; }
    void inject_relay_stuck_open(bool b) { relay_stuck_open = b; }
    void inject_r_int_jump(bool b) { r_int_jump = b; }

    void step(double soc, double i_load, double v_meas) {
        double eff_r = r_int_base;
        if (r_int_jump) eff_r = r_int_base * 5.0;
        r_int = eff_r;

        double v_ideal = v_oc(soc) - i_load * eff_r;

        if (relay_stuck_open) {
            v_nom = 0.0;
            mode = BusMode::ISOLATE_BUS;
            r_v = std::abs(v_meas - v_nom);
            return;
        }

        v_nom = v_ideal;
        double v_meas_used = v_meas + sensor_drift;
        r_v = std::abs(v_meas_used - v_nom);

        if (r_v > 0.5) {
            mode = BusMode::DEGRADED;
        } else if (i_load > 2.0) {
            mode = BusMode::SHED_LOAD;
        } else {
            mode = BusMode::NOMINAL;
        }
    }
};
