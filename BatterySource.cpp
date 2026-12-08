#include"BatterySource.hpp"
#include<cmath>

BatterySource::BatterySource(): ElectricitySource("Battery"), voltage(12), capacity_ah(100),
    initial_charge(100), stored_energy(1200), efficiency(90), reserve_percent(20),
    inverter_limit(600), charge_limit(300){}

bool BatterySource::setData(double volt, double ah, double initial, double eff,
                           double reserve, double inverter, double charge_power){
    if(!isfinite(volt) || !isfinite(ah) || !isfinite(initial) || !isfinite(eff) ||
       !isfinite(reserve) || !isfinite(inverter) || !isfinite(charge_power)) return false;
    if(volt <= 0 || volt > 600 || ah < 0 || ah > 10000 || initial < 0 || initial > 100)
        return false;
    if(eff <= 0 || eff > 100 || reserve < 0 || reserve > 100 || inverter <= 0 ||
       inverter > 100000 || charge_power < 0 || charge_power > 100000) return false;
    voltage = volt;
    capacity_ah = ah;
    initial_charge = initial;
    efficiency = eff;
    reserve_percent = reserve;
    inverter_limit = inverter;
    charge_limit = charge_power;
    resetCharge();
    return true;
}
double BatterySource::getVoltage() const{return voltage;}
double BatterySource::getCapacityAh() const{return capacity_ah;}
double BatterySource::getInitialCharge() const{return initial_charge;}
double BatterySource::getStoredEnergy() const{return stored_energy;}
double BatterySource::getEfficiency() const{return efficiency;}
double BatterySource::getReservePercent() const{return reserve_percent;}
double BatterySource::getInverterLimit() const{return inverter_limit;}
double BatterySource::getChargeLimit() const{return charge_limit;}
double BatterySource::getChargePercent() const{
    if(voltage * capacity_ah == 0) return 0;
    return stored_energy / (voltage * capacity_ah) * 100;
}
double BatterySource::getUsableEnergy() const{
    // Keep the configured reserve in storage even during an outage.
    double usable = stored_energy - voltage * capacity_ah * reserve_percent / 100;
    if(usable < 0) usable = 0;
    return usable;
}
void BatterySource::resetCharge(){stored_energy = voltage * capacity_ah * initial_charge / 100;}

double BatterySource::charge(double energy_wh){
    if(!isEnabled() || !isfinite(energy_wh) || energy_wh <= 0) return 0;
    if(energy_wh > charge_limit * 0.5) energy_wh = charge_limit * 0.5;
    // Only 95% of the accepted input becomes stored energy.
    double input_needed = (voltage * capacity_ah - stored_energy) / 0.95;
    if(energy_wh > input_needed) energy_wh = input_needed;
    if(energy_wh < 0) return 0;
    stored_energy += energy_wh * 0.95;
    return energy_wh;
}
double BatterySource::supplyEnergy(double request_wh){
    if(!isEnabled() || !isfinite(request_wh) || request_wh <= 0) return 0;
    double available = getAvailablePower(0) * 0.5;
    if(request_wh > available) request_wh = available;
    // The battery must spend more energy than the inverter can deliver.
    stored_energy -= request_wh / (efficiency / 100);
    return request_wh;
}
double BatterySource::estimateRuntime(double load_watts) const{
    if(!isEnabled() || !isfinite(load_watts) || load_watts <= 0 || load_watts > inverter_limit)
        return 0;
    return getUsableEnergy() * efficiency / 100 / load_watts;
}
double BatterySource::getAvailablePower(int minute) const{
    if(!isEnabled() || minute < 0 || minute >= 1440) return 0;
    // Express deliverable half-hour energy as watts before applying the inverter cap.
    double available = getUsableEnergy() * efficiency / 100 / 0.5;
    if(available > inverter_limit) available = inverter_limit;
    return available;
}