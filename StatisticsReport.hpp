#ifndef StatisticsReport_HPP
#define StatisticsReport_HPP
#include "House.hpp"
#include "GridSource.hpp"

struct DailyStep{
    int minute;
    double demand_wh, grid_wh;
    double unmet_wh;
    bool grid_available;
    double solar_wh = 0, solar_to_load_wh = 0, battery_wh = 0;
    double charge_wh = 0, loss_wh = 0, curtailed_wh = 0, battery_percent = 0;
    double grid_charge_wh = 0;
};

class StatisticsReport{
    DailyStep steps[48];
    int step_count;
    double demand_kwh, grid_kwh, unmet_kwh;
    double estimated_cost, peak_load;
    double solar_kwh = 0, battery_kwh = 0, curtailed_kwh = 0, loss_kwh = 0;
    double initial_energy = 0, final_energy = 0;
    public:
        StatisticsReport();
        bool calculateDay(const House& home, const GridSource& grid, double unit_rate);
        void addStep(const DailyStep& day_step, double unit_rate);
        int getStepCount() const;
        const DailyStep* getStep(int idx) const;
        const DailyStep* operator[](int idx) const;
        double getDemandKWh() const;
        double getGridKWh() const;
        double getSolarKWh() const;
        double getBatteryKWh() const;
        double getCurtailedKWh() const;
        double getLossKWh() const;
        void setBatteryEnergy(double initial_wh, double final_wh);
        double getUnmetKWh() const;
        double getEstimatedCost() const;
        double getPeakLoad() const;
        double getEnergyBalanceError() const;
};
#endif
