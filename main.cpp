#include <httplib.h>
#include <nlohmann/json.hpp>
#include "battery.hpp"
#include "bus.hpp"

#include <iostream>

using json = nlohmann::json;

int main() {
    Battery battery;
    battery.use_built_in();

    PowerBus bus;

    httplib::Server svr;

    svr.Get("/health", [&](const httplib::Request&, httplib::Response& res) {
        json j;
        j["status"] = "ok";
        j["battery_ah"] = battery.ah;
        j["soh"] = battery.soh;
        j["soc"] = battery.soc;
        j["mode"] = mode_name(bus.mode);
        j["v_nom"] = bus.v_nom;
        j["r_v"] = bus.r_v;
        res.set_content(j.dump(), "application/json");
    });

    svr.Post("/telemetry", [&](const httplib::Request& req, httplib::Response& res) {
        json j = json::parse(req.body);
        double soc = j.value("soc", battery.soc);
        double i_load = j.value("i_load", 0.0);
        double v_meas = j.value("v_meas", 0.0);
        bus.step(soc, i_load, v_meas);

        json out;
        out["v_nom"] = bus.v_nom;
        out["r_v"] = bus.r_v;
        out["mode"] = mode_name(bus.mode);
        out["relay_stuck_open"] = bus.relay_stuck_open;
        out["r_int_jump"] = bus.r_int_jump;
        out["sensor_drift"] = bus.sensor_drift;
        res.set_content(out.dump(), "application/json");
    });

    svr.Post("/fault-inject", [&](const httplib::Request& req, httplib::Response& res) {
        json j = json::parse(req.body);
        if (j.contains("sensor_drift")) bus.inject_sensor_drift(j["sensor_drift"].get<double>());
        if (j.contains("relay_stuck_open")) bus.inject_relay_stuck_open(j["relay_stuck_open"].get<bool>());
        if (j.contains("r_int_jump")) bus.inject_r_int_jump(j["r_int_jump"].get<bool>());

        json out;
        out["ok"] = true;
        out["mode"] = mode_name(bus.mode);
        res.set_content(out.dump(), "application/json");
    });

    std::cout << "adapt-guard listening on :8080\n";
    svr.listen("0.0.0.0", 8080);
    return 0;
}
