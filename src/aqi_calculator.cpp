#include "aqi_calculator.h"
#include <algorithm>
#include <cmath>
#include <utility>

static AqiBreakpoint bp(float low, float high, int aqi_low, int aqi_high) {
    return {low, high, aqi_low, aqi_high};
}

AqiCalculator::AqiCalculator() {
    pm25_breakpoints_ = {
        bp(0.0f, 12.0f, 0, 50), bp(12.1f, 35.4f, 51, 100),
        bp(35.5f, 55.4f, 101, 150), bp(55.5f, 150.4f, 151, 200),
        bp(150.5f, 250.4f, 201, 300), bp(250.5f, 350.4f, 301, 400),
        bp(350.5f, 500.4f, 401, 500)
    };
    pm10_breakpoints_ = {
        bp(0.0f, 54.0f, 0, 50), bp(55.0f, 154.0f, 51, 100),
        bp(155.0f, 254.0f, 101, 150), bp(255.0f, 354.0f, 151, 200),
        bp(355.0f, 424.0f, 201, 300), bp(425.0f, 504.0f, 301, 400),
        bp(505.0f, 604.0f, 401, 500)
    };
    co_breakpoints_ = {
        bp(0.0f, 4.4f, 0, 50), bp(4.5f, 9.4f, 51, 100),
        bp(9.5f, 12.4f, 101, 150), bp(12.5f, 15.4f, 151, 200),
        bp(15.5f, 30.4f, 201, 300), bp(30.5f, 40.4f, 301, 400),
        bp(40.5f, 50.4f, 401, 500)
    };
    no2_breakpoints_ = {
        bp(0.0f, 53.0f, 0, 50), bp(54.0f, 100.0f, 51, 100),
        bp(101.0f, 360.0f, 101, 150), bp(361.0f, 649.0f, 151, 200),
        bp(650.0f, 1249.0f, 201, 300), bp(1250.0f, 1649.0f, 301, 400),
        bp(1650.0f, 2049.0f, 401, 500)
    };
    o3_breakpoints_ = {
        bp(0.0f, 54.0f, 0, 50), bp(55.0f, 70.0f, 51, 100),
        bp(71.0f, 85.0f, 101, 150), bp(86.0f, 105.0f, 151, 200),
        bp(106.0f, 200.0f, 201, 300)
    };
}

int AqiCalculator::calculate_pollutant_aqi(
    float concentration,
    const std::vector<AqiBreakpoint>& breakpoints) const {
    for (const auto& bp : breakpoints) {
        if (concentration >= bp.bp_low && concentration <= bp.bp_high) {
            float aqi = (static_cast<float>(bp.aqi_high - bp.aqi_low) /
                         (bp.bp_high - bp.bp_low)) *
                        (concentration - bp.bp_low) +
                        bp.aqi_low;
            return static_cast<int>(std::round(aqi));
        }
    }
    if (concentration > breakpoints.back().bp_high) {
        return 500;
    }
    return 0;
}

std::string AqiCalculator::get_category(int aqi) {
    if (aqi <= 50) return "Good";
    if (aqi <= 100) return "Moderate";
    if (aqi <= 150) return "Unhealthy for Sensitive Groups";
    if (aqi <= 200) return "Unhealthy";
    if (aqi <= 300) return "Very Unhealthy";
    return "Hazardous";
}

std::string AqiCalculator::get_color(int aqi) {
    if (aqi <= 50) return "#00E400";
    if (aqi <= 100) return "#FFFF00";
    if (aqi <= 150) return "#FF7E00";
    if (aqi <= 200) return "#FF0000";
    if (aqi <= 300) return "#8F3F97";
    return "#7E0023";
}

std::string AqiCalculator::get_health_implication(int aqi) {
    if (aqi <= 50) return "Air quality is satisfactory, and air pollution poses little or no risk.";
    if (aqi <= 100) return "Air quality is acceptable. However, there may be a risk for some people, particularly those who are unusually sensitive to air pollution.";
    if (aqi <= 150) return "Members of sensitive groups may experience health effects. The general public is less likely to be affected.";
    if (aqi <= 200) return "Everyone may begin to experience health effects; members of sensitive groups may experience more serious health effects.";
    if (aqi <= 300) return "Health alert: everyone may experience more serious health effects.";
    return "Health warnings of emergency conditions. The entire population is more likely to be affected.";
}

AqiResult AqiCalculator::calculate_aqi(const SensorReading& reading) const {
    int pm25 = calculate_pollutant_aqi(reading.pm25_std, pm25_breakpoints_);
    int pm10 = calculate_pollutant_aqi(reading.pm100_std, pm10_breakpoints_);
    int co = calculate_pollutant_aqi(reading.co_conc, co_breakpoints_);
    int no2 = calculate_pollutant_aqi(reading.no2_conc * 1000.0f, no2_breakpoints_);
    int o3 = calculate_pollutant_aqi(reading.o3_conc * 1000.0f, o3_breakpoints_);

    std::vector<std::pair<std::string, int>> values = {
        {"PM2.5", pm25}, {"PM10", pm10}, {"CO", co}, {"NO2", no2}, {"O3", o3}
    };
    auto dominant = std::max_element(values.begin(), values.end(),
        [](const auto& left, const auto& right) {
            return left.second < right.second;
        });

    int aqi = dominant->second;
    return {aqi, get_category(aqi), get_color(aqi),
            get_health_implication(aqi), dominant->first};
}
