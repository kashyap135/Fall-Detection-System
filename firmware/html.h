// html.h
const char html_page[] PROGMEM = R"rawliteral(
<!DOCTYPE HTML>
<html lang="en">
<head>
  <meta charset="UTF-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1.0"/>
  <title>ESP32 Sensor Dashboard</title>
  <style>
    * {
      box-sizing: border-box;
    }
    body {
      font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
      margin: 0;
      padding: 16px;
      background: #f1f5f9;
      color: #1e293b;
    }
    .container {
      max-width: 800px;
      margin: auto;
      padding-bottom: 32px;
    }
    h1 {
      text-align: center;
      color: #1d4ed8;
      font-size: 28px;
      margin-bottom: 24px;
    }
    h2 {
      margin-top: 0;
      color: #0f172a;
    }
    .card {
      background: white;
      border-radius: 12px;
      padding: 20px;
      margin-bottom: 24px;
      box-shadow: 0 6px 12px rgba(0,0,0,0.05);
      transition: transform 0.2s ease-in-out;
    }
    .card:hover {
      transform: scale(1.01);
    }
    .reading {
      display: flex;
      align-items: center;
      gap: 16px;
      margin: 12px 0;
    }
    .label {
      flex: 1;
      color: #475569;
      font-size: 14px;
    }
    .value {
      min-width: 80px;
      text-align: right;
      font-weight: 600;
      color: #1d4ed8;
    }
    .bar-container {
      flex: 2;
      height: 10px;
      background: #e2e8f0;
      border-radius: 6px;
      overflow: hidden;
    }
    .bar {
      height: 100%;
      width: 0%;
      transition: width 0.4s ease-in-out, background-color 0.4s ease-in-out;
    }
    .normal { background: #10b981; }
    .warning { background: #facc15; }
    .danger { background: #ef4444; }

    .status {
      margin-left: 8px;
      font-weight: bold;
    }
    .status.normal { color: #10b981; }
    .status.fall { color: #dc2626; }

    .fall-alert {
      display: none;
      background: #fee2e2;
      border: 1px solid #dc2626;
      color: #dc2626;
      padding: 10px;
      border-radius: 8px;
      margin-top: 10px;
      text-align: center;
      font-weight: bold;
      animation: blink 1s infinite;
    }
    @keyframes blink {
      0%, 100% { opacity: 1; }
      50% { opacity: 0.5; }
    }
    
    #map {
      height: 300px;
      width: 100%;
      border-radius: 8px;
      margin-top: 16px;
    }
    
    .refresh-control {
      display: flex;
      align-items: center;
      justify-content: space-between;
      margin-bottom: 16px;
    }
    
    .button {
      background: #2563eb;
      color: white;
      border: none;
      padding: 8px 16px;
      border-radius: 6px;
      cursor: pointer;
      font-size: 14px;
      transition: background 0.2s;
    }
    .button:hover {
      background: #1d4ed8;
    }
    
    #refreshRate {
      padding: 6px;
      border-radius: 4px;
      border: 1px solid #cbd5e1;
    }
    
    .footer {
      text-align: center;
      font-size: 14px;
      color: #64748b;
      margin-top: 24px;
    }
    
    .tabs {
      display: flex;
      margin-bottom: 16px;
    }
    
    .tab {
      padding: 10px 20px;
      background: #e2e8f0;
      border-radius: 8px 8px 0 0;
      cursor: pointer;
      font-weight: 500;
      margin-right: 4px;
    }
    
    .tab.active {
      background: white;
      border-bottom: 2px solid #2563eb;
      color: #2563eb;
    }
    
    .tab-content {
      display: none;
    }
    
    .tab-content.active {
      display: block;
    }
    
    .last-update {
      font-size: 12px;
      color: #64748b;
      text-align: right;
      margin-top: 8px;
    }
    
    .map-location-dot {
      position: relative;
      width: 16px;
      height: 16px;
      background: #2563eb;
      border-radius: 50%;
      border: 2px solid white;
      box-shadow: 0 0 0 2px rgba(37, 99, 235, 0.3);
    }
    
    .coordinates-box {
      background: rgba(255, 255, 255, 0.9);
      padding: 8px;
      border-radius: 4px;
      font-size: 12px;
      position: absolute;
      bottom: 10px;
      left: 10px;
      z-index: 100;
      box-shadow: 0 2px 4px rgba(0,0,0,0.1);
    }
    
    @media (max-width: 600px) {
      .reading {
        flex-direction: column;
        align-items: flex-start;
        gap: 8px;
      }
      
      .value {
        text-align: left;
      }
      
      .bar-container {
        width: 100%;
      }
      
      .refresh-control {
        flex-direction: column;
        gap: 10px;
      }
      
      .refresh-control div {
        width: 100%;
      }
      
      .button {
        width: 100%;
      }
    }
  </style>
</head>
<body>
  <div class="container">
    <h1>ESP32 Sensor Dashboard</h1>
    
    <div class="refresh-control">
      <div>
        <label for="refreshRate">Refresh Rate:</label>
        <select id="refreshRate">
          <option value="1000">1 second</option>
          <option value="2000" selected>2 seconds</option>
          <option value="5000">5 seconds</option>
          <option value="10000">10 seconds</option>
        </select>
      </div>
      <button id="downloadData" class="button">Export Data</button>
    </div>

    <div class="tabs">
      <div class="tab active" data-tab="accelerometer">Accelerometer</div>
      <div class="tab" data-tab="gps">GPS & Map</div>
    </div>

    <div id="accelerometer" class="tab-content card active">
      <h2>ADXL345 Accelerometer</h2>
      <div class="reading">
        <span class="label">X-axis (Roll)</span>
        <div class="bar-container"><div class="bar" id="roll-bar"></div></div>
        <span class="value" id="roll">--</span>
      </div>
      <div class="reading">
        <span class="label">Y-axis (Pitch)</span>
        <div class="bar-container"><div class="bar" id="pitch-bar"></div></div>
        <span class="value" id="pitch">--</span>
      </div>
      <div class="reading">
        <span class="label">Z-axis (Yaw)</span>
        <div class="bar-container"><div class="bar" id="yaw-bar"></div></div>
        <span class="value" id="yaw">--</span>
      </div>
      <div class="reading">
        <span class="label">Fall Status</span>
        <span class="value status normal" id="status">Normal</span>
      </div>
      <div class="fall-alert" id="fallAlert">⚠️ FALL DETECTED - CHECK IMMEDIATELY!</div>
      <div class="last-update">Last updated: <span id="accelTimestamp">--</span></div>
    </div>

    <div id="gps" class="tab-content card">
      <h2>GPS Module</h2>
      <div class="reading">
        <span class="label">Latitude</span>
        <span class="value" id="latitude">--</span>
      </div>
      <div class="reading">
        <span class="label">Longitude</span>
        <span class="value" id="longitude">--</span>
      </div>
      <div class="reading">
        <span class="label">Speed</span>
        <div class="bar-container"><div class="bar" id="speed-bar"></div></div>
        <span class="value" id="speed">--</span>
      </div>
      
      <!-- Embedded Map -->
      <div id="map"></div>
      <div class="last-update">Last updated: <span id="gpsTimestamp">--</span></div>
    </div>
    
    <div class="footer">
      ESP32 Sensor Dashboard • v1.2
    </div>
  </div>

  <!-- Load Leaflet.js for mapping -->
  <link rel="stylesheet" href="https://cdnjs.cloudflare.com/ajax/libs/leaflet/1.9.4/leaflet.min.css" />
  <script src="https://cdnjs.cloudflare.com/ajax/libs/leaflet/1.9.4/leaflet.min.js"></script>

  <script>
    // Initialize variables
    let sensorData = {
      accelerometer: { roll: 0, pitch: 0, yaw: 0, fallStatus: 'Normal' },
      gps: { latitude: 0, longitude: 0, speed: 0 }
    };
    
    let refreshInterval = 2000;
    let refreshTimer;
    let map, marker;
    let mapInitialized = false;
    
    // Initialize tabs
    document.querySelectorAll('.tab').forEach(tab => {
      tab.addEventListener('click', function() {
        document.querySelectorAll('.tab').forEach(t => t.classList.remove('active'));
        document.querySelectorAll('.tab-content').forEach(t => t.classList.remove('active'));
        
        this.classList.add('active');
        document.getElementById(this.dataset.tab).classList.add('active');
        
        // Initialize map when GPS tab is clicked
        if (this.dataset.tab === 'gps' && !mapInitialized && sensorData.gps.latitude !== 0) {
          initMap();
        }
      });
    });
    
    function initMap() {
      if (mapInitialized) return;
      
      // Initialize map with default view
      map = L.map('map').setView([sensorData.gps.latitude || 0, sensorData.gps.longitude || 0], 15);
      
      // Add OpenStreetMap tiles
      L.tileLayer('https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png', {
        maxZoom: 19,
        attribution: '© OpenStreetMap contributors'
      }).addTo(map);
      
      // Add marker for current position
      marker = L.marker([sensorData.gps.latitude || 0, sensorData.gps.longitude || 0]).addTo(map);
      
      mapInitialized = true;
    }
    
    function updateMap() {
      if (!mapInitialized) return;
      
      const lat = sensorData.gps.latitude;
      const lng = sensorData.gps.longitude;
      
      // Update marker position
      marker.setLatLng([lat, lng]);
      
      // Center map on marker
      map.setView([lat, lng], map.getZoom());
      
      // Update marker popup with coordinates and speed
      marker.bindPopup(`
        <b>Current Location</b><br>
        Lat: ${lat.toFixed(6)}<br>
        Lng: ${lng.toFixed(6)}<br>
        Speed: ${sensorData.gps.speed.toFixed(1)} km/h
      `).openPopup();
    }
    
    function updateRefreshRate() {
      const rate = parseInt(document.getElementById('refreshRate').value);
      clearInterval(refreshTimer);
      refreshInterval = rate;
      refreshTimer = setInterval(fetchData, refreshInterval);
    }
    
    function formatTimestamp() {
      const now = new Date();
      return now.toLocaleTimeString();
    }
    
    function updateBar(id, value, max, reverse = false) {
      const bar = document.getElementById(id);
      let percent = (value / max) * 100;
      if (reverse) percent = 100 - percent;
      percent = Math.max(0, Math.min(100, percent));
      bar.style.width = percent + '%';

      if (percent < 33) bar.className = 'bar normal';
      else if (percent < 66) bar.className = 'bar warning';
      else bar.className = 'bar danger';
    }

    function updateValue(id, value, unit = '') {
      const el = document.getElementById(id);
      el.textContent = parseFloat(value).toFixed(1) + unit;
    }

    function updateFallStatus(status) {
      const statusEl = document.getElementById('status');
      const alertEl = document.getElementById('fallAlert');
      if (status === 'Fall Detected') {
        statusEl.textContent = status;
        statusEl.className = 'value status fall';
        alertEl.style.display = 'block';
      } else {
        statusEl.textContent = 'Normal';
        statusEl.className = 'value status normal';
        alertEl.style.display = 'none';
      }
    }
    
    function downloadData() {
      const dataStr = JSON.stringify(sensorData, null, 2);
      const dataBlob = new Blob([dataStr], { type: 'application/json' });
      const url = URL.createObjectURL(dataBlob);
      const link = document.createElement('a');
      link.href = url;
      link.download = `esp32-sensor-data-${new Date().toISOString().split('T')[0]}.json`;
      document.body.appendChild(link);
      link.click();
      document.body.removeChild(link);
    }

    function fetchData() {
      fetch('/readADXL345')
        .then(r => r.json())
        .then(data => {
          sensorData.accelerometer = {
            roll: parseFloat(data[0]),
            pitch: parseFloat(data[1]),
            yaw: parseFloat(data[2]),
            fallStatus: data[3]
          };
          
          updateValue('roll', data[0], '°');
          updateValue('pitch', data[1], '°');
          updateValue('yaw', data[2], '°');
          updateFallStatus(data[3]);
          updateBar('roll-bar', Math.abs(data[0]), 180);
          updateBar('pitch-bar', Math.abs(data[1]), 180);
          updateBar('yaw-bar', Math.abs(data[2]), 180);
          document.getElementById('accelTimestamp').textContent = formatTimestamp();
        })
        .catch(err => console.error('Error fetching accelerometer data:', err));

      fetch('/readGPS')
        .then(r => r.json())
        .then(data => {
          sensorData.gps = {
            latitude: parseFloat(data[0]),
            longitude: parseFloat(data[1]),
            speed: parseFloat(data[2])
          };
          
          updateValue('latitude', data[0]);
          updateValue('longitude', data[1]);
          updateValue('speed', data[2], ' km/h');
          updateBar('speed-bar', data[2], 100); // assuming 100 km/h max
          document.getElementById('gpsTimestamp').textContent = formatTimestamp();
          
          // Initialize map if GPS tab is active and map not yet initialized
          if (document.querySelector('.tab[data-tab="gps"]').classList.contains('active')) {
            if (!mapInitialized) {
              initMap();
            }
            updateMap();
          }
        })
        .catch(err => console.error('Error fetching GPS data:', err));
    }

    // Event listeners
    document.getElementById('refreshRate').addEventListener('change', updateRefreshRate);
    document.getElementById('downloadData').addEventListener('click', downloadData);
    
    // Initial data fetch
    fetchData();
    refreshTimer = setInterval(fetchData, refreshInterval);
  </script>
</body>
</html>
)rawliteral";