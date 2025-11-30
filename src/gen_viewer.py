from __future__ import print_function
import os
import json
import glob

# HTML Template with the Player Logic
HTML_TEMPLATE = """
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>VLSI Routing Visualization</title>
    <style>
        body { font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif; background-color: #f4f4f9; display: flex; flex-direction: column; align-items: center; padding: 20px; }
        h1 { color: #333; margin-bottom: 10px; }
        
        .viewer-container {
            width: 800px;
            height: 800px;
            background-color: white;
            border: 2px solid #ddd;
            box-shadow: 0 4px 6px rgba(0,0,0,0.1);
            display: flex;
            justify-content: center;
            align-items: center;
            margin-bottom: 20px;
            overflow: hidden; 
        }
        
        img#mainImage {
            max-width: 100%;
            max-height: 100%;
            transition: transform 0.1s;
        }

        .controls {
            background: white;
            padding: 20px;
            border-radius: 8px;
            box-shadow: 0 2px 4px rgba(0,0,0,0.1);
            display: flex;
            gap: 15px;
            align-items: center;
            flex-wrap: wrap;
            justify-content: center;
            width: 800px;
        }

        button {
            padding: 10px 20px;
            cursor: pointer;
            background-color: #007bff;
            color: white;
            border: none;
            border-radius: 5px;
            font-size: 14px;
        }
        button:hover { background-color: #0056b3; }
        
        .status-bar { margin-top: 10px; font-weight: bold; color: #555; }
        .speed-control { display: flex; align-items: center; gap: 10px; }
    </style>
</head>
<body>

    <h1>Global Routing Visualizer</h1>

    <div class="controls" style="margin-bottom: 10px; background: #e9ecef;">
        <label>Testcase: <select id="caseSelect" onchange="loadConfig()"></select></label>
        <label>Mode: <select id="modeSelect" onchange="loadConfig()"></select></label>
    </div>

    <div class="viewer-container">
        <img id="mainImage" src="" alt="Routing Step">
    </div>

    <div class="controls">
        <button onclick="firstFrame()">&#10094;&#10094; Start</button>
        <button onclick="prevFrame()">&#10094; Prev</button>
        <button id="playBtn" onclick="togglePlay()">&#9658; Play</button>
        <button onclick="nextFrame()">Next &#10095;</button>
        <button onclick="lastFrame()">End &#10095;&#10095;</button>

        <div class="speed-control">
            <span>Speed:</span>
            <input type="range" id="speedSlider" min="50" max="1000" value="200" step="50" oninput="updateSpeed()">
            <span id="speedDisplay">200ms</span>
        </div>
    </div>

    <div class="status-bar" id="statusText">Net: 0 / 0</div>

    <script>
        // DATA POPULATED BY PYTHON SCRIPT
        var structure = __DATA_JSON__;

        var currentCase = "";
        var currentMode = "";
        var currentIndex = 1;
        var maxIndex = 0;
        var isPlaying = false;
        var playInterval;
        var speed = 200;

        var caseSelect = document.getElementById('caseSelect');
        var modeSelect = document.getElementById('modeSelect');

        // Populate Case Select
        for (var key in structure) {
            var opt = document.createElement('option');
            opt.value = key;
            opt.innerHTML = key;
            caseSelect.appendChild(opt);
        }

        function loadConfig() {
            currentCase = caseSelect.value;
            var modes = Object.keys(structure[currentCase]);
            
            var selectedMode = modeSelect.value;
            modeSelect.innerHTML = "";
            
            for (var i = 0; i < modes.length; i++) {
                var opt = document.createElement('option');
                opt.value = modes[i];
                opt.innerHTML = modes[i];
                modeSelect.appendChild(opt);
            }
            
            var found = false;
            for (var i = 0; i < modes.length; i++) {
                if (modes[i] === selectedMode) found = true;
            }
            if (found) modeSelect.value = selectedMode;
            
            currentMode = modeSelect.value;
            maxIndex = structure[currentCase][currentMode];
            currentIndex = 1;
            updateImage();
        }

        function getFileName(idx) {
            // FIX: Add leading zero if index is less than 10
            // 1 -> "01", 10 -> "10"
            var numStr = idx < 10 ? "0" + idx : idx;
            return currentCase + "/" + currentMode + "/net" + numStr + ".svg";
        }

        function updateImage() {
            var img = document.getElementById('mainImage');
            img.src = getFileName(currentIndex);
            document.getElementById('statusText').innerText = "Net: " + currentIndex + " / " + maxIndex;
        }

        function nextFrame() {
            if (currentIndex < maxIndex) {
                currentIndex++;
                updateImage();
            } else if (isPlaying) {
                togglePlay();
            }
        }

        function prevFrame() {
            if (currentIndex > 1) {
                currentIndex--;
                updateImage();
            }
        }

        function firstFrame() { currentIndex = 1; updateImage(); }
        function lastFrame() { currentIndex = maxIndex; updateImage(); }

        function togglePlay() {
            var btn = document.getElementById('playBtn');
            if (isPlaying) {
                clearInterval(playInterval);
                isPlaying = false;
                btn.innerHTML = "&#9658; Play";
                btn.style.backgroundColor = "#007bff";
            } else {
                if(currentIndex === maxIndex) currentIndex = 1; 
                playInterval = setInterval(nextFrame, speed);
                isPlaying = true;
                btn.innerHTML = "&#10074;&#10074; Pause";
                btn.style.backgroundColor = "#dc3545";
            }
        }

        function updateSpeed() {
            speed = 1050 - document.getElementById('speedSlider').value;
            document.getElementById('speedDisplay').innerText = speed + "ms";
            if (isPlaying) {
                clearInterval(playInterval);
                playInterval = setInterval(nextFrame, speed);
            }
        }

        loadConfig();
    </script>
</body>
</html>
"""

def generate_viewer():
    # 1. Determine paths relative to src/
    src_dir = os.path.dirname(os.path.abspath(__file__))
    vis_dir = os.path.abspath(os.path.join(src_dir, "../global_visualize"))

    if not os.path.exists(vis_dir):
        print("Error: Could not find directory: {}".format(vis_dir))
        return

    data_structure = {}
    
    # 2. Scan folders inside global_visualize
    items = os.listdir(vis_dir)
    
    for d in items:
        full_path = os.path.join(vis_dir, d)
        
        # Check if it's a directory (like gr3_10_10)
        if os.path.isdir(full_path):
            
            # Check for subfolders 'accumulate' and 'individual'
            for mode in ['accumulate', 'individual']:
                mode_path = os.path.join(full_path, mode)
                
                if os.path.exists(mode_path):
                    if d not in data_structure:
                        data_structure[d] = {}
                    
                    # Count .svg files
                    svg_files = glob.glob(os.path.join(mode_path, "*.svg"))
                    svg_count = len(svg_files)
                    
                    if svg_count > 0:
                        data_structure[d][mode] = svg_count
    
    # 3. Inject data into HTML
    json_data = json.dumps(data_structure)
    final_html = HTML_TEMPLATE.replace("__DATA_JSON__", json_data)
    
    # 4. Save HTML inside global_visualize/
    output_path = os.path.join(vis_dir, "view_routing.html")
    
    with open(output_path, "w") as f:
        f.write(final_html)
    
    print("-" * 30)
    print("Success! Generated: {}".format(output_path))
    print("Download the entire 'global_visualize' folder to your PC.")
    print("Then open 'view_routing.html' in your browser.")
    print("-" * 30)

if __name__ == "__main__":
    generate_viewer()