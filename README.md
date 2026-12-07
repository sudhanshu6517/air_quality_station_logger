# Air Quality Station Logger & AQI Reporter

A C++ application for monitoring air quality using various sensors, calculating Air Quality Index (AQI) using EPA standards, and logging data for analysis.

## Features

- **Multi-sensor support**: PMS5003/PMS7003, SDS011 (particulate matter), BME680 (temperature, humidity, pressure, VOC)
- **EPA AQI Calculation**: Standard US EPA Air Quality Index for PM2.5, PM10, CO, NO2, O3
- **Data Logging**: Daily CSV files with timestamps and all sensor readings
- **Export**: CSV and JSON export for historical data analysis
- **Real-time Display**: Console output with color-coded AQI categories
- **Configurable**: Command-line options for devices, intervals, and log directories

## Hardware Requirements

| Sensor | Measures | Interface | Example Device |
|--------|----------|-----------|----------------|
| PMS5003 | PM1.0, PM2.5, PM10 | UART (9600 baud) | Plantower PMS5003 |
| SDS011 | PM2.5, PM10 | UART (9600 baud) | Nova Fitness SDS011 |
| BME680 | Temp, Humidity, Pressure, Gas | I2C | Bosch BME680 |

## Building

### Linux/macOS
```bash
mkdir build && cd build
cmake ..
make
```

### Windows (MSVC)
```bash
mkdir build && cd build
cmake ..
cmake --build . --config Release
```

## Usage

```bash
# Run with default settings
./air_quality_station

# Specify custom devices
./air_quality_station --pm-device /dev/ttyUSB0 --env-device /dev/i2c-1

# Change reading interval (seconds)
./air_quality_station --interval 60

# Export all data to CSV and exit
./air_quality_station --export-csv air_quality_export.csv

# Custom log directory
./air_quality_station --log-dir /var/log/air_quality
```

## Output

### Console Output
```
=== Air Quality Reading ===
Timestamp: 1701234567
Sensor: PMS5003 (/dev/ttyUSB0)
PM1.0: 12.5 μg/m³
PM2.5: 35.2 μg/m³
PM10:  42.8 μg/m³
Temp:  22.1 °C
Humid: 45.3 %
CO:    0.000 ppm
NO2:   0.000 ppm
O3:    0.000 ppm
Pressure: 1013 hPa
---------------------------
AQI: 87 (Moderate)
Dominant: PM2.5
Health: Air quality is acceptable. However, there may be a risk for some people...
Color: #FFFF00
```

### CSV Log Format
```csv
timestamp,sensor_id,sensor_type,pm1.0,pm2.5,pm10,temperature,humidity,co,no2,o3,pressure,aqi,category,dominant_pollutant
2023-11-29 10:30:00,/dev/ttyUSB0,PMS5003,12.5,35.2,42.8,22.1,45.3,0.000,0.000,0.000,1013,87,Moderate,PM2.5
```

## AQI Categories (EPA Standard)

| AQI Range | Category | Color | Health Implication |
|-----------|----------|-------|-------------------|
| 0-50 | Good | 🟢 Green | Satisfactory, little/no risk |
| 51-100 | Moderate | 🟡 Yellow | Acceptable, risk for sensitive people |
| 101-150 | Unhealthy for Sensitive Groups | 🟠 Orange | Sensitive groups may experience effects |
| 151-200 | Unhealthy | 🔴 Red | Everyone may experience effects |
| 201-300 | Very Unhealthy | 🟣 Purple | Health alert: serious effects |
| 301-500 | Hazardous | 🟤 Maroon | Emergency conditions |

## Project Structure

```
air_quality_station_logger/
├── CMakeLists.txt          # Build configuration
├── README.md               # This file
├── include/
│   ├── sensor.h            # Sensor interface and implementations
│   ├── aqi_calculator.h    # AQI calculation logic
│   └── data_logger.h       # Data logging and export
├── src/
│   ├── main.cpp            # Main application
│   ├── sensor.cpp          # Sensor implementations
│   ├── aqi_calculator.cpp  # AQI calculations
│   └── data_logger.cpp     # Logging implementation
└── data/                   # Log files (created at runtime)
```

## Extending

### Adding a New Sensor
1. Create a new class inheriting from `SensorInterface` in `include/sensor.h`
2. Implement the `read()` method in `src/sensor.cpp`
3. Register the sensor in `main.cpp`

### Adding a New Pollutant to AQI
1. Add breakpoints to `AqiCalculator::init_breakpoints()`
2. Add calculation in `AqiCalculator::calculate_aqi()`

## License

MIT License - feel free to use and modify.

## References

- [EPA AQI Technical Assistance Document](https://www.airnow.gov/sites/default/files/2020-05/aqi-technical-assistance-document-sept2018.pdf)
- [Plantower PMS5003 Datasheet](https://www.plantower.com/)
- [Nova Fitness SDS011 Datasheet](http://www.novafitness.com/)
- [Bosch BME680 Datasheet](https://www.bosch-sensortec.com/)