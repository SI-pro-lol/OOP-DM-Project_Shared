#ifndef SolarSource_HPP
#define SolarSource_HPP
#include "ElectricitySource.hpp"

class SolarSource: public ElectricitySource{
    int panel_count;
    double panel_power;
    public:
        SolarSource();
        bool setData(int count, double power_w);
        int getPanelCount() const;
        double getPanelPower() const;
        double getAvailablePower(int minute) const override;
};
#endif