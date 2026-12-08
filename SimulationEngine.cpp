#include"SimulationEngine.hpp"
#include<cmath>
#include<algorithm>

SimulationEngine::SimulationEngine(const House& home, const GridSource& grid_source,
                                   const SolarSource& solar_source, const BatterySource& battery_source):
    house(home), grid(grid_source), grid_supply(grid_source), solar_supply(solar_source),
    battery(battery_source){}

bool SimulationEngine::runDay(double unit_rate, StatisticsReport& report,
                             bool allow_grid_charging) const{
    return runPeriod(0, 1440, unit_rate, report, allow_grid_charging);
}

bool SimulationEngine::runPeriod(int start_minute, int duration_minutes,
                                 double unit_rate, StatisticsReport& report, bool allow_grid_charging) const{
    if(!isfinite(unit_rate) || unit_rate < 0 || unit_rate > 10000) return false;
    if(start_minute < 0 || start_minute >= 1440 || start_minute % 30 != 0 ||
       duration_minutes < 30 || duration_minutes > 1440 || duration_minutes % 30 != 0) return false;
    StatisticsReport daily_report;
    // Use a fresh battery state so repeating a run gives the same result.
    BatterySource working_battery = battery;
    working_battery.resetCharge();
    double initial_energy = working_battery.getStoredEnergy();

    for(int elapsed = 0; elapsed < duration_minutes; elapsed += 30){
        // Keep using the same daily schedules after midnight.
        int minute = (start_minute + elapsed) % 1440;
        DailyStep step = {};
        step.minute = minute;
        step.grid_available = grid.isGridAvailable(minute);
        step.demand_wh = house.getTotalLoad(minute) * 0.5;
        // Use solar first, then grid. Half an hour converts watts to Wh.
        step.solar_wh = solar_supply.getAvailablePower(minute) * 0.5;
        step.solar_to_load_wh = step.solar_wh;
        if(step.solar_to_load_wh > step.demand_wh) step.solar_to_load_wh = step.demand_wh;
        double remaining = step.demand_wh - step.solar_to_load_wh;
        const double grid_capacity_wh = grid_supply.getAvailablePower(minute) * 0.5;
        step.grid_wh = std::min(remaining, grid_capacity_wh);
        remaining -= step.grid_wh;

        // Remaining demand keeps the original share of backup-priority load.
        double backup_needed = 0;
        if(step.demand_wh > 0)
            backup_needed = remaining * (house.getBackupLoad(minute) * 0.5) / step.demand_wh;
        double before = working_battery.getStoredEnergy();
        step.battery_wh = working_battery.supplyEnergy(backup_needed);
        step.loss_wh = before - working_battery.getStoredEnergy() - step.battery_wh;
        step.unmet_wh = remaining - step.battery_wh;
        if(step.unmet_wh < 0) step.unmet_wh = 0;

        double surplus = step.solar_wh - step.solar_to_load_wh;
        if(step.battery_wh == 0){
            before = working_battery.getStoredEnergy();
            step.charge_wh = working_battery.charge(surplus);
            if(allow_grid_charging){
                double charge_budget = working_battery.getChargeLimit() * 0.5 - step.charge_wh;
                step.grid_charge_wh = working_battery.charge(std::min(charge_budget, grid_capacity_wh - step.grid_wh));
            }
            step.loss_wh += step.charge_wh + step.grid_charge_wh - (working_battery.getStoredEnergy() - before);
        }
        step.curtailed_wh = surplus - step.charge_wh;
        step.battery_percent = working_battery.isEnabled() ? working_battery.getChargePercent() : 0;
        daily_report.addStep(step, unit_rate);
    }
    daily_report.setBatteryEnergy(initial_energy, working_battery.getStoredEnergy());
    report = daily_report;
    return true;
}