#include "sensor.h"
#include "aqi_calculator.h"
#include "data_logger.h"
#include <iostream>
#include <memory>
#include <vector>
#include <thread>
#include <chrono>
#include <signal.h>
#include <iomanip>

volatile sig_atomic_t running = 1;

void signal_handler(int signal) {
    if (signal == SIGINT || signal == SIGTERM) {
        running = 0;
    }
}

void print_reading(const SensorReading& reading, const AqiResult& aqi) {
    std::cout << "\n=== Air Quality Reading ===" << std::endl;
    std::cout << "Timestamp: " << reading.timestamp << std::endl;
    std::cout << "Sensor: " << reading.sensor_type << " (" << reading.sensor_id << ")" << std::endl;
    std::cout << "PM1.0: " << std::fixed << std::setprecision(1) << reading.pm10_std << " μg/m³" << std::endl;
    std::cout << "PM2.5: " << std::fixed << std::setprecision(1) << reading.pm25_std << " μg/m³" << std::endl;
    std::cout << "PM10:  " << std::fixed << std::setprecision(1) << reading.pm100_std << " μg/m³" << std::endl;
    std::cout << "Temp:  " << std::fixed << std::setprecision(1) << reading.temperature << " °C" << std::endl;
    std::cout << "Humid: " << std::fixed << std::setprecision(1) << reading.humidity << " %" << std::endl;
    std::cout << "CO:    " << std::fixed << std::setprecision(3) << reading.co_conc << " ppm" << std::endl;
    std::cout << "NO2:   " << std::fixed << std::setprecision(3) << reading.no2_conc << " ppm" << std::endl;
    std::cout << "O3:    " << std::fixed << std::setprecision(3) << reading.o3_conc << " ppm" << std::endl;
    std::cout << "Pressure: " << reading.pressure << " hPa" << std::endl;
    std::cout << "---------------------------" << std::endl;
    std::cout << "AQI: " << aqi.aqi << " (" << aqi.category << ")" << std::endl;
    std::cout << "Dominant: " << aqi.dominant_pollutant << std::endl;
    std::cout << "Health: " << aqi.health_implication << std::endl;
    std::cout << "Color: " << aqi.color << std::endl;
}

int main(int argc, char* argv[]) {
    // Parse command line arguments
    std::string pm_sensor_device = "/dev/ttyUSB0";
    std::string env_sensor_device = "/dev/i2c-1";
    int interval_seconds = 30;
    std::string log_dir = "data";
    bool export_csv = false;
    std::string export_file;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--pm-device" && i + 1 < argc) pm_sensor_device = argv[++i];
        else if (arg == "--env-device" && i + 1 < argc) env_sensor_device = argv[++i];
        else if (arg == "--interval" && i + 1 < argc) interval_seconds = std::stoi(argv[++i]);
        else if (arg == "--log-dir" && i + 1 < argc) log_dir = argv[++i];
        else if (arg == "--export-csv" && i + 1 < argc) { export_csv = true; export_file = argv[++i]; }
        else if (arg == "--help") {
            std::cout << "Air Quality Station Logger & AQI Reporter\n";
            std::cout << "Usage: " << argv[0] << " [options]\n";
            std::cout << "Options:\n";
            std::cout << "  --pm-device <path>    PM sensor device (default: /dev/ttyUSB0)\n";
            std::cout << "  --env-device <path>   Environmental sensor device (default: /dev/i2c-1)\n";
            std::cout << "  --interval <seconds>  Reading interval (default: 30)\n";
            std::cout << "  --log-dir <path>      Log directory (default: data)\n";
            std::cout << "  --export-csv <file>   Export all data to CSV and exit\n";
            std::cout << "  --help                Show this help\n";
            return 0;
        }
    }

    // Setup signal handler
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    // Initialize components
    AqiCalculator aqi_calc;
    DataLogger logger(log_dir);

    // Create sensors (in real use, would detect available sensors)
    std::vector<std::unique_ptr<SensorInterface>> sensors;
    sensors.push_back(std::make_unique<Pms5003>(pm_sensor_device));
    sensors.push_back(std::make_unique<Bme680>(env_sensor_device));

    // Handle export mode
    if (export_csv && !export_file.empty()) {
        logger.export_csv(export_file);
        std::cout << "Data exported to " << export_file << std::endl;
        return 0;
    }

    std::cout << "=== Air Quality Station Logger Started ===" << std::endl;
    std::cout << "PM Sensor: " << pm_sensor_device << std::endl;
    std::cout << "Env Sensor: " << env_sensor_device << std::endl;
    std::cout << "Interval: " << interval_seconds << " seconds" << std::endl;
    std::cout << "Log Dir: " << log_dir << std::endl;
    std::cout << "Press Ctrl+C to stop\n" << std::endl;

    // Main reading loop
    SensorReading reading;
    while (running) {
        bool any_read = false;

        for (auto& sensor : sensors) {
            if (sensor->read(reading)) {
                any_read = true;
                AqiResult aqi = aqi_calc.calculate_aqi(reading);
                print_reading(reading, aqi);
                logger.log_reading(reading, aqi);
            }
        }

        if (!any_read) {
            std::cerr << "Warning: No sensor data received" << std::endl;
        }

        // Sleep until next interval
        for (int i = 0; i < interval_seconds && running; ++i) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    }

    std::cout << "\n=== Shutting down ===" << std::endl;
    logger.flush();
    std::cout << "Done." << std::endl;

    return 0;
}