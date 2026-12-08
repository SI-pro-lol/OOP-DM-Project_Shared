#include"Room.hpp"
#include <utility>

Room::Room(string new_room_name): room_name("Room"), app_count(0){
    setRoomName(new_room_name);
}
Room::Room(const Room& source_room)
    : room_name(source_room.room_name), app_count(0)
{
    for(int i = 0; i < source_room.app_count; ++i)
    {
        Appliance* copy = source_room.appliances[i]->clone();
        copy->owner = this;
        appliances[app_count++] = copy;
    }
}
Room& Room::operator=(const Room& source_room){
    if(this != &source_room){
        // Finish cloning before changing this room. The temporary deletes the old appliances.
        Room copy(source_room);
        room_name.swap(copy.room_name);
        std::swap(appliances, copy.appliances);
        std::swap(app_count, copy.app_count);
        for(int i = 0; i < app_count; ++i) appliances[i]->owner = this;
        for(int i = 0; i < copy.app_count; ++i) copy.appliances[i]->owner = &copy;
    }
    return *this;
}
Room::~Room(){clearAppliances();}
void Room::clearAppliances(){
    for(int i = 0; i < app_count; i++){
        delete appliances[i];
        appliances[i] = nullptr;
    }
    app_count = 0;
}
string Room::getRoomName() const{return room_name;}
bool Room::setRoomName(string new_room_name){
    if(new_room_name.empty() || new_room_name.size() > 60 || new_room_name.find_first_not_of(" \t\r\n") == string::npos)
        return false;
    room_name = new_room_name;
    return true;
}
int Room::getApplianceCount() const{return app_count;}
Appliance* Room::getAppliance(int app_index){
    if(app_index < 0 || app_index >= app_count) return nullptr;
    return appliances[app_index];
}
const Appliance* Room::getAppliance(int app_index) const{
    if(app_index < 0 || app_index >= app_count) return nullptr;
    return appliances[app_index];
}
Appliance* Room::getAppliance(const string& name){
    for(int i = 0; i < app_count; ++i)
        if(appliances[i]->getApplianceName() == name) return appliances[i];
    return nullptr;
}
bool Room::addAppliance(Appliance* app){
    if(app == nullptr || app->owner || app_count == MAX_APPLIANCES) return false;
    // Inserting a detached clone creates a new logical appliance.
    if(app->cloned) app->app_id = Appliance::next_id++;
    app->cloned = false;
    app->owner = this;
    appliances[app_count++] = app;
    return true;
}
bool Room::replaceAppliance(int app_index, Appliance* app){
    if(app_index < 0 || app_index >= app_count || app == nullptr) return false;
    if(appliances[app_index] == app) return true;
    if(app->owner) return false;
    app->app_id = appliances[app_index]->app_id;
    app->cloned = false;
    app->owner = this;
    delete appliances[app_index];
    appliances[app_index] = app;
    return true;
}
bool Room::removeAppliance(int app_index){
    if(app_index < 0 || app_index >= app_count) return false;
    delete appliances[app_index];
    for(int i = app_index; i < app_count - 1; i++) appliances[i] = appliances[i + 1];
    appliances[--app_count] = nullptr;
    return true;
}
double Room::getRoomLoad(int minute) const{
    double total = 0;
    for(int i = 0; i < app_count; i++)
        if(appliances[i]->isRunningAt(minute)) total += appliances[i]->getTotalPower();
    return total;
}
double Room::getBackupLoad(int minute) const{
    double total = 0;
    for(int i = 0; i < app_count; i++)
        if(appliances[i]->isBackupPriority() && appliances[i]->isRunningAt(minute))
            total += appliances[i]->getTotalPower();
    return total;
}