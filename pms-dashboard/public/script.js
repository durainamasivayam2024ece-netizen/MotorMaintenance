// Dashboard JavaScript

let fftChart, vibrationTrendChart;
let vibrationGauge, temperatureGauge, currentGauge;
let gaugeInitialized = false;

// Initialize gauges and charts when page loads
document.addEventListener('DOMContentLoaded', () => {
    // Load gauge library dynamically if not available
    if (typeof Gauge === 'undefined') {
        loadGaugeLibrary();
    } else {
        initGauges();
    }
    initCharts();
    fetchData();
    setInterval(fetchData, 2000);
});

function loadGaugeLibrary() {
    const script = document.createElement('script');
    script.src = 'https://cdn.jsdelivr.net/npm/gaugeJS/dist/gauge.min.js';
    script.onload = () => {
        setTimeout(initGauges, 500); // Wait a bit for library to initialize
    };
    document.head.appendChild(script);
}

function initGauges() {
    if (gaugeInitialized) return;
    
    try {
        // Vibration Gauge (0-2g range)
        const vibrationTarget = document.getElementById('vibrationGauge');
        if (!vibrationTarget) return;
        
        vibrationGauge = new Gauge(vibrationTarget).setOptions({
            angle: 0.15, // The span of the gauge arc
            lineWidth: 0.44, // Line thickness
            radiusScale: 1, // Relative radius
            pointer: {
                length: 0.6, // Relative to gauge radius
                strokeWidth: 0.035, // The thickness
                color: '#000000' // Pointer color
            },
            limitMax: true, // If false, max value increases automatically
            limitMin: true, // If false, min value decreases automatically
            colorStart: '#6FADCF', // Colors
            colorStop: '#8FC0DA', // Just experiment with them
            strokeColor: '#E0E0E0', // To see which ones work best for you
            generateGradient: true,
            highDpiSupport: true, // High resolution support
            staticZones: [
                {strokeStyle: "#F03E3E", min: 1.1, max: 2, name: "Danger"}, // Red
                {strokeStyle: "#FFDD00", min: 0.9, max: 1.1, name: "Warning"}, // Yellow
                {strokeStyle: "#30B32D", min: 0, max: 0.9, name: "Normal"} // Green
            ],
            staticLabels: {
                font: "12px 'Segoe UI'", // What font?
                labels: [0, 0.5, 1, 1.5, 2], // What labels to display
                color: "#000000", // Font color
                fractionDigits: 1 // Precision of displayed numbers
            }
        });
        vibrationGauge.maxValue = 2;
        vibrationGauge.setMinValue(0);
        vibrationGauge.set(0); // Initial value

        // Temperature Gauge (0-100°C range)
        const tempTarget = document.getElementById('temperatureGauge');
        temperatureGauge = new Gauge(tempTarget).setOptions({
            angle: 0.15,
            lineWidth: 0.44,
            radiusScale: 1,
            pointer: {
                length: 0.6,
                strokeWidth: 0.035,
                color: '#000000'
            },
            limitMax: true,
            limitMin: true,
            colorStart: '#6FADCF',
            colorStop: '#8FC0DA',
            strokeColor: '#E0E0E0',
            generateGradient: true,
            highDpiSupport: true,
            staticZones: [
                {strokeStyle: "#F03E3E", min: 50, max: 100, name: "Danger"},
                {strokeStyle: "#FFDD00", min: 40, max: 50, name: "Warning"},
                {strokeStyle: "#30B32D", min: 0, max: 40, name: "Normal"}
            ],
            staticLabels: {
                font: "12px 'Segoe UI'",
                labels: [0, 20, 40, 60, 80, 100],
                color: "#000000",
                fractionDigits: 0
            }
        });
        temperatureGauge.maxValue = 100;
        temperatureGauge.setMinValue(0);
        temperatureGauge.set(0);

        // Current Gauge (0-5A range)
        const currentTarget = document.getElementById('currentGauge');
        currentGauge = new Gauge(currentTarget).setOptions({
            angle: 0.15,
            lineWidth: 0.44,
            radiusScale: 1,
            pointer: {
                length: 0.6,
                strokeWidth: 0.035,
                color: '#000000'
            },
            limitMax: true,
            limitMin: true,
            colorStart: '#6FADCF',
            colorStop: '#8FC0DA',
            strokeColor: '#E0E0E0',
            generateGradient: true,
            highDpiSupport: true,
            staticZones: [
                {strokeStyle: "#F03E3E", min: 2, max: 5, name: "Danger"},
                {strokeStyle: "#FFDD00", min: 1.5, max: 2, name: "Warning"},
                {strokeStyle: "#30B32D", min: 0, max: 1.5, name: "Normal"}
            ],
            staticLabels: {
                font: "12px 'Segoe UI'",
                labels: [0, 1, 2, 3, 4, 5],
                color: "#000000",
                fractionDigits: 1
            }
        });
        currentGauge.maxValue = 5;
        currentGauge.setMinValue(0);
        currentGauge.set(0);
        
        gaugeInitialized = true;
        console.log('Gauges initialized successfully');
    } catch (error) {
        console.error('Error initializing gauges:', error);
        setTimeout(initGauges, 1000); // Retry after 1 second
    }
}

function initCharts() {
    // FFT Chart (Frequency Spectrum)
    const fftCtx = document.getElementById('fftChart').getContext('2d');
    fftChart = new Chart(fftCtx, {
        type: 'bar',
        data: {
            labels: [],
            datasets: [{
                label: 'Magnitude (g)',
                data: [],
                backgroundColor: 'rgba(33, 150, 243, 0.7)',
                borderColor: 'rgb(25, 118, 210)',
                borderWidth: 1,
                borderRadius: 4
            }]
        },
        options: {
            responsive: true,
            maintainAspectRatio: false,
            plugins: {
                legend: { display: false },
                tooltip: { 
                    mode: 'index',
                    intersect: false,
                    backgroundColor: '#2c3e50',
                    titleColor: '#fff',
                    bodyColor: '#fff'
                }
            },
            scales: {
                y: { 
                    beginAtZero: true,
                    title: { 
                        display: true, 
                        text: 'Magnitude (g)',
                        color: '#666',
                        font: { size: 12 }
                    },
                    grid: { color: 'rgba(0,0,0,0.05)' }
                },
                x: {
                    title: { 
                        display: true, 
                        text: 'Frequency (Hz)',
                        color: '#666',
                        font: { size: 12 }
                    },
                    grid: { display: false }
                }
            }
        }
    });
    
    // Vibration Trend Chart (Mini)
    const trendCtx = document.getElementById('vibrationTrendChart').getContext('2d');
    vibrationTrendChart = new Chart(trendCtx, {
        type: 'line',
        data: {
            labels: [],
            datasets: [{
                data: [],
                borderColor: '#2196F3',
                backgroundColor: 'rgba(33, 150, 243, 0.1)',
                tension: 0.4,
                pointRadius: 2,
                borderWidth: 2,
                fill: true
            }]
        },
        options: {
            responsive: true,
            maintainAspectRatio: false,
            plugins: { legend: { display: false } },
            scales: {
                x: { display: false },
                y: { display: false }
            },
            elements: { line: { tension: 0.4 } }
        }
    });
}

async function fetchData() {
    try {
        const response = await fetch('/api/data');
        if (!response.ok) throw new Error('Network response was not ok');
        const data = await response.json();
        
        const historyResponse = await fetch('/api/history');
        const history = await historyResponse.json();
        
        updateUI(data, history);
        updateConnectionStatus(true);
    } catch (error) {
        console.error('Error fetching data:', error);
        updateConnectionStatus(false);
    }
}

function updateUI(data, history) {
    // Update gauges if initialized
    if (gaugeInitialized) {
        try {
            vibrationGauge.set(Math.min(data.vibration, 2));
            temperatureGauge.set(Math.min(data.temperature, 100));
            currentGauge.set(Math.min(data.current, 5));
        } catch (error) {
            console.error('Error updating gauges:', error);
        }
    }
    
    // Update gauge value displays
    document.getElementById('vibrationValue').textContent = data.vibration.toFixed(2) + ' g';
    document.getElementById('temperatureValue').textContent = data.temperature.toFixed(1) + ' °C';
    document.getElementById('currentValue').textContent = data.current.toFixed(2) + ' A';
    
    // Update alert badges
    const vibrationAlert = document.querySelector('.vibration-alert');
    const tempAlert = document.querySelector('.temp-alert');
    const currentAlert = document.querySelector('.current-alert');
    const freqAlert = document.querySelector('.freq-alert');
    
    if (vibrationAlert) vibrationAlert.classList.toggle('d-none', !data.vibration_alert);
    if (tempAlert) tempAlert.classList.toggle('d-none', !data.temp_alert);
    if (currentAlert) currentAlert.classList.toggle('d-none', !data.current_alert);
    if (freqAlert) freqAlert.classList.toggle('d-none', !data.freq_alert);
    
    // Update card styles
    document.getElementById('vibrationCard').classList.toggle('alert-card', data.vibration_alert);
    document.getElementById('tempCard').classList.toggle('alert-card', data.temp_alert);
    document.getElementById('currentCard').classList.toggle('alert-card', data.current_alert);
    
    // Update FFT chart
    if (data.frequencies && data.fft && fftChart) {
        fftChart.data.labels = data.frequencies.map(f => f.toFixed(1));
        fftChart.data.datasets[0].data = data.fft;
        fftChart.update();
    }
    
    // Update trend chart
    if (history.timestamps && history.timestamps.length > 0 && vibrationTrendChart) {
        vibrationTrendChart.data.labels = history.timestamps;
        vibrationTrendChart.data.datasets[0].data = history.vibration;
        vibrationTrendChart.update();
    }
    
    // Update alerts list
    updateAlertList(data);
}

function updateAlertList(data) {
    const alertList = document.getElementById('alertList');
    if (!alertList) return;
    
    const alerts = [];
    
    if (data.vibration_alert) {
        alerts.push(`<div class="alert-item alert-item-danger">
            <i class="bi bi-exclamation-triangle-fill me-2"></i>
            Abnormal vibration: ${data.vibration.toFixed(2)}g
        </div>`);
    }
    
    if (data.freq_alert) {
        alerts.push(`<div class="alert-item alert-item-warning">
            <i class="bi bi-gear-fill me-2"></i>
            Bearing fault possible at ${data.dominant_freq.toFixed(1)}Hz
        </div>`);
    }
    
    if (data.temp_alert) {
        alerts.push(`<div class="alert-item alert-item-danger">
            <i class="bi bi-thermometer-half me-2"></i>
            High temperature: ${data.temperature.toFixed(1)}°C
        </div>`);
    }
    
    if (data.current_alert) {
        alerts.push(`<div class="alert-item alert-item-danger">
            <i class="bi bi-lightning-fill me-2"></i>
            High current: ${data.current.toFixed(2)}A
        </div>`);
    }
    
    if (alerts.length === 0) {
        alertList.innerHTML = '<div class="alert-item-info"><i class="bi bi-check-circle me-2"></i>No active alerts</div>';
    } else {
        alertList.innerHTML = alerts.join('');
    }
}

function updateConnectionStatus(connected) {
    const dot = document.getElementById('connectionDot');
    const text = document.getElementById('connectionText');
    
    if (!dot || !text) return;
    
    if (connected) {
        dot.className = 'status-dot connected';
        text.innerHTML = '<i class="bi bi-wifi me-1"></i>ESP32: Connected';
        text.style.color = '#4CAF50';
    } else {
        dot.className = 'status-dot disconnected';
        text.innerHTML = '<i class="bi bi-wifi-off me-1"></i>ESP32: Disconnected';
        text.style.color = '#f44336';
    }
}

function logout() {
    window.location.href = '/logout';
}