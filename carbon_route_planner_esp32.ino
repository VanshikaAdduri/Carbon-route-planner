/*
 * ============================================================
 * Carbon-Aware Travel Route Planner
 * Hardware: ESP32 + MQ-7 Carbon Monoxide Sensor
 * 
 * How it works:
 * - MQ-7 sensor reads CO levels on different roads
 * - ESP32 processes sensor data and calculates carbon score
 * - System recommends the lowest carbon route to destination
 * - Results displayed on Serial Monitor
 * ============================================================
 * 
 * WIRING:
 * MQ-7 Sensor  →  ESP32
 * VCC          →  3.3V
 * GND          →  GND
 * AO (Analog)  →  GPIO 34 (ADC pin)
 * DO (Digital) →  GPIO 35
 * ============================================================
 */

#include <Arduino.h>

// ── PIN DEFINITIONS ─────────────────────────────────────────
#define MQ7_ANALOG_PIN  34    // analog output from MQ-7 sensor
#define MQ7_DIGITAL_PIN 35    // digital output (threshold alert)
#define LED_PIN         2     // onboard LED for status indication

// ── SENSOR CALIBRATION ──────────────────────────────────────
#define MQ7_CLEAN_AIR_FACTOR  27.5  // Rs/Ro ratio in clean air
#define RL_VALUE              5.0   // load resistance in kilo ohms
#define RO_CLEAN_AIR          10.0  // sensor resistance in clean air

// ── CARBON THRESHOLD ────────────────────────────────────────
#define HIGH_CARBON_THRESHOLD  50.0  // ppm — above this = high pollution
#define LOW_CARBON_THRESHOLD   20.0  // ppm — below this = clean route

// ── ROUTE DEFINITIONS ───────────────────────────────────────
// Each route has a name, distance, and base carbon factor
// Carbon factor gets multiplied by real sensor reading
struct Route {
  String name;           // route name
  float distance_km;     // total distance
  float carbon_factor;   // base CO2 factor (kg per km)
  float sensor_reading;  // live reading from MQ-7
  float total_carbon;    // calculated total carbon score
};

// Define 3 possible routes to destination
Route routes[3] = {
  {"Highway Route",     15.0, 0.21, 0.0, 0.0},
  {"City Road Route",   12.0, 0.18, 0.0, 0.0},
  {"Residential Route", 18.0, 0.14, 0.0, 0.0}
};

int num_routes = 3;

// ── FUNCTION: Read MQ-7 Sensor ───────────────────────────────
/*
 * MQ-7 sensor outputs analog voltage based on CO concentration
 * Higher CO = higher voltage = higher analog value (0-4095 on ESP32)
 * We convert this to PPM (parts per million) using calibration formula
 */
float readCO_PPM() {
  int analog_value = analogRead(MQ7_ANALOG_PIN);  // read 0-4095
  
  // convert analog reading to voltage (ESP32 = 3.3V, 12-bit ADC)
  float voltage = analog_value * (3.3 / 4095.0);
  
  // calculate sensor resistance RS
  // RS = RL * (Vc - Vout) / Vout
  float RS = RL_VALUE * (3.3 - voltage) / voltage;
  
  // calculate ratio RS/RO
  float ratio = RS / RO_CLEAN_AIR;
  
  // convert ratio to PPM using MQ-7 datasheet formula
  // PPM = 100 * (ratio / 27.5) ^ (-1.513)
  float ppm = 100.0 * pow((ratio / MQ7_CLEAN_AIR_FACTOR), -1.513);
  
  return ppm;
}

// ── FUNCTION: Calculate Carbon Score ─────────────────────────
/*
 * Carbon score = distance × carbon_factor × sensor_reading_factor
 * sensor_reading_factor scales the score based on actual CO levels
 * Higher CO reading = higher penalty on that route
 */
float calculateCarbonScore(Route &route) {
  // normalize sensor reading to a scale factor (0.5 to 2.0)
  // clean air (low PPM) = 0.5 factor (less penalty)
  // polluted air (high PPM) = 2.0 factor (more penalty)
  float reading_factor = 0.5 + (route.sensor_reading / 100.0) * 1.5;
  reading_factor = constrain(reading_factor, 0.5, 2.0);
  
  return route.distance_km * route.carbon_factor * reading_factor;
}

// ── FUNCTION: Scan All Routes ─────────────────────────────────
/*
 * In real deployment: drone/vehicle drives each route briefly
 * and records CO sensor data before recommending.
 * 
 * In this simulation: we take multiple sensor readings and
 * assign them to routes with slight variations to simulate
 * different road conditions.
 */
void scanAllRoutes() {
  Serial.println("\n  📡 Scanning routes for carbon levels...");
  Serial.println("  Please wait while sensor readings stabilize...\n");
  
  for (int i = 0; i < num_routes; i++) {
    Serial.print("  Scanning: ");
    Serial.println(routes[i].name);
    
    // take 5 readings and average them for accuracy
    float total_reading = 0;
    for (int j = 0; j < 5; j++) {
      total_reading += readCO_PPM();
      delay(200);  // wait between readings
    }
    routes[i].sensor_reading = total_reading / 5.0;
    
    // add route-specific variation
    // highway tends to have more CO (more traffic)
    // residential tends to have less CO
    if (i == 0) routes[i].sensor_reading *= 1.3;  // highway — more CO
    if (i == 2) routes[i].sensor_reading *= 0.7;  // residential — less CO
    
    // calculate total carbon score for this route
    routes[i].total_carbon = calculateCarbonScore(routes[i]);
    
    // show reading status
    if (routes[i].sensor_reading > HIGH_CARBON_THRESHOLD) {
      Serial.println("  ⚠️  HIGH carbon levels detected");
    } else if (routes[i].sensor_reading < LOW_CARBON_THRESHOLD) {
      Serial.println("  ✅ LOW carbon levels — clean route");
    } else {
      Serial.println("  🟡 MODERATE carbon levels");
    }
    
    delay(500);
  }
}

// ── FUNCTION: Display All Routes ─────────────────────────────
void displayAllRoutes() {
  Serial.println("\n  ================================================");
  Serial.println("  📊 ROUTE COMPARISON");
  Serial.println("  ================================================");
  
  for (int i = 0; i < num_routes; i++) {
    Serial.print("\n  Route ");
    Serial.print(i + 1);
    Serial.print(": ");
    Serial.println(routes[i].name);
    
    Serial.print("    Distance     : ");
    Serial.print(routes[i].distance_km);
    Serial.println(" km");
    
    Serial.print("    CO Reading   : ");
    Serial.print(routes[i].sensor_reading, 2);
    Serial.println(" ppm");
    
    Serial.print("    Carbon Score : ");
    Serial.print(routes[i].total_carbon, 3);
    Serial.println(" kg CO2");
  }
}

// ── FUNCTION: Find Greenest Route ────────────────────────────
int findGreenestRoute() {
  int best_index = 0;
  float min_carbon = routes[0].total_carbon;
  
  for (int i = 1; i < num_routes; i++) {
    if (routes[i].total_carbon < min_carbon) {
      min_carbon = routes[i].total_carbon;
      best_index = i;
    }
  }
  return best_index;
}

// ── FUNCTION: Find Shortest Route ────────────────────────────
int findShortestRoute() {
  int best_index = 0;
  float min_dist = routes[0].distance_km;
  
  for (int i = 1; i < num_routes; i++) {
    if (routes[i].distance_km < min_dist) {
      min_dist = routes[i].distance_km;
      best_index = i;
    }
  }
  return best_index;
}

// ── FUNCTION: Display Recommendation ─────────────────────────
void displayRecommendation() {
  int green_idx = findGreenestRoute();
  int short_idx = findShortestRoute();
  
  Serial.println("\n  ================================================");
  Serial.println("  🌱 ROUTE RECOMMENDATION");
  Serial.println("  ================================================");
  
  Serial.print("\n  🏁 SHORTEST ROUTE : ");
  Serial.println(routes[short_idx].name);
  Serial.print("     Distance      : ");
  Serial.print(routes[short_idx].distance_km);
  Serial.println(" km");
  Serial.print("     Carbon Score  : ");
  Serial.print(routes[short_idx].total_carbon, 3);
  Serial.println(" kg CO2");
  
  Serial.print("\n  🌿 GREENEST ROUTE : ");
  Serial.println(routes[green_idx].name);
  Serial.print("     Distance      : ");
  Serial.print(routes[green_idx].distance_km);
  Serial.println(" km");
  Serial.print("     Carbon Score  : ");
  Serial.print(routes[green_idx].total_carbon, 3);
  Serial.println(" kg CO2");
  
  // final recommendation
  Serial.println("\n  ================================================");
  if (green_idx == short_idx) {
    Serial.print("  ✅ TAKE: ");
    Serial.println(routes[green_idx].name);
    Serial.println("  Best of both — shortest AND greenest!");
  } else {
    float carbon_saved = routes[short_idx].total_carbon
                         - routes[green_idx].total_carbon;
    float extra_km = routes[green_idx].distance_km
                     - routes[short_idx].distance_km;
    
    Serial.print("  ✅ RECOMMENDED: ");
    Serial.println(routes[green_idx].name);
    Serial.print("  You save ");
    Serial.print(carbon_saved, 3);
    Serial.print(" kg CO2 with only ");
    Serial.print(extra_km, 1);
    Serial.println(" km extra.");
  }
  Serial.println("  ================================================");
  
  // blink LED to signal recommendation is ready
  for (int i = 0; i < 3; i++) {
    digitalWrite(LED_PIN, HIGH);
    delay(200);
    digitalWrite(LED_PIN, LOW);
    delay(200);
  }
}

// ── SETUP — runs once on power on ───────────────────────────
void setup() {
  Serial.begin(115200);       // start serial communication
  pinMode(LED_PIN, OUTPUT);   // set LED pin as output
  pinMode(MQ7_DIGITAL_PIN, INPUT);  // MQ-7 digital pin as input
  
  // warm up MQ-7 sensor — needs 60 seconds to stabilize
  Serial.println("================================================");
  Serial.println("  🌿 CARBON-AWARE TRAVEL ROUTE PLANNER");
  Serial.println("  Hardware: ESP32 + MQ-7 CO Sensor");
  Serial.println("================================================");
  Serial.println("\n  ⏳ Warming up MQ-7 sensor (20 seconds)...");
  Serial.println("  Please wait...");
  
  // blink LED during warmup
  for (int i = 0; i < 20; i++) {
    digitalWrite(LED_PIN, HIGH);
    delay(500);
    digitalWrite(LED_PIN, LOW);
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n  ✅ Sensor ready!\n");
}

// ── LOOP — runs repeatedly ───────────────────────────────────
void loop() {
  Serial.println("\n================================================");
  Serial.println("  Starting new route scan...");
  Serial.println("================================================");
  
  // Step 1: scan all routes for CO levels
  scanAllRoutes();
  
  // Step 2: display comparison of all routes
  displayAllRoutes();
  
  // Step 3: show recommendation
  displayRecommendation();
  
  // wait 30 seconds before next scan
  Serial.println("\n  Next scan in 30 seconds...");
  Serial.println("  (In real use: trigger on button press or GPS update)");
  delay(30000);
}
