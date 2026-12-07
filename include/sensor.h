#ifndef SENSOR_H
#define SENSOR_H

#include <string>
#include <cstdint>

struct SensorReading {
    std::string sensor_id;
    std::string sensor_type;
    float pm10_std;      // PM1.0 concentration (μg/m³)
    float pm25_std;      // PM2.5 concentration (μg/m³)
    float pm100_std;     // PM10 concentration (μg/m³)
    float temperature;   // Temperature (°C)
    float humidity;      // Relative humidity (%)
    float co_conc;       // CO concentration (ppm)
    float no2_conc;      // NO2 concentration (ppm)
    float o3_conc;       // O3 concentration (ppm)
    int16_t pressure;    // Atmospheric pressure (hPa)
    uint32_t timestamp;  // Reading timestamp
};

struct AqiBreakpoint {
    float bp_low;      // Breakpoint concentration low
    float bp_high;     // Breakpoint concentration high
    int aqi_low;       // AQI breakpoint low
    int aqi_high;      // AQI breakpoint high
};

class SensorInterface {
public:
    virtual ~SensorInterface() = default;
    virtual bool read(SensorReading& reading) = 0;
    virtual std::string get_type() const = 0;
    virtual std::string get_id() const = 0;
};

class Pms5003 : public SensorInterface {
public:
    Pms5003(const std::string& device_path);
    bool read(SensorReading& reading) override;
    std::string get_type() const override { return "PMS5003"; }
    std::string get_id() const override { return device_path_; }

private:
    std::string device_path_;
};

class Sds011 : public SensorInterface {
public:
    Sds011(const std::string& device_path);
    bool read(SensorReading& reading) override;
    std::string get_type() const override { return "SDS011"; }
    std::string get_id() const override { return device_path_; }

private:
    std::string device_path_;
};

class Bme680 : public SensorInterface {
public:
    Bme680(const std::string& i2c_path = "/dev/i2c-1");
    bool read(SensorReading& reading) override;
    std::string get_type() const override { return "BME680"; }
    std::string get_id() const override { return i2c_path_; }

private:
    std::string i2c_path_;
};

#endif // SENSOR_H