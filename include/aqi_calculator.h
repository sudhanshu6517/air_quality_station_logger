#ifndef AQI_CALCULATOR_H
#define AQI_CALCULATOR_H

#include "sensor.h"
#include <string>
#include <vector>

struct AqiResult {
    int aqi;
    std::string category;
    std::string color;
    std::string health_implication;
    std::string dominant_pollutant;
};

class AqiCalculator {
public:
    AqiCalculator();
    AqiResult calculate_aqi(const SensorReading& reading) const;

private:
    std::vector<AqiBreakpoint> pm25_breakpoints_;
    std::vector<AqiBreakpoint> pm10_breakpoints_;
    std::vector<AqiBreakpoint> co_breakpoints_;
    std::vector<AqiBreakpoint> no2_breakpoints_;
    std::vector<AqiBreakpoint> o3_breakpoints_;

    int calculate_pollutant_aqi(float concentration,
                                const std::vector<AqiBreakpoint>& breakpoints) const;
    static std::string get_category(int aqi);
    static std::string get_color(int aqi);
    static std::string get_health_implication(int aqi);
};

#endif // AQI_CALCULATOR_H
