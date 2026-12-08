#ifndef BatterySource_HPP
#define BatterySource_HPP
#include "ElectricitySource.hpp"

class BatterySource: public ElectricitySource{
    double voltage, capacity_ah;
    double initial_charge, stored_energy;
    double efficiency, reserve_percent;
    double inverter_limit, charge_limit;

    public:
        BatterySource();
        bool setData(double volt, double ah, double initial, double eff,
                     double reserve, double inverter, double charge_power);
        double getVoltage() const;
        double getCapacityAh() const;
        double getInitialCharge() const;
        double getStoredEnergy() const;
        double getChargePercent() const;
        double getEfficiency() const;
        double getReservePercent() const;
        double getInverterLimit() const;
        double getChargeLimit() const;
        double getUsableEnergy() const;
        void resetCharge();
        double charge(double energy_wh);
        double supplyEnergy(double request_wh);
        double estimateRuntime(double load_watts) const;
        double getAvailablePower(int minute) const override;
};
#endif