# Carbon-Aware Travel Route Planner 🌿

Recommends the most carbon-efficient travel route between two locations by evaluating all possible paths through a city road network.

## 📖 What it does
- Models a city road network as a graph — locations are nodes, roads are edges
- Each road has a type (highway / city / residential) with different carbon emission factors
- Finds ALL possible routes using BFS and calculates distance + CO2 for each
- Recommends both the shortest route and the greenest (least carbon) route
- Interactive CLI — user types source and destination, system recommends

## 💡 Two Versions
| Version | Language | Carbon Measurement |
|---|---|---|
| Python Version | Python | Mathematical model — distance × carbon factor |
| ESP32 Version | C / Arduino | MQ-7 CO sensor reads real CO levels in ppm |

The ESP32 version was the original hardware implementation. The Python version simulates the same routing logic mathematically for software demonstration.

## 🛠️ Tech Stack
- Language: Python (simulation) + C/Arduino (ESP32 hardware)
- Hardware: ESP32 microcontroller + MQ-7 Carbon Monoxide sensor
- Concepts: OOP, Graph, BFS, IoT, Sensor Integration

## 📦 Data Structures Used
| DS | Where | Why |
|---|---|---|
| Graph (adjacency list) | City road network | Roads connect locations like edges |
| BFS (modified) | find_all_paths() | Find ALL routes not just shortest |
| Dictionary | roads{}, locations{} | O(1) node lookup |
| OOP (3 classes) | Road, CityNetwork, RoutePlanner | Clean modular design |

## 🏃 How to Run (Python version)
```bash
python carbon_route_planner.py
```

## 🔌 Hardware Setup (ESP32 version)
```
MQ-7 Sensor  →  ESP32
VCC          →  3.3V
GND          →  GND
AO (Analog)  →  GPIO 34
DO (Digital) →  GPIO 35
```
Open `carbon_route_planner_esp32.ino` in Arduino IDE, select ESP32 board, upload.

## 📊 Sample Output
```
All routes from Hitech City to LB Nagar:
Route 1: Hitech City → Madhapur → Banjara Hills → Ameerpet → Uppal → LB Nagar
         Distance: 27km | CO2: 4.572kg

Route 2: Hitech City → Gachibowli → Ameerpet → Uppal → LB Nagar
         Distance: 31km | CO2: 4.893kg

🏁 SHORTEST ROUTE : Route 1 — 27km
🌱 GREENEST ROUTE : Route 1 — 4.572kg CO2
✅ Best choice — shortest AND greenest!
```

## 🔧 How to Customise
- Add more Hyderabad locations in `main()`
- Change road types to see how carbon scores shift
- Modify carbon factors based on real emission data
