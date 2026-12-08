#ifndef ScheduledAppliance_HPP
#define ScheduledAppliance_HPP
#include"Appliance.hpp"

class ScheduledAppliance: public Appliance{
    int start_minute, end_minute;
    public:
        ScheduledAppliance(string nam = "Appliance", double power = 0, int qty = 1);
        bool setSchedule(int start, int end);
        int getStartMinute() const;
        int getEndMinute() const;
        bool isRunningAt(int minute) const override;
        Appliance* clone() const override;
        string getTypeName() const override;
};
#endif
