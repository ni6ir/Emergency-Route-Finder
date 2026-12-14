EMERGENCY ROUTE FINDER AND RESPONSE MANAGEMENT SYSTEM
=====================================================

ABOUT
-----
A terminal-based C++17 academic simulation that uses fixed arrays, linear
search, Bubble Sort, and an array-backed stack. It includes seven preset
locations with sample geographic coordinates, three simulated route corridors,
user-submitted emergency requests, admin authentication, and route history.

IMPORTANT ROUTING ACCURACY NOTE
-------------------------------
The program calculates the straight-line geographic distance between two
coordinates using the Haversine formula. It then creates three illustrative
corridor paths using fixed waypoint-offset patterns, calculates the segment
distances, and uses Bubble Sort to select the shortest corridor that is open.
Turn instructions (compass heading, left/right turns, and segment distances)
are generated from those sample waypoint coordinates. The displayed segment
meters add up exactly to the displayed corridor distance.

These are generated educational directions, NOT verified street-by-street
navigation. Coordinates alone do not contain road names, intersections,
traffic rules, one-way restrictions, bridges, or actual street geometry. Real
turn-by-turn routing requires a road-network dataset or a mapping/routing API.

A road-route distance cannot be shorter than the straight-line distance between
the same endpoints. The straight line is the geometric lower bound. Therefore,
the simulated corridor routes are intentionally a little LONGER than the
straight-line distance, not shorter.

PRESET LOCATIONS
----------------
1. Hospital       23.8103 N, 90.4321 E
2. Police Station 23.7937 N, 90.4145 E
3. Fire Station   23.7488 N, 90.3668 E
4. Public Shelter 23.8234 N, 90.3654 E
5. Airport        23.8433 N, 90.3977 E
6. Rail Station   23.7322 N, 90.4263 E
7. Market         23.7806 N, 90.4070 E

These are illustrative sample coordinates around Dhaka, not verified
coordinates for specific facilities. Replace them in the `locations` array in
EmergencyRouteFinder.cpp with verified coordinates for your chosen locations.

ROUTE SEARCH
------------
Users can:
1. Enter their own latitude and longitude, then choose a preset destination.
2. Choose a starting preset location and a destination preset location.

Coordinates can be entered as decimal degrees, for example:
Latitude: 23.8103 N
Longitude: 90.4321 E
Positive values mean North/East; negative values mean South/West. N/S and E/W
suffixes are also accepted.

The program calculates the straight-line distance, generates up to three
sample corridor candidates, skips blocked corridors, sorts available routes
by total distance with Bubble Sort, and recommends the shortest open corridor.
Every route displays four direction segments and an arrival instruction.
The four displayed segment distances add up to the displayed route distance.

ADMIN AND USER ROLES
--------------------
USER DASHBOARD (NO ACCOUNT REQUIRED)
1. Show preset locations and coordinates.
2. Show route corridor status.
3. Find shortest route.
4. Submit an emergency request.

ADMIN DASHBOARD (LOGIN REQUIRED)
1. Show preset locations and coordinates.
2. Show route corridor status.
3. Find shortest route.
4. Update route corridor status.
5. View emergency requests.
6. Assign or update request priority: Low, Medium, or Critical.
7. Process the next emergency.
8. View route history.
9. Remove latest route from history.
10. View system statistics.
11. Create another admin account.

Emergency submissions store the user's incident coordinates and a preset
destination. Users cannot assign priority or process requests. New requests
start with priority 0 (Awaiting admin assignment). An admin assigns priority;
Bubble Sort maintains descending priority order. Only an admin can process the
highest-priority request. If every corridor is blocked, the request remains in
the queue.

SIMULATED CORRIDOR MANAGEMENT
-----------------------------
There are three illustrative corridors: Central, Eastern, and Western. Admins
can mark each one OPEN or BLOCKED. Route searches only consider open corridors.
These corridor names are placeholders for this academic simulation; they do
not represent actual roads on a city map.

DATA STRUCTURES AND ALGORITHMS
------------------------------
1. Fixed arrays: locations, corridors, route candidates, emergencies, admin
   accounts, route history, and waypoint coordinates.
2. Linear search: admin lookup and emergency request lookup.
3. Bubble Sort: shortest-route ordering and emergency-priority ordering.
4. Array-backed stack: route history (last in, first out).
5. Linear traversal: displaying locations, corridors, requests, and statistics.
6. Haversine formula: calculates straight-line geographic distance.

No vector, list, map, set, STL queue, STL stack, graph traversal, BFS, DFS,
Dijkstra, A*, recursion, or dynamically allocated collection is used.
The coordinate and route geometry calculations are ordinary mathematical
functions; they do not introduce a graph data structure or advanced DSA.

NAVIGATION COMMANDS
-------------------
The navigation instructions are shown once, at program startup.
- Type BACK at an input prompt to return to the previous input step.
- Type EXIT at an input prompt to return to the current dashboard.
- Commands are case-insensitive.
- At a dashboard, BACK and EXIT keep the current dashboard visible.
- Users return to the welcome menu with option 0.
- Admins log out with option 0 in the Admin Dashboard.

ADMIN ACCOUNT NOTES
-------------------
- The first admin account is created from the welcome menu.
- After the first account exists, public admin sign-up is closed.
- Additional admin accounts can only be created by a logged-in admin.
- Admin accounts reset when the program closes.
- Passwords are stored as ordinary text in memory. This is an academic demo,
  not secure production authentication. Do not use a real or reused password.

COMPILE ON WINDOWS (MINGW / G++)
--------------------------------
Open PowerShell or Command Prompt in this folder and run:

g++ -std=c++17 -Wall -Wextra -pedantic EmergencyRouteFinder.cpp -o EmergencyRouteFinder.exe

Then run:

.\EmergencyRouteFinder.exe

You can also double-click build.bat to compile, then run.bat to launch.

COMPILE ON LINUX
----------------
g++ -std=c++17 -Wall -Wextra -pedantic EmergencyRouteFinder.cpp -o EmergencyRouteFinder
./EmergencyRouteFinder

LIMITATIONS
-----------
- Sample facility coordinates and corridor geometry are illustrative.
- Generated directions are not real navigation instructions.
- There is no GPS device input, live traffic, road map, or mapping service.
- Only three sample route corridors are available for each coordinate pair.
- All program data and admin accounts reset when the application closes.
- This is an academic simulation, not a real emergency response service.
