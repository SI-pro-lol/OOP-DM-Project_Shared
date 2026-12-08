#include"House.hpp"

House::House(string new_home_name): home_n("My house"), floors{Floor("Ground floor")}{
    setHouseName(new_home_name);
}
string House::getHouseName() const{return home_n;}
bool House::setHouseName(string new_home_name)
{
    if(new_home_name.empty() || new_home_name.size() > 60 || new_home_name.find_first_not_of(" \t\r\n") == string::npos){return false;}
    home_n = new_home_name;
    return true;
}
int House::getFloorCount() const{return static_cast<int>(floors.size());}
Floor& House::getFloor(int floor_index){return floors.at(floor_index);}
const Floor& House::getFloor(int floor_index) const{return floors.at(floor_index);}
Floor* House::getFloor(const string& name){
    for(Floor& floor : floors)
        if(floor.getFloorName() == name) return &floor;
    return nullptr;
}
void House::addFloor(){
    floors.emplace_back("Floor " + std::to_string(getFloorCount()));
}
bool House::removeFloor(int floor_index){
    if(floor_index <= 0 || floor_index >= getFloorCount()) return false;
    floors.erase(floors.begin() + floor_index);
    for(int i = floor_index; i < getFloorCount(); ++i)
        floors[i].setFloorName("Floor " + std::to_string(i));
    return true;
}
double House::getTotalLoad(int minute) const{
    double total = 0;
    for(const Floor& floor : floors) total += floor.getFloorLoad(minute);
    return total;
}
double House::getBackupLoad(int minute) const{
    double total = 0;
    for(const Floor& floor : floors) total += floor.getBackupLoad(minute);
    return total;
}