#include"StatisticsReport.hpp"
#include"SimulationEngine.hpp"

StatisticsReport::StatisticsReport(): steps(), step_count(0), demand_kwh(0), grid_kwh(0), unmet_kwh(0), estimated_cost(0), peak_load(0){}

void StatisticsReport::addStep(const DailyStep& day_step, double unit_rate){
    if(step_count == 48) return;
    steps[step_count++] = day_step;
    demand_kwh += day_step.demand_wh / 1000;
    // Grid energy used to charge the battery is also billed.
    double grid_import_kwh = (day_step.grid_wh + day_step.grid_charge_wh) / 1000;
    grid_kwh += grid_import_kwh;
    solar_kwh += day_step.solar_wh / 1000;
    battery_kwh += day_step.battery_wh / 1000;
    curtailed_kwh += day_step.curtailed_wh / 1000;
    loss_kwh += day_step.loss_wh / 1000;
    unmet_kwh += day_step.unmet_wh / 1000;
    estimated_cost += grid_import_kwh * unit_rate;
    if(day_step.demand_wh * 2 > peak_load) peak_load = day_step.demand_wh * 2;
}
int StatisticsReport::getStepCount() const{return step_count;}
const DailyStep* StatisticsReport::getStep(int idx) const{
    return (*this)[idx];
}
const DailyStep* StatisticsReport::operator[](int idx) const{
    if(idx < 0 || idx >= step_count) return nullptr;
    return &steps[idx];
}
double StatisticsReport::getDemandKWh() const{return demand_kwh;}
double StatisticsReport::getGridKWh() const{return grid_kwh;}
double StatisticsReport::getSolarKWh() const{return solar_kwh;}
double StatisticsReport::getBatteryKWh() const{return battery_kwh;}
double StatisticsReport::getCurtailedKWh() const{return curtailed_kwh;}
double StatisticsReport::getLossKWh() const{return loss_kwh;}
void StatisticsReport::setBatteryEnergy(double initial_wh, double final_wh){
    initial_energy = initial_wh;
    final_energy = final_wh;
}
double StatisticsReport::getUnmetKWh() const{return unmet_kwh;}
double StatisticsReport::getEstimatedCost() const{return estimated_cost;}
double StatisticsReport::getPeakLoad() const{return peak_load;}
double StatisticsReport::getEnergyBalanceError() const{
    // Storage depletion counts as input; losses and unused solar count as output.
    double input_kwh = solar_kwh + grid_kwh + (initial_energy - final_energy) / 1000;
    double output_kwh = demand_kwh - unmet_kwh + curtailed_kwh + loss_kwh;
    return input_kwh - output_kwh;
}

bool StatisticsReport::calculateDay(const House& home, const GridSource& grid, double unit_rate){
    SolarSource solar;
    BatterySource battery;
    solar.setEnabled(false);
    battery.setEnabled(false);
    return SimulationEngine(home, grid, solar, battery).runDay(unit_rate, *this);
}
