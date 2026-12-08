#ifndef Floor_HPP
#define Floor_HPP
#include "Room.hpp"

class Floor
{
    static const int MAX_ROOMS = 8;
    string floor_label;
    Room rooms[MAX_ROOMS];
    int room_slots[MAX_ROOMS] = {};
    int room_count;
    public:
        Floor(string floor_name = "Ground floor");
        string getFloorName() const;
        void setFloorName(string floor_name);
        int getRoomCount() const;
        Room* getRoom(int room_index);
        const Room* getRoom(int room_index) const;
        Room* getRoom(const string& name);
        bool addRoom(string room_name);
        bool removeRoom(int room_index);
        int getRoomAtSlot(int slot) const;
        bool moveRoomToSlot(int room_index, int slot);
        double getFloorLoad(int minute) const;
        double getBackupLoad(int minute) const;
};
#endif