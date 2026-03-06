# Backend Integration Guide - MQTT to Database

## Overview

Gateway publishes telemetry data to MQTT broker with MAC address as identifier.
Backend subscribes to MQTT topics and stores data to PostgreSQL using `esp32_uid` for lookup.

## MQTT Topic Structure

### Telemetry from Nest Nodes

```
Topic: swiftlead/tel/{ESP32_MAC}
Example: swiftlead/tel/24:6F:28:DD:EE:FF

Payload (JSON):
{
  "esp32_uid": "24:6F:28:DD:EE:FF",
  "temp": 28.5,
  "rh": 75.2,
  "nh3": 0.15,
  "rssi": -45,
  "timestamp": 1234567890,
  "seq": 123
}
```

### Control Commands (for logging/audit)

```
Topic: swiftlead/cmd/{ESP32_MAC}
Example: swiftlead/cmd/24:6F:28:AA:BB:CC

Payload (JSON):
{
  "esp32_uid": "24:6F:28:AA:BB:CC",
  "cmd": "sprayer_set",
  "value": 1,
  "timestamp": 1234567890
}
```

## Database Provisioning

### 1. Register New Node

When installing a new ESP32 node, get MAC from serial monitor and insert to database:

```sql
-- Insert new nest node
INSERT INTO node (id, rbw_id, node_type, node_code, esp32_uid, status_node, installed_at)
VALUES (
  gen_random_uuid(),
  'your-rbw-uuid-here',
  'nest',
  'NEST-LT1-01',
  '24:6F:28:DD:EE:FF',  -- MAC from ESP32 serial log
  'online',
  NOW()
);

-- Get the newly created node_id
SELECT id FROM node WHERE esp32_uid = '24:6F:28:DD:EE:FF';
-- Returns: e.g., '550e8400-e29b-41d4-a716-446655440000'

-- Insert sensors for this node
INSERT INTO sensor (id, node_id, sensor_type, sensor_name, unit, is_active)
VALUES
  (gen_random_uuid(), '550e8400-e29b-41d4-a716-446655440000', 'temp', 'SHT31 Temperature', '°C', true),
  (gen_random_uuid(), '550e8400-e29b-41d4-a716-446655440000', 'humid', 'SHT31 Humidity', '%', true),
  (gen_random_uuid(), '550e8400-e29b-41d4-a716-446655440000', 'ammonia', 'MQ-135 NH3', 'ppm', true);
```

### 2. Provision Pump Node

```sql
INSERT INTO node (id, rbw_id, node_type, node_code, esp32_uid, has_pump, status_node, installed_at)
VALUES (
  gen_random_uuid(),
  'your-rbw-uuid-here',
  'pump',
  'PUMP-01',
  '24:6F:28:AA:BB:CC',  -- Pump ESP32 MAC
  true,
  'online',
  NOW()
);
```

### 3. Provision LMB Node

```sql
INSERT INTO node (id, rbw_id, node_type, node_code, esp32_uid, has_audio, status_node, installed_at)
VALUES (
  gen_random_uuid(),
  'your-rbw-uuid-here',
  'lmb',
  'LMB-01',
  '24:6F:28:11:22:33',  -- LMB ESP32 MAC
  true,
  'online',
  NOW()
);
```

## Backend MQTT Handler (Example in Node.js)

```javascript
const mqtt = require("mqtt");
const { Pool } = require("pg");

// PostgreSQL connection
const pool = new Pool({
  host: "localhost",
  database: "swiftlead",
  user: "postgres",
  password: "your_password",
});

// MQTT connection
const client = mqtt.connect("mqtt://localhost:1883");

client.on("connect", () => {
  console.log("Connected to MQTT broker");

  // Subscribe to all telemetry
  client.subscribe("swiftlead/tel/#");

  // Subscribe to control commands (for audit)
  client.subscribe("swiftlead/cmd/#");
});

client.on("message", async (topic, message) => {
  const parts = topic.split("/");

  if (parts[1] === "tel") {
    // Telemetry message
    await handleTelemetry(message);
  } else if (parts[1] === "cmd") {
    // Control command (log for audit)
    await handleControl(message);
  }
});

async function handleTelemetry(message) {
  try {
    const data = JSON.parse(message.toString());
    const { esp32_uid, temp, rh, nh3, rssi, timestamp } = data;

    // Get sensor IDs for this node
    const sensors = await pool.query(
      `
      SELECT s.id, s.sensor_type
      FROM sensor s
      JOIN node n ON n.id = s.node_id
      WHERE n.esp32_uid = $1 AND s.is_active = true
    `,
      [esp32_uid]
    );

    if (sensors.rows.length === 0) {
      console.warn(`No sensors found for MAC: ${esp32_uid}`);
      return;
    }

    // Insert readings for each sensor type
    for (const sensor of sensors.rows) {
      let value;

      switch (sensor.sensor_type) {
        case "temp":
          value = temp;
          break;
        case "humid":
          value = rh;
          break;
        case "ammonia":
          value = nh3;
          break;
        default:
          continue;
      }

      await pool.query(
        `
        INSERT INTO sensor_reading (sensor_id, recorded_at, value)
        VALUES ($1, to_timestamp($2 / 1000.0), $3)
      `,
        [sensor.id, timestamp, value]
      );
    }

    // Update node last_seen
    await pool.query(
      `
      UPDATE node 
      SET last_seen = NOW(), status_node = 'online'
      WHERE esp32_uid = $1
    `,
      [esp32_uid]
    );

    console.log(
      `Telemetry stored: ${esp32_uid} - T:${temp} RH:${rh} NH3:${nh3}`
    );
  } catch (err) {
    console.error("Error handling telemetry:", err);
  }
}

async function handleControl(message) {
  try {
    const data = JSON.parse(message.toString());
    const { esp32_uid, cmd, value, timestamp } = data;

    // Update node state
    if (cmd === "sprayer_set") {
      await pool.query(
        `
        UPDATE node 
        SET state_pump = $1
        WHERE esp32_uid = $2
      `,
        [value === 1, esp32_uid]
      );

      console.log(`Pump control: ${esp32_uid} -> ${value ? "ON" : "OFF"}`);
    } else if (cmd === "audio_set" || cmd === "call_bird") {
      await pool.query(
        `
        UPDATE node 
        SET state_audio = $1
        WHERE esp32_uid = $2
      `,
        [value === 1, esp32_uid]
      );

      console.log(`Audio control: ${esp32_uid} -> ${value ? "PLAY" : "STOP"}`);
    }
  } catch (err) {
    console.error("Error handling control:", err);
  }
}
```

## SQL Queries for Common Operations

### Get all telemetry for a specific RBW

```sql
SELECT
  n.node_code,
  n.esp32_uid,
  s.sensor_type,
  sr.recorded_at,
  sr.value,
  s.unit
FROM sensor_reading sr
JOIN sensor s ON s.id = sr.sensor_id
JOIN node n ON n.id = s.node_id
WHERE n.rbw_id = 'your-rbw-uuid'
  AND sr.recorded_at >= NOW() - INTERVAL '1 hour'
ORDER BY sr.recorded_at DESC;
```

### Get latest readings for all nodes in RBW

```sql
SELECT DISTINCT ON (n.id, s.sensor_type)
  n.node_code,
  n.esp32_uid,
  n.status_node,
  n.last_seen,
  s.sensor_type,
  sr.value,
  s.unit,
  sr.recorded_at
FROM node n
JOIN sensor s ON s.id IN (
  SELECT id FROM sensor WHERE node_id = n.id AND is_active = true
)
LEFT JOIN sensor_reading sr ON sr.sensor_id = s.id
WHERE n.rbw_id = 'your-rbw-uuid'
ORDER BY n.id, s.sensor_type, sr.recorded_at DESC NULLS LAST;
```

### Check offline nodes (no data in last 5 minutes)

```sql
SELECT
  n.node_code,
  n.esp32_uid,
  n.node_type,
  n.last_seen,
  NOW() - n.last_seen AS offline_duration
FROM node n
WHERE n.rbw_id = 'your-rbw-uuid'
  AND (n.last_seen IS NULL OR n.last_seen < NOW() - INTERVAL '5 minutes')
  AND n.uninstalled_at IS NULL
ORDER BY n.last_seen DESC NULLS LAST;
```

### Get node info by MAC address

```sql
SELECT
  n.id,
  n.node_code,
  n.node_type,
  n.esp32_uid,
  r.name AS rbw_name,
  r.code AS rbw_code,
  n.status_node,
  n.last_seen
FROM node n
JOIN rbw r ON r.id = n.rbw_id
WHERE n.esp32_uid = '24:6F:28:DD:EE:FF';
```

## Alert Generation Example

```sql
-- Create alert for high ammonia
INSERT INTO alert (id, rbw_id, node_id, sensor_id, alert_type, severity, message)
SELECT
  gen_random_uuid(),
  n.rbw_id,
  n.id,
  s.id,
  'ammonia_high',
  2,
  'NH3 level high: ' || sr.value || ' ppm at ' || sr.recorded_at
FROM sensor_reading sr
JOIN sensor s ON s.id = sr.sensor_id
JOIN node n ON n.id = s.node_id
WHERE s.sensor_type = 'ammonia'
  AND sr.value > 5.0  -- Threshold: 5 ppm
  AND sr.recorded_at >= NOW() - INTERVAL '1 minute'
  AND NOT EXISTS (
    -- Don't duplicate alert if already created in last 10 minutes
    SELECT 1 FROM alert a
    WHERE a.sensor_id = s.id
      AND a.alert_type = 'ammonia_high'
      AND a.created_at >= NOW() - INTERVAL '10 minutes'
  );
```

## Notes

1. **MAC Address Format**: Always uppercase with colons (e.g., `24:6F:28:DD:EE:FF`)
2. **Timestamp**: Unix timestamp in milliseconds from ESP32
3. **MQTT QoS**: Use QoS 1 for telemetry to ensure delivery
4. **Retention**: Consider data retention policy for sensor_reading table (e.g., keep only 30 days)
5. **Indexing**: Existing indexes on `esp32_uid` and `recorded_at` ensure fast queries
