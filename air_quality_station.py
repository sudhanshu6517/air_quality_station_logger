#!/usr/bin/env python3
"""
Air Quality Station Logger & AQI Reporter (Python Version)

A standalone air quality monitoring station that:
1. Reads sensor data (PM2.5, PM10, CO, NO2, O3, temperature, humidity)
2. Logs data to CSV files
3. Calculates Air Quality Index (AQI) using EPA standard
4. Generates reports

Works without compilation - just run: python air_quality_station.py
"""

import argparse
import csv
import json
import os
import signal
import sys
import time
from dataclasses import dataclass, asdict
from datetime import datetime
from pathlib import Path
from typing import Optional, List
import threading


@dataclass
class SensorReading:
    """Single sensor reading with all measurements."""
    sensor_id: str
    sensor_type: str
    pm10_std: float       # PM1.0 (ug/m3)
    pm25_std: float       # PM2.5 (ug/m3)
    pm100_std: float      # PM10 (ug/m3)
    temperature: float    # C
    humidity: float       # %RH
    co_conc: float        # CO (ppm)
    no2_conc: float       # NO2 (ppm)
    o3_conc: float        # O3 (ppm)
    pressure: float       # hPa
    timestamp: int        # Unix epoch


@dataclass
class AqiBreakpoint:
    """AQI breakpoint for piecewise linear interpolation."""
    bp_low: float
    bp_high: float
    aqi_low: int
    aqi_high: int


@dataclass
class AqiResult:
    """AQI calculation result."""
    aqi: int
    category: str
    color: str
    health_implication: str
    dominant_pollutant: str


class AqiCalculator:
    """EPA-standard AQI calculator using piecewise linear interpolation."""

    def __init__(self):
        # EPA PM2.5 breakpoints (ug/m3, 24-hour average)
        self.pm25_breakpoints = [
            AqiBreakpoint(0.0, 12.0, 0, 50),
            AqiBreakpoint(12.1, 35.4, 51, 100),
            AqiBreakpoint(35.5, 55.4, 101, 150),
            AqiBreakpoint(55.5, 150.4, 151, 200),
            AqiBreakpoint(150.5, 250.4, 201, 300),
            AqiBreakpoint(250.5, 350.4, 301, 400),
            AqiBreakpoint(350.5, 500.4, 401, 500),
        ]

        # EPA PM10 breakpoints (ug/m3, 24-hour average)
        self.pm10_breakpoints = [
            AqiBreakpoint(0.0, 54.0, 0, 50),
            AqiBreakpoint(55.0, 154.0, 51, 100),
            AqiBreakpoint(155.0, 254.0, 101, 150),
            AqiBreakpoint(255.0, 354.0, 151, 200),
            AqiBreakpoint(355.0, 424.0, 201, 300),
            AqiBreakpoint(425.0, 504.0, 301, 400),
            AqiBreakpoint(505.0, 604.0, 401, 500),
        ]

        # EPA CO breakpoints (ppm, 8-hour average)
        self.co_breakpoints = [
            AqiBreakpoint(0.0, 4.4, 0, 50),
            AqiBreakpoint(4.5, 9.4, 51, 100),
            AqiBreakpoint(9.5, 12.4, 101, 150),
            AqiBreakpoint(12.5, 15.4, 151, 200),
            AqiBreakpoint(15.5, 30.4, 201, 300),
            AqiBreakpoint(30.5, 40.4, 301, 400),
            AqiBreakpoint(40.5, 50.4, 401, 500),
        ]

        # EPA NO2 breakpoints (ppb, 1-hour average)
        self.no2_breakpoints = [
            AqiBreakpoint(0.0, 53.0, 0, 50),
            AqiBreakpoint(54.0, 100.0, 51, 100),
            AqiBreakpoint(101.0, 360.0, 101, 150),
            AqiBreakpoint(361.0, 649.0, 151, 200),
            AqiBreakpoint(650.0, 1249.0, 201, 300),
            AqiBreakpoint(1250.0, 1649.0, 301, 400),
            AqiBreakpoint(1650.0, 2049.0, 401, 500),
        ]

        # EPA O3 breakpoints (ppb, 8-hour average)
        self.o3_breakpoints = [
            AqiBreakpoint(0.0, 54.0, 0, 50),
            AqiBreakpoint(55.0, 70.0, 51, 100),
            AqiBreakpoint(71.0, 85.0, 101, 150),
            AqiBreakpoint(86.0, 105.0, 151, 200),
            AqiBreakpoint(106.0, 200.0, 201, 300),
        ]

    def calculate_pollutant_aqi(self, concentration: float, breakpoints: List[AqiBreakpoint]) -> int:
        """Calculate AQI for a single pollutant using piecewise linear interpolation."""
        for bp in breakpoints:
            if bp.bp_low <= concentration <= bp.bp_high:
                aqi = ((bp.aqi_high - bp.aqi_low) / (bp.bp_high - bp.bp_low)) * \
                      (concentration - bp.bp_low) + bp.aqi_low
                return int(round(aqi))

        # Above highest breakpoint
        if concentration > breakpoints[-1].bp_high:
            return 500
        return 0

    def calculate_aqi(self, reading: SensorReading) -> AqiResult:
        """Calculate overall AQI from sensor reading (EPA standard)."""
        # Calculate AQI for each pollutant
        pm25_aqi = self.calculate_pollutant_aqi(reading.pm25_std, self.pm25_breakpoints)
        pm10_aqi = self.calculate_pollutant_aqi(reading.pm100_std, self.pm10_breakpoints)
        co_aqi = self.calculate_pollutant_aqi(reading.co_conc, self.co_breakpoints)
        no2_aqi = self.calculate_pollutant_aqi(reading.no2_conc * 1000.0, self.no2_breakpoints)  # ppm -> ppb
        o3_aqi = self.calculate_pollutant_aqi(reading.o3_conc * 1000.0, self.o3_breakpoints)    # ppm -> ppb

        # Overall AQI is the maximum
        aqi_values = {
            "PM2.5": pm25_aqi,
            "PM10": pm10_aqi,
            "CO": co_aqi,
            "NO2": no2_aqi,
            "O3": o3_aqi,
        }

        dominant = max(aqi_values, key=aqi_values.get)
        aqi = aqi_values[dominant]

        return AqiResult(
            aqi=aqi,
            category=self.get_category(aqi),
            color=self.get_color(aqi),
            health_implication=self.get_health_implication(aqi),
            dominant_pollutant=dominant
        )

    @staticmethod
    def get_category(aqi: int) -> str:
        if aqi <= 50: return "Good"
        if aqi <= 100: return "Moderate"
        if aqi <= 150: return "Unhealthy for Sensitive Groups"
        if aqi <= 200: return "Unhealthy"
        if aqi <= 300: return "Very Unhealthy"
        return "Hazardous"

    @staticmethod
    def get_color(aqi: int) -> str:
        if aqi <= 50: return "#00E400"      # Green
        if aqi <= 100: return "#FFFF00"     # Yellow
        if aqi <= 150: return "#FF7E00"     # Orange
        if aqi <= 200: return "#FF0000"     # Red
        if aqi <= 300: return "#8F3F97"     # Purple
        return "#7E0023"                    # Maroon

    @staticmethod
    def get_health_implication(aqi: int) -> str:
        if aqi <= 50: return "Air quality is satisfactory, and air pollution poses little or no risk."
        if aqi <= 100: return "Air quality is acceptable. However, there may be a risk for some people, particularly those who are unusually sensitive to air pollution."
        if aqi <= 150: return "Members of sensitive groups may experience health effects. The general public is less likely to be affected."
        if aqi <= 200: return "Everyone may begin to experience health effects; members of sensitive groups may experience more serious health effects."
        if aqi <= 300: return "Health alert: everyone may experience more serious health effects."
        return "Health warnings of emergency conditions. The entire population is more likely to be affected."


class SensorSimulator:
    """Simulates sensor readings for testing without hardware."""

    SENSORS = {
        "pms5003": {
            "type": "PMS5003",
            "pm10_std": (8.0, 25.0),
            "pm25_std": (15.0, 60.0),
            "pm100_std": (20.0, 80.0),
            "temperature": (18.0, 28.0),
            "humidity": (35.0, 65.0),
            "co_conc": (0.0, 0.0),
            "no2_conc": (0.0, 0.0),
            "o3_conc": (0.0, 0.0),
            "pressure": (1000.0, 1025.0),
        },
        "sds011": {
            "type": "SDS011",
            "pm10_std": (10.0, 30.0),
            "pm25_std": (20.0, 70.0),
            "pm100_std": (25.0, 90.0),
            "temperature": (18.0, 28.0),
            "humidity": (35.0, 65.0),
            "co_conc": (0.0, 0.0),
            "no2_conc": (0.0, 0.0),
            "o3_conc": (0.0, 0.0),
            "pressure": (1000.0, 1025.0),
        },
        "bme680": {
            "type": "BME680",
            "pm10_std": (0.0, 0.0),
            "pm25_std": (0.0, 0.0),
            "pm100_std": (0.0, 0.0),
            "temperature": (18.0, 28.0),
            "humidity": (35.0, 65.0),
            "co_conc": (0.1, 2.0),
            "no2_conc": (0.01, 0.05),
            "o3_conc": (0.01, 0.08),
            "pressure": (1000.0, 1025.0),
        },
    }

    def __init__(self, sensor_name: str, device_path: str):
        self.sensor_name = sensor_name
        self.device_path = device_path
        self.config = self.SENSORS.get(sensor_name, self.SENSORS["pms5003"])
        import random
        self.rng = random.Random()
        self.rng.seed(hash(device_path) % (2**32))

    def read(self) -> SensorReading:
        """Generate a simulated reading."""
        def rand_range(lo, hi):
            return self.rng.uniform(lo, hi)

        return SensorReading(
            sensor_id=self.device_path,
            sensor_type=self.config["type"],
            pm10_std=rand_range(*self.config["pm10_std"]),
            pm25_std=rand_range(*self.config["pm25_std"]),
            pm100_std=rand_range(*self.config["pm100_std"]),
            temperature=rand_range(*self.config["temperature"]),
            humidity=rand_range(*self.config["humidity"]),
            co_conc=rand_range(*self.config["co_conc"]),
            no2_conc=rand_range(*self.config["no2_conc"]),
            o3_conc=rand_range(*self.config["o3_conc"]),
            pressure=rand_range(*self.config["pressure"]),
            timestamp=int(time.time())
        )


class DataLogger:
    """Logs sensor readings with AQI to daily CSV files."""

    def __init__(self, log_dir: str = "data"):
        self.log_dir = Path(log_dir)
        self.log_dir.mkdir(parents=True, exist_ok=True)
        self.current_file = None
        self.current_date = None
        self.file_handle = None
        self.lock = threading.Lock()

    def _get_today_filename(self) -> str:
        return f"air_quality_{datetime.now().strftime('%Y-%m-%d')}.csv"

    def _ensure_daily_file(self):
        today = self._get_today_filename()
        if today != self.current_date:
            if self.file_handle:
                self.file_handle.close()

            filepath = self.log_dir / today
            file_exists = filepath.exists()
            self.file_handle = open(filepath, 'a', newline='')
            self.current_file = csv.writer(self.file_handle)

            if not file_exists:
                # Write header
                self.current_file.writerow([
                    "timestamp", "sensor_id", "sensor_type",
                    "pm1.0", "pm2.5", "pm10",
                    "temperature", "humidity",
                    "co", "no2", "o3", "pressure",
                    "aqi", "category", "dominant_pollutant"
                ])
            self.current_date = today

    def log_reading(self, reading: SensorReading, aqi: AqiResult):
        """Log a reading with its AQI result."""
        with self.lock:
            self._ensure_daily_file()

            dt = datetime.fromtimestamp(reading.timestamp)
            self.current_file.writerow([
                dt.strftime('%Y-%m-%d %H:%M:%S'),
                reading.sensor_id,
                reading.sensor_type,
                f"{reading.pm10_std:.1f}",
                f"{reading.pm25_std:.1f}",
                f"{reading.pm100_std:.1f}",
                f"{reading.temperature:.1f}",
                f"{reading.humidity:.1f}",
                f"{reading.co_conc:.3f}",
                f"{reading.no2_conc:.3f}",
                f"{reading.o3_conc:.3f}",
                f"{reading.pressure:.1f}",
                aqi.aqi,
                aqi.category,
                aqi.dominant_pollutant
            ])
            self.file_handle.flush()

    def export_csv(self, output_file: str, start_time: int = 0, end_time: int = 0):
        """Export all data to a single CSV file."""
        with open(output_file, 'w', newline='') as out:
            writer = csv.writer(out)
            writer.writerow([
                "timestamp", "sensor_id", "sensor_type",
                "pm1.0", "pm2.5", "pm10",
                "temperature", "humidity",
                "co", "no2", "o3", "pressure",
                "aqi", "category", "dominant_pollutant"
            ])

            for csv_file in sorted(self.log_dir.glob("*.csv")):
                with open(csv_file, 'r') as f:
                    reader = csv.reader(f)
                    next(reader, None)  # Skip header
                    for row in reader:
                        if not row:
                            continue
                        ts = row[0]
                        if start_time or end_time:
                            try:
                                row_ts = int(datetime.strptime(ts, '%Y-%m-%d %H:%M:%S').timestamp())
                                if start_time and row_ts < start_time:
                                    continue
                                if end_time and row_ts > end_time:
                                    continue
                            except:
                                pass
                        writer.writerow(row)
        print(f"Exported to {output_file}")

    def export_json(self, output_file: str):
        """Export all data to JSON."""
        all_data = []
        for csv_file in sorted(self.log_dir.glob("*.csv")):
            with open(csv_file, 'r') as f:
                reader = csv.DictReader(f)
                for row in reader:
                    all_data.append(row)

        with open(output_file, 'w') as f:
            json.dump(all_data, f, indent=2)
        print(f"Exported to {output_file}")

    def close(self):
        if self.file_handle:
            self.file_handle.close()


def print_reading(reading: SensorReading, aqi: AqiResult):
    """Pretty print a reading with AQI."""
    print(f"\n{'='*50}")
    print(f"=== Air Quality Reading ===")
    print(f"{'='*50}")
    dt = datetime.fromtimestamp(reading.timestamp)
    print(f"Time:     {dt.strftime('%Y-%m-%d %H:%M:%S')}")
    print(f"Sensor:   {reading.sensor_type} ({reading.sensor_id})")
    print(f"PM 1.0:   {reading.pm10_std:.1f} ug/m3")
    print(f"PM 2.5:   {reading.pm25_std:.1f} ug/m3")
    print(f"PM 10:    {reading.pm100_std:.1f} ug/m3")
    print(f"Temp:     {reading.temperature:.1f} C")
    print(f"Humid:    {reading.humidity:.1f} %")
    print(f"CO:       {reading.co_conc:.3f} ppm")
    print(f"NO2:      {reading.no2_conc:.3f} ppm")
    print(f"O3:       {reading.o3_conc:.3f} ppm")
    print(f"Pressure: {reading.pressure:.1f} hPa")
    print(f"{'-'*50}")
    print(f"AQI:      {aqi.aqi} ({aqi.category})")
    print(f"Dominant: {aqi.dominant_pollutant}")
    print(f"Health:   {aqi.health_implication}")
    print(f"{'='*50}")


def main():
    parser = argparse.ArgumentParser(
        description="Air Quality Station Logger & AQI Reporter",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  python air_quality_station.py                          # Run with defaults
  python air_quality_station.py --interval 60            # 60 second interval
  python air_quality_station.py --export-csv data.csv    # Export all data and exit
  python air_quality_station.py --sensors pms5003,bme680 # Specific sensors
        """
    )
    parser.add_argument('--interval', type=int, default=30,
                        help='Reading interval in seconds (default: 30)')
    parser.add_argument('--log-dir', default='data',
                        help='Log directory (default: data)')
    parser.add_argument('--sensors', default='pms5003,bme680',
                        help='Comma-separated sensors: pms5003,sds011,bme680 (default: pms5003,bme680)')
    parser.add_argument('--export-csv', metavar='FILE',
                        help='Export all data to CSV and exit')
    parser.add_argument('--export-json', metavar='FILE',
                        help='Export all data to JSON and exit')
    parser.add_argument('--device-pm', default='/dev/ttyUSB0',
                        help='PM sensor device path (default: /dev/ttyUSB0)')
    parser.add_argument('--device-env', default='/dev/i2c-1',
                        help='Environmental sensor device path (default: /dev/i2c-1)')

    args = parser.parse_args()

    # Initialize
    aqi_calc = AqiCalculator()
    logger = DataLogger(args.log_dir)

    # Handle export mode
    if args.export_csv:
        logger.export_csv(args.export_csv)
        return 0
    if args.export_json:
        logger.export_json(args.export_json)
        return 0

    # Parse sensors
    sensor_names = [s.strip() for s in args.sensors.split(',')]
    sensors = []
    for name in sensor_names:
        if name in ('pms5003', 'sds011'):
            sensors.append(SensorSimulator(name, args.device_pm))
        elif name == 'bme680':
            sensors.append(SensorSimulator(name, args.device_env))
        else:
            print(f"Unknown sensor: {name}", file=sys.stderr)
            return 1

    if not sensors:
        print("No valid sensors specified", file=sys.stderr)
        return 1

    # Signal handling
    running = True
    def signal_handler(sig, frame):
        nonlocal running
        running = False
        print("\n\nShutting down...")
    signal.signal(signal.SIGINT, signal_handler)
    signal.signal(signal.SIGTERM, signal_handler)

    # Print startup info
    print(f"""
=== Air Quality Station Logger & AQI Reporter ===
  Sensors:   {', '.join(s.sensor_name for s in sensors)}
  Interval:  {args.interval} seconds
  Log Dir:   {args.log_dir}
  Press Ctrl+C to stop
""")

    # Main loop
    try:
        while running:
            for sensor in sensors:
                reading = sensor.read()
                aqi = aqi_calc.calculate_aqi(reading)
                print_reading(reading, aqi)
                logger.log_reading(reading, aqi)

            # Sleep with early exit check
            for _ in range(args.interval):
                if not running:
                    break
                time.sleep(1)
    finally:
        logger.close()
        print("\nDone.")

    return 0


if __name__ == '__main__':
    sys.exit(main())