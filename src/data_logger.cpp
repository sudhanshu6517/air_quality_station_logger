#include "data_logger.h"
#include <filesystem>
#include <iomanip>
#include <ctime>
#include <chrono>

namespace fs = std::filesystem;

DataLogger::DataLogger(const std::string& log_dir) : log_dir_(log_dir) {
    fs::create_directories(log_dir_);
    ensure_daily_file();
}

DataLogger::~DataLogger() {
    flush();
    if (csv_file_.is_open()) {
        csv_file_.close();
    }
}

void DataLogger::ensure_daily_file() {
    std::string new_date = get_today_filename();
    if (new_date != current_date_) {
        if (csv_file_.is_open()) {
            csv_file_.close();
        }
        csv_file_.open(log_dir_ + "/" + new_date + ".csv", std::ios::app);
        if (csv_file_.is_open() && csv_file_.tellp() == 0) {
            // Write header
            csv_file_ << "timestamp,sensor_id,sensor_type,pm1.0,pm2.5,pm10,temperature,humidity,co,no2,o3,pressure,aqi,category,dominant_pollutant\n";
        }
        current_date_ = new_date;
    }
}

std::string DataLogger::get_today_filename() const {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    std::tm tm = *std::localtime(&time_t);

    std::ostringstream oss;
    oss << "air_quality_"
        << std::put_time(&tm, "%Y-%m-%d");
    return oss.str();
}

std::string DataLogger::format_timestamp(uint32_t timestamp) const {
    std::time_t t = static_cast<std::time_t>(timestamp);
    std::tm tm = *std::localtime(&t);
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

void DataLogger::log_reading(const SensorReading& reading, const AqiResult& aqi) {
    std::lock_guard<std::mutex> lock(log_mutex_);
    ensure_daily_file();

    if (!csv_file_.is_open()) return;

    csv_file_ << format_timestamp(reading.timestamp) << ","
              << reading.sensor_id << ","
              << reading.sensor_type << ","
              << std::fixed << std::setprecision(1) << reading.pm10_std << ","
              << std::fixed << std::setprecision(1) << reading.pm25_std << ","
              << std::fixed << std::setprecision(1) << reading.pm100_std << ","
              << std::fixed << std::setprecision(1) << reading.temperature << ","
              << std::fixed << std::setprecision(1) << reading.humidity << ","
              << std::fixed << std::setprecision(3) << reading.co_conc << ","
              << std::fixed << std::setprecision(3) << reading.no2_conc << ","
              << std::fixed << std::setprecision(3) << reading.o3_conc << ","
              << reading.pressure << ","
              << aqi.aqi << ","
              << aqi.category << ","
              << aqi.dominant_pollutant << "\n";

    csv_file_.flush();
}

bool DataLogger::export_csv(const std::string& filename, uint32_t start_time, uint32_t end_time) const {
    // Combine all daily files into one CSV
    std::ofstream out(filename);
    if (!out.is_open()) return false;

    out << "timestamp,sensor_id,sensor_type,pm1.0,pm2.5,pm10,temperature,humidity,co,no2,o3,pressure,aqi,category,dominant_pollutant\n";

    for (const auto& entry : fs::directory_iterator(log_dir_)) {
        if (entry.path().extension() == ".csv") {
            std::ifstream in(entry.path());
            std::string line;
            bool first = true;
            while (std::getline(in, line)) {
                if (first) { first = false; continue; } // Skip header
                if (!line.empty()) out << line << "\n";
            }
        }
    }
    return true;
}

bool DataLogger::export_json(const std::string& filename, uint32_t start_time, uint32_t end_time) const {
    std::ofstream out(filename);
    if (!out.is_open()) return false;

    out << "[\n";
    bool first = true;

    for (const auto& entry : fs::directory_iterator(log_dir_)) {
        if (entry.path().extension() == ".csv") {
            std::ifstream in(entry.path());
            std::string line;
            bool skip_header = true;
            while (std::getline(in, line)) {
                if (skip_header) { skip_header = false; continue; }
                if (line.empty()) continue;

                // Parse CSV line and write JSON
                // Simplified - in production use a proper CSV parser
                if (!first) out << ",\n";
                first = false;

                // This is a simplified JSON output
                out << "  {\"raw\": \"" << line << "\"}";
            }
        }
    }
    out << "\n]\n";
    return true;
}

void DataLogger::get_recent_readings(int count, std::vector<SensorReading>& readings, std::vector<AqiResult>& aqi_results) const {
    // Simplified - would read from CSV files in reverse order
    (void)count;
    (void)readings;
    (void)aqi_results;
}

void DataLogger::flush() {
    std::lock_guard<std::mutex> lock(log_mutex_);
    if (csv_file_.is_open()) {
        csv_file_.flush();
    }
}