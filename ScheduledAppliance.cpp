#include "ScheduledAppliance.hpp"

ScheduledAppliance::ScheduledAppliance(string name, double power_w, int qty):
    Appliance(name, power_w, qty), start_minute(0), end_minute(1440){}

bool ScheduledAppliance::setSchedule(int start, int end){
    if(start < 0 || start >= 1440 || end < 0 || end > 1440 ||
       start % 30 != 0 || end % 30 != 0 || start == end) return false;
    start_minute = start;
    end_minute = end;
    return true;
}

int ScheduledAppliance::getStartMinute() const{return start_minute;}
int ScheduledAppliance::getEndMinute() const{return end_minute;}

bool ScheduledAppliance::isRunningAt(int minute) const{
    if(!isEnabled() || minute < 0 || minute >= 1440) return false;
    if(start_minute < end_minute) return minute >= start_minute && minute < end_minute;
    // An overnight schedule covers both sides of midnight.
    return minute >= start_minute || minute < end_minute;
}

Appliance* ScheduledAppliance::clone() const{return new ScheduledAppliance(*this);}
string ScheduledAppliance::getTypeName() const{return "Scheduled";}