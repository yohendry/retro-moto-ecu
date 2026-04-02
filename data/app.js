// ===== Sensor Polling =====
let pollInterval = null;
const POLL_INTERVAL = 500;  // Poll every 500ms
let connectionStatus = false;

function initSensorPolling() {
  pollInterval = setInterval(pollSensors, POLL_INTERVAL);
  // Do initial poll
  pollSensors();
}

function pollSensors() {
  fetch('/api/sensors')
    .then(response => {
      if (response.ok) {
        updateConnectionStatus(true);
        return response.json();
      } else {
        throw new Error('HTTP error, status = ' + response.status);
      }
    })
    .then(data => {
      updateDashboard(data);
    })
    .catch(error => {
      console.error('Sensor poll failed:', error);
      updateConnectionStatus(false);
    });
}

function updateConnectionStatus(connected) {
  const indicator = document.getElementById('status-indicator');
  const text = document.getElementById('status-text');

  if (connected !== connectionStatus) {
    connectionStatus = connected;
    if (connected) {
      indicator.className = 'status-indicator status-connected';
      text.textContent = 'Connected';
    } else {
      indicator.className = 'status-indicator status-disconnected';
      text.textContent = 'Disconnected';
    }
  }
}

// ===== Dashboard Updates =====
function updateDashboard(data) {
  // Real-time metrics
  if (data.speed !== undefined) {
    document.getElementById('speed').textContent = data.speed.toFixed(1);
  }
  if (data.rpm !== undefined) {
    document.getElementById('rpm').textContent = Math.round(data.rpm);
  }
  if (data.roll !== undefined) {
    document.getElementById('roll').textContent = data.roll.toFixed(1) + '°';
  }
  if (data.accel !== undefined) {
    document.getElementById('accel').textContent = data.accel.toFixed(2);
  }

  // Fault status
  if (data.faultStatus !== undefined) {
    updateFaultStatus(data.faultStatus);
  }

  // Event counters
  if (data.fallCount !== undefined) {
    document.getElementById('fall-count').textContent = data.fallCount;
  }
  if (data.crashCount !== undefined) {
    document.getElementById('crash-count').textContent = data.crashCount;
  }

  // Odometer and trips
  if (data.odometer !== undefined) {
    document.getElementById('odometer').textContent = data.odometer.toFixed(1);
  }
  if (data.tripA !== undefined) {
    document.getElementById('trip-a').textContent = data.tripA.toFixed(1);
  }
  if (data.tripB !== undefined) {
    document.getElementById('trip-b').textContent = data.tripB.toFixed(1);
  }

  // System info
  if (data.firmwareVersion !== undefined) {
    document.getElementById('firmware-version').textContent = data.firmwareVersion;
  }
  if (data.wifiSignal !== undefined) {
    document.getElementById('wifi-signal').textContent = data.wifiSignal;
  }
  if (data.uptime !== undefined) {
    document.getElementById('uptime').textContent = formatUptime(data.uptime);
  }
}

function updateFaultStatus(faultStatus) {
  const faultBox = document.getElementById('fault-status');
  const faultTitle = document.querySelector('.fault-title');
  const faultCodes = document.getElementById('fault-codes');

  if (faultStatus === 0) {
    // No faults
    faultBox.classList.remove('active');
    faultTitle.textContent = 'Status: Normal';
    faultCodes.textContent = 'No active faults';
  } else {
    // Faults detected
    faultBox.classList.add('active');
    faultTitle.textContent = 'Status: Fault Detected';

    let faultList = [];
    if (faultStatus & 0x01) faultList.push('P1601 (Fall)');
    if (faultStatus & 0x02) faultList.push('P1602 (Crash)');

    faultCodes.textContent = faultList.join(', ');
  }
}

function formatUptime(seconds) {
  const hours = Math.floor(seconds / 3600);
  const minutes = Math.floor((seconds % 3600) / 60);
  return `${hours}h ${minutes}m`;
}

// ===== API Calls =====
function sendCommand(key, value) {
  return fetch('/api/command', {
    method: 'POST',
    headers: {
      'Content-Type': 'application/json'
    },
    body: JSON.stringify({ key, value })
  })
  .then(response => response.json())
  .then(data => {
    if (data.success) {
      console.log(`Command ${key}=${value} sent successfully`);
      return true;
    } else {
      console.error(`Command failed: ${data.error}`);
      alert(`Error: ${data.error}`);
      return false;
    }
  })
  .catch(error => {
    console.error('API call failed:', error);
    alert('Failed to send command. Check connection.');
    return false;
  });
}

// ===== Form Handlers =====
// Range input value display updates
document.getElementById('fall-threshold')?.addEventListener('input', (e) => {
  document.getElementById('fall-threshold-display').textContent = e.target.value + '°';
});

document.getElementById('crash-threshold')?.addEventListener('input', (e) => {
  document.getElementById('crash-threshold-display').textContent = e.target.value + 'G';
});

document.getElementById('headlight-delay')?.addEventListener('input', (e) => {
  document.getElementById('headlight-delay-display').textContent = e.target.value + 's';
});

document.getElementById('distance-limit')?.addEventListener('input', (e) => {
  document.getElementById('distance-limit-display').textContent = e.target.value + 'm';
});

// Blinker mode selection - show/hide TIME_LIMIT group
document.getElementById('blinker-mode')?.addEventListener('change', (e) => {
  const timeLimitGroup = document.getElementById('time-limit-group');
  if (e.target.value === '1') {  // TIME_MODE
    timeLimitGroup.style.display = 'flex';
  } else {
    timeLimitGroup.style.display = 'none';
  }
});

// ===== Save Functions (called from HTML onclick handlers) =====
function saveFallThreshold() {
  const value = parseInt(document.getElementById('fall-threshold').value);
  sendCommand('FALL_THRESHOLD', value);
}

function saveCrashThreshold() {
  const value = parseFloat(document.getElementById('crash-threshold').value);
  sendCommand('CRASH_THRESHOLD', value);
}

function saveHeadlightDelay() {
  const value = parseInt(document.getElementById('headlight-delay').value);
  sendCommand('HEADLIGHT_DELAY', value);
}

function saveBlinkerMode() {
  const value = parseInt(document.getElementById('blinker-mode').value);
  sendCommand('BLINKER_MODE', value);
}

function saveTimeLimit() {
  const value = parseInt(document.getElementById('time-limit').value);
  sendCommand('TIME_LIMIT', value);
}

function saveDistanceLimit() {
  const value = parseFloat(document.getElementById('distance-limit').value);
  sendCommand('DISTANCE_LIMIT', value);
}

function saveWheelCircumference() {
  const value = parseFloat(document.getElementById('wheel-circumference').value);
  sendCommand('WHEEL_CIRCUMFERENCE', value);
}

function saveNumCylinders() {
  const value = parseInt(document.getElementById('num-cylinders').value);
  sendCommand('NUM_CYLINDERS', value);
}

function clearFault() {
  if (confirm('Clear all active faults?')) {
    sendCommand('CLEAR_FAULT', 1).then(success => {
      if (success) {
        // Fault status will update via WebSocket
        console.log('Fault cleared');
      }
    });
  }
}

function resetTripA() {
  if (confirm('Reset Trip A to 0?')) {
    sendCommand('TRIP_RESET_A', 1).then(success => {
      if (success) {
        document.getElementById('trip-a').textContent = '0';
      }
    });
  }
}

function resetTripB() {
  if (confirm('Reset Trip B to 0?')) {
    sendCommand('TRIP_RESET_B', 1).then(success => {
      if (success) {
        document.getElementById('trip-b').textContent = '0';
      }
    });
  }
}

// ===== Initialization =====
document.addEventListener('DOMContentLoaded', () => {
  // Initialize sensor polling
  initSensorPolling();

  // Load current configuration from API
  fetch('/api/config')
    .then(response => response.json())
    .then(config => {
      if (config.fall_threshold !== undefined) {
        document.getElementById('fall-threshold').value = config.fall_threshold;
        document.getElementById('fall-threshold-display').textContent = config.fall_threshold + '°';
      }
      if (config.crash_threshold !== undefined) {
        document.getElementById('crash-threshold').value = config.crash_threshold;
        document.getElementById('crash-threshold-display').textContent = config.crash_threshold + 'G';
      }
      if (config.headlight_delay !== undefined) {
        document.getElementById('headlight-delay').value = config.headlight_delay;
        document.getElementById('headlight-delay-display').textContent = config.headlight_delay + 's';
      }
      if (config.blinker_mode !== undefined) {
        document.getElementById('blinker-mode').value = config.blinker_mode;
        // Show/hide time limit group based on mode
        const timeLimitGroup = document.getElementById('time-limit-group');
        if (config.blinker_mode === 1) {
          timeLimitGroup.style.display = 'flex';
        } else {
          timeLimitGroup.style.display = 'none';
        }
      }
      if (config.time_limit !== undefined) {
        document.getElementById('time-limit').value = config.time_limit;
      }
      if (config.distance_limit !== undefined) {
        document.getElementById('distance-limit').value = config.distance_limit;
        document.getElementById('distance-limit-display').textContent = config.distance_limit + 'm';
      }
      if (config.wheel_circumference !== undefined) {
        document.getElementById('wheel-circumference').value = config.wheel_circumference;
      }
      if (config.num_cylinders !== undefined) {
        document.getElementById('num-cylinders').value = config.num_cylinders;
      }
    })
    .catch(error => {
      console.error('Failed to load configuration:', error);
    });
});
