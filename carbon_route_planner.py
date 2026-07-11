import random
from collections import deque

# ============================================================
# Carbon-Aware Travel Route Planner
# Python simulation of ESP32 embedded system logic
#
# Finds the most carbon-efficient route between two locations
# by evaluating all possible paths through a city road network
# ============================================================

# ============================================================
# CLASS 1: Road
# Represents a road connecting two locations
# ============================================================
class Road:
    def __init__(self, from_loc, to_loc, distance_km, road_type):
        self.from_loc = from_loc          # starting location
        self.to_loc = to_loc              # ending location
        self.distance_km = distance_km    # length in km
        self.road_type = road_type        # highway / city / residential

        # carbon emission factor per km based on road type
        # highway = more speed = more fuel = more carbon
        self.carbon_factor = {
            "highway":     0.21,   # kg CO2 per km
            "city":        0.18,   # kg CO2 per km
            "residential": 0.14,   # kg CO2 per km (slow = less fuel)
        }.get(road_type, 0.18)

    def carbon_emission(self):
        """Calculate total carbon emission for this road segment"""
        return round(self.distance_km * self.carbon_factor, 3)

    def __str__(self):
        return (f"{self.from_loc} → {self.to_loc} | "
                f"{self.distance_km}km | "
                f"{self.road_type} | "
                f"CO2: {self.carbon_emission()}kg")


# ============================================================
# CLASS 2: CityNetwork
# The full road network — locations connected by roads
# ============================================================
class CityNetwork:
    def __init__(self, city_name):
        self.city_name = city_name
        self.locations = set()           # all location names
        self.roads = {}                  # adjacency list: {loc: [Road]}

    def add_location(self, name):
        """Add a location to the network"""
        self.locations.add(name)
        if name not in self.roads:
            self.roads[name] = []

    def add_road(self, from_loc, to_loc, distance_km, road_type):
        """Add a bidirectional road between two locations"""
        road1 = Road(from_loc, to_loc, distance_km, road_type)
        road2 = Road(to_loc, from_loc, distance_km, road_type)
        self.roads[from_loc].append(road1)
        self.roads[to_loc].append(road2)

    def find_all_paths(self, start, end, max_stops=6):
        """
        Find ALL possible paths from start to end using BFS.
        Returns list of paths — each path is a list of locations.
        max_stops limits path length to avoid infinite loops.
        """
        all_paths = []
        # queue stores: (current_location, path_so_far, visited_set)
        queue = deque()
        queue.append((start, [start], {start}))

        while queue:
            current, path, visited = queue.popleft()

            # reached destination — save this path
            if current == end:
                all_paths.append(path)
                continue

            # stop if path is getting too long
            if len(path) >= max_stops:
                continue

            # explore neighbours
            for road in self.roads.get(current, []):
                neighbour = road.to_loc
                if neighbour not in visited:
                    new_visited = visited | {neighbour}  # add to visited
                    queue.append((neighbour, path + [neighbour], new_visited))

        return all_paths

    def calculate_path_stats(self, path):
        """
        Calculate total distance and carbon emission for a path.
        Returns (total_distance, total_carbon, road_details)
        """
        total_distance = 0
        total_carbon = 0
        road_details = []

        for i in range(len(path) - 1):
            from_loc = path[i]
            to_loc = path[i + 1]

            # find the road connecting these two locations
            road = None
            for r in self.roads.get(from_loc, []):
                if r.to_loc == to_loc:
                    road = r
                    break

            if road:
                total_distance += road.distance_km
                total_carbon += road.carbon_emission()
                road_details.append(road)

        return round(total_distance, 2), round(total_carbon, 3), road_details

    def find_shortest_route(self, start, end):
        """Find route with minimum distance"""
        paths = self.find_all_paths(start, end)
        if not paths:
            return None, None, None

        best_path = min(paths,
                        key=lambda p: self.calculate_path_stats(p)[0])
        distance, carbon, roads = self.calculate_path_stats(best_path)
        return best_path, distance, carbon

    def find_greenest_route(self, start, end):
        """Find route with minimum carbon emission"""
        paths = self.find_all_paths(start, end)
        if not paths:
            return None, None, None

        best_path = min(paths,
                        key=lambda p: self.calculate_path_stats(p)[1])
        distance, carbon, roads = self.calculate_path_stats(best_path)
        return best_path, distance, carbon


# ============================================================
# CLASS 3: RoutePlanner
# Main interface — takes user input and recommends routes
# ============================================================
class RoutePlanner:
    def __init__(self, network):
        self.network = network

    def display_all_routes(self, start, end):
        """Show all possible routes with stats"""
        paths = self.network.find_all_paths(start, end)

        if not paths:
            print(f"\n  ❌ No route found from {start} to {end}")
            return

        print(f"\n  📍 All routes from {start} to {end}:")
        print("  " + "-"*55)

        route_stats = []
        for i, path in enumerate(paths):
            distance, carbon, _ = self.network.calculate_path_stats(path)
            route_stats.append((path, distance, carbon))
            print(f"  Route {i+1}: {' → '.join(path)}")
            print(f"           Distance: {distance}km | "
                  f"CO2: {carbon}kg")

        return route_stats

    def recommend(self, start, end):
        """Recommend shortest and greenest routes"""
        print("\n" + "="*57)
        print(f"  🌿 CARBON-AWARE ROUTE PLANNER — {self.network.city_name}")
        print("="*57)

        # show all routes
        route_stats = self.display_all_routes(start, end)

        if not route_stats:
            return

        # shortest route
        shortest_path, shortest_dist, shortest_carbon = \
            self.network.find_shortest_route(start, end)

        # greenest route
        green_path, green_dist, green_carbon = \
            self.network.find_greenest_route(start, end)

        print(f"\n  🏁 SHORTEST ROUTE:")
        print(f"     Path     : {' → '.join(shortest_path)}")
        print(f"     Distance : {shortest_dist} km")
        print(f"     CO2      : {shortest_carbon} kg")

        print(f"\n  🌱 GREENEST ROUTE (least carbon):")
        print(f"     Path     : {' → '.join(green_path)}")
        print(f"     Distance : {green_dist} km")
        print(f"     CO2      : {green_carbon} kg")

        # carbon saved by taking green route vs shortest
        if shortest_path != green_path:
            carbon_saved = round(shortest_carbon - green_carbon, 3)
            extra_km = round(green_dist - shortest_dist, 2)
            print(f"\n  💡 RECOMMENDATION:")
            print(f"     Take the GREENEST route!")
            print(f"     You save {carbon_saved}kg of CO2")
            if extra_km > 0:
                print(f"     at the cost of only {extra_km}km extra distance")
            else:
                print(f"     and it's also {abs(extra_km)}km shorter!")
        else:
            print(f"\n  💡 RECOMMENDATION:")
            print(f"     The shortest route IS the greenest route!")
            print(f"     Best choice: {' → '.join(shortest_path)}")

        print("="*57)

    def interactive_mode(self):
        """CLI interface for user to input source and destination"""
        print("\n" + "="*57)
        print("  🌿 CARBON-AWARE TRAVEL ROUTE PLANNER")
        print(f"  City: {self.network.city_name}")
        print("="*57)

        print(f"\n  Available locations:")
        for loc in sorted(self.network.locations):
            print(f"    → {loc}")

        while True:
            print("\n  " + "-"*40)
            start = input("  Enter starting location (or 'quit'): ").strip()
            if start.lower() == 'quit':
                print("  Thanks for using Carbon-Aware Planner! 🌿")
                break

            if start not in self.network.locations:
                print(f"  ❌ '{start}' not found. Try again.")
                continue

            end = input("  Enter destination: ").strip()
            if end not in self.network.locations:
                print(f"  ❌ '{end}' not found. Try again.")
                continue

            if start == end:
                print("  ❌ Start and destination are the same!")
                continue

            self.recommend(start, end)


# ============================================================
# MAIN — Build Hyderabad city network and run planner
# ============================================================
def main():
    # Step 1: Create city network
    hyd = CityNetwork("Hyderabad")

    # Step 2: Add locations
    locations = [
        "Hitech City", "Gachibowli", "Madhapur",
        "Jubilee Hills", "Banjara Hills", "Ameerpet",
        "Secunderabad", "Uppal", "LB Nagar"
    ]
    for loc in locations:
        hyd.add_location(loc)

    # Step 3: Add roads with distance and type
    #
    # Road types and their carbon factors:
    # highway     → 0.21 kg CO2/km (fast but more emissions)
    # city        → 0.18 kg CO2/km (moderate)
    # residential → 0.14 kg CO2/km (slow but least emissions)
    #
    hyd.add_road("Hitech City",  "Madhapur",      3,  "city")
    hyd.add_road("Hitech City",  "Gachibowli",    5,  "highway")
    hyd.add_road("Madhapur",     "Jubilee Hills",  4,  "city")
    hyd.add_road("Gachibowli",   "Jubilee Hills",  6,  "residential")
    hyd.add_road("Jubilee Hills", "Banjara Hills", 3,  "city")
    hyd.add_road("Banjara Hills", "Ameerpet",      4,  "city")
    hyd.add_road("Ameerpet",     "Secunderabad",   8,  "highway")
    hyd.add_road("Ameerpet",     "Uppal",          12, "highway")
    hyd.add_road("Secunderabad", "Uppal",          10, "city")
    hyd.add_road("Uppal",        "LB Nagar",       5,  "residential")
    hyd.add_road("Madhapur",     "Banjara Hills",  5,  "residential")
    hyd.add_road("Gachibowli",   "Ameerpet",       9,  "highway")

    # Step 4: Create planner and run
    planner = RoutePlanner(hyd)

    # Demo mode — show a sample route first
    print("\n  🔍 Demo: Finding routes from Hitech City to LB Nagar...")
    planner.recommend("Hitech City", "LB Nagar")

    # Interactive mode — user picks their own route
    print("\n  Now try your own route!")
    planner.interactive_mode()


if __name__ == "__main__":
    main()
