// src/visualize_global.cpp
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <cmath>
#include <cstdlib>
#include <cctype>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <algorithm>
#include <cstdio>


using namespace std;

struct Edge {
    int x1, y1, x2, y2;
    string name; // e.g., "00_10"
};

struct Pattern {
    string filename;
    int wire;
    vector<int> edges; // indices into global edges[]
};

static string trim(const string &s) {
    size_t b = s.find_first_not_of(" \t\r\n");
    if (b == string::npos) return "";
    size_t e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

static string coordCode(int x, int y) {
    string s(2, '0');
    s[0] = char('0' + x);
    s[1] = char('0' + y);
    return s;
}

// Parse testcase: GridMap, routing_capacity, num_of_nets, and pins per net
static bool parseTestcase(const string &testcaseName,
                          int &rows, int &cols,
                          int &capacity,
                          int &numNets,
                          vector< vector< pair<int,int> > > &netPins)
{
    string path = "testcase/" + testcaseName + ".txt";
    ifstream fin(path.c_str());
    if (!fin) {
        cerr << "[ERROR] Cannot open testcase file " << path << "\n";
        return false;
    }

    rows = cols = capacity = numNets = 0;
    string line;
    bool gotHeader = false;

    // First pass: header + num_of_nets
    while (getline(fin, line)) {
        string s = trim(line);
        if (s.empty()) continue;
        if (s[0] == '#' || (s.size() >= 2 && s[0] == '/' && s[1] == '/')) continue;

        if (s.find("GridMap") == 0) {
            istringstream iss(s);
            string tag;
            iss >> tag >> rows >> cols;
            gotHeader = true;
        } else if (s.find("routing_capacity") == 0) {
            istringstream iss(s);
            string tag;
            iss >> tag >> capacity;
        } else if (s.find("num_of_nets") == 0) {
            istringstream iss(s);
            string tag;
            iss >> tag >> numNets;
            break; // nets follow
        }
    }

    if (!gotHeader || rows <= 0 || cols <= 0 || capacity <= 0 || numNets <= 0) {
        cerr << "[ERROR] Invalid header in " << path << "\n";
        return false;
    }

    netPins.assign(numNets + 1, vector<pair<int,int>>());

    // Second pass: nets
    while (getline(fin, line)) {
        string s = line;
        // strip // comments
        size_t cpos = s.find("//");
        if (cpos != string::npos) s = s.substr(0, cpos);
        s = trim(s);
        if (s.empty()) continue;

        if (s.rfind("net", 0) == 0) {
            istringstream iss(s);
            string tok;
            iss >> tok; // "netX"
            if (tok.size() < 4) continue;
            int netId = atoi(tok.substr(3).c_str());
            if (netId <= 0 || netId > numNets) continue;

            char ch;
            while (iss >> ch) {
                if (ch == '(') {
                    int x, y;
                    // parse x
                    while (iss.peek() == ' ' || iss.peek() == '\t' || iss.peek() == ',')
                        iss.get();
                    iss >> x;
                    // parse y
                    while (iss.peek() == ' ' || iss.peek() == '\t' || iss.peek() == ',')
                        iss.get();
                    iss >> y;
                    // consume until ')'
                    while (iss && ch != ')') iss >> ch;
                    netPins[netId].push_back({x, y});
                }
            }
        }
    }
    fin.close();
    return true;
}

// Parse "E_00_10" → suffix "00_10"
static bool parseEdgeVarSuffix(const string &tok, string &suffix) {
    if (tok.size() < 7) return false;
    if (tok[0] != 'E' || tok[1] != '_') return false;
    size_t first = tok.find('_');
    size_t second = tok.find('_', first + 1);
    if (first == string::npos || second == string::npos) return false;

    string s1 = tok.substr(first + 1, second - first - 1);
    string s2 = tok.substr(second + 1);
    if (s1.size() != 2 || s2.size() != 2) return false;
    suffix = s1 + "_" + s2;
    return true;
}

// Scan library/<testcase>/net<netId>/, same logic as gen_global_lp
static void loadPatternsForNet(const string &testcaseName,
                               int netId,
                               int topN,
                               const vector<Edge> &edges,
                               const map<string,int> &edgeIndex,
                               vector<Pattern> &outPatterns)
{
    (void)edges; // not used here, but kept for symmetry with gen_global_lp
    outPatterns.clear();

    string dirPath = "library/" + testcaseName + "/net" + to_string(netId);
    DIR *dp = opendir(dirPath.c_str());
    if (!dp) {
        cerr << "[WARN] Cannot open " << dirPath << " (no patterns for net "
             << netId << ")\n";
        return;
    }

    struct Cand {
        string filename;
        int wire;
    };
    vector<Cand> candidates;

    while (true) {
        dirent *de = readdir(dp);
        if (!de) break;
        string name = de->d_name;
        if (name == "." || name == "..") continue;
        if (name.rfind("len", 0) != 0) continue;

        size_t us = name.find('_', 3);
        size_t dot = name.rfind(".txt");
        if (dot == string::npos) continue;
        if (us == string::npos || us > dot) continue;

        string wireStr = name.substr(3, us - 3);
        int wire = atoi(wireStr.c_str());
        if (wire <= 0) continue;

        Cand c;
        c.filename = dirPath + "/" + name;
        c.wire = wire;
        candidates.push_back(c);
    }
    closedir(dp);

    if (candidates.empty()) {
        cerr << "[WARN] No len*.txt patterns in " << dirPath << " for net "
             << netId << "\n";
        return;
    }

    sort(candidates.begin(), candidates.end(),
         [](const Cand &a, const Cand &b) {
             if (a.wire != b.wire) return a.wire < b.wire;
             return a.filename < b.filename;
         });

    if (topN <= 0) topN = 1;
    if ((int)candidates.size() > topN) {
        candidates.resize(topN);
    }

    for (size_t i = 0; i < candidates.size(); ++i) {
        const Cand &c = candidates[i];
        ifstream fin(c.filename.c_str());
        if (!fin) {
            cerr << "[WARN] Cannot open pattern file " << c.filename << "\n";
            continue;
        }

        Pattern pat;
        pat.filename = c.filename;
        pat.wire = c.wire;

        string line;
        while (getline(fin, line)) {
            string s = trim(line);
            if (s.empty()) continue;
            if (s[0] == '#') continue;
            istringstream iss(s);
            string tok;
            iss >> tok;
            string suf;
            if (!parseEdgeVarSuffix(tok, suf)) continue;

            auto it = edgeIndex.find(suf);
            if (it == edgeIndex.end()) {
                cerr << "[WARN] Edge " << suf << " in " << c.filename
                     << " not in grid; ignoring\n";
                continue;
            }
            pat.edges.push_back(it->second);
        }
        fin.close();

        sort(pat.edges.begin(), pat.edges.end());
        pat.edges.erase(unique(pat.edges.begin(), pat.edges.end()), pat.edges.end());

        if (pat.edges.empty()) {
            cerr << "[WARN] Pattern " << c.filename << " has no edges; skipped\n";
            continue;
        }

        outPatterns.push_back(pat);
    }

    if (outPatterns.empty()) {
        cerr << "[WARN] All patterns for net " << netId
             << " were empty or unreadable\n";
    }
}

// Parse "z_n12_p8" → net=12, pat=8
static bool parseZName(const string &name, int &netId, int &patId) {
    if (name.rfind("z_n", 0) != 0) return false;
    size_t mid = name.find("_p", 3);
    if (mid == string::npos) return false;
    string ns = name.substr(3, mid - 3);
    string ps = name.substr(mid + 2);
    if (ns.empty() || ps.empty()) return false;
    netId = atoi(ns.c_str());
    patId = atoi(ps.c_str());
    return (netId > 0 && patId > 0);
}

// Hex helper
static string toHex2(int v) {
    static const char *hex = "0123456789ABCDEF";
    v = max(0, min(255, v));
    string s(2, '0');
    s[0] = hex[(v >> 4) & 0xF];
    s[1] = hex[v & 0xF];
    return s;
}

// Non-linear gradient 1..capacity: pale red → dense green
static string heatColor(int count, int capacity) {
    if (count <= 0) return "none";
    if (capacity <= 0) capacity = 1;

    int c = std::min(count, capacity);
    double t_lin = (capacity == 1) ? 1.0
                                   : (double)(c - 1) / (double)(capacity - 1);

    // gamma > 1 makes high counts stand out more
    const double gamma = 2.0;
    double t = std::pow(t_lin, gamma);

    // Start: pale red (~255,200,200)
    // End:   dense green (~0,255,0)
    int r = (int)std::round(255.0 * (1.0 - t) +   0.0 * t);
    int g = (int)std::round(200.0 * (1.0 - t) + 255.0 * t);
    int b = (int)std::round(200.0 * (1.0 - t) +   0.0 * t);

    return "#" + toHex2(r) + toHex2(g) + toHex2(b);
}

// Common SVG layout
struct SvgLayout {
    double CELL;
    double MARGIN_SIDE;
    double MARGIN_BOTTOM;
    double MARGIN_TOP_GRID;
    double width;
    double height;
};

static SvgLayout makeLayout(int Nx, int Ny) {
    SvgLayout L;
    L.CELL = 100.0;
    L.MARGIN_SIDE = 80.0;
    L.MARGIN_BOTTOM = 80.0;
    L.MARGIN_TOP_GRID = 140.0;
    L.width  = L.MARGIN_SIDE * 2 + (Nx - 1) * L.CELL;
    L.height = L.MARGIN_TOP_GRID + L.MARGIN_BOTTOM + (Ny - 1) * L.CELL;
    return L;
}

// (x,y) → SVG coords (px,py)
static pair<double,double> svgPos(const SvgLayout &L, int Nx, int Ny, int x, int y) {
    double px = L.MARGIN_SIDE + x * L.CELL;
    double py = L.MARGIN_TOP_GRID + (Ny - 1 - y) * L.CELL;
    return {px, py};
}

// Write individual net SVG (single tree, pins marked)
static void writeIndividualSvg(const string &testcaseName,
                               int netId,
                               int rows, int cols,
                               const vector<Edge> &edges,
                               const vector<int> &edgeCount,
                               const vector< pair<int,int> > &pins)
{
    int Ny = rows;
    int Nx = cols;
    SvgLayout L = makeLayout(Nx, Ny);

    string dirRoot = "global_visualize";
    mkdir(dirRoot.c_str(), 0777);
    string caseDir = dirRoot + "/" + testcaseName;
    mkdir(caseDir.c_str(), 0777);
    string indivDir = caseDir + "/individual";
    mkdir(indivDir.c_str(), 0777);

    char fname[32];
    std::snprintf(fname, sizeof(fname), "net%02d.svg", netId);
    string svgPath = indivDir + "/" + string(fname);
    ofstream svg(svgPath.c_str());
    if (!svg) {
        cerr << "[ERROR] Cannot open " << svgPath << " for writing\n";
        return;
    }

    svg << "<svg xmlns='http://www.w3.org/2000/svg' "
        << "width='" << L.width << "' height='" << L.height << "' "
        << "viewBox='0 0 " << L.width << " " << L.height << "'>\n";

    svg << "<rect x='0' y='0' width='" << L.width << "' height='" << L.height
        << "' fill='white'/>\n";

    svg << "<text x='" << (L.width / 2.0) << "' y='40' "
        << "text-anchor='middle' font-size='32' fill='black'>"
        << testcaseName << " net" << netId << "</text>\n";

    // Grid
    svg << "<g stroke='#dddddd' stroke-width='2'>\n";
    for (int x = 0; x < Nx; ++x) {
        auto p0 = svgPos(L, Nx, Ny, x, 0);
        auto p1 = svgPos(L, Nx, Ny, x, Ny - 1);
        svg << "<line x1='" << p0.first << "' y1='" << p0.second
            << "' x2='" << p1.first << "' y2='" << p1.second << "'/>\n";
    }
    for (int y = 0; y < Ny; ++y) {
        auto p0 = svgPos(L, Nx, Ny, 0, y);
        auto p1 = svgPos(L, Nx, Ny, Nx - 1, y);
        svg << "<line x1='" << p0.first << "' y1='" << p0.second
            << "' x2='" << p1.first << "' y2='" << p1.second << "'/>\n";
    }
    svg << "</g>\n";

    // Edges for this net
    svg << "<g stroke='black' stroke-width='8' stroke-linecap='round'>\n";
    for (size_t e = 0; e < edges.size(); ++e) {
        if (edgeCount[e] <= 0) continue;
        const Edge &ed = edges[e];
        auto p1 = svgPos(L, Nx, Ny, ed.x1, ed.y1);
        auto p2 = svgPos(L, Nx, Ny, ed.x2, ed.y2);
        svg << "<line x1='" << p1.first << "' y1='" << p1.second
            << "' x2='" << p2.first << "' y2='" << p2.second << "'/>\n";
    }
    svg << "</g>\n";

    // Nodes (light circles)
    const double NODE_R = 12.0;
    svg << "<g stroke='black' stroke-width='3' fill='white'>\n";
    for (int y = 0; y < Ny; ++y) {
        for (int x = 0; x < Nx; ++x) {
            auto p = svgPos(L, Nx, Ny, x, y);
            svg << "<circle cx='" << p.first << "' cy='" << p.second
                << "' r='" << NODE_R << "'/>\n";
        }
    }
    svg << "</g>\n";

    // Terminals = pins from testcase
    const double TERM_R = 18.0;
    svg << "<g stroke='black' stroke-width='2' fill='red'>\n";
    for (auto &pt : pins) {
        int x = pt.first;
        int y = pt.second;
        if (x < 0 || x >= Nx || y < 0 || y >= Ny) continue;
        auto p = svgPos(L, Nx, Ny, x, y);
        svg << "<circle cx='" << p.first << "' cy='" << p.second
            << "' r='" << TERM_R << "'/>\n";
    }
    svg << "</g>\n";

    svg << "</svg>\n";
    svg.close();

    cout << "[INFO] Wrote individual net SVG: " << svgPath << "\n";
}

// Write accumulated SVG (nets 1..uptoNet) using heat colors, no pins
static void writeAccumulatedSvg(const string &testcaseName,
                                int uptoNet,
                                int rows, int cols,
                                int capacity,
                                const vector<Edge> &edges,
                                const vector<int> &edgeCount)
{
    int Ny = rows;
    int Nx = cols;
    SvgLayout L = makeLayout(Nx, Ny);

    string dirRoot = "global_visualize";
    mkdir(dirRoot.c_str(), 0777);
    string caseDir = dirRoot + "/" + testcaseName;
    mkdir(caseDir.c_str(), 0777);
    string accDir = caseDir + "/accumulate";
    mkdir(accDir.c_str(), 0777);

    char fname[32];
    std::snprintf(fname, sizeof(fname), "net%02d.svg", uptoNet);
    string svgPath = accDir + "/" + string(fname);
    ofstream svg(svgPath.c_str());
    if (!svg) {
        cerr << "[ERROR] Cannot open " << svgPath << " for writing\n";
        return;
    }

    svg << "<svg xmlns='http://www.w3.org/2000/svg' "
        << "width='" << L.width << "' height='" << L.height << "' "
        << "viewBox='0 0 " << L.width << " " << L.height << "'>\n";

    svg << "<rect x='0' y='0' width='" << L.width << "' height='" << L.height
        << "' fill='white'/>\n";

    svg << "<text x='" << (L.width / 2.0) << "' y='40' "
        << "text-anchor='middle' font-size='32' fill='black'>"
        << testcaseName << " accumulated up to net" << uptoNet << "</text>\n";

    // Grid
    svg << "<g stroke='#eeeeee' stroke-width='2'>\n";
    for (int x = 0; x < Nx; ++x) {
        auto p0 = svgPos(L, Nx, Ny, x, 0);
        auto p1 = svgPos(L, Nx, Ny, x, Ny - 1);
        svg << "<line x1='" << p0.first << "' y1='" << p0.second
            << "' x2='" << p1.first << "' y2='" << p1.second << "'/>\n";
    }
    for (int y = 0; y < Ny; ++y) {
        auto p0 = svgPos(L, Nx, Ny, 0, y);
        auto p1 = svgPos(L, Nx, Ny, Nx - 1, y);
        svg << "<line x1='" << p0.first << "' y1='" << p0.second
            << "' x2='" << p1.first << "' y2='" << p1.second << "'/>\n";
    }
    svg << "</g>\n";

    // Heat-colored edges
    svg << "<g stroke-linecap='round'>\n";
    for (size_t e = 0; e < edges.size(); ++e) {
        int cnt = edgeCount[e];
        if (cnt <= 0) continue;
        const Edge &ed = edges[e];
        auto p1 = svgPos(L, Nx, Ny, ed.x1, ed.y1);
        auto p2 = svgPos(L, Nx, Ny, ed.x2, ed.y2);

        string col = heatColor(cnt, capacity);
        // Slightly thicker when more wires pass through
        double w = 4.0 + 2.0 * std::min(cnt, capacity);

        svg << "<line x1='" << p1.first << "' y1='" << p1.second
            << "' x2='" << p2.first << "' y2='" << p2.second
            << "' stroke='" << col << "' stroke-width='" << w << "'/>\n";
    }
    svg << "</g>\n";

    svg << "</svg>\n";
    svg.close();

    cout << "[INFO] Wrote accumulated SVG: " << svgPath << "\n";
}

int main(int argc, char *argv[]) {
    if (argc < 2 || argc > 3) {
        cerr << "Usage: bin/visualize_global <testcase_name> [topN]\n";
        cerr << "Example:\n";
        cerr << "  bin/visualize_global sample2_4_5 30\n";
        return 1;
    }

    string testcaseName = argv[1];
    int topN = 10;
    if (argc >= 3) {
        topN = atoi(argv[2]);
        if (topN <= 0) topN = 10;
    }

    int rows, cols, capacity, numNets;
    vector< vector< pair<int,int> > > netPins;
    if (!parseTestcase(testcaseName, rows, cols, capacity, numNets, netPins)) {
        return 1;
    }

    // Build edges from grid
    vector<Edge> edges;
    map<string,int> edgeIndex;

    for (int y = 0; y < rows; ++y) {
        for (int x = 0; x < cols - 1; ++x) {
            Edge e;
            e.x1 = x;   e.y1 = y;
            e.x2 = x+1; e.y2 = y;
            e.name = coordCode(x,y) + "_" + coordCode(x+1,y);
            int idx = (int)edges.size();
            edges.push_back(e);
            edgeIndex[e.name] = idx;
        }
    }

    for (int x = 0; x < cols; ++x) {
        for (int y = 0; y < rows - 1; ++y) {
            Edge e;
            e.x1 = x;   e.y1 = y;
            e.x2 = x;   e.y2 = y+1;
            e.name = coordCode(x,y) + "_" + coordCode(x,y+1);
            int idx = (int)edges.size();
            edges.push_back(e);
            edgeIndex[e.name] = idx;
        }
    }

    if (edges.empty()) {
        cerr << "[ERROR] No edges in grid\n";
        return 1;
    }

    // Read solution FIRST: figure out which pattern index is chosen per net
    string solPath = "solution/" + testcaseName + ".sol";
    ifstream fin(solPath.c_str());
    if (!fin) {
        cerr << "[ERROR] Cannot open solution file " << solPath << "\n";
        return 1;
    }

    vector<int> chosenPattern(numNets + 1, -1);   // 0-based index
    vector<int> maxPatId(numNets + 1, 0);         // max pId seen (1-based)
    string line;
    while (getline(fin, line)) {
        string s = trim(line);
        if (s.empty()) continue;
        if (s[0] == '#') continue;

        istringstream iss(s);
        string name;
        double val;
        if (!(iss >> name >> val)) continue;

        int netId, patId;
        if (!parseZName(name, netId, patId)) continue;
        if (netId < 1 || netId > numNets) continue;

        if (val >= 0.5) {
            chosenPattern[netId] = patId - 1;          // store 0-based
            maxPatId[netId] = std::max(maxPatId[netId], patId);
        }
    }
    fin.close();

    // Load patterns (same sort/topN as gen_global_lp), but ensure we have
    // at least as many as the largest pattern index used in the solution.
    vector< vector<Pattern> > netPatterns(numNets + 1);
    for (int n = 1; n <= numNets; ++n) {
        int needed = topN;
        if (maxPatId[n] > 0) {
            needed = std::max(needed, maxPatId[n]);
        }
        loadPatternsForNet(testcaseName, n, needed, edges, edgeIndex, netPatterns[n]);
    }

    // Individual SVGs
    for (int n = 1; n <= numNets; ++n) {
        int pIdx = chosenPattern[n];
        if (pIdx < 0) {
            cerr << "[WARN] No chosen pattern for net " << n << "\n";
            continue;
        }
        if (pIdx >= (int)netPatterns[n].size()) {
            cerr << "[WARN] Chosen pattern p" << (pIdx+1)
                 << " out of range for net " << n
                 << " (have " << netPatterns[n].size() << " patterns)\n";
            continue;
        }

        vector<int> edgeCount(edges.size(), 0);
        for (int eIdx : netPatterns[n][pIdx].edges) {
            if (eIdx >= 0 && eIdx < (int)edges.size())
                edgeCount[eIdx] = 1;
        }

        writeIndividualSvg(testcaseName, n, rows, cols,
                           edges, edgeCount,
                           netPins[n]);
    }

    // Accumulated SVGs
    vector<int> globalCount(edges.size(), 0);
    for (int n = 1; n <= numNets; ++n) {
        int pIdx = chosenPattern[n];
        if (pIdx >= 0 && pIdx < (int)netPatterns[n].size()) {
            for (int eIdx : netPatterns[n][pIdx].edges) {
                if (eIdx >= 0 && eIdx < (int)edges.size())
                    globalCount[eIdx] += 1;
            }
        }
        writeAccumulatedSvg(testcaseName, n, rows, cols,
                            capacity, edges, globalCount);
    }

    cout << "[INFO] Done. Check global_visualize/" << testcaseName
         << "/{individual,accumulate}\n";
    return 0;
}
