#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <utility>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <sys/stat.h>
#include <sys/types.h>

using namespace std;

struct Edge {
    int x1, y1, x2, y2;
};

static inline string trim(const string &s) {
    size_t b = s.find_first_not_of(" \t\r\n");
    if (b == string::npos) return "";
    size_t e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

// Parse "E_xy_uv" into (x1,y1,x2,y2), assuming one digit per coord (0..9)
bool parseEdgeName(const string &var, int &x1, int &y1, int &x2, int &y2) {
    // Expect something like "E_01_11"
    if (var.size() < 7 || var[0] != 'E' || var[1] != '_')
        return false;
    // Find the underscores
    size_t first = var.find('_');             // after 'E'
    size_t second = var.find('_', first + 1); // between from/to
    if (first == string::npos || second == string::npos)
        return false;

    string s1 = var.substr(first + 1, second - first - 1); // e.g. "01"
    string s2 = var.substr(second + 1);                    // e.g. "11"

    if (s1.size() != 2 || s2.size() != 2)
        return false; // simple case: 0..9 range

    x1 = s1[0] - '0';
    y1 = s1[1] - '0';
    x2 = s2[0] - '0';
    y2 = s2[1] - '0';
    return true;
}

// Parse a line like: net2 (0, 3) (1, 0) (4, 2)
// Return all (x,y) pairs that appear.
static vector<pair<int,int>> parseNetPins(const string &line) {
    vector<pair<int,int>> pins;
    size_t i = 0;
    while (i < line.size()) {
        if (line[i] == '(') {
            ++i;
            // parse x
            while (i < line.size() && isspace((unsigned char)line[i])) ++i;
            int x = 0;
            bool hasX = false;
            while (i < line.size() && isdigit((unsigned char)line[i])) {
                x = x * 10 + (line[i] - '0');
                hasX = true;
                ++i;
            }
            if (!hasX) break;

            // skip spaces and comma
            while (i < line.size() &&
                   (isspace((unsigned char)line[i]) || line[i] == ',')) ++i;

            // parse y
            int y = 0;
            bool hasY = false;
            while (i < line.size() && isdigit((unsigned char)line[i])) {
                y = y * 10 + (line[i] - '0');
                hasY = true;
                ++i;
            }
            if (!hasY) break;

            // skip to ')'
            while (i < line.size() && line[i] != ')') ++i;
            if (i < line.size() && line[i] == ')') ++i;

            pins.push_back({x, y});
        } else {
            ++i;
        }
    }
    return pins;
}


// Parse testcase file to get (rows, cols) and terminals of netIdx
bool parseTestcase(const string &testcaseFile,
                   int netIdx,
                   int &rows, int &cols,
                   vector<pair<int,int>> &terminals) {
    ifstream fin(testcaseFile.c_str());
    if (!fin) {
        cerr << "[WARN] Cannot open testcase file: " << testcaseFile << "\n";
        return false;
    }

    rows = cols = 0;
    string line;
    bool gotGrid = false;
    bool gotNumNets = false;

    // First pass: find GridMap and num_of_nets
    while (getline(fin, line)) {
        string s = trim(line);
        if (s.empty()) continue;

        if (s.rfind("GridMap", 0) == 0) {
            // "GridMap H W"
            istringstream iss(s);
            string tag;
            iss >> tag >> rows >> cols;
            gotGrid = true;
        } else if (s.rfind("num_of_nets", 0) == 0) {
            gotNumNets = true;
            break;  // nets follow
        }
    }

    if (!gotGrid) {
        cerr << "[WARN] GridMap line not found in " << testcaseFile << "\n";
    }
    if (!gotNumNets) {
        cerr << "[WARN] num_of_nets line not found in " << testcaseFile << "\n";
        return gotGrid;
    }

    // Second pass: find the specific net line and parse all (x,y) pins
    terminals.clear();
    bool foundNet = false;

    while (getline(fin, line)) {
        string s = line;
        // strip C++-style comments
        size_t cpos = s.find("//");
        if (cpos != string::npos) s = s.substr(0, cpos);
        s = trim(s);
        if (s.empty()) continue;

        if (s.rfind("net", 0) == 0) {
            istringstream iss(s);
            string netToken;
            iss >> netToken;              // e.g. "net2"
            if (netToken.size() < 4) continue;

            int k = atoi(netToken.substr(3).c_str());
            if (k != netIdx) continue;

            // <-- this is the important part: grab ALL pins
            vector<pair<int,int>> pins = parseNetPins(s);
            if (!pins.empty()) {
                terminals = pins;
            }
            foundNet = true;
            break;
        }
    }

    if (!foundNet) {
        cerr << "[WARN] net" << netIdx
             << " not found in " << testcaseFile << "\n";
    }

    return gotGrid;
}



// Extract testcase name, net dir name, net index, length and pattern id from path:
//   library/sample2_4_5/net1/len8_3.txt
bool parsePathInfo(const string &path,
                   string &testcaseName,
                   string &netDirName,
                   int &netIdx,
                   int &lenValue,
                   int &patternId) {
    testcaseName.clear();
    netDirName.clear();
    netIdx = lenValue = patternId = 0;

    // find "library/"
    size_t posLib = path.find("library/");
    size_t start = (posLib == string::npos) ? 0 : (posLib + 8);

    // "sample2_4_5/net1/len8_3.txt"
    size_t posNet = path.find("/net", start);
    if (posNet == string::npos) return false;
    testcaseName = path.substr(start, posNet - start);

    size_t netStart = posNet + 1; // after '/'
    size_t netEnd = path.find('/', netStart);
    if (netEnd == string::npos) return false;
    netDirName = path.substr(netStart, netEnd - netStart); // e.g. "net1"

    // extract netIdx from "net1"
    if (netDirName.size() > 3) {
        netIdx = atoi(netDirName.substr(3).c_str());
    }

    // filename: "len8_3.txt"
    size_t slash = path.find_last_of("/\\");
    string fname = (slash == string::npos) ? path : path.substr(slash + 1);
    size_t dot = fname.rfind('.');
    string stem = (dot == string::npos) ? fname : fname.substr(0, dot);
    // split by '_': ["len8","3"]
    size_t us = stem.find('_');
    string lenTok = (us == string::npos) ? stem : stem.substr(0, us);
    string patTok = (us == string::npos) ? ""   : stem.substr(us + 1);
    if (lenTok.size() >= 4 && lenTok.rfind("len", 0) == 0) {
        lenValue = atoi(lenTok.substr(3).c_str());
    }
    if (!patTok.empty()) {
        patternId = atoi(patTok.c_str());
    }

    return true;
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        cerr << "Usage: visualize <pattern-file>\n";
        cerr << "Example:\n";
        cerr << "  bin/visualize library/sample2_4_5/net1/len8_3.txt\n";
        return 1;
    }

    string patternFile = argv[1];

    // --------- Parse path info ---------
    string testcaseName;
    string netDirName; // e.g. "net1"
    int netIdx = 0, lenValue = 0, patternId = 0;
    if (!parsePathInfo(patternFile, testcaseName, netDirName,
                       netIdx, lenValue, patternId)) {
        cerr << "[WARN] Could not fully parse path info from " << patternFile << "\n";
    }

    // --------- Parse testcase for grid + terminals ---------
    int rows = 0, cols = 0;
    vector<pair<int,int>> terminalsFromFile;
    string testcaseFile = "testcase/" + testcaseName + ".txt";
    parseTestcase(testcaseFile, netIdx, rows, cols, terminalsFromFile);

    if (rows <= 0 || cols <= 0) {
        // Fallback: assume small grid if testcase missing
        rows = 3;
        cols = 3;
        cerr << "[WARN] Using fallback grid 3x3\n";
    }

    // rows = # of y-levels (0..rows-1), cols = # of x-levels (0..cols-1)
    int Ny = rows;
    int Nx = cols;

    // --------- Parse pattern edges ---------
    ifstream fin(patternFile.c_str());
    if (!fin) {
        cerr << "Error: cannot open pattern file " << patternFile << "\n";
        return 1;
    }

    vector<Edge> edges;
    string line;
    double wirelength = 0.0; // optional, if header has it

    while (getline(fin, line)) {
        string s = trim(line);
        if (s.empty()) continue;
        if (s[0] == '#') {
            // try to get wirelength from header if present
            size_t pos = s.find("wirelength");
            if (pos != string::npos) {
                size_t eq = s.find('=', pos);
                if (eq != string::npos) {
                    istringstream iss(s.substr(eq + 1));
                    iss >> wirelength;
                }
            }
            continue;
        }
        istringstream iss(s);
        string var;
        iss >> var;
        if (var.size() > 2 && var[0] == 'E' && var[1] == '_') {
            int x1,y1,x2,y2;
            if (parseEdgeName(var, x1,y1,x2,y2)) {
                Edge e{ x1, y1, x2, y2 };
                edges.push_back(e);
            }
        }
    }
    fin.close();

    if (edges.empty()) {
        cerr << "[WARN] No edges found in " << patternFile << "\n";
    }

    // --------- Compute leaf nodes (for fallback terminal coloring) ---------
    map<pair<int,int>, int> deg;
    for (const auto &e : edges) {
        deg[make_pair(e.x1, e.y1)]++;
        deg[make_pair(e.x2, e.y2)]++;
    }
    set<pair<int,int>> leafNodes;
    for (auto &kv : deg) {
        if (kv.second == 1) leafNodes.insert(kv.first);
    }

    // Decide which nodes are terminals to show in red:
    set<pair<int,int>> terminals;
    if (!terminalsFromFile.empty()) {
        // Use testcase net pins
        for (auto &p : terminalsFromFile) {
            terminals.insert(p); // (x,y)
        }
    } else {
        // Fallback: use leaf nodes of tree
        terminals = leafNodes;
    }

    // --------- SVG layout parameters (bigger, centered, no clipping) ---------
    const double CELL = 100.0;       // distance between grid points
    const double MARGIN_SIDE = 80.0; // left/right margin
    const double MARGIN_BOTTOM = 80.0;
    const double MARGIN_TOP_GRID = 140.0; // space for title above grid

    double width  = MARGIN_SIDE * 2 + (Nx - 1) * CELL;
    double height = MARGIN_TOP_GRID + MARGIN_BOTTOM + (Ny - 1) * CELL;

    const double NODE_R = 12.0;
    const double TERM_R = 18.0;

    // --------- Build output path: visualize/<testcase>/<netDir>/lenX_Y.svg ---------
    string baseVis = "visualize";
    mkdir(baseVis.c_str(), 0777);

    string caseDir = baseVis + "/" + testcaseName;
    mkdir(caseDir.c_str(), 0777);

    string netDir = caseDir + "/" + netDirName;
    mkdir(netDir.c_str(), 0777);

    ostringstream oss;
    oss << netDir << "/len" << lenValue << "_" << patternId << ".svg";
    string svgFile = oss.str();

    ofstream svg(svgFile.c_str());
    if (!svg) {
        cerr << "Error: cannot open SVG file " << svgFile << " for writing\n";
        return 1;
    }

    svg << "<svg xmlns='http://www.w3.org/2000/svg' "
        << "width='" << width  << "' height='" << height << "' "
        << "viewBox='0 0 " << width << " " << height << "'>\n";

    // Background
    svg << "<rect x='0' y='0' width='" << width << "' height='" << height
        << "' fill='white'/>\n";

    // Title
    svg << "<text x='" << (width / 2.0) << "' y='40' "
        << "text-anchor='middle' font-size='32' fill='black'>";

    if (!testcaseName.empty()) {
        svg << testcaseName << " ";
    }
    if (!netDirName.empty()) {
        svg << netDirName << " ";
    }
    if (lenValue > 0) {
        svg << "len" << lenValue;
    }
    if (patternId > 0) {
        svg << "_" << patternId;
    }
    if (wirelength > 0.0) {
        svg << "  (wirelength=" << wirelength << ")";
    }
    svg << "</text>\n";

    // Lambda: map (x,y) -> (px,py) in SVG coords.
    auto nodePos = [&](int x, int y) {
        double px = MARGIN_SIDE + x * CELL;
        // y = 0 at bottom, Ny-1 at top
        double py = MARGIN_TOP_GRID + (Ny - 1 - y) * CELL;
        return pair<double,double>(px, py);
    };

    // Grid lines (light grey)
    svg << "<g stroke='#dddddd' stroke-width='2'>\n";
    for (int x = 0; x < Nx; ++x) {
        auto p0 = nodePos(x, 0);
        auto p1 = nodePos(x, Ny - 1);
        svg << "<line x1='" << p0.first << "' y1='" << p0.second
            << "' x2='" << p1.first << "' y2='" << p1.second << "'/>\n";
    }
    for (int y = 0; y < Ny; ++y) {
        auto p0 = nodePos(0, y);
        auto p1 = nodePos(Nx - 1, y);
        svg << "<line x1='" << p0.first << "' y1='" << p0.second
            << "' x2='" << p1.first << "' y2='" << p1.second << "'/>\n";
    }
    svg << "</g>\n";

    // Steiner edges (thick black)
    svg << "<g stroke='black' stroke-width='8' stroke-linecap='round'>\n";
    for (const auto &e : edges) {
        auto p1 = nodePos(e.x1, e.y1);
        auto p2 = nodePos(e.x2, e.y2);
        svg << "<line x1='" << p1.first << "' y1='" << p1.second
            << "' x2='" << p2.first << "' y2='" << p2.second << "'/>\n";
    }
    svg << "</g>\n";

    // Nodes (white circles with black border)
    svg << "<g stroke='black' stroke-width='4' fill='white'>\n";
    for (int y = 0; y < Ny; ++y) {
        for (int x = 0; x < Nx; ++x) {
            auto p = nodePos(x, y);
            svg << "<circle cx='" << p.first << "' cy='" << p.second
                << "' r='" << NODE_R << "'/>\n";
        }
    }
    svg << "</g>\n";

    // Terminals (red filled circles)
    svg << "<g stroke='black' stroke-width='2' fill='red'>\n";
    for (auto &t : terminals) {
        int x = t.first;
        int y = t.second;
        if (x < 0 || x >= Nx || y < 0 || y >= Ny) continue;
        auto p = nodePos(x, y);
        svg << "<circle cx='" << p.first << "' cy='" << p.second
            << "' r='" << TERM_R << "'/>\n";
    }
    svg << "</g>\n";

    // Coordinate labels under each node
    svg << "<g fill='#666666' font-size='20'>\n";
    for (int y = 0; y < Ny; ++y) {
        for (int x = 0; x < Nx; ++x) {
            auto p = nodePos(x, y);
            double tx = p.first;
            double ty = p.second + 28; // below node so nothing is cut
            svg << "<text x='" << tx << "' y='" << ty
                << "' text-anchor='middle'>("
                << x << "," << y << ")</text>\n";
        }
    }
    svg << "</g>\n";

    svg << "</svg>\n";
    svg.close();

    cout << "SVG written to " << svgFile << "\n";
    return 0;
}
