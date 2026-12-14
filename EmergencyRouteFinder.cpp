#include <iostream>
#include <iomanip>
#include <string>
#include <limits>
#include <sstream>
#include <cctype>
#include <cmath>
using namespace std;

const int LOCATION_COUNT = 7;
const int CORRIDOR_COUNT = 3;
const int MAX_EMERGENCIES = 50;
const int HISTORY_SIZE = 20;
const int MAX_ADMINS = 10;
const int ROUTE_POINTS = 5;
const int ROUTE_SEGMENTS = 4;
const double EARTH_RADIUS_METERS = 6371000.0;
const double PI = 3.14159265358979323846;

struct GeoPoint {
    double latitude;
    double longitude;
};

struct Location {
    string name;
    GeoPoint coordinate;
};

struct Corridor {
    string name;
    bool blocked;
    double offsets[3];
};

struct RouteResult {
    string originName;
    string destinationName;
    int corridorIndex;
    GeoPoint points[ROUTE_POINTS];
    int segmentMeters[ROUTE_SEGMENTS];
    double straightDistanceMeters;
    int totalDistanceMeters;
};

struct Emergency {
    int id;
    string description;
    GeoPoint sourceCoordinate;
    int destination;
    int priority;
};

struct Admin {
    string username;
    string password;
};

Location locations[LOCATION_COUNT] = {
    {"Hospital",       {23.8103, 90.4321}},
    {"Police Station", {23.7937, 90.4145}},
    {"Fire Station",   {23.7488, 90.3668}},
    {"Public Shelter", {23.8234, 90.3654}},
    {"Airport",        {23.8433, 90.3977}},
    {"Rail Station",   {23.7322, 90.4263}},
    {"Market",         {23.7806, 90.4070}}
};

Corridor corridors[CORRIDOR_COUNT] = {
    {"Central Corridor", false, { 0.08, -0.04,  0.06}},
    {"Eastern Corridor", false, {-0.10,  0.06, -0.09}},
    {"Western Corridor", false, { 0.13,  0.01, -0.12}}
};

Emergency emergencyQueue[MAX_EMERGENCIES];
int emergencyCount = 0;
int nextEmergencyId = 1;
int completedEmergencyCount = 0;

RouteResult routeHistory[HISTORY_SIZE];
int historyTop = -1;

Admin admins[MAX_ADMINS];
int adminCount = 0;
int loggedInAdminIndex = -1;

enum NavigationAction { NAV_NONE, NAV_BACK, NAV_EXIT };
NavigationAction navigationAction = NAV_NONE;
bool inputClosed = false;

string trimText(const string &value) {
    size_t first = value.find_first_not_of(" \t\r\n");
    if (first == string::npos) return "";
    size_t last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

string upperText(string value) {
    for (size_t i = 0; i < value.length(); i++) {
        value[i] = static_cast<char>(toupper(static_cast<unsigned char>(value[i])));
    }
    return value;
}

bool checkNavigationCommand(const string &value) {
    string command = upperText(trimText(value));
    if (command == "BACK") {
        navigationAction = NAV_BACK;
        return true;
    }
    if (command == "EXIT") {
        navigationAction = NAV_EXIT;
        return true;
    }
    return false;
}

int readNumber(const string &message, int minimum, int maximum) {
    while (true) {
        string line;
        navigationAction = NAV_NONE;
        cout << message << '\n' << "> ";

        if (!getline(cin, line)) {
            inputClosed = true;
            return -1;
        }

        line = trimText(line);
        if (checkNavigationCommand(line)) return -1;

        int number;
        char extraCharacter;
        istringstream input(line);
        if ((input >> number) && !(input >> extraCharacter) &&
            number >= minimum && number <= maximum) {
            return number;
        }

        cout << "Invalid input. Enter a number from " << minimum << " to "
             << maximum << ".\n";
    }
}

string readText(const string &message) {
    while (true) {
        string value;
        navigationAction = NAV_NONE;
        cout << message << '\n' << "> ";

        if (!getline(cin, value)) {
            inputClosed = true;
            return "";
        }

        value = trimText(value);
        if (checkNavigationCommand(value)) return "";
        if (!value.empty()) return value;
        cout << "This field cannot be empty.\n";
    }
}

double readCoordinate(const string &message, bool isLatitude) {
    while (true) {
        string line;
        navigationAction = NAV_NONE;
        cout << message << '\n' << "> ";

        if (!getline(cin, line)) {
            inputClosed = true;
            return 0.0;
        }

        line = trimText(line);
        if (checkNavigationCommand(line)) return 0.0;

        istringstream input(line);
        double value;
        char suffix = '\0';
        char extra = '\0';
        if (!(input >> value)) {
            cout << "Invalid coordinate. Enter decimal degrees, such as 23.8103 N.\n";
            continue;
        }

        if (input >> suffix) {
            suffix = static_cast<char>(toupper(static_cast<unsigned char>(suffix)));
            if (input >> extra) {
                cout << "Invalid coordinate format.\n";
                continue;
            }
            if (isLatitude) {
                if (suffix != 'N' && suffix != 'S') {
                    cout << "Latitude suffix must be N or S.\n";
                    continue;
                }
                value = fabs(value);
                if (suffix == 'S') value = -value;
            } else {
                if (suffix != 'E' && suffix != 'W') {
                    cout << "Longitude suffix must be E or W.\n";
                    continue;
                }
                value = fabs(value);
                if (suffix == 'W') value = -value;
            }
        }

        double limit = isLatitude ? 90.0 : 180.0;
        if (value < -limit || value > limit) {
            cout << (isLatitude ? "Latitude" : "Longitude")
                 << " is out of range. Allowed range: " << -limit << " to " << limit << ".\n";
            continue;
        }
        return value;
    }
}

double toRadians(double degrees) {
    return degrees * PI / 180.0;
}

double toDegrees(double radians) {
    return radians * 180.0 / PI;
}

double clampValue(double value, double minimum, double maximum) {
    if (value < minimum) return minimum;
    if (value > maximum) return maximum;
    return value;
}

double distanceMeters(const GeoPoint &first, const GeoPoint &second) {
    double lat1 = toRadians(first.latitude);
    double lat2 = toRadians(second.latitude);
    double deltaLat = toRadians(second.latitude - first.latitude);
    double deltaLon = toRadians(second.longitude - first.longitude);

    double a = sin(deltaLat / 2.0) * sin(deltaLat / 2.0) +
               cos(lat1) * cos(lat2) *
               sin(deltaLon / 2.0) * sin(deltaLon / 2.0);
    a = clampValue(a, 0.0, 1.0);
    double centralAngle = 2.0 * atan2(sqrt(a), sqrt(1.0 - a));
    return EARTH_RADIUS_METERS * centralAngle;
}

double initialBearing(const GeoPoint &first, const GeoPoint &second) {
    double lat1 = toRadians(first.latitude);
    double lat2 = toRadians(second.latitude);
    double deltaLon = toRadians(second.longitude - first.longitude);

    double y = sin(deltaLon) * cos(lat2);
    double x = cos(lat1) * sin(lat2) -
               sin(lat1) * cos(lat2) * cos(deltaLon);
    double bearing = fmod(toDegrees(atan2(y, x)) + 360.0, 360.0);
    return bearing;
}

GeoPoint destinationPoint(const GeoPoint &start, double bearingDegrees, double distance) {
    double angularDistance = distance / EARTH_RADIUS_METERS;
    double bearing = toRadians(bearingDegrees);
    double lat1 = toRadians(start.latitude);
    double lon1 = toRadians(start.longitude);

    double lat2 = asin(sin(lat1) * cos(angularDistance) +
                       cos(lat1) * sin(angularDistance) * cos(bearing));
    double lon2 = lon1 + atan2(sin(bearing) * sin(angularDistance) * cos(lat1),
                               cos(angularDistance) - sin(lat1) * sin(lat2));

    GeoPoint result;
    result.latitude = toDegrees(lat2);
    result.longitude = toDegrees(lon2);
    result.longitude = fmod(result.longitude + 540.0, 360.0) - 180.0;
    return result;
}

GeoPoint interpolateGreatCircle(const GeoPoint &start, const GeoPoint &end, double fraction) {
    double lat1 = toRadians(start.latitude);
    double lon1 = toRadians(start.longitude);
    double lat2 = toRadians(end.latitude);
    double lon2 = toRadians(end.longitude);

    double x1 = cos(lat1) * cos(lon1);
    double y1 = cos(lat1) * sin(lon1);
    double z1 = sin(lat1);
    double x2 = cos(lat2) * cos(lon2);
    double y2 = cos(lat2) * sin(lon2);
    double z2 = sin(lat2);

    double dot = clampValue(x1 * x2 + y1 * y2 + z1 * z2, -1.0, 1.0);
    double omega = acos(dot);

    if (omega < 0.000000001) return start;

    double sinOmega = sin(omega);
    double weight1 = sin((1.0 - fraction) * omega) / sinOmega;
    double weight2 = sin(fraction * omega) / sinOmega;

    double x = weight1 * x1 + weight2 * x2;
    double y = weight1 * y1 + weight2 * y2;
    double z = weight1 * z1 + weight2 * z2;

    GeoPoint result;
    result.latitude = toDegrees(atan2(z, sqrt(x * x + y * y)));
    result.longitude = toDegrees(atan2(y, x));
    return result;
}

string compassDirection(double bearing) {
    const string directions[8] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
    int index = static_cast<int>(floor((bearing + 22.5) / 45.0)) % 8;
    return directions[index];
}

double signedTurn(double fromBearing, double toBearing) {
    double difference = fmod(toBearing - fromBearing + 540.0, 360.0) - 180.0;
    return difference;
}

string turnInstruction(double turnDegrees) {
    double amount = fabs(turnDegrees);
    if (amount < 18.0) return "Continue straight";

    string side = (turnDegrees > 0.0) ? "right" : "left";
    if (amount >= 155.0) return "Make a U-turn";
    if (amount >= 110.0) return "Make a sharp " + side + " turn";
    if (amount >= 45.0) return "Turn " + side;
    return "Bear " + side;
}

string coordinateText(const GeoPoint &point) {
    ostringstream output;
    output << fixed << setprecision(4) << fabs(point.latitude)
           << (point.latitude >= 0.0 ? " N, " : " S, ")
           << fabs(point.longitude)
           << (point.longitude >= 0.0 ? " E" : " W");
    return output.str();
}

void showLocations() {
    cout << "\n================ PRESET LOCATIONS ================\n";
    cout << left << setw(5) << "No." << setw(20) << "Location" << "Coordinates\n";
    cout << "--------------------------------------------------\n";
    for (int i = 0; i < LOCATION_COUNT; i++) {
        cout << left << setw(5) << i + 1 << setw(20) << locations[i].name
             << coordinateText(locations[i].coordinate) << '\n';
    }
}

void showCorridors() {
    cout << "\n============== SIMULATED ROAD CORRIDORS ==============\n";
    for (int i = 0; i < CORRIDOR_COUNT; i++) {
        cout << i + 1 << ". " << left << setw(22) << corridors[i].name
             << (corridors[i].blocked ? "BLOCKED" : "OPEN") << '\n';
    }
    cout << "These are sample corridors for this educational simulation.\n";
}

int chooseLocation(const string &message) {
    showLocations();
    return readNumber(message, 1, LOCATION_COUNT) - 1;
}

RouteResult buildRoute(const GeoPoint &origin, const GeoPoint &destination,
                       const string &originName, const string &destinationName,
                       int corridorIndex) {
    RouteResult route;
    route.originName = originName;
    route.destinationName = destinationName;
    route.corridorIndex = corridorIndex;
    route.straightDistanceMeters = distanceMeters(origin, destination);
    route.totalDistanceMeters = 0;

    route.points[0] = origin;
    route.points[ROUTE_POINTS - 1] = destination;

    double overallBearing = initialBearing(origin, destination);
    const double fractions[3] = {0.25, 0.50, 0.75};

    for (int i = 0; i < 3; i++) {
        GeoPoint base = interpolateGreatCircle(origin, destination, fractions[i]);
        double signedOffset = corridors[corridorIndex].offsets[i] * route.straightDistanceMeters;
        double sideBearing = overallBearing + (signedOffset >= 0.0 ? 90.0 : -90.0);
        route.points[i + 1] = destinationPoint(base, sideBearing, fabs(signedOffset));
    }

    for (int i = 0; i < ROUTE_SEGMENTS; i++) {
        double segmentLength = distanceMeters(route.points[i], route.points[i + 1]);
        route.segmentMeters[i] = static_cast<int>(lround(segmentLength));
        route.totalDistanceMeters += route.segmentMeters[i];
    }

    int minimumMeters = static_cast<int>(ceil(route.straightDistanceMeters));
    if (route.totalDistanceMeters < minimumMeters) {
        route.segmentMeters[ROUTE_SEGMENTS - 1] += minimumMeters - route.totalDistanceMeters;
        route.totalDistanceMeters = minimumMeters;
    }
    return route;
}

int findAvailableRoutes(const GeoPoint &origin, const GeoPoint &destination,
                        const string &originName, const string &destinationName,
                        RouteResult results[]) {
    int resultCount = 0;
    for (int i = 0; i < CORRIDOR_COUNT; i++) {
        if (corridors[i].blocked) continue;
        results[resultCount] = buildRoute(origin, destination, originName,
                                          destinationName, i);
        resultCount++;
    }

    for (int i = 0; i < resultCount - 1; i++) {
        for (int j = 0; j < resultCount - i - 1; j++) {
            if (results[j].totalDistanceMeters > results[j + 1].totalDistanceMeters) {
                RouteResult temporary = results[j];
                results[j] = results[j + 1];
                results[j + 1] = temporary;
            }
        }
    }
    return resultCount;
}

void printRouteDirections(const RouteResult &route, int routeNumber, bool recommended) {
    cout << "\n--------------------------------------------------\n";
    cout << "Route " << routeNumber << " - " << corridors[route.corridorIndex].name;
    if (recommended) cout << "  [SHORTEST AVAILABLE]";
    cout << '\n';
    cout << "From: " << route.originName << " (" << coordinateText(route.points[0]) << ")\n";
    cout << "To:   " << route.destinationName << " ("
         << coordinateText(route.points[ROUTE_POINTS - 1]) << ")\n";
    cout << fixed << setprecision(2);
    cout << "Straight-line distance: " << route.straightDistanceMeters / 1000.0 << " km\n";
    cout << "Estimated corridor distance: " << route.totalDistanceMeters
         << " m (" << route.totalDistanceMeters / 1000.0 << " km)\n";
    cout << "Directions:\n";

    for (int i = 0; i < ROUTE_SEGMENTS; i++) {
        double bearing = initialBearing(route.points[i], route.points[i + 1]);
        if (i == 0) {
            cout << "  1. Head " << compassDirection(bearing) << " for "
                 << route.segmentMeters[i] << " m.\n";
        } else {
            double previousBearing = initialBearing(route.points[i - 1], route.points[i]);
            double turn = signedTurn(previousBearing, bearing);
            cout << "  " << i + 1 << ". " << turnInstruction(turn) << ", then head "
                 << compassDirection(bearing) << " for " << route.segmentMeters[i] << " m.\n";
        }
    }
    cout << "  5. You have arrived at " << route.destinationName << ".\n";
    cout << "  Direction segment total: " << route.totalDistanceMeters << " m.\n";
}

void showRouteResults(const GeoPoint &origin, const GeoPoint &destination,
                      const string &originName, const string &destinationName,
                      bool saveToHistory) {
    RouteResult results[CORRIDOR_COUNT];
    int resultCount = findAvailableRoutes(origin, destination, originName,
                                          destinationName, results);

    if (resultCount == 0) {
        cout << "No route is currently available. All simulated corridors are blocked.\n";
        return;
    }

    cout << "\nNOTE: Directions are generated from sample corridor geometry. They are\n";
    cout << "illustrative only and are not verified street-by-street navigation.\n";
    cout << "\nAvailable routes, shortest first:\n";

    for (int i = 0; i < resultCount; i++) {
        printRouteDirections(results[i], i + 1, i == 0);
    }

    cout << "\nRecommended: Route 1, the shortest currently open simulated corridor.\n";
    if (saveToHistory) {
        if (historyTop == HISTORY_SIZE - 1) {
            for (int i = 0; i < HISTORY_SIZE - 1; i++) routeHistory[i] = routeHistory[i + 1];
            historyTop--;
        }
        historyTop++;
        routeHistory[historyTop] = results[0];
        cout << "Recommended route saved to route history.\n";
    }
}

void findEmergencyRoute() {
    cout << "\n========== FIND AN EMERGENCY ROUTE ==========\n";
    cout << "1. My coordinates to a preset location\n";
    cout << "2. Between two preset locations\n";

    int mode = 0;
    int sourceLocation = -1;
    int destinationLocation = -1;
    GeoPoint origin = {0.0, 0.0};
    string originName;
    int step = 0;

    while (!inputClosed) {
        if (step == 0) {
            mode = readNumber("Choose route search type:", 1, 2);
        } else if (mode == 1 && step == 1) {
            origin.latitude = readCoordinate("Enter your latitude (example: 23.8103 N):", true);
        } else if (mode == 1 && step == 2) {
            origin.longitude = readCoordinate("Enter your longitude (example: 90.4321 E):", false);
        } else if (mode == 2 && step == 1) {
            sourceLocation = chooseLocation("Choose starting location number:");
        } else if (mode == 2 && step == 2) {
            destinationLocation = chooseLocation("Choose destination location number:");
        } else if (mode == 1 && step == 3) {
            destinationLocation = chooseLocation("Choose destination location number:");
        }

        if (inputClosed) return;
        if (navigationAction == NAV_EXIT) {
            cout << "Returning to the current dashboard.\n";
            return;
        }
        if (navigationAction == NAV_BACK) {
            if (step > 0) {
                step--;
                cout << "Returning to the previous input step.\n";
            } else {
                cout << "Returning to the current dashboard.\n";
                return;
            }
            continue;
        }

        step++;
        int requiredSteps = (mode == 1) ? 4 : 3;
        if (step >= requiredSteps) break;
    }
    if (inputClosed) return;

    GeoPoint destination = locations[destinationLocation].coordinate;
    string destinationName = locations[destinationLocation].name;

    if (mode == 1) {
        originName = "Your location";
        if (distanceMeters(origin, destination) < 1.0) {
            cout << "Your coordinates are already at the selected destination.\n";
            return;
        }
    } else {
        if (sourceLocation == destinationLocation) {
            cout << "Starting location and destination must be different.\n";
            return;
        }
        origin = locations[sourceLocation].coordinate;
        originName = locations[sourceLocation].name;
    }

    showRouteResults(origin, destination, originName, destinationName, true);
}

void registerEmergency() {
    if (emergencyCount == MAX_EMERGENCIES) {
        cout << "Emergency request list is full. Please try again later.\n";
        return;
    }

    cout << "\n========== SUBMIT EMERGENCY REQUEST ==========\n";
    Emergency newEmergency;
    newEmergency.id = 0;
    newEmergency.description = "";
    newEmergency.sourceCoordinate = {0.0, 0.0};
    newEmergency.destination = -1;
    newEmergency.priority = 0;

    int step = 0;
    while (step < 4 && !inputClosed) {
        if (step == 0) {
            newEmergency.description = readText("Emergency type or description:");
        } else if (step == 1) {
            newEmergency.sourceCoordinate.latitude = readCoordinate(
                "Enter incident latitude (example: 23.8103 N):", true);
        } else if (step == 2) {
            newEmergency.sourceCoordinate.longitude = readCoordinate(
                "Enter incident longitude (example: 90.4321 E):", false);
        } else {
            newEmergency.destination = chooseLocation("Choose required destination number:");
        }

        if (inputClosed) return;
        if (navigationAction == NAV_EXIT) {
            cout << "Request submission cancelled. Returning to the user dashboard.\n";
            return;
        }
        if (navigationAction == NAV_BACK) {
            if (step > 0) {
                step--;
                cout << "Returning to the previous input step.\n";
            } else {
                cout << "Returning to the user dashboard.\n";
                return;
            }
            continue;
        }
        step++;
    }
    if (inputClosed) return;

    if (distanceMeters(newEmergency.sourceCoordinate,
                       locations[newEmergency.destination].coordinate) < 1.0) {
        cout << "Incident coordinates match the destination. Submit a different incident location.\n";
        return;
    }

    newEmergency.id = nextEmergencyId++;
    emergencyQueue[emergencyCount] = newEmergency;
    emergencyCount++;

    cout << "Emergency request #" << newEmergency.id << " submitted successfully.\n";
    cout << "An administrator must review and assign its priority.\n";
}

void showEmergencyQueue() {
    cout << "\n========== EMERGENCY REQUESTS ==========\n";
    if (emergencyCount == 0) {
        cout << "There are no pending emergency requests.\n";
        return;
    }

    for (int i = 0; i < emergencyCount; i++) {
        cout << "\nQueue position: " << i + 1 << '\n';
        cout << "Request ID: #" << emergencyQueue[i].id << '\n';
        cout << "Description: " << emergencyQueue[i].description << '\n';
        cout << "Incident coordinates: " << coordinateText(emergencyQueue[i].sourceCoordinate) << '\n';
        cout << "Destination: " << locations[emergencyQueue[i].destination].name << '\n';
        cout << "Priority: ";
        if (emergencyQueue[i].priority == 3) cout << "Critical\n";
        else if (emergencyQueue[i].priority == 2) cout << "Medium\n";
        else if (emergencyQueue[i].priority == 1) cout << "Low\n";
        else cout << "Awaiting admin assignment\n";
    }
}

void updateCorridorStatus() {
    if (loggedInAdminIndex == -1) {
        cout << "Access denied. Admin login is required.\n";
        return;
    }

    int corridorNumber = -1;
    int status = -1;
    int step = 0;
    while (step < 2 && !inputClosed) {
        if (step == 0) {
            showCorridors();
            corridorNumber = readNumber("Choose a corridor to update:", 1, CORRIDOR_COUNT) - 1;
        } else {
            cout << "1. Mark as OPEN\n2. Mark as BLOCKED\n";
            status = readNumber("Choose new status:", 1, 2);
        }

        if (inputClosed) return;
        if (navigationAction == NAV_EXIT) {
            cout << "Returning to the admin dashboard.\n";
            return;
        }
        if (navigationAction == NAV_BACK) {
            if (step > 0) {
                step--;
                cout << "Returning to the previous input step.\n";
            } else {
                cout << "Returning to the admin dashboard.\n";
                return;
            }
            continue;
        }
        step++;
    }
    if (inputClosed) return;

    corridors[corridorNumber].blocked = (status == 2);
    cout << corridors[corridorNumber].name << " is now "
         << (corridors[corridorNumber].blocked ? "BLOCKED" : "OPEN") << ".\n";
}

void sortEmergencyQueue() {
    for (int i = 0; i < emergencyCount - 1; i++) {
        for (int j = 0; j < emergencyCount - i - 1; j++) {
            if (emergencyQueue[j].priority < emergencyQueue[j + 1].priority) {
                Emergency temporary = emergencyQueue[j];
                emergencyQueue[j] = emergencyQueue[j + 1];
                emergencyQueue[j + 1] = temporary;
            }
        }
    }
}

int findEmergencyIndex(int requestId) {
    for (int i = 0; i < emergencyCount; i++) {
        if (emergencyQueue[i].id == requestId) return i;
    }
    return -1;
}

void assignEmergencyPriority() {
    if (loggedInAdminIndex == -1) {
        cout << "Access denied. Admin login is required.\n";
        return;
    }
    if (emergencyCount == 0) {
        cout << "There are no pending emergency requests.\n";
        return;
    }

    int requestId = -1;
    int selectedIndex = -1;
    int priority = -1;
    int step = 0;
    while (step < 2 && !inputClosed) {
        if (step == 0) {
            showEmergencyQueue();
            requestId = readNumber("Enter the request ID to assign a priority:", 1, nextEmergencyId - 1);
            if (navigationAction == NAV_NONE && !inputClosed) {
                selectedIndex = findEmergencyIndex(requestId);
                if (selectedIndex == -1) {
                    cout << "That request ID is not currently in the queue.\n";
                    continue;
                }
            }
        } else {
            cout << "1. Low\n2. Medium\n3. Critical\n";
            priority = readNumber("Select priority for this request:", 1, 3);
        }

        if (inputClosed) return;
        if (navigationAction == NAV_EXIT) {
            cout << "Returning to the admin dashboard.\n";
            return;
        }
        if (navigationAction == NAV_BACK) {
            if (step > 0) {
                step--;
                cout << "Returning to request selection.\n";
            } else {
                cout << "Returning to the admin dashboard.\n";
                return;
            }
            continue;
        }
        step++;
    }
    if (inputClosed) return;

    emergencyQueue[selectedIndex].priority = priority;
    sortEmergencyQueue();
    cout << "Priority updated for request #" << requestId << ".\n";
    cout << "The emergency queue has been reordered by priority.\n";
}

void processNextEmergency() {
    if (loggedInAdminIndex == -1) {
        cout << "Access denied. Admin login is required.\n";
        return;
    }
    cout << "\n========== PROCESS NEXT EMERGENCY ==========\n";

    if (emergencyCount == 0) {
        cout << "There are no pending emergency requests.\n";
        return;
    }
    if (emergencyQueue[0].priority == 0) {
        cout << "The pending requests have not received priority assignments.\n";
        cout << "Assign a priority before processing an emergency.\n";
        return;
    }

    Emergency current = emergencyQueue[0];
    cout << "Processing request #" << current.id << ": " << current.description << '\n';
    cout << "Incident coordinates: " << coordinateText(current.sourceCoordinate) << '\n';
    cout << "Destination: " << locations[current.destination].name << '\n';

    RouteResult results[CORRIDOR_COUNT];
    int resultCount = findAvailableRoutes(current.sourceCoordinate,
        locations[current.destination].coordinate, "Incident location",
        locations[current.destination].name, results);

    if (resultCount == 0) {
        cout << "No route is currently available. This request remains in the queue.\n";
        cout << "An admin must reopen a corridor and try again.\n";
        return;
    }

    cout << "\nRecommended emergency route:\n";
    printRouteDirections(results[0], 1, true);
    if (historyTop == HISTORY_SIZE - 1) {
        for (int i = 0; i < HISTORY_SIZE - 1; i++) routeHistory[i] = routeHistory[i + 1];
        historyTop--;
    }
    historyTop++;
    routeHistory[historyTop] = results[0];

    for (int i = 0; i < emergencyCount - 1; i++) {
        emergencyQueue[i] = emergencyQueue[i + 1];
    }
    emergencyCount--;
    completedEmergencyCount++;
    cout << "Emergency request processed successfully.\n";
}

void showRouteHistory() {
    cout << "\n========== ROUTE HISTORY (NEWEST FIRST) ==========\n";
    if (historyTop == -1) {
        cout << "No route history is available.\n";
        return;
    }
    int number = 1;
    for (int i = historyTop; i >= 0; i--) {
        cout << "\n" << number << ". " << routeHistory[i].originName
             << " -> " << routeHistory[i].destinationName << '\n';
        cout << "Corridor: " << corridors[routeHistory[i].corridorIndex].name << '\n';
        cout << "Distance: " << routeHistory[i].totalDistanceMeters << " m\n";
        number++;
    }
}

void removeLatestHistory() {
    if (historyTop == -1) {
        cout << "Route history is empty.\n";
        return;
    }
    cout << "Removed the most recent route from history.\n";
    historyTop--;
}

void showStatistics() {
    int blockedCorridors = 0;
    int unassignedRequests = 0;
    for (int i = 0; i < CORRIDOR_COUNT; i++) {
        if (corridors[i].blocked) blockedCorridors++;
    }
    for (int i = 0; i < emergencyCount; i++) {
        if (emergencyQueue[i].priority == 0) unassignedRequests++;
    }

    cout << "\n========== SYSTEM STATISTICS ==========\n";
    cout << "Preset locations: " << LOCATION_COUNT << '\n';
    cout << "Simulated route corridors: " << CORRIDOR_COUNT << '\n';
    cout << "Open corridors: " << CORRIDOR_COUNT - blockedCorridors << '\n';
    cout << "Blocked corridors: " << blockedCorridors << '\n';
    cout << "Pending emergency requests: " << emergencyCount << '\n';
    cout << "Awaiting priority assignment: " << unassignedRequests << '\n';
    cout << "Processed emergencies: " << completedEmergencyCount << '\n';
    cout << "Routes in history: " << historyTop + 1 << '\n';
    cout << "Registered admins this session: " << adminCount << '\n';
}

int findAdmin(const string &username) {
    for (int i = 0; i < adminCount; i++) {
        if (admins[i].username == username) return i;
    }
    return -1;
}

void signUpAdmin(bool fromAdminDashboard) {
    if (fromAdminDashboard && loggedInAdminIndex == -1) {
        cout << "Access denied. An administrator must be logged in.\n";
        return;
    }
    if (!fromAdminDashboard && adminCount > 0) {
        cout << "An initial administrator already exists. Log in first.\n";
        return;
    }
    if (adminCount == MAX_ADMINS) {
        cout << "The administrator account limit has been reached.\n";
        return;
    }

    cout << "\n========== ADMIN SIGN UP ==========\n";
    string username;
    string password;
    int step = 0;
    while (step < 2 && !inputClosed) {
        if (step == 0) username = readText("Create admin username:");
        else password = readText("Create admin password:");

        if (inputClosed) return;
        if (navigationAction == NAV_EXIT) {
            cout << "Sign up cancelled. Returning to the current dashboard.\n";
            return;
        }
        if (navigationAction == NAV_BACK) {
            if (step > 0) step--;
            else return;
            continue;
        }
        if (step == 0 && findAdmin(username) != -1) {
            cout << "That username is already registered. Choose another.\n";
            continue;
        }
        step++;
    }
    if (inputClosed) return;

    admins[adminCount].username = username;
    admins[adminCount].password = password;
    adminCount++;
    cout << "Admin account created successfully. Use Admin Login to sign in.\n";
}

bool loginAdmin() {
    if (adminCount == 0) {
        cout << "No admin account exists. Create the first admin account first.\n";
        return false;
    }

    cout << "\n========== ADMIN LOGIN ==========\n";
    string username;
    string password;
    int step = 0;
    while (step < 2 && !inputClosed) {
        if (step == 0) username = readText("Admin username:");
        else password = readText("Admin password:");

        if (inputClosed) return false;
        if (navigationAction == NAV_EXIT) {
            cout << "Returning to the welcome menu.\n";
            return false;
        }
        if (navigationAction == NAV_BACK) {
            if (step > 0) step--;
            else return false;
            continue;
        }
        step++;
    }
    if (inputClosed) return false;

    int adminIndex = findAdmin(username);
    if (adminIndex == -1 || admins[adminIndex].password != password) {
        cout << "Incorrect username or password. Login failed.\n";
        return false;
    }

    loggedInAdminIndex = adminIndex;
    cout << "Login successful. Welcome, " << admins[adminIndex].username << ".\n";
    return true;
}

void showWelcomeMenu() {
    cout << "\n================================================\n";
    cout << "       EMERGENCY ROUTE FINDER SYSTEM\n";
    cout << "================================================\n";
    cout << "1. Continue as User\n";
    cout << "2. Admin Sign Up\n";
    cout << "3. Admin Login\n";
    cout << "0. Exit Program\n";
    cout << "================================================\n";
}

void showUserMenu() {
    cout << "\n================================================\n";
    cout << "                  USER DASHBOARD\n";
    cout << "================================================\n";
    cout << "1. Show preset locations and coordinates\n";
    cout << "2. Show route corridor status\n";
    cout << "3. Find shortest route\n";
    cout << "4. Submit an emergency request\n";
    cout << "0. Return to welcome menu\n";
    cout << "================================================\n";
}

void userDashboard() {
    while (!inputClosed) {
        showUserMenu();
        int choice = readNumber("Enter your choice:", 0, 4);
        if (inputClosed) return;
        if (navigationAction == NAV_EXIT || navigationAction == NAV_BACK) continue;

        switch (choice) {
            case 1: showLocations(); break;
            case 2: showCorridors(); break;
            case 3: findEmergencyRoute(); break;
            case 4: registerEmergency(); break;
            case 0:
                cout << "Returning to the welcome menu.\n";
                return;
        }
    }
}

void showAdminMenu() {
    cout << "\n================================================\n";
    cout << "                  ADMIN DASHBOARD\n";
    cout << "================================================\n";
    cout << "1. Show preset locations and coordinates\n";
    cout << "2. Show route corridor status\n";
    cout << "3. Find shortest route\n";
    cout << "4. Update route corridor status\n";
    cout << "5. View emergency requests\n";
    cout << "6. Assign or update emergency priority\n";
    cout << "7. Process next emergency\n";
    cout << "8. View route history\n";
    cout << "9. Remove latest route from history\n";
    cout << "10. View system statistics\n";
    cout << "11. Create another admin account\n";
    cout << "0. Logout\n";
    cout << "================================================\n";
}

void adminDashboard() {
    while (!inputClosed && loggedInAdminIndex != -1) {
        showAdminMenu();
        int choice = readNumber("Enter your choice:", 0, 11);
        if (inputClosed) return;
        if (navigationAction == NAV_EXIT || navigationAction == NAV_BACK) continue;

        switch (choice) {
            case 1: showLocations(); break;
            case 2: showCorridors(); break;
            case 3: findEmergencyRoute(); break;
            case 4: updateCorridorStatus(); break;
            case 5: showEmergencyQueue(); break;
            case 6: assignEmergencyPriority(); break;
            case 7: processNextEmergency(); break;
            case 8: showRouteHistory(); break;
            case 9: removeLatestHistory(); break;
            case 10: showStatistics(); break;
            case 11: signUpAdmin(true); break;
            case 0:
                cout << "Admin " << admins[loggedInAdminIndex].username << " logged out.\n";
                loggedInAdminIndex = -1;
                return;
        }
    }
}

int main() {
    cout << "Emergency Route Finder and Response Management System\n";
    cout << "Users do not need an account. Administrative actions require admin login.\n";
    cout << "NAVIGATION INSTRUCTIONS: Type BACK to return to the immediately previous input step and EXIT to return to the current dashboard.\n";

    while (!inputClosed) {
        showWelcomeMenu();
        int choice = readNumber("Enter your choice:", 0, 3);
        if (inputClosed) break;
        if (navigationAction == NAV_EXIT || navigationAction == NAV_BACK) continue;

        switch (choice) {
            case 1:
                userDashboard();
                break;
            case 2:
                signUpAdmin(false);
                break;
            case 3:
                if (loginAdmin()) adminDashboard();
                break;
            case 0:
                cout << "Exiting Emergency Route Finder.\n";
                return 0;
        }
    }

    cout << "Input stream closed. Exiting Emergency Route Finder.\n";
    return 0;
}
