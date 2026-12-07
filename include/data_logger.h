#ifndef DATA_LOGGER_H
#define DATA_LOGGER_H

#include "sensor.h"
#include "aqi_calculator.h"
#include <string>
#include <fstream>
#include <mutex>
#include <vector>

class DataLogger {
public:
    DataLogger(const std::string& log_dir = "data");
    ~DataLogger();

    // Log a sensor reading with AQI
    void log_reading(const SensorReading& reading, const AqiResult& aqi);

    // Export data to CSV
    bool export_csv(const std::string& filename, uint32_t start_time = 0, uint32_t end_time = 0) const;

    // Export data to JSON
    bool export_json(const std::string& filename, uint32_t start_time = 0, uint32_t end_time = 0) const;

    // Get last N readings
    void get_recent_readings(int count, std::vector<SensorReading>& readings, std::vector<AqiResult>& aqi_results) const;

    // Flush buffers
    void flush();

private:
    std::string log_dir_;
    std::ofstream csv_file_;
    std::string current_date_;
    mutable std::mutex log_mutex_;

    void ensure_daily_file();
    std::string get_today_filename() const;
    std::string format_timestamp(uint32_t timestamp) const;
};

#endif // DATA_LOGGER_H