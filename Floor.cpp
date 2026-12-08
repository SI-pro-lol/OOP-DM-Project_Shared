#include "Floor.hpp"

Floor::Floor(string floor_name): floor_label(floor_name), room_count(0){}
string Floor::getFloorName() const{return floor_label;}
void Floor::setFloorName(string floor_name){floor_label = floor_name;}
int Floor::getRoomCount() const{return room_count;}
Room* Floor::getRoom(int room_index){
    if(room_index < 0 || room_index >= room_count) return nullptr;
    return &rooms[room_index];
}
const Room* Floor::getRoom(int room_index) const{
    if(room_index < 0 || room_index >= room_count) return nullptr;
    return &rooms[room_index];
}
Room* Floor::getRoom(const string& name){
    for(int i = 0; i < room_count; ++i)
        if(rooms[i].getRoomName() == name) return &rooms[i];
    return nullptr;
}
bool Floor::addRoom(string room_name){
    if(room_count == MAX_ROOMS) return false;
    Room room;
    if(!room.setRoomName(room_name)) return false;
    int slot = 0;
    while(getRoomAtSlot(slot) != -1) ++slot;
    room_slots[room_count] = slot;
    rooms[room_count] = room;
    ++room_count;
    return true;
}
bool Floor::removeRoom(int room_index){
    if(room_index < 0 || room_index >= room_count) return false;
    // Move the remaining rooms to fill the gap
    for(int i = room_index; i < room_count - 1; i++){
        rooms[i] = rooms[i + 1];
        room_slots[i] = room_slots[i + 1];
    }
    rooms[--room_count] = Room();
    return true;
}
int Floor::getRoomAtSlot(int slot) const{
    for(int i = 0; i < room_count; i++)
        if(room_slots[i] == slot) return i;
    return -1;
}
bool Floor::moveRoomToSlot(int room_index, int slot){
    if(!getRoom(room_index) || slot < 0 || slot >= MAX_ROOMS) return false;
    int occupying_room = getRoomAtSlot(slot);
    if(occupying_room != -1) room_slots[occupying_room] = room_slots[room_index];
    room_slots[room_index] = slot;
    return true;
}
double Floor::getFloorLoad(int minute) const{
    double total = 0;
    for(int i = 0; i < room_count; i++) total += rooms[i].getRoomLoad(minute);
    return total;
}
double Floor::getBackupLoad(int minute) const{
    double total = 0;
    for(int i = 0; i < room_count; i++) total += rooms[i].getBackupLoad(minute);
    return total;
}