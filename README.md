# IC Tester Pro v3.1

[![GitHub license](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
[![Arduino](https://img.shields.io/badge/Arduino-Pro%20Mega-00979D?logo=arduino)](https://www.arduino.cc/)
[![Release](https://img.shields.io/badge/release-v3.1-brightgreen)](../../releases/tag/v3.1)

A professional **IC TTL/CMOS Tester** for Arduino Pro Mega with automatic pin count detection, dynamic pin mapping, and comprehensive testing capabilities for 14, 16, 18, and 20-pin DIP integrated circuits.

## 🌟 Key Features

### **Multi-Pin IC Support**
- ✅ **14-pin DIP** (TTL Standard) - 7400 series
- ✅ **16-pin DIP** (CMOS Standard) - 4000 series  
- ✅ **18-pin DIP** (Extended)
- ✅ **20-pin DIP** (Extended CMOS)

### **Smart Detection**
- 🔍 **Automatic Pin Count Detection** - No manual configuration needed
- 🔄 **Dynamic Pin Mapping** - VCC/GND automatically configured
- 📊 **IC Identification** - Identifies IC type and family

### **Comprehensive Testing**
- ✓ **Logic Gates**: AND, OR, NOT, NAND, NOR, XOR
- ✓ **Flip-Flops**: JK, D, SR, T
- ✓ **Decoders**: 3-to-8, 2-to-4, 4-to-10
- ✓ **Multiplexers**: 8-to-1, 16-to-1, 4-to-1

### **Real-Time Monitoring**
- 📈 Voltage Measurement (0-10V)
- ⚡ Current Measurement (-5A to +5A)
- 🌡️ Temperature Estimation
- 💾 Optional SD Card Logging

## 📦 Hardware Required

| Component | Quantity | Notes |
|-----------|----------|-------|
| Arduino Pro Mega 2560 | 1 | Main controller |
| LCD 16x2 I2C | 1 | User interface |
| ZIF Socket 20-pin DIP | 1 | IC insertion socket |
| Push Button 12mm | 4 | MENU/OK, UP, DOWN, BACK |
| ACS712-5A Sensor | 1 | Current measurement |
| Resistor 10k | 2 | Voltage divider |
| Resistor 4.7k | 2 | I2C pull-up |
| Capacitor 100nF | 5 | Bypass filtering |
| Capacitor 1µF | 3 | Signal filtering |
| Capacitor 1000µF | 1 | Bulk power supply |

See [Hardware List](docs/HARDWARE_LIST.md) for complete component list.

## 🚀 Quick Start

### 1. **Installation**
```bash
# Clone the repository
git clone https://github.com/spektrakomunikasiselamat-pagi/IC-Tester-Pro.git
cd IC-Tester-Pro
