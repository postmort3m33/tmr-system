# ESP32 Triple Modular Redundancy (TMR) Environmental Sensor System

A fault-tolerant environmental monitoring system built on an ESP32 using three BME280 sensors and an ST7735 display. Implements Triple Modular Redundancy with majority voting, sensor health scoring, and lifetime dropout tracking — concepts drawn from real aerospace and safety-critical system design.

![Image](project-image2.png)

---

## Hardware

| Component | Details |
|-----------|---------|
| Microcontroller | ESP32 (38-pin) |
| Display | ST7735 1.8" TFT (160x128) |
| Sensors | 3x Bosch BME280 (Temperature, Pressure, Humidity) |
| Protocol | I2C (dual bus) |

---

## How It Works

### 1. Communication Layer Health Check

Every loop, before reading any data, the system probes each sensor's I2C address using `Wire.beginTransmission()` / `Wire.endTransmission()`. This returns:

- `0` — Device present and acknowledged
- `2` — NACK, no device responding

This is the ground truth for sensor presence. Data is never read from a sensor that isn't responding. Critically, this approach detects failure at the **hardware communication layer** rather than trying to validate sensor readings by value, which would be unreliable — extreme readings could be real.

### 2. Majority Voting

All three sensors measure temperature. The system computes pairwise differences between every combination:

- S1 vs S2
- S2 vs S3
- S1 vs S3

If two sensors agree within a configurable tolerance, both are flagged as in-tolerance. The final trusted temperature is the average of all in-tolerance sensors.

### 3. Sensor Health Scoring

Each sensor accumulates two independent metrics:

**Voting Score** — how often has this sensor been part of the majority since last reconnect?
```
votingScore = (s1StateCounter / totalS1Readings) * 100.0
```

**Dropout Penalty** — permanent exponential decay applied once per dropout event, never recovers:
```
finalHealth = votingScore * pow(decayFactor, dropoutCount)
```

With `decayFactor = 0.7`:
- 0 dropouts → up to 100% possible
- 1 dropout → 70% ceiling, permanent
- 2 dropouts → 49% ceiling, permanent
- 3 dropouts → 34% ceiling, permanent

A sensor that reconnects and votes perfectly will climb back toward its decayed ceiling — but can never exceed it. This is intentional. In a system with no maintenance capability (such as a spacecraft), a dropout is a serious reliability event that should permanently affect trust.

### 4. Dropout Detection

The system tracks the transition moment a sensor goes offline using previous-state comparison:

```cpp
if (statusCode1 == 2 && prevStatusCode1 == 0) {
    s1DropoutCount += 1;
}
```

Only the transition from online to offline increments the counter — not every loop while offline. The dropout count never resets for the lifetime of the program.

---

## Dependencies

- [TFT_eSPI](https://github.com/Bodmer/TFT_eSPI)
- [Adafruit BME280 Library](https://github.com/adafruit/Adafruit_BME280_Library)
- [Adafruit Unified Sensor](https://github.com/adafruit/Adafruit_Sensor)

---

## Design Philosophy

This system was designed with the following principles:

- **Fail at the bus, not the data** — sensor presence is validated via I2C ACK/NACK, not by checking if readings look reasonable
- **Majority rules** — no single sensor is trusted over the consensus of the group
- **Permanent history** — dropout events are recorded for the system lifetime and permanently affect health scoring
- **No replacement assumed** — health scoring is designed for systems where sensors cannot be swapped mid-operation.
