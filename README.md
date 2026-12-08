# Smart Home Energy Simulator

## Project Description

Our project is a Windows application developed in C++ using SFML. It helps users understand household electricity consumption, manage appliances, simulate load shedding and estimate electricity costs.

Users can create floors and rooms, add appliances, configure their operating schedules and use different electricity sources, including grid, solar panels and battery backup.

The program generates a report showing energy consumption, electricity costs, battery usage and unmet electricity demand.

## How to Use

Open `SmartHome.exe` and click **Start simulator**. A demo house is already configured for testing.

The application contains three main sections:

- **Rooms & Appliances:** Manage floors, rooms, appliances and their operating schedules.
- **Power Sources:** Configure grid capacity, load shedding, solar panels and battery backup.
- **Daily Report:** Select the starting time, duration and electricity rate, then click Simulate to view the results.

## Compilation and Execution

Open PowerShell in the project directory and set the SFML library path:

```powershell
$sfml = "$env:LOCALAPPDATA\SmartHomeBuildFiles\external\SFML"
```

Compile the project using:

```powershell
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -mwindows -DSFML_STATIC "-I$sfml\include" *.cpp "-L$sfml\lib" -lsfml-graphics-s -lsfml-window-s -lsfml-system-s -lfreetype -lopengl32 -lwinmm -lgdi32 -luser32 -ladvapi32 -static-libgcc -static-libstdc++ -o SmartHome.exe
```

If SFML is installed at a different location, update the `$sfml` variable.

### Run the Application

```powershell
.\SmartHome.exe
```

### Alternative Build Method

```powershell
.\build.cmd
if ($LASTEXITCODE -eq 0) { .\SmartHome.exe }
```

The compilation command enables compiler warnings and uses static linking to reduce external runtime dependencies.

## Classes and Their Justifications

| Class | Purpose and Justification |
|---|---|
| Appliance | Abstract parent class containing common appliance properties. It prevents repetition of code in derived classes. |
| BasicAppliance | Represents appliances that run whenever enabled. It does not require scheduling information. |
| ScheduledAppliance | Represents appliances that operate during specific hours, including overnight schedules. |
| Room | Manages appliances, their memory and electricity demand. It keeps appliance management separate from the rest of the house. |
| Floor | Manages rooms and their positions. It also calculates their combined electricity demand. |
| House | Manages all floors and calculates total household electricity demand. |
| ElectricitySource | Abstract parent class providing a common interface for different electricity sources. |
| GridSource | Manages grid capacity and load-shedding timings. |
| SolarSource | Calculates available solar power based on the time of day and panel capacity. |
| BatterySource | Handles battery capacity, charging, discharging, efficiency and reserve limits separately from the simulation logic. |
| SimulationEngine | Combines household demand and available electricity sources to perform the simulation. |
| StatisticsReport | Stores simulation results and calculates electricity costs, energy losses and other statistics. |
| Gui | Handles user interaction through SFML without placing electricity calculations inside the graphical interface. |
| DailyStep (struct) | Groups the results of an individual half-hour simulation interval. |

Each major class has separate `.hpp` and `.cpp` files to keep the project organized and modular.

## Object-Oriented Design Concepts

### B.1 — Inheritance

We implemented two inheritance hierarchies:

```text
Appliance
    ├── BasicAppliance
    └── ScheduledAppliance

ElectricitySource
    ├── GridSource
    ├── SolarSource
    └── BatterySource
```

We used inheritance because these derived classes share common properties but require different behavior. This reduces code repetition.

### B.2 — Polymorphism

Appliance and ElectricitySource are abstract classes containing pure virtual functions and virtual destructors.

For example, Appliance declares:

```cpp
virtual bool isRunningAt(int minute) const = 0;
virtual Appliance* clone() const = 0;
virtual string getTypeName() const = 0;
```

Room stores different appliance types using parent-class pointers:

```cpp
Appliance* appliances[MAX_APPLIANCES];
```

When `isRunningAt()` is called, the correct derived-class implementation is selected at runtime.

Similarly, GridSource, SolarSource and BatterySource override `getAvailablePower()`.

We used polymorphism to handle different object types through a common interface without manually checking their types.

### B.3 — Operator Overloading

| Class | Operator | Justification |
|---|---|---|
| Room | `operator=` | Performs deep copying when assigning one room to another. This prevents rooms from sharing the same appliance memory. |
| StatisticsReport | `operator[]` | Allows the GUI to access individual simulation records using `day_rpt[i]`. |

Both operators are used in the application and provide natural functionality for their respective classes.

### B.4 — Function Overloading

Function overloading is implemented in three classes:

| Class | Overloaded function |
|---|---|
| House | `getFloor()` |
| Floor | `getRoom()` |
| Room | `getAppliance()` |

These functions allow objects to be accessed using either their names or indices. Const and non-const versions are also provided where required.

We used overloading to perform the same logical operation using different types of input.

### B.5 — Class Relationships

#### Composition

Composition represents strong ownership, where one class manages the lifetime of another object.

| Owner | Owned objects |
|---|---|
| House | Floors |
| Floor | Rooms |
| Room | Appliances |
| StatisticsReport | DailyStep records |
| Gui | House, electricity sources, SimulationEngine and StatisticsReport |

When a House is destroyed, its floors are destroyed along with their rooms. Similarly, Room deletes the dynamically allocated appliances it owns.

Although Room stores appliances using pointers, this is composition because Room is responsible for their ownership and destruction.

We used composition because it naturally represents the household structure and provides clear ownership of objects.

#### Aggregation

SimulationEngine has an aggregation relationship with GridSource, SolarSource and BatterySource.

```text
SimulationEngine ── GridSource
                 ── SolarSource
                 ── BatterySource
```

The electricity sources are owned by Gui, while SimulationEngine maintains non-owning connections to them.

Destroying SimulationEngine does not destroy the original electricity sources. They must remain alive while the engine uses them.

We used aggregation because the simulation requires existing electricity-source configurations without taking ownership of them.

#### Association

SimulationEngine has an association with House.

```text
SimulationEngine ─── House
```

The engine reads household electricity demand but does not manage or own the House.

The House is owned by Gui and can exist independently of SimulationEngine.

We used association to keep household management separate from simulation calculations.

### B.6 — Static Members

Appliance contains a static ID counter:

```cpp
static int next_id;
```

It is shared among appliance objects and assigns IDs to newly created appliances.

Room and Floor also contain static capacity limits:

```cpp
static const int MAX_APPLIANCES = 20;
static const int MAX_ROOMS = 8;
```

Gui contains static helper functions such as `readTime()` and `readNumber()`.

We used static members because these values and functions belong to the class rather than individual objects.

### B.7 — Dynamic Memory

Appliances are dynamically created according to user input:

```cpp
Appliance* app = new BasicAppliance();
```

Room takes ownership of successfully added appliances and releases their memory when they are removed or when the room is destroyed.

Since Room owns dynamically allocated objects, it implements the Rule of Three:

```cpp
Room(const Room& source_room);
Room& operator=(const Room& source_room);
~Room();
```

The copy constructor and assignment operator perform deep copying using `clone()`, while the destructor releases owned appliances.

We used dynamic memory because appliances need to be created and removed during runtime. Deep copying prevents different rooms from sharing the same appliance memory.

### B.8 — No Global Variables

The main application objects are stored inside Gui rather than being declared globally.

Other classes access the required information through functions, references and pointers.

This keeps ownership clear and prevents unnecessary dependencies between classes.

### B.9 — Design Pattern: Prototype

We used the **Prototype Design Pattern**, which is a creational design pattern that creates objects by copying existing objects.

#### Participating Classes

| Class | Pattern role |
|---|---|
| Appliance | Abstract Prototype |
| BasicAppliance | Concrete Prototype |
| ScheduledAppliance | Concrete Prototype |
| Room | Client |

Appliance declares a pure virtual cloning function:

```cpp
virtual Appliance* clone() const = 0;
```

The derived classes implement their own cloning functions:

```cpp
Appliance* BasicAppliance::clone() const {
    return new BasicAppliance(*this);
}
```

```cpp
Appliance* ScheduledAppliance::clone() const {
    return new ScheduledAppliance(*this);
}
```

Room uses these functions when copying appliances:

```cpp
Appliance* copy = source_room.appliances[i]->clone();
copy->owner = this;
appliances[app_count++] = copy;
```

#### Justification

Room stores different appliance types through Appliance pointers. When copying a room, simply copying the pointers would cause both rooms to share the same appliance objects.

The Prototype pattern solves this problem by allowing each appliance to create an independent copy of itself while preserving its actual derived type and properties.

It also allows us to introduce new appliance types without changing the copying logic inside Room.

### B.10 — Code Reuse

Common appliance functionality is implemented in Appliance, while common electricity-source functionality is implemented in ElectricitySource.

`SimulationEngine::runDay()` uses `runPeriod()` so full-day and partial-day simulations share the same calculation logic.

Room also reuses memory-management functions, while Gui uses common input-validation and graphical helper functions.

We used code reuse to reduce duplication and make the project easier to maintain.

## Encapsulation and Abstraction

Encapsulation is implemented by keeping class attributes private and accessing them through public member functions. For example, `Appliance::setData()` validates appliance information before updating it.

Abstraction is implemented through Appliance and ElectricitySource. Both classes provide common interfaces while leaving implementation details to their derived classes.

## Simulation Logic

The simulation runs in half-hour intervals.

```text
Energy (Wh) = Power (W) × 0.5
Energy (kWh) = Energy (Wh) / 1000
```

Electricity is supplied in the following order:

Solar electricity.
Grid electricity.
Battery backup for the calculated backup-priority share.
Remaining demand is recorded as unmet demand.

The electricity bill is calculated using:

```text
Cost = Grid Energy Imported (kWh) × Electricity Rate
```

## UML Class Diagram

The complete class diagram is available in:

[UML_SmartHouse.drawio](UML_SmartHouse.drawio)

It shows the classes, attributes, functions, inheritance, composition, aggregation, association and Prototype design pattern.

## Testing

For the default house configuration, with solar and battery disabled, a two-hour grid outage and a rate of PKR 40 per kWh, the expected results are:

| Parameter | Expected result |

| Household load | 330 W |
| Daily demand | 7.92 kWh |
| Grid consumption | 7.26 kWh |
| Unmet demand | 0.66 kWh |
| Electricity cost | PKR 290.40 |

Further testing instructions are available in `TEST_GUIDE.md`.

## Limitations

Simulations use half-hour intervals.
Each simulation covers a maximum of 24 hours.
Solar generation uses a simplified time-based model.
Electricity costs use a fixed rate per kWh.
Household configurations are not saved after closing the application.