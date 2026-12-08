#include "SolarSource.hpp"
#include <cmath>

SolarSource::SolarSource(): ElectricitySource("Solar"), panel_count(2), panel_power(400){}

bool SolarSource::setData(int count, double power_w){
    if(count < 0 || count > 100 || !std::isfinite(power_w) || power_w < 0 || power_w > 2000)
        return false;
    panel_count = count;
    panel_power = power_w;
    return true;
}
int SolarSource::getPanelCount() const{return panel_count;}
double SolarSource::getPanelPower() const{return panel_power;}

double SolarSource::getAvailablePower(int minute) const{
    // Model daylight with straight lines from sunrise to noon to sunset.
    if(!isEnabled() || minute <= 360 || minute >= 1080) return 0;
    return panel_count * panel_power * (1.0 - std::abs(minute - 720) / 360.0);
}
