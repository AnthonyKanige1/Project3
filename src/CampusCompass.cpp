#include "CampusCompass.h"

#include <algorithm>
#include <fstream>
#include <functional>
#include <iostream>
#include <queue>
#include <set>
#include <sstream>


bool ValidID(const std::string& id) {
    if (id.size()!= 8) {
        return false;
    }
    for (char c : id) {
        if (c < '0' || c > '9') {
            return false;
        }
    }
    return true;
}

bool ValidName(const std::string& name) {
    bool hasLetter = false;
    for (char c : name) {
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) {
            hasLetter = true;
        } else if (c != ' ') {
            return false;
        }
    }
    return hasLetter;
}

bool ValidCode(const std::string& code) {
    if (code.size() != 7) 
    {
        return false;
    }
    for (std::size_t i = 0; i < 3; ++i) {
        if (code[i] < 'A' || code[i] > 'Z') {
            return false;
        }
    }
    for (std::size_t i = 3; i < 7; ++i) {
        if (code[i] < '0' || code[i] > '9') 
        {
            return false;
        }
    }
    return true;
}

bool Status(bool success, std::ostream& output) {
    output << (success ? "successful\n" : "unsuccessful\n");
    return success;
}

std::string Trim(const std::string& text) {
    std::size_t first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return "";
    }
    std::size_t last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

std::vector<std::string> SplitCSV(const std::string& line) {
    std::vector<std::string> fields;
    std::stringstream ss(line);
    std::string field;
    while (std::getline(ss, field, ',')) {
        fields.push_back(Trim(field));
    }
    return fields;
}

int ParseTime(const std::string& text) {
    int hour = std::stoi(text.substr(0, 2));
    int minute = std::stoi(text.substr(3, 2));
    return hour * 60 + minute;
}


std::pair<int, int> Graph::RoadKey(int from, int to) {
    return {std::min(from, to), std::max(from, to)};
}

int Graph::OtherEnd(const Road& road, int location) {
    return road.from == location ? road.to : road.from;
}

bool Graph::AddRoad(int from, int to, int minutes, const std::string& fromName, const std::string& toName) {
    auto key = RoadKey(from, to);
    if (roadIndex.count(key) != 0) {
        return false;
    }
    std::size_t index = roads.size();
    roads.push_back({from, to, minutes, true});
    roadIndex[key] = index;
    neighbors[from].push_back(index);
    neighbors[to].push_back(index);
    locationNames[from]= fromName;
    locationNames[to] = toName;
    return true;
}

bool Graph::HasLocation(int location) const {
    return neighbors.count(location) != 0;
}

std::string Graph::EdgeStatus(int from, int to) const {
    auto found = roadIndex.find(RoadKey(from, to));
    if (found ==roadIndex.end()) {
        return "DNE";
    }
    return roads[found->second].open ? "open" : "closed";
}

bool Graph::ToggleEdgesClosure(const std::vector<std::pair<int, int>>& endpoints) {
    if (endpoints.empty()) {
        return false;
    }
    for (const auto& edge : endpoints) 
    {
        auto found = roadIndex.find(RoadKey(edge.first, edge.second));
        if (found== roadIndex.end()) 
        {
            return false;
        }
        roads[found->second].open = !roads[found->second].open;
    }
    return true;
}

bool Graph::IsConnected(int from, int to) const {
    if (!HasLocation(from) ||!HasLocation(to)) {
        return false;
    }
    if (from == to) {
        return true;
    }
    std::queue<int> pending;
    std::set<int> visited{from};
    pending.push(from);
    while (!pending.empty()) {
        int current = pending.front();
        pending.pop();
        for (std::size_t index : neighbors.at(current)) {
            const Road& road = roads[index];
            if (!road.open) 
            {
                continue;
            }
            int next = OtherEnd(road, current);
            if (visited.count(next) != 0) 
            {
                continue;
            }
            if (next == to) 
            {
                return true;
            }
            visited.insert(next);
            pending.push(next);
        }
    }
    return false;
}
// Dijkstra's algorithm to find shortest walking times using open roads
Graph::Paths Graph::ShortestPaths(int source) const {
    Paths paths;
    if (!HasLocation(source)) {
        return paths;
    }
    using Entry = std::pair<Time, int>;
    std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> pending;
    paths.distance[source]= 0;
    pending.push({0, source});
    while (!pending.empty()){
        Time distance = pending.top().first;
        int current = pending.top().second;
        pending.pop();
        if (distance > paths.distance[current]) {
            continue;
        }
        for (std::size_t index :neighbors.at(current)) {
            const Road& road = roads[index];
            if (!road.open) {
                continue;
            }
            int next = OtherEnd(road, current);
            Time candidate = distance + road.minutes;
            if (paths.distance.count(next) == 0 || candidate < paths.distance[next]) 
            {
                paths.distance[next] = candidate;
                paths.previous[next] = current;
                pending.push({candidate, next});
            }
        }
    }
    return paths;
}
// collects vertices on shortest paths, then run Prim's MST on open edges between them
Graph::Time Graph::StudentZoneCost(int residence, const std::vector<int>& destinations) const {
    Paths paths = ShortestPaths(residence);
    if (paths.distance.empty()) {
        return 0;
    }
    std::set<int> selected{residence};
    for (int destination : destinations) {
        if (paths.distance.count(destination) == 0)
        {
            continue;
        }
        int current = destination;
        while (true) 
        {
            if (selected.count(current) != 0) 
            {
                break;
            }
            selected.insert(current);
            current = paths.previous.at(current);
        }
    }

    using Entry = std::pair<int, int>;
    std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> pending;
    std::set<int> visited;
    pending.push({0, residence});
    Time total = 0;
    while (!pending.empty()) {
        int weight = pending.top().first;
        int current = pending.top().second;
        
        pending.pop();
        
        if (visited.count(current) != 0) {
            continue;
        }
        
        visited.insert(current);
        total += weight;
        
        for (std::size_t index : neighbors.at(current)) {
            
            const Road& road = roads[index];
            int next = OtherEnd(road, current);
            
            if (road.open && selected.count(next) != 0 && visited.count(next) == 0) {
                pending.push({road.minutes, next});
            }
        }
    }
    return total;
}

bool CampusCompass::ParseCSV(const std::string& edgesFilepath, const std::string& classesFilepath) {
    std::ifstream edgesFile(edgesFilepath);
    std::ifstream classesFile(classesFilepath);
    std::string line;
    
    if (!std::getline(edgesFile, line) || !std::getline(classesFile, line)) {
        return false;
    }

    campus = Graph{};
    courses.clear();
    students.clear();

    while (std::getline(edgesFile, line)) {
        if (Trim(line).empty()) {
            continue;
        }
        auto fields = SplitCSV(line);
        if (fields.size() != 5) {
            return false;
        }
        campus.AddRoad(std::stoi(fields[0]), std::stoi(fields[1]),
                       std::stoi(fields[4]), fields[2], fields[3]);
    }

    while (std::getline(classesFile, line)) {
        if (Trim(line).empty()) {
            continue;
        }
        auto fields = SplitCSV(line);
        if (fields.size() != 4) {
            return false;
        }
        Course course;
        course.location = std::stoi(fields[1]);
        course.start = ParseTime(fields[2]);
        course.end = ParseTime(fields[3]);
        courses[fields[0]] = course;
    }

    return true;
}

bool CampusCompass::HasCourse(const std::string& code) const {
    return ValidCode(code) && courses.count(code) != 0;
}

bool CampusCompass::Insert(const std::string& name, const std::string& id, int residence,
                           const std::vector<std::string>& codes) {
    if (!ValidName(name)|| !ValidID(id)) {
        return false;
    }
    if (students.count(id)!= 0 || !campus.HasLocation(residence)) {
        return false;
    }
    if (codes.empty() || codes.size()>6) {
        return false;
    }
    for (const auto& code :codes) {
        if (!HasCourse(code)) {
            return false;
        }
    }
    students[id] = Student{name, residence, codes};
    return true;
}

bool CampusCompass::Remove(const std::string& id) {
    return students.erase(id) != 0;
}

bool CampusCompass::DropClass(const std::string& id, const std::string& code) {
    auto student = students.find(id);
    if (student == students.end() ||!HasCourse(code)) {
        return false;
    }
    auto& codes = student->second.classes;
    auto enrolled = std::find(codes.begin(),codes.end(), code);
    if (enrolled ==codes.end()) {
        return false;
    }
    if (codes.size()== 1) 
    {
        students.erase(student);
    } 
    else {
        codes.erase(enrolled);
    }
    return true;
}

bool CampusCompass::ReplaceClass(const std::string& id, const std::string& oldCode,
                                 const std::string& newCode) {
    auto student = students.find(id);
    if (student == students.end() || !HasCourse(oldCode) || !HasCourse(newCode)) {
        return false;
    }
    auto& codes = student->second.classes;
    if (std::find(codes.begin(), codes.end(), newCode) != codes.end()) {
        return false;
    }
    auto enrolled= std::find(codes.begin(), codes.end(), oldCode);
    if (enrolled == codes.end()) {
        return false;
    }
    *enrolled = newCode;
    return true;
}

std::size_t CampusCompass::RemoveClass(const std::string& code) {
    std::size_t affected = 0;
    auto student = students.begin();
    while (student != students.end()) {
        auto& codes = student->second.classes;
        auto enrolled =std::find(codes.begin(), codes.end(), code);
        if (enrolled != codes.end()) {
            codes.erase(enrolled);
            ++affected;
        }
        if (codes.empty()) {
            student = students.erase(student);
        } else {
            ++student;
        }
    }
    return affected;
}

void CampusCompass::PrintShortestEdges(const Student& student, std::ostream& output) const {
    auto codes = student.classes;
    std::sort(codes.begin(), codes.end());
    Graph::Paths paths = campus.ShortestPaths(student.residence);
    output << "Time For Shortest Edges: " << student.name << '\n';
    for (const auto& code : codes) {
        int location = courses.at(code).location;
        Graph::Time minutes = paths.distance.count(location) ? paths.distance.at(location) : -1;
        output << code << ": " << minutes << '\n';
    }
}

void CampusCompass::PrintStudentZone(const Student& student, std::ostream& output) const {
    std::vector<int> destinations;
    for (const auto& code : student.classes) {
        destinations.push_back(courses.at(code).location);
    }
    output << "Student Zone Cost For " << student.name << ": "
           << campus.StudentZoneCost(student.residence, destinations) << '\n';
}
// Sorts classes by start time and checks travel time between each pair 
bool CampusCompass::VerifySchedule(const Student& student, std::ostream& output) const {
    if (student.classes.size() < 2) {
        return Status(false, output);
    }
    std::vector<std::pair<std::string, Course>> schedule;
    for (const auto& code : student.classes) {
        schedule.push_back({code, courses.at(code)});
    }
    std::sort(schedule.begin(), schedule.end(), [](const auto& left, const auto& right) {
        if (left.second.start != right.second.start) 
        {
            return left.second.start < right.second.start;
        }
        return left.first < right.first;
    });

    output << "Schedule Check for " << student.name << ":\n";
    bool feasible = true;
    for (std::size_t i = 1; i < schedule.size(); ++i) {
        const auto& earlier= schedule[i - 1];
        const auto& later = schedule[i];
        
        Graph::Paths paths =campus.ShortestPaths(earlier.second.location);
        
        auto distance = paths.distance.find(later.second.location);
        bool reachable = distance != paths.distance.end() && distance->second <= later.second.start - earlier.second.end;
        output << earlier.first << " - " << later.first << ": ";
        Status(reachable, output);
        feasible = feasible && reachable;
    }
    return feasible;
}

bool CampusCompass::ParseCommand(const std::string& command) {
    return ParseCommand(command, std::cout);
}
// Parse and execute one input command
bool CampusCompass::ParseCommand(const std::string& command, std::ostream& output) {
    std::istringstream input(command);
    std::string action;
    input >> action;

    if (action == "insert") {
        std::string name, id;
        int residence = 0, count = 0;
        input >> std::ws;
        if (input.get() != '"' || !std::getline(input, name, '"')) {
            return Status(false, output);
        }
        if (!(input >> id >> residence >> count) || count < 1 || count > 6) {
            return Status(false, output);
        }
        std::vector<std::string> codes;
        for (int i = 0; i < count; ++i) {
            std::string code;
            if (!(input >> code)) {
                return Status(false, output);
            }
            codes.push_back(code);
        }
        std::string extra;
        if (input >> extra) {
            return Status(false, output);
        }
        return Status(Insert(name, id, residence, codes), output);
    }

    if (action == "remove") {
        std::string id;
        if (!(input >> id) || !ValidID(id)) {
            return Status(false, output);
        }
        return Status(Remove(id), output);
    }

    if (action == "dropClass") {
        std::string id, code;
        if (!(input >> id >> code) || !ValidID(id)) {
            return Status(false, output);
        }
        return Status(DropClass(id, code), output);
    }

    if (action == "replaceClass") {
        std::string id, oldCode, newCode;
        if (!(input >> id >> oldCode >> newCode) || !ValidID(id)) {
            return Status(false, output);
        }
        return Status(ReplaceClass(id, oldCode, newCode), output);
    }

    if (action == "removeClass") {
        std::string code;
        if (!(input >> code) || !HasCourse(code)) 
        {
            return Status(false, output);
        }
        std::size_t affected = RemoveClass(code);
        if (affected == 0) 
        {
            return Status(false, output);
        }
        output << affected << '\n';
        return true;
    }

    if (action == "toggleEdgesClosure") {
        int count = 0;
        if (!(input >> count) || count < 1) {
            return Status(false, output);
        }
        std::vector<std::pair<int, int>> endpoints;
        for (int i = 0; i < count; ++i) {
            int from = 0, to = 0;
            if (!(input >> from >> to)) {
                return Status(false, output);
            }
            endpoints.push_back({from, to});
        }
        return Status(campus.ToggleEdgesClosure(endpoints), output);
    }

    if (action == "checkEdgeStatus") {
        int from = 0, to = 0;
        if (!(input >> from >> to)) {
            return Status(false, output);
        }
        output << campus.EdgeStatus(from, to) << '\n';
        return true;
    }

    if (action == "isConnected") {
        int from = 0, to = 0;
        if (!(input >> from >> to)) {
            return Status(false, output);
        }
        return Status(campus.IsConnected(from, to), output);
    }

    if (action == "printShortestEdges" || action == "printStudentZone" || action == "verifySchedule") {
        std::string id;
        if (!(input >> id) || !ValidID(id)) {
            return Status(false, output);
        }
        auto student = students.find(id);
        if (student == students.end()) {
            return Status(false, output);
        }
        if (action == "printShortestEdges") {
            PrintShortestEdges(student->second, output);
        } else if (action == "printStudentZone") {
            PrintStudentZone(student->second, output);
        } else {
            return VerifySchedule(student->second, output);
        }
        return true;
    }

    return Status(false, output);
}
