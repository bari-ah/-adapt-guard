# adapt-guard

`adapt-guard` is a C++20 service for DC power-bus residual monitoring, fault
injection, and 18650 Li-ion state-of-health (SoH) estimation. It is modeled on
NASA Ames's ADAPT electrical power testbed and NASA PCoE battery aging runs
(`B0005`, `B0006`, `B0007`, and `B0018`), with a nominal capacity of `2.0 Ah`
and an end-of-life capacity of `1.4 Ah`.

## Model

- Capacity is integrated across a discharge trace: `Q = integral(|I(t)| dt)`.
- State of health is estimated as `SoH = Q / 2.0 Ah`, clamped to `[0, 1]`.
- Nominal bus voltage and voltage residual are:
  - `v_nom = v_oc(soc) - i_load * r_int`
  - `r_v = |v_meas - v_nom|`
- Bus operating modes: `NOMINAL` → `DEGRADED` → `SHED_LOAD` → `ISOLATE_BUS`.
- Fault flags: `r_int_jump`, `relay_stuck_open`, and `sensor_drift`.

## Files

- `CMakeLists.txt` — C++20 build configuration; fetches `cpp-httplib` and
  `nlohmann/json`.
- `battery.hpp` — discharge-trace capacity integration and a built-in sample run.
- `bus.hpp` — DC bus voltage model, residual check, fault injection, and mode
  transitions.
- `main.cpp` — HTTP server exposing `/health`, `/telemetry`, and
  `/fault-inject` on port `8080`.

## Build and run

```bash
cmake -B build && cmake --build build
./build/adapt-guard
```

The server listens on `0.0.0.0:8080`.

## Smoke tests

With the service running:

```bash
curl -s http://localhost:8080/health; echo
curl -s -X POST http://localhost:8080/telemetry \
  -H "Content-Type: application/json" \
  -d '{"soc":0.8,"i_load":2.0,"v_meas":3.85}'; echo
curl -s -X POST http://localhost:8080/fault-inject \
  -H "Content-Type: application/json" \
  -d '{"r_int_jump":true}'; echo
```

`/fault-inject` accepts one or more fault properties as JSON fields. For example,
send `{"sensor_drift":0.1}` to set sensor drift or
`{"relay_stuck_open":true}` to simulate a stuck-open relay. The endpoint updates
the fault state; send telemetry afterward to evaluate the bus with that fault.

Typical responses for the health check and telemetry request above are:

```json
{"battery_ah":2.0,"mode":"NOMINAL","r_v":0.0,"soc":1.0,"soh":1.0,"status":"ok","v_nom":0.0}
{"mode":"NOMINAL","r_int_jump":false,"r_v":0.22999999999999998,"relay_stuck_open":false,"sensor_drift":0.0,"v_nom":3.62}
```

The fault-injection request returns a response shaped like:

```json
{"mode":"NOMINAL","ok":true}
```
