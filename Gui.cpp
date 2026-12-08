#include"Gui.hpp"
#include"BasicAppliance.hpp"
#include"ScheduledAppliance.hpp"
#include<sstream>
#include<iomanip>
#include<cmath>
#include<cstdlib>
#include<algorithm>
#include<memory>
using namespace std;

enum ControlId{
    ID_TABS = 100, ID_HOUSE_NAME, ID_RENAME_HOUSE, ID_ROOM_LIST, ID_ROOM_NAME,
    ID_ADD_ROOM, ID_RENAME_ROOM, ID_REMOVE_ROOM, ID_APPLIANCE_LIST,
    ID_APPLIANCE_NAME, ID_POWER, ID_QUANTITY,
    ID_ENABLED, ID_ADD_APPLIANCE, ID_UPDATE_APPLIANCE, ID_REMOVE_APPLIANCE,
    ID_CLEAR_APPLIANCE, ID_GRID_ENABLED, ID_GRID_LIMIT, ID_OUTAGE_START, ID_OUTAGE_DURATION,
    ID_APPLY_SOURCES, ID_RATE, ID_RUN_DAY, ID_REPORT_LIST,
    ID_PREV_FLOOR, ID_NEXT_FLOOR, ID_ADD_FLOOR, ID_REMOVE_FLOOR, ID_POSITION_ROOM,
    ID_START, ID_EXIT
};

string Gui::getText(Widget c){return c->text;}
void Gui::putText(Widget c, string txt){c->text = txt;}
bool Gui::checked(Widget c){return c->on;}
void Gui::setChecked(Widget c, bool on){c->on = on;}
static string numberText(double number, int places = 2){
    ostringstream txt;
    txt << fixed << setprecision(places) << number;
    return txt.str();
}
static string timeText(int minute){
    ostringstream txt;
    txt << setfill('0') << setw(2) << minute / 60 << ':' << setw(2) << minute % 60;
    return txt.str();
}
static sf::FloatRect roomSlotBounds(int slot){
    return {34.f + (slot % 4) * 60.f, 554.f + (slot / 4) * 31.f, 55.f, 27.f};
}
bool Gui::readNumber(Widget control, double low, double high, double& number){
    string txt = getText(control);
    char* parse_end;
    number = strtod(txt.c_str(), &parse_end);
    return parse_end != txt.c_str() && *parse_end == '\0' && isfinite(number) && number >= low && number <= high;
}
bool Gui::readTime(Widget control, int& minute, bool allow_end){
    string txt = getText(control);
    if(txt.size() != 5 || txt[2] != ':') return false;
    if(txt[0] < '0' || txt[0] > '9' || txt[1] < '0' || txt[1] > '9' ||
       txt[3] < '0' || txt[3] > '9' || txt[4] < '0' || txt[4] > '9') return false;
    int hour = (txt[0] - '0') * 10 + txt[1] - '0';
    int minute_part = (txt[3] - '0') * 10 + txt[4] - '0';
    if(allow_end && hour == 24 && minute_part == 0){minute = 1440; return true;}
    if(hour > 23 || (minute_part != 0 && minute_part != 30)) return false;
    minute = hour * 60 + minute_part;
    return true;
}
void Gui::addColumn(Widget c, int, const char* title, int width){
    c->columns.push_back(title); c->widths.push_back(width);
}
void Gui::putCell(Widget c, int row, int column, string value){
    if(row >= static_cast<int>(c->rows.size())) c->rows.resize(row + 1);
    if(column >= static_cast<int>(c->rows[row].size())) c->rows[row].resize(column + 1);
    c->rows[row][column] = value;
}
Gui::Gui(): home("My home"), engine(home, grid, solar, battery),
    unit_rate(40), rm_sel(0), app_sel(-1), active_page(-1), report_ready(false){
    solar.setEnabled(false);
    battery.setEnabled(false);
    addDemoData();
}
Gui::~Gui() = default;
void Gui::addDemoData(){
    Floor* ground = home.getFloor("Ground floor");
    ground->addRoom("Living room");
    ground->addRoom("Kitchen");
    auto add_demo = [](Room& room, const string& name, double watts, int qty){
        if(room.getAppliance(name)) return;
        std::unique_ptr<Appliance> app(new BasicAppliance(name, watts, qty));
        // The room looks after the appliance once it accepts it.
        if(room.addAppliance(app.get())) app.release();
    };
    add_demo(*ground->getRoom("Living room"), "Ceiling fan", 75, 2);
    add_demo(*ground->getRoom("Living room"), "LED light", 10, 3);
    add_demo(*ground->getRoom("Kitchen"), "Refrigerator", 150, 1);
}
Gui::Widget Gui::addControl(int page, const char* type, string txt, int id,
    int x, int y, int width, int height, unsigned long style){
    Control c;
    c.page = page; c.id = id; c.text = txt;
    c.bounds = sf::FloatRect(float(x), float(y), float(width), float(height));
    string t(type);
    c.kind = t == "EDIT" ? 1 : t == "BUTTON" ? (style == 1 ? 3 : 2) :
             (t == "LISTBOX" || t == "TABLE") ? 4 : 0;
    controls.push_back(c);
    return &controls.back();
}
void Gui::addLabel(int page, string txt, int x, int y, int width){
    addControl(page, "STATIC", txt, 0, x, y, width, 23);
}
Gui::Widget Gui::addEdit(int page, string txt, int id, int x, int y, int width){
    return addControl(page, "EDIT", txt, id, x, y, width, 28);
}
void Gui::setup(){
    addLabel(-1, "Welcome", 436, 252, 210);
    addLabel(-1, "Set up a house and check its electricity use.", 436, 287, 360);
    addControl(-1, "BUTTON", "Start simulator", ID_START, 436, 326, 141, 34);
    addControl(-1, "BUTTON", "Exit", ID_EXIT, 587, 326, 64, 34);
    makeHouseholdPage();
    makeSourcesPage();
    makeReportPage();
    status_text = addControl(-2, "STATIC", "Ready. Changes are kept for this session only.",
                            0, 24, 657, 1030, 32);
    selectFloor(0);
}
void Gui::makeHouseholdPage(){
    addLabel(0, "House name", 34, 125, 105);
    home_n_box = addEdit(0, home.getHouseName(), ID_HOUSE_NAME, 137, 121, 240);
    addControl(0, "BUTTON", "Rename house", ID_RENAME_HOUSE, 388, 120, 135, 28, 0);
    addControl(0, "BUTTON", "<", ID_PREV_FLOOR, 553, 120, 32, 28);
    floor_text = addControl(0, "STATIC", "Ground floor", 0, 595, 125, 137, 23);
    addControl(0, "BUTTON", ">", ID_NEXT_FLOOR, 735, 120, 32, 28);
    addControl(0, "BUTTON", "Add floor", ID_ADD_FLOOR, 781, 120, 104, 28);
    addControl(0, "BUTTON", "Remove floor", ID_REMOVE_FLOOR, 897, 120, 134, 28);
    addLabel(0, "Rooms (maximum 8)", 34, 169, 220);
    room_list = addControl(0, "LISTBOX", "", ID_ROOM_LIST, 34, 194, 235, 198,
        0);
    addLabel(0, "Room name", 34, 405, 220);
    rm_n_box = addEdit(0, "", ID_ROOM_NAME, 34, 430, 235);
    addControl(0, "BUTTON", "Add", ID_ADD_ROOM, 34, 470, 68, 29, 0);
    addControl(0, "BUTTON", "Rename", ID_RENAME_ROOM, 110, 470, 76, 29, 0);
    addControl(0, "BUTTON", "Remove", ID_REMOVE_ROOM, 194, 470, 75, 29, 0);
    addLabel(0, "Floor layout", 34, 514, 100);
    move_room_box = addControl(0, "BUTTON", "Position room", ID_POSITION_ROOM, 154, 509, 115, 27);
    layout_hint = addControl(0, "STATIC", "Click a room tile to select it.", 0, 34, 620, 235, 17);

    addLabel(0, "Appliances in the selected room (maximum 20)", 291, 169, 730);
    appliance_list = addControl(0, "TABLE", "", ID_APPLIANCE_LIST, 291, 194, 747, 198,
        0);

    addColumn(appliance_list, 0, "Name", 180);
    addColumn(appliance_list, 1, "W/unit", 72);
    addColumn(appliance_list, 2, "Qty", 45);
    addColumn(appliance_list, 3, "ON", 45);
    addColumn(appliance_list, 4, "Schedule", 150);
    addColumn(appliance_list, 5, "Backup", 85);
    addColumn(appliance_list, 6, "ID", 75);

    addLabel(0, "Appliance name", 291, 405, 230);
    addLabel(0, "Power per unit (W)", 787, 405, 150);
    addLabel(0, "Quantity", 948, 405, 85);
    app_n_box = addEdit(0, "", ID_APPLIANCE_NAME, 291, 430, 254);
    pwr_box = addEdit(0, "75", ID_POWER, 787, 430, 140);
    qty_box = addEdit(0, "1", ID_QUANTITY, 948, 430, 85);
    enabled_box = addControl(0, "BUTTON", "Switched ON", ID_ENABLED, 567, 430, 160, 30, 1);
    scheduled_box = addControl(0, "BUTTON", "Use schedule", 0, 291, 485, 130, 28, 1);
    addLabel(0, "Start (HH:MM)", 428, 466, 110);
    schedule_start_box = addEdit(0, "00:00", 0, 428, 489, 95);
    addLabel(0, "End (HH:MM)", 541, 466, 110);
    schedule_end_box = addEdit(0, "24:00", 0, 541, 489, 95);
    backup_box = addControl(0, "BUTTON", "Battery backup", 0, 663, 485, 180, 28, 1);
    setChecked(enabled_box, true);
    addControl(0, "BUTTON", "Add appliance", ID_ADD_APPLIANCE, 291, 541, 155, 32, 0);
    addControl(0, "BUTTON", "Update selected", ID_UPDATE_APPLIANCE, 459, 541, 165, 32, 0);
    addControl(0, "BUTTON", "Remove selected", ID_REMOVE_APPLIANCE, 637, 541, 168, 32, 0);
    addControl(0, "BUTTON", "Clear form", ID_CLEAR_APPLIANCE, 818, 541, 154, 32, 0);
}
void Gui::makeSourcesPage(){
    addLabel(1, "Grid connection", 40, 130, 260);
    grid_enabled_box = addControl(1, "BUTTON", "Grid enabled", ID_GRID_ENABLED, 40, 160, 240, 28, 1);
    setChecked(grid_enabled_box, grid.isEnabled());
    addLabel(1, "Connection limit (W)", 40, 205, 250);
    grid_limit_box = addEdit(1, numberText(grid.getGridLimit(), 0), ID_GRID_LIMIT, 40, 232, 260);
    addLabel(1, "Daily outage starts (HH:MM)", 40, 275, 270);
    outage_start_box = addEdit(1, timeText(grid.getOutageStart()), ID_OUTAGE_START, 40, 302, 260);
    addLabel(1, "Outage duration (minutes)", 40, 345, 265);
    outage_duration_box = addEdit(1, to_string(grid.getOutageDuration()), ID_OUTAGE_DURATION, 40, 372, 260);
    addControl(1, "STATIC", "One repeating daily outage.\r\nUse 0 minutes for no outage.\r\nDuration must be a multiple of 30.\r\nAn outage may cross midnight.", 0,
        40, 420, 270, 105, 0);

    addControl(1, "BUTTON", "Apply source settings", ID_APPLY_SOURCES, 40, 559, 260, 33, 0);

    addLabel(1, "Solar panels", 362, 130, 250);
    solar_enabled_box = addControl(1, "BUTTON", "Solar enabled", 0, 362, 160, 240, 28, 1);
    setChecked(solar_enabled_box, solar.isEnabled());
    addLabel(1, "Panel count", 362, 205);
    panel_count_box = addEdit(1, to_string(solar.getPanelCount()), 0, 362, 232, 245);
    addLabel(1, "Rated power per panel (W)", 362, 275, 240);
    panel_power_box = addEdit(1, numberText(solar.getPanelPower(), 0), 0, 362, 302, 245);
    addControl(1, "STATIC", "06:00 and 18:00: zero output.\r\nNoon: rated power.\r\nSurplus solar charges the battery.",
        0, 362, 370, 255, 105, 0);

    addLabel(1, "Battery backup", 692, 130, 320);
    battery_enabled_box = addControl(1, "BUTTON", "Battery enabled", 0, 692, 160, 268, 28, 1);
    setChecked(battery_enabled_box, battery.isEnabled());
    addLabel(1, "Voltage (V)", 692, 205, 154);
    addLabel(1, "Capacity (Ah)", 862, 205, 165);
    voltage_box = addEdit(1, numberText(battery.getVoltage(), 0), 0, 692, 232, 145);
    capacity_box = addEdit(1, numberText(battery.getCapacityAh(), 0), 0, 862, 232, 145);
    addLabel(1, "Starting charge (%)", 692, 275, 165);
    addLabel(1, "Discharge efficiency (%)", 862, 275, 175);
    initial_charge_box = addEdit(1, numberText(battery.getInitialCharge(), 0), 0, 692, 302, 145);
    efficiency_box = addEdit(1, numberText(battery.getEfficiency(), 0), 0, 862, 302, 145);
    addLabel(1, "Reserve (%)", 692, 345, 154);
    addLabel(1, "Inverter limit (W)", 862, 345, 165);
    reserve_box = addEdit(1, numberText(battery.getReservePercent(), 0), 0, 692, 372, 145);
    inverter_limit_box = addEdit(1, numberText(battery.getInverterLimit(), 0), 0, 862, 372, 145);
    addLabel(1, "Charge limit (W)", 692, 415, 165);
    charge_limit_box = addEdit(1, numberText(battery.getChargeLimit(), 0), 0, 692, 442, 145);
    grid_charge_box = addControl(1, "BUTTON", "Allow grid charging", 0, 692, 494, 260, 28, 1);
    addLabel(1, "Uses spare grid capacity after solar.", 692, 529, 305);
}
void Gui::makeReportPage(){
    addLabel(2, "Rate (PKR/kWh)", 38, 132, 121);
    rate_box = addEdit(2, numberText(unit_rate), ID_RATE, 162, 128, 85);
    addLabel(2, "Start (HH:MM)", 271, 132, 101);
    simulation_start_box = addEdit(2, "00:00", 0, 375, 128, 90);
    addLabel(2, "Duration (hours)", 494, 132, 112);
    simulation_hours_box = addEdit(2, "24", 0, 613, 128, 78);
    addControl(2, "BUTTON", "Simulate", ID_RUN_DAY, 718, 126, 145, 31, 0);
    addLabel(2, "30-minute steps", 888, 132, 142);
    summary_text = addControl(2, "STATIC", "Click Simulate to calculate this setup.",
        0, 38, 178, 994, 118, 0);
    report_list = addControl(2, "TABLE", "", ID_REPORT_LIST, 38, 304, 994, 267,
        0);

    const char* columns[] = {"Time", "Demand W", "Solar W", "Grid W", "Battery W", "Charge %", "Unmet W", "Grid status"};
    int widths[] = {85, 120, 120, 120, 120, 120, 120, 165};
    for(int i = 0; i < 8; i++) addColumn(report_list, i, columns[i], widths[i]);
    addLabel(2, "Grid import includes battery charging. Cost excludes taxes and surcharges.", 38, 591, 990);
}
void Gui::showPage(int page){
    active_page = page;
    focused = nullptr;
    setPositionMode(false);
}
void Gui::setPositionMode(bool enabled){
    setChecked(move_room_box, enabled);
    putText(move_room_box, enabled ? "Cancel positioning" : "Position room");
    putText(layout_hint, enabled ? "Click a square to move or swap." : "Click a room tile to select it.");
}
void Gui::selectFloor(int floor_index){
    floor_sel = floor_index;
    rm_sel = 0;
    setPositionMode(false);
    putText(floor_text, home.getFloor(floor_sel).getFloorName() +
        " (" + to_string(floor_sel + 1) + "/" + to_string(home.getFloorCount()) + ")");
    refreshRooms();
}
void Gui::refreshRooms(){
    setPositionMode(false);
    room_list->rows.clear();
    room_list->scroll = 0;
    room_list->selected = -1;
    int item_cnt = home.getFloor(floor_sel).getRoomCount();
    for(int i = 0; i < item_cnt; i++){
        string entered_name = home.getFloor(floor_sel).getRoom(i)->getRoomName();
        room_list->rows.push_back({to_string(i + 1) + ". " + entered_name});
    }
    if(item_cnt == 0) rm_sel = -1;
    else if(rm_sel < 0 || rm_sel >= item_cnt) rm_sel = 0;
    if(rm_sel >= 0){
        room_list->selected = rm_sel;
        room_list->scroll = std::max(0, rm_sel - int(room_list->bounds.height / 28) + 1);
        putText(rm_n_box, home.getFloor(floor_sel).getRoom(rm_sel)->getRoomName());
    }else putText(rm_n_box, "");
    refreshAppliances();
}
void Gui::refreshAppliances(){
    app_sel = -1;
    appliance_list->rows.clear(); appliance_list->scroll = 0;
    Room* room = home.getFloor(floor_sel).getRoom(rm_sel);
    if(room){
        for(int i = 0; i < room->getApplianceCount(); i++){
            const Appliance* app = room->getAppliance(i);
            putCell(appliance_list, i, 0, app->getApplianceName());
            putCell(appliance_list, i, 1, numberText(app->getRatedPower(), 1));
            putCell(appliance_list, i, 2, to_string(app->getQuantity()));
            putCell(appliance_list, i, 3, app->isEnabled() ? "Yes" : "No");
            const auto* scheduled = dynamic_cast<const ScheduledAppliance*>(app);
            putCell(appliance_list, i, 4, scheduled ?
                timeText(scheduled->getStartMinute()) + " - " + timeText(scheduled->getEndMinute()) : "All day");
            putCell(appliance_list, i, 5, app->isBackupPriority() ? "Yes" : "No");
            putCell(appliance_list, i, 6, to_string(app->getApplianceId()));
        }
    }
    clearApplianceForm();
}
void Gui::clearApplianceForm(){
    app_sel = -1;
    appliance_list->selected = -1;
    putText(app_n_box, "");
    putText(pwr_box, "75");
    putText(qty_box, "1");
    setChecked(enabled_box, true);
    setChecked(scheduled_box, false);
    setChecked(backup_box, false);
    putText(schedule_start_box, "00:00");
    putText(schedule_end_box, "24:00");
}
void Gui::loadAppliance(){
    Room* room = home.getFloor(floor_sel).getRoom(rm_sel);
    if(!room) return;
    const Appliance* app = room->getAppliance(app_sel);
    if(!app) return;
    putText(app_n_box, app->getApplianceName());
    putText(pwr_box, numberText(app->getRatedPower(), 1));
    putText(qty_box, to_string(app->getQuantity()));
    setChecked(enabled_box, app->isEnabled());
    setChecked(backup_box, app->isBackupPriority());
    const auto* scheduled = dynamic_cast<const ScheduledAppliance*>(app);
    setChecked(scheduled_box, scheduled != nullptr);
    putText(schedule_start_box, scheduled ? timeText(scheduled->getStartMinute()) : "00:00");
    putText(schedule_end_box, scheduled ? timeText(scheduled->getEndMinute()) : "24:00");
}
Appliance* Gui::readAppliance(){
    string entered_name = getText(app_n_box);
    double power_w, qty;
    if(!readNumber(pwr_box, 0, 20000, power_w) || !readNumber(qty_box, 1, 100, qty) || floor(qty) != qty){
        showError("Enter a valid power (0-20000 W) and whole-number quantity (1-100).");
        return nullptr;
    }
    std::unique_ptr<Appliance> app;
    if(checked(scheduled_box)){
        int start, end;
        if(!readTime(schedule_start_box, start) || !readTime(schedule_end_box, end, true) || start == end){
            showError("Use different start and end times on the hour or half hour. The end can be 24:00 or cross midnight.");
            return nullptr;
        }
        auto* scheduled = new ScheduledAppliance();
        scheduled->setSchedule(start, end);
        app.reset(scheduled);
    }else{
        app.reset(new BasicAppliance());
    }
    if(!app->setData(entered_name, power_w, static_cast<int>(qty), checked(enabled_box), checked(backup_box))){
        showError("Enter an appliance name of 1-60 characters.");
        return nullptr;
    }
    return app.release();
}
bool Gui::applySources(){
    double limit, duration;
    int start;
    if(!readNumber(grid_limit_box, 0, 100000, limit) || !readTime(outage_start_box, start) ||
       !readNumber(outage_duration_box, 0, 1440, duration) || fmod(duration, 30) != 0){
        showError("Check the grid limit and outage. Use HH:MM and a duration in multiples of 30 minutes.");
        return false;
    }
    GridSource new_grid = grid;
    SolarSource new_solar = solar;
    BatterySource new_battery = battery;
    double panels, panel_power;
    if(!readNumber(panel_count_box, 0, 100, panels) || floor(panels) != panels ||
       !readNumber(panel_power_box, 0, 2000, panel_power) ||
       !new_solar.setData(static_cast<int>(panels), panel_power)){
        showError("Enter a whole-number panel count (0-100) and rated power (0-2000 W per panel).");
        return false;
    }
    double volts, capacity, initial, efficiency, reserve, inverter, charge;
    if(!readNumber(voltage_box, 0, 600, volts) ||
       !readNumber(capacity_box, 0, 10000, capacity) ||
       !readNumber(initial_charge_box, 0, 100, initial) ||
       !readNumber(efficiency_box, 0, 100, efficiency) ||
       !readNumber(reserve_box, 0, 100, reserve) ||
       !readNumber(inverter_limit_box, 0, 100000, inverter) ||
       !readNumber(charge_limit_box, 0, 100000, charge) ||
       !new_battery.setData(volts, capacity, initial, efficiency, reserve, inverter, charge)){
        showError("Check battery settings. Voltage (up to 600 V), efficiency and inverter limit must be above zero. Capacity allows 0-10000 Ah. Charge and inverter limits allow up to 100000 W. Percentages allow up to 100%.");
        return false;
    }
    if(!new_grid.setData(limit, start, static_cast<int>(duration))){
        showError("One or more source settings are outside the allowed range.");
        return false;
    }
    new_grid.setEnabled(checked(grid_enabled_box));
    new_solar.setEnabled(checked(solar_enabled_box));
    new_battery.setEnabled(checked(battery_enabled_box));
    grid = new_grid;
    solar = new_solar;
    battery = new_battery;
    clearReport();
    setStatus("Source settings applied. Run the day again to update the results.");
    return true;
}
void Gui::clearReport(){
    report_ready = false;
    report_list->rows.clear(); report_list->scroll = 0;
    putText(summary_text, "Settings have changed. Click Simulate to calculate this setup.");
}
void Gui::calculateReport(){
    double rate;
    if(!readNumber(rate_box, 0, 10000, rate)){
        showError("Enter a flat energy rate between 0 and 10000 PKR per kWh.");
        return;
    }
    int start;
    double hours;
    if(!readTime(simulation_start_box, start)){
        showError("Enter a start time from 00:00 to 23:30 on the hour or half hour.");
        return;
    }
    if(!readNumber(simulation_hours_box, 0.5, 24, hours) || floor(hours * 2) != hours * 2){
        showError("Enter a duration from 0.5 to 24 hours in half-hour increments.");
        return;
    }
    if(!applySources()) return;
    unit_rate = rate;
    int duration = static_cast<int>(hours * 60);
    bool grid_charging = checked(grid_charge_box);
    bool success = start == 0 && duration == 1440
        ? engine.runDay(unit_rate, day_rpt, grid_charging)
        : engine.runPeriod(start, duration, unit_rate, day_rpt, grid_charging);
    if(success){
        report_ready = true;
        showReport();
        setStatus("Simulated " + numberText(hours, 1) + " hours from " + timeText(start) +
            " (" + to_string(day_rpt.getStepCount()) + " half-hour intervals).");
    }
}
void Gui::showReport(){
    if(!report_ready) return;
    string summary = "Demand: " + numberText(day_rpt.getDemandKWh()) +
        " kWh     Grid import: " + numberText(day_rpt.getGridKWh()) +
        " kWh     Solar generated: " + numberText(day_rpt.getSolarKWh()) +
        " kWh\r\n\r\nBattery supplied: " + numberText(day_rpt.getBatteryKWh()) +
        " kWh     Unmet demand: " + numberText(day_rpt.getUnmetKWh()) +
        " kWh     Estimated grid cost: PKR " + numberText(day_rpt.getEstimatedCost()) +
        "\r\n\r\nUnused solar: " + numberText(day_rpt.getCurtailedKWh()) +
        " kWh     Battery losses: " + numberText(day_rpt.getLossKWh()) + " kWh";
    putText(summary_text, summary);
    report_list->rows.clear(); report_list->scroll = 0;
    for(int i = 0; i < day_rpt.getStepCount(); i++){
        // Each row in the report covers one half-hour step.
        const DailyStep* day_step = day_rpt[i];
        putCell(report_list, i, 0, timeText(day_step->minute));
        putCell(report_list, i, 1, numberText(day_step->demand_wh * 2, 1));
        putCell(report_list, i, 2, numberText(day_step->solar_wh * 2, 1));
        putCell(report_list, i, 3, numberText((day_step->grid_wh + day_step->grid_charge_wh) * 2, 1));
        putCell(report_list, i, 4, numberText(day_step->battery_wh * 2, 1));
        putCell(report_list, i, 5, battery.isEnabled() ? numberText(day_step->battery_percent, 1) : "Off");
        putCell(report_list, i, 6, numberText(day_step->unmet_wh * 2, 1));
        putCell(report_list, i, 7, day_step->grid_available ? "Available" : "Outage / off");
    }
}
void Gui::setStatus(string txt){putText(status_text, txt);}
void Gui::showError(string txt){error = txt; focused = nullptr;}

void Gui::onCommand(int id){
    if(id == ID_START) showPage(0);
    else if(id == ID_EXIT) window.close();
    else if(id == ID_RENAME_HOUSE){
        if(!home.setHouseName(getText(home_n_box))) showError("Enter a house name of 1-60 characters.");
        else setStatus("House name updated for this session.");
    }
    else if(id == ID_PREV_FLOOR){
        if(floor_sel > 0) selectFloor(floor_sel - 1);
    }
    else if(id == ID_NEXT_FLOOR){
        if(floor_sel + 1 < home.getFloorCount()) selectFloor(floor_sel + 1);
    }
    else if(id == ID_ADD_FLOOR){
        home.addFloor();
        selectFloor(home.getFloorCount() - 1);
        clearReport();
        setStatus("Floor added. Add rooms to start configuring it.");
    }
    else if(id == ID_REMOVE_FLOOR){
        if(floor_sel == 0){showError("The ground floor is required."); return;}
        if(pending_remove != id){
            pending_remove = id;
            error = "Remove this floor and all its rooms and appliances?";
            return;
        }
        pending_remove = 0;
        home.removeFloor(floor_sel);
        selectFloor(std::min(floor_sel, home.getFloorCount() - 1));
        clearReport();
        setStatus("Floor removed.");
    }
    else if(id == ID_POSITION_ROOM){
        if(rm_sel < 0){showError("Add or select a room first."); return;}
        setPositionMode(!checked(move_room_box));
    }
    else if(id == ID_ROOM_LIST){
        setPositionMode(false);
        rm_sel = room_list->selected;
        Room* room = home.getFloor(floor_sel).getRoom(rm_sel);
        if(room) putText(rm_n_box, room->getRoomName());
        refreshAppliances();
    }
    else if(id == ID_ADD_ROOM){
        if(!home.getFloor(floor_sel).addRoom(getText(rm_n_box))) showError("Enter a room name. Maximum 8 rooms.");
        else{
            rm_sel = home.getFloor(floor_sel).getRoomCount() - 1;
            refreshRooms();
            clearReport();
            setStatus("Room added.");
        }
    }
    else if(id == ID_RENAME_ROOM){
        Room* room = home.getFloor(floor_sel).getRoom(rm_sel);
        if(!room || !room->setRoomName(getText(rm_n_box))) showError("Select a room and enter a valid name.");
        else{refreshRooms(); setStatus("Room renamed.");}
    }
    else if(id == ID_REMOVE_ROOM){
        if(rm_sel < 0){showError("Select a room first."); return;}
        if(pending_remove != id){pending_remove = id; error = "Remove this room and its appliances?"; return;} pending_remove = 0;
        home.getFloor(floor_sel).removeRoom(rm_sel);
        refreshRooms();
        clearReport();
        setStatus("Room removed.");
    }
    else if(id == ID_ADD_APPLIANCE || id == ID_UPDATE_APPLIANCE){
        Room* room = home.getFloor(floor_sel).getRoom(rm_sel);
        if(!room){showError("Add or select a room first."); return;}
        if(id == ID_UPDATE_APPLIANCE && app_sel < 0){showError("Select an appliance row first."); return;}
        Appliance* app = readAppliance();
        if(!app) return;
        bool accepted;
        if(id == ID_ADD_APPLIANCE) accepted = room->addAppliance(app);
        else accepted = room->replaceAppliance(app_sel, app);
        if(!accepted){delete app; showError("Could not add or update the appliance. Maximum 20 per room."); return;}
        refreshAppliances();
        clearReport();
        setStatus("Appliance saved for this session. Run the day to see its effect.");
    }
    else if(id == ID_REMOVE_APPLIANCE){
        Room* room = home.getFloor(floor_sel).getRoom(rm_sel);
        if(!room || app_sel < 0){showError("Select an appliance row first."); return;}
        if(pending_remove != id){pending_remove = id; error = "Remove the selected appliance?"; return;} pending_remove = 0;
        room->removeAppliance(app_sel);
        refreshAppliances();
        clearReport();
        setStatus("Appliance removed.");
    }
    else if(id == ID_CLEAR_APPLIANCE) clearApplianceForm();
    else if(id == ID_APPLY_SOURCES) applySources();
    else if(id == ID_RUN_DAY) calculateReport();
}


void Gui::box(sf::FloatRect rect, sf::Color color, sf::Color outline){
    sf::RectangleShape shape({rect.width, rect.height});
    shape.setPosition(rect.left, rect.top); shape.setFillColor(color);
    shape.setOutlineColor(outline);
    shape.setOutlineThickness(-1.f);
    window.draw(shape);
}
void Gui::text(string value, float x, float y, unsigned size, sf::Color color, float max_width){
    value.erase(std::remove(value.begin(), value.end(), '\r'), value.end());
    sf::Text label(value, font, size);
    while(label.getLocalBounds().width > max_width && !value.empty()){
        value.pop_back(); label.setString(value);
    }
    label.setPosition(x, y); label.setFillColor(color); window.draw(label);
}
void Gui::draw(){
    const sf::Color ink(23, 41, 63), muted(70, 92, 118);
    const sf::Color navy(19, 49, 83), blue(31, 94, 157), pale(233, 242, 251);
    const sf::Color border(192, 207, 225), background(240, 245, 251), white = sf::Color::White;
    const sf::Color danger(150, 44, 53), blush(255, 240, 242);
    auto mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window));
    window.clear(background);
    box({0, 0, 1080, 76}, navy);
    box({0, 73, 1080, 3}, blue);
    text("Smart Home Energy Simulator", 25, 18, 26, white);
    const char* tabs[] = {"Rooms & appliances", "Power sources", "Daily report"};
    for(int i = 0; active_page >= 0 && i < 3; ++i){
        sf::FloatRect tab(float(20 + i * 350), 83, 340, 30);
        bool selected = i == active_page;
        box(tab, selected ? blue : (tab.contains(mouse) ? pale : white), selected ? blue : border);
        text(tabs[i], tab.left+14, 87, 16, selected ? white : navy);
    }
    box({20, 117, 1040, 526}, white, border);
    if(active_page >= 0) box({20, 650, 1040, 32}, pale, border);

    for(auto& c : controls){
        if(c.page != active_page && (&c != status_text || active_page < 0)) continue;
        auto r = c.bounds;

        if(c.kind == 0){
            text(c.text, r.left, r.top, &c == layout_hint ? 13 : 15, muted, r.width);
            continue;
        }
        if(c.kind == 1){
            box(r, focused == &c && replace_text ? pale : white, focused == &c ? blue : border);
            string value = c.text;
            sf::Text measure(value, font, 16);
            while(measure.getLocalBounds().width > r.width-18 && !value.empty()){
                value.erase(value.begin()); measure.setString(value);
            }
            text(value + (focused == &c ? "|" : ""), r.left+8, r.top+3, 16, ink, r.width-12);
        }else if(c.kind == 2){
            bool main_action = c.id == ID_START || c.id == ID_RUN_DAY || c.id == ID_APPLY_SOURCES ||
                               c.id == ID_ADD_FLOOR || c.id == ID_ADD_APPLIANCE ||
                               (c.id == ID_POSITION_ROOM && c.on);
            bool remove_action = c.id == ID_REMOVE_FLOOR || c.id == ID_REMOVE_ROOM || c.id == ID_REMOVE_APPLIANCE;
            bool hover = r.contains(mouse);
            box(r, main_action ? (hover ? navy : blue) : (hover ? (remove_action ? blush : pale) : white),
                main_action || focused == &c ? blue : border);
            sf::Text measure(c.text, font, 14);
            text(c.text, r.left+(r.width-measure.getLocalBounds().width)/2, r.top+5, 14,
                main_action ? white : (remove_action ? danger : navy), r.width-6);
        }else if(c.kind == 3){
            box({r.left, r.top+4, 20, 20}, c.on ? blue : white, focused == &c ? navy : border);
            if(c.on) text("X", r.left+4, r.top+3, 17, white);
            text(c.text, r.left+29, r.top+4, 15, ink, r.width-29);
        }else if(c.kind == 4){
            box(r, white, border);
            float head = c.columns.empty() ? 0.f : 28.f;
            if(head){
                box({r.left, r.top, r.width, head}, navy);
                float x = r.left;
                for(size_t i=0; i<c.columns.size(); ++i){
                    text(c.columns[i], x+9, r.top+4, 14, white, float(c.widths[i]-12));
                    x += c.widths[i];
                }
            }
            int visible = int((r.height-head)/28);
            for(int n=0; n<visible && n+c.scroll<int(c.rows.size()); ++n){
                int row = n+c.scroll; float y=r.top+head+n*28;
                bool selected = row == c.selected;
                box({r.left+1, y, r.width-2, 27}, selected ? blue : (row % 2 ? background : white));
                float x = r.left;
                for(size_t k=0; k<c.rows[row].size(); ++k){
                    float width = c.widths.empty() ? r.width : float(c.widths[k]);
                    text(c.rows[row][k], x+9, y+4, 14, selected ? white : ink, width-16);
                    x += width;
                }
            }
            if(c.rows.empty()) text("No entries yet", r.left+12, r.top+head+12, 14, muted);
            int hidden = int(c.rows.size()) - visible;
            if(hidden > 0){
                float track = r.height-head-4;
                float thumb = track * visible / c.rows.size();
                box({r.left+r.width-5, r.top+head+2+(track-thumb)*c.scroll/hidden, 3, thumb}, blue);
            }
        }
    }
    if(active_page == 0){
        for(int slot = 0; slot < 8; ++slot){
            auto bounds = roomSlotBounds(slot);
            int room_index = home.getFloor(floor_sel).getRoomAtSlot(slot);
            const Room* room = home.getFloor(floor_sel).getRoom(room_index);
            bool selected = room && room_index == rm_sel;
            box(bounds, selected ? blue : (room || bounds.contains(mouse) ? pale : background), border);
            text(room ? to_string(room_index + 1) : "Empty", bounds.left+6, bounds.top+4, 13,
                selected ? white : navy, bounds.width-9);
        }
    }
    if(!error.empty()){
        box({0,0,1080,695}, sf::Color(19,49,83,105));
        box({200,245,680,185}, white, border);
        text(pending_remove ? "Confirm removal" : "Check input", 225,263,23,ink);
        // Wrap long validation messages into readable lines.
        string line; float y=306;
        std::istringstream words(error); string word;
        while(words >> word){
            sf::Text measure(line+word, font, 16);
            if(measure.getLocalBounds().width > 620){text(line,225,y,16,ink); line.clear(); y+=22;}
            line+=word+" ";
        }
        text(line,225,y,16,ink);
        box({655,383,195,32}, pending_remove ? danger : blue);
        text(pending_remove ? "Remove (Enter)" : "OK (Enter)",675,388,15,white);
        if(pending_remove) text("Cancel (Esc)",230,388,15,muted);
    }
    window.display();
}
// While a dialog is open, input belongs only to that dialog.
void Gui::handleDialogEvent(const sf::Event& event){
    bool accept = event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Enter;
    bool cancel = event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape;
    if(event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left){
        auto point = window.mapPixelToCoords({event.mouseButton.x, event.mouseButton.y});
        accept = sf::FloatRect(655, 383, 195, 32).contains(point);
        cancel = pending_remove && sf::FloatRect(220, 380, 200, 40).contains(point);
    }
    if(accept){
        error.clear();
        if(pending_remove) onCommand(pending_remove);
    }else if(cancel){
        error.clear();
        pending_remove = 0;
    }
}

void Gui::handleClick(sf::Vector2f p){
    focused = nullptr;
    replace_text = false;
    for(int i=0; active_page >= 0 && i<3; ++i)
        if(sf::FloatRect(float(20+i*350),83,340,30).contains(p)){showPage(i); return;}
    if(active_page == 0){
        for(int slot = 0; slot < 8; ++slot){
            if(!roomSlotBounds(slot).contains(p)) continue;
            if(checked(move_room_box)){
                if(home.getFloor(floor_sel).moveRoomToSlot(rm_sel, slot))
                    setStatus("Room placement updated.");
                else showError("Select a room before moving it.");
                setPositionMode(false);
            }else{
                int room_index = home.getFloor(floor_sel).getRoomAtSlot(slot);
                if(room_index != -1 && room_index != rm_sel){
                    room_list->selected = room_index;
                    room_list->scroll = std::max(0, room_index - int(room_list->bounds.height / 28) + 1);
                    onCommand(ID_ROOM_LIST);
                }
            }
            return;
        }
    }
    for(auto& c:controls){
        if(c.page != active_page || !c.bounds.contains(p)) continue;
        if(c.kind==1){focused=&c; return;}
        if(c.kind==2){onCommand(c.id); return;}
        if(c.kind==3){c.on=!c.on; return;}
        if(c.kind==4){
            float head=c.columns.empty()?0.f:28.f;
            int visible = int((c.bounds.height-head)/28);
            if(p.y<c.bounds.top+head || p.y>=c.bounds.top+head+visible*28) return;
            int row=int((p.y-c.bounds.top-head)/28)+c.scroll;
            if(row>=int(c.rows.size())) return;
            c.selected=row;
            if(c.id==ID_ROOM_LIST) onCommand(c.id);
            else if(c.id==ID_APPLIANCE_LIST){app_sel=row; loadAppliance();}
            return;
        }
    }
}

void Gui::handleEvent(const sf::Event& e){
    if(e.type == sf::Event::Closed){window.close(); return;}
    if(!error.empty()){
        handleDialogEvent(e);
        return;
    }
    if(e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left){
        handleClick(window.mapPixelToCoords({e.mouseButton.x, e.mouseButton.y}));
        return;
    }
    if(e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::Escape){
        setPositionMode(false);
        focused = nullptr;
        replace_text = false;
        return;
    }
    if(e.type == sf::Event::MouseWheelScrolled){
        auto p=window.mapPixelToCoords({e.mouseWheelScroll.x,e.mouseWheelScroll.y});
        for(auto& c:controls) if(c.page==active_page && c.kind==4 && c.bounds.contains(p)){
            int visible=int((c.bounds.height-(c.columns.empty()?0:28))/28);
            int maximum=std::max(0,int(c.rows.size())-visible);
            c.scroll=std::max(0,std::min(maximum,c.scroll+(e.mouseWheelScroll.delta<0?3:-3)));
        }
    }
    if(e.type==sf::Event::KeyPressed && e.key.code==sf::Keyboard::Tab){
        std::vector<Widget> fields;
        for(auto& c:controls) if(c.page==active_page && c.kind>=1 && c.kind<=3) fields.push_back(&c);
        if(!fields.empty()){
            auto it=std::find(fields.begin(),fields.end(),focused);
            int index=it==fields.end() ? (e.key.shift ? 0 : -1) : int(it-fields.begin());
            focused=fields[(index+(e.key.shift ? int(fields.size())-1 : 1))%fields.size()];
            replace_text=false;
        }
    }
    if(e.type==sf::Event::KeyPressed && focused){
        if(e.key.code==sf::Keyboard::Enter && focused->kind==2){onCommand(focused->id); return;}
        if(e.key.code==sf::Keyboard::Space && focused->kind==3){focused->on=!focused->on; return;}
        if(e.key.control && e.key.code==sf::Keyboard::A && focused->kind==1){
            replace_text=true; return;
        }
    }
    if(e.type==sf::Event::TextEntered && focused && focused->kind==1){
        auto ch=e.text.unicode;
        if(ch==8){
            if(replace_text) focused->text.clear();
            else if(!focused->text.empty()) focused->text.pop_back();
            replace_text=false;
        }else if(ch>=32 && ch<127){
            if(replace_text) focused->text.clear();
            replace_text=false;
            if(focused->text.size()<60) focused->text+=char(ch);
        }
    }
}
int Gui::run(HINSTANCE, int){
    // Use the Windows font so the app can run without an assets folder.
    char windows_dir[MAX_PATH] = {};
    UINT length = GetWindowsDirectoryA(windows_dir, MAX_PATH);
    if(length == 0 || length >= MAX_PATH) return 1;
    if(!font.loadFromFile(string(windows_dir) + "/Fonts/segoeui.ttf")) return 1;
    window.create(sf::VideoMode(1080,695),"Smart Home Energy Simulator",
                  sf::Style::Titlebar | sf::Style::Close);
    window.setFramerateLimit(60);
    setup();
    while(window.isOpen()){
        sf::Event e;
        while(window.pollEvent(e)) handleEvent(e);
        if(window.isOpen()) draw();
    }
    return 0;
}