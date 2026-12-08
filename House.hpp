#ifndef House_HPP
#define House_HPP
#include"Floor.hpp"
#include<deque>

// Holds the floors whose loads make up the household demand.
class House
{
    string home_n;
    std::deque<Floor> floors;
    public:
        House(string new_home_name = "My house");
        string getHouseName() const;
        bool setHouseName(string new_home_name);
        int getFloorCount() const;
        Floor& getFloor(int floor_index = 0);
        const Floor& getFloor(int floor_index = 0) const;
        Floor* getFloor(const string& name);
        void addFloor();
        bool removeFloor(int floor_index);
        double getTotalLoad(int minute) const;
        double getBackupLoad(int minute) const;
};
#endif