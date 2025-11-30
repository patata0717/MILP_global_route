// src/gen_lp.cpp
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cctype>
#include <cstdlib>
#include <map>

#include <sys/stat.h>
#include <sys/types.h>

using std::string;
using std::vector;
using std::cout;
using std::cerr;
using std::endl;

static string trim(const string& s) {
    size_t i = 0;
    while (i < s.size() && std::isspace((unsigned char)s[i])) ++i;
    if (i == s.size()) return "";
    size_t j = s.size() - 1;
    while (j > i && std::isspace((unsigned char)s[j])) --j;
    return s.substr(i, j - i + 1);
}

static string itos(int x) {
    std::ostringstream oss;
    oss << x;
    return oss.str();
}

// encode (x,y) -> "xy" (single digit each, 0..9)
static string coordCode(int x, int y) {
    string s(2, '0');
    s[0] = char('0' + x);
    s[1] = char('0' + y);
    return s;
}

// Simple pair struct
struct Pt {
    int x, y;
};

// Parse line like: net1 (0, 3) (1, 0) ...
// Extract (x,y) pairs
static vector<Pt> parseNetLine(const string& line) {
    vector<Pt> pins;
    size_t i = 0;
    while (i < line.size()) {
        if (line[i] == '(') {
            ++i;
            // parse x
            while (i < line.size() && std::isspace((unsigned char)line[i])) ++i;
            int x = 0;
            bool hasX = false;
            while (i < line.size() && std::isdigit((unsigned char)line[i])) {
                x = x * 10 + (line[i] - '0');
                hasX = true;
                ++i;
            }
            if (!hasX) break;
            // skip spaces and comma
            while (i < line.size() && (std::isspace((unsigned char)line[i]) || line[i] == ',')) ++i;
            // parse y
            int y = 0;
            bool hasY = false;
            while (i < line.size() && std::isdigit((unsigned char)line[i])) {
                y = y * 10 + (line[i] - '0');
                hasY = true;
                ++i;
            }
            if (!hasY) break;
            // skip to ')'
            while (i < line.size() && line[i] != ')') ++i;
            if (i < line.size() && line[i] == ')') ++i;

            Pt p; p.x = x; p.y = y;
            pins.push_back(p);
        } else {
            ++i;
        }
    }
    return pins;
}

struct Edge {
    int x1, y1, x2, y2;
    string suffix;  // like "01_02"
    string E, F, A; // E_..., f_..., a_...
};

int main(int argc, char* argv[]) {
    if (argc != 3) {
        cerr << "Usage: bin/gen_lp.out <path/to/testcase>.txt <netId>\n";
        cerr << "Example:\n"
             << "  bin/gen_lp.out testcase/sample1_3_3.txt 1\n";
        return 1;
    }

    string testcasePath = argv[1];
    int netId = std::atoi(argv[2]);
    if (netId <= 0) {
        cerr << "Error: netId must be >= 1\n";
        return 1;
    }

    std::ifstream fin(testcasePath.c_str());
    if (!fin) {
        cerr << "Error: cannot open testcase file " << testcasePath << endl;
        return 1;
    }

    int rows = -1, cols = -1;
    int numNets = -1;
    vector< vector<Pt> > nets; // nets[netIndex] = pins

    // First pass: read GridMap, num_of_nets, and nets
    {
        string line;
        while (std::getline(fin, line)) {
            line = trim(line);
            if (line.empty()) continue;
            if (line[0] == '#' || line[0] == '/') continue;

            std::istringstream iss(line);
            string tok;
            iss >> tok;

            if (tok == "GridMap") {
                int a, b;
                if (!(iss >> a >> b)) {
                    cerr << "Error: malformed GridMap line: " << line << endl;
                    return 1;
                }
                // User convention: GridMap H W => 0 <= x <= W-1, 0 <= y <= H-1
                rows = a; // H (y dimension)
                cols = b; // W (x dimension)
            } else if (tok == "num_of_nets") {
                if (!(iss >> numNets)) {
                    cerr << "Error: malformed num_of_nets line: " << line << endl;
                    return 1;
                }
                if (numNets <= 0) {
                    cerr << "Error: num_of_nets must be > 0\n";
                    return 1;
                }
                nets.assign(numNets + 1, vector<Pt>()); // 1-based
            } else if (tok.compare(0, 3, "net") == 0) {
                // e.g. "net1"
                string netName = tok;
                int id = 0;
                for (size_t i = 3; i < netName.size(); ++i) {
                    if (std::isdigit((unsigned char)netName[i])) {
                        id = id * 10 + (netName[i] - '0');
                    }
                }
                if (id <= 0 || id > numNets) {
                    // ignore lines with net index outside declared range
                    continue;
                }
                vector<Pt> pins = parseNetLine(line);
                if (!pins.empty()) {
                    nets[id] = pins;
                }
            }
        }
    }
    fin.close();

    if (rows <= 0 || cols <= 0) {
        cerr << "Error: GridMap not properly defined in " << testcasePath << endl;
        return 1;
    }
    if (numNets <= 0) {
        cerr << "Error: num_of_nets not properly defined in " << testcasePath << endl;
        return 1;
    }
    if (netId > numNets) {
        cerr << "Error: requested netId " << netId
             << " > num_of_nets " << numNets << endl;
        return 1;
    }
    if (nets.empty() || nets[netId].size() < 2) {
        cerr << "Error: net " << netId << " has fewer than 2 pins\n";
        return 1;
    }

    const vector<Pt>& pins = nets[netId];
    int numPins = (int)pins.size();
    int K = numPins - 1; // total flow out of root = #sinks

    // Root = first pin; others are sinks
    Pt root = pins[0];
    vector<Pt> sinks;
    for (int i = 1; i < numPins; ++i) sinks.push_back(pins[i]);

    // --------------------------------------------------
    // Build edges for the grid:
    //   x in [0..cols-1], y in [0..rows-1]
    //   Horizontal: (x,y)-(x+1,y)
    //   Vertical:   (x,y)-(x,y+1)
    // --------------------------------------------------
    vector<Edge> edges;
    // horizontal
    for (int y = 0; y < rows; ++y) {
        for (int x = 0; x < cols - 1; ++x) {
            Edge e;
            e.x1 = x;
            e.y1 = y;
            e.x2 = x + 1;
            e.y2 = y;
            string c1 = coordCode(e.x1, e.y1);
            string c2 = coordCode(e.x2, e.y2);
            e.suffix = c1 + "_" + c2;
            e.E = "E_" + e.suffix;
            e.F = "f_" + e.suffix;
            e.A = "a_" + e.suffix;
            edges.push_back(e);
        }
    }
    // vertical
    for (int x = 0; x < cols; ++x) {
        for (int y = 0; y < rows - 1; ++y) {
            Edge e;
            e.x1 = x;
            e.y1 = y;
            e.x2 = x;
            e.y2 = y + 1;
            string c1 = coordCode(e.x1, e.y1);
            string c2 = coordCode(e.x2, e.y2);
            e.suffix = c1 + "_" + c2;
            e.E = "E_" + e.suffix;
            e.F = "f_" + e.suffix;
            e.A = "a_" + e.suffix;
            edges.push_back(e);
        }
    }

    if (edges.empty()) {
        cerr << "Error: no edges generated for grid\n";
        return 1;
    }

    // Map sinks to quick lookup
    std::map<string, bool> sinkMap; // "x,y" -> true
    for (size_t i = 0; i < sinks.size(); ++i) {
        string key = itos(sinks[i].x) + "," + itos(sinks[i].y);
        sinkMap[key] = true;
    }

    // derive testcaseName
    string testcaseName = testcasePath;
    {
        size_t pos = testcaseName.find_last_of("/\\");
        if (pos != string::npos) testcaseName = testcaseName.substr(pos + 1);
        pos = testcaseName.rfind('.');
        if (pos != string::npos) testcaseName = testcaseName.substr(0, pos);
    }

    // ensure LP/ exists
    mkdir("LP", 0777);
    string lpPath = "LP/" + testcaseName + "_net" + itos(netId) + ".lp";

    std::ofstream lp(lpPath.c_str());
    if (!lp) {
        cerr << "Error: cannot open " << lpPath << " for write\n";
        return 1;
    }

    // --------------------------------------------------
    // Write LP
    // --------------------------------------------------

    lp << "\\ Steiner tree ILP for " << testcaseName
       << ", net " << netId << "\n";
    lp << "\\ GridMap " << rows << "x" << cols
       << " (0 <= x <= " << (cols - 1)
       << ", 0 <= y <= " << (rows - 1) << ")\n";
    lp << "\\ pins:";
    for (size_t i = 0; i < pins.size(); ++i) {
        lp << " (" << pins[i].x << "," << pins[i].y << ")";
    }
    lp << "\n\n";

    // Objective
    lp << "Minimize\n  obj: ";
    for (size_t i = 0; i < edges.size(); ++i) {
        if (i > 0) lp << " + ";
        lp << edges[i].E;
    }
    lp << "\n\nSubject To\n";

    // Node flow-balance constraints
    // Each node (x,y): sum(outgoing) - sum(incoming) = supply
    // Outgoing edges: (x,y)-(x+1,y) or (x,y)-(x,y+1) => +f
    // Incoming edges: (x-1,y)-(x,y) or (x,y-1)-(x,y) => -f
    for (int y = 0; y < rows; ++y) {
        for (int x = 0; x < cols; ++x) {
            string nodeName = "n_" + coordCode(x, y);

            std::ostringstream lhs;
            bool first = true;

            for (size_t ei = 0; ei < edges.size(); ++ei) {
                const Edge& e = edges[ei];
                // if node is (x,y)
                if (e.x1 == x && e.y1 == y) {
                    // oriented out of node
                    if (!first) lhs << " + ";
                    lhs << e.F;
                    first = false;
                } else if (e.x2 == x && e.y2 == y) {
                    // oriented into node
                    if (!first) lhs << " - ";
                    else        lhs << "-";
                    lhs << e.F;
                    first = false;
                }
            }

            int rhs = 0;
            if (x == root.x && y == root.y) {
                rhs = K;  // root supply
            } else {
                string key = itos(x) + "," + itos(y);
                if (sinkMap.count(key)) {
                    rhs = -1;  // each sink demand
                } else {
                    rhs = 0;   // Steiner / intermediate
                }
            }

            lp << "  " << nodeName << ":  ";
            if (first) {
                // no incident edges? then 0 = rhs
                lp << "0 = " << rhs << "\n";
            } else {
                lp << lhs.str() << " = " << rhs << "\n";
            }
        }
    }

    lp << "\n  \\ Linking |f_e| to edge selection: 1 <= |f_e| <= "
       << K << " if E_e = 1, else |f_e| = 0\n\n";

    // link constraints
    for (size_t i = 0; i < edges.size(); ++i) {
        const Edge& e = edges[i];
        lp << "  link_" << e.suffix << "_lb:  "
           << e.A << " - " << e.E << " >= 0\n";
        lp << "  link_" << e.suffix << "_ub:  "
           << e.A << " - " << K << " " << e.E << " <= 0\n";
    }

    // Bounds
    lp << "\nBounds\n";
    for (size_t i = 0; i < edges.size(); ++i) {
        const Edge& e = edges[i];
        lp << "  -" << K << " <= " << e.F << " <= " << K << "\n";
    }
    lp << "\n";
    for (size_t i = 0; i < edges.size(); ++i) {
        const Edge& e = edges[i];
        lp << "  0 <= " << e.A << " <= " << K << "\n";
    }
    lp << "\n";

    // Binary section
    lp << "Binary\n";
    for (size_t i = 0; i < edges.size(); ++i) {
        lp << "  " << edges[i].E << "\n";
    }
    lp << "\n";

    // ABS general constraints
    lp << "General Constraints\n";
    for (size_t i = 0; i < edges.size(); ++i) {
        const Edge& e = edges[i];
        lp << "  gc_" << e.suffix << ": "
           << e.A << " = ABS ( " << e.F << " )\n";
    }

   lp << "\nEnd\n";
   lp.close();
   
   // Log to stderr so we never accidentally pipe it into the LP file
   cerr << "LP written to " << lpPath << endl;

   return 0;
}
