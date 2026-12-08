#ifndef SimulationEngine_HPP
#define SimulationEngine_HPP
#include "House.hpp"
#include "GridSource.hpp"
#include "SolarSource.hpp"
#include "BatterySource.hpp"
#include "StatisticsReport.hpp"

class SimulationEngine{
    const House& house;
    const GridSource& grid;
    const ElectricitySource& grid_supply;
    const ElectricitySource& solar_supply;
    const BatterySource& battery;
    public:
        SimulationEngine(const House& home, const GridSource& grid_source, const SolarSource& solar_source, const BatterySource& battery_source);
        SimulationEngine(const SimulationEngine&) = delete;
        SimulationEngine& operator=(const SimulationEngine&) = delete;
        bool runDay(double unit_rate, StatisticsReport& report, bool allow_grid_charging = false) const;
        bool runPeriod(int start_minute, int duration_minutes, double unit_rate, StatisticsReport& report, bool allow_grid_charging = false) const;
};
#endif