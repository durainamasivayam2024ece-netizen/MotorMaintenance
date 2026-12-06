/**
 * Predictive Maintenance System - Web Dashboard Server
 * Runs on: http://10.39.224.195:3000
 */

const express = require('express');
const bodyParser = require('body-parser');
const cors = require('cors');
const session = require('express-session');
const path = require('path');

const app = express();
const PORT = 3000;

// Middleware
app.use(cors());
app.use(bodyParser.json());
app.use(bodyParser.urlencoded({ extended: true }));
app.use(express.static(path.join(__dirname, 'public')));

// Session configuration
app.use(session({
    secret: 'pms-secret-key-2025',
    resave: false,
    saveUninitialized: false,
    cookie: { maxAge: 3600000 } // 1 hour
}));

// Simple user validation (in production, use database)
const validUser = {
    username: 'admin',
    password: 'admin123'
};

// Sensor data storage
let sensorData = {
    timestamp: Date.now(),
    vibration: 1.02,
    dominant_freq: 25.3,
    temperature: 45.2,
    current: 1.45,
    power: 333.5,
    vibration_alert: false,
    temp_alert: false,
    current_alert: false,
    freq_alert: false,
    fft: Array(31).fill(0).map(() => Math.random() * 0.5),
    frequencies: Array(31).fill(0).map((_, i) => i * 3.125)
};

// History data for trends
let historyData = {
    timestamps: [],
    vibration: [],
    temperature: [],
    current: []
};

// ============= ROUTES =============

// Login page
app.get('/', (req, res) => {
    if (req.session.user) {
        res.redirect('/dashboard');
    } else {
        res.sendFile(path.join(__dirname, 'views', 'login.html'));
    }
});

// Login API
app.post('/api/login', (req, res) => {
    const { username, password } = req.body;
    
    if (username === validUser.username && password === validUser.password) {
        req.session.user = { username: 'admin' };
        res.json({ success: true });
    } else {
        res.status(401).json({ success: false, message: 'Invalid credentials' });
    }
});

// Logout
app.get('/logout', (req, res) => {
    req.session.destroy();
    res.redirect('/');
});

// Dashboard page
app.get('/dashboard', (req, res) => {
    if (!req.session.user) {
        res.redirect('/');
    } else {
        res.sendFile(path.join(__dirname, 'views', 'dashboard.html'));
    }
});

// API endpoint to receive data from ESP32
app.post('/api/data', (req, res) => {
    const data = req.body;
    
    sensorData = {
        ...data,
        timestamp: Date.now()
    };
    
    // Update history (keep last 20 points)
    const now = new Date().toLocaleTimeString();
    historyData.timestamps.push(now);
    historyData.vibration.push(data.vibration);
    historyData.temperature.push(data.temperature);
    historyData.current.push(data.current);
    
    if (historyData.timestamps.length > 20) {
        historyData.timestamps.shift();
        historyData.vibration.shift();
        historyData.temperature.shift();
        historyData.current.shift();
    }
    
    console.log(`📊 Data received: V:${data.vibration.toFixed(2)}g, T:${data.temperature.toFixed(1)}°C, C:${data.current.toFixed(2)}A`);
    
    res.json({ success: true });
});

// API endpoint to get latest sensor data
app.get('/api/data', (req, res) => {
    res.json(sensorData);
});

// API endpoint to get history data
app.get('/api/history', (req, res) => {
    res.json(historyData);
});

// Start server
app.listen(PORT, '0.0.0.0', () => {
    console.log(`\n=================================`);
    console.log(`✅ PMS Dashboard Server Running`);
    console.log(`=================================`);
    console.log(`📍 URL: http://10.39.224.195:${PORT}`);
    console.log(`=================================\n`);
});