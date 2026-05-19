 #include <Adafruit_NeoPixel.h>

// LED Strip Settings
#define LED_PIN 10      // Data pin for LED strip
#define NUM_LEDS 60     // Total number of LEDs
#define LEDS_PER_POT 12 // LEDs per potentiometer
Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

// Potentiometer Pins
const int potPins[5] = {A0, A1, A2, A3, A6};

// Values to send to Deej
int potValues[5] = {0, 0, 0, 0, 0};

// Function to blend between two colors (Light Blue → Pink)
uint32_t blendColor(uint8_t r1, uint8_t g1, uint8_t b1, uint8_t r2, uint8_t g2, uint8_t b2, float ratio) {
    uint8_t r = r1 + ratio * (r2 - r1);
    uint8_t g = g1 + ratio * (g2 - g1);
    uint8_t b = b1 + ratio * (b2 - b1);
    
    // Make sure the green component doesn't get too high to prevent white
    if (g > 200) g = 200;

    // Apply 25% brightness (multiply by 0.25)
    r = (uint8_t)(r * 0.25);
    g = (uint8_t)(g * 0.25); 
    b = (uint8_t)(b * 0.25);

    return strip.Color(r, g, b);
}

// Function to map values and update LEDs
void updateLEDs() {
    strip.clear();  // Ensure all LEDs are off before updating

    // Read the value of the first potentiometer (for capping others)
    int firstPotValue = analogRead(potPins[0]);
    int mappedFirstPotValue = map(firstPotValue, 0, 1023, 0, LEDS_PER_POT + 1);  // Get the mapped value for first potentiometer
    
    for (int i = 0; i < 5; i++) {
        int value = analogRead(potPins[i]);  
        int mappedValue = map(value, 0, 1023, 0, LEDS_PER_POT + 1);  // Map potentiometer value to LED range

        // Apply the cap based on the first potentiometer's value
        if (i != 0) { // Skip for the first potentiometer
            mappedValue = min(mappedValue, mappedFirstPotValue);
        }

        int startLED = i * LEDS_PER_POT;  // Define section start
        int endLED = startLED + mappedValue;  // Last active LED for this potentiometer

        for (int j = startLED; j < startLED + LEDS_PER_POT; j++) {  // Iterate only within this pot's section
            if (j < endLED) {
                float ratio = (float)(j - startLED) / (LEDS_PER_POT - 2);  // Smooth transition excluding last 2 LEDs
                
                if (j >= endLED - 2) {
                    strip.setPixelColor(j, strip.Color(255, 0, 150));  // Last 2 LEDs full pink
                } else {
                    strip.setPixelColor(j, blendColor(0, 200, 255, 255, 0, 150, ratio));  // Smooth transition
                }
            } else {
                strip.setPixelColor(j, strip.Color(0, 0, 0));  // Off if not active
            }
        }
    }

    strip.show();  // Refresh LED strip
}

void setup() {
    Serial.begin(9600);   // Serial communication for Deej
    strip.begin();        // Initialize LED strip
    strip.show();         // Turn off all LEDs initially
}

void loop() {
    bool changed = false;

    for (int i = 0; i < 5; i++) {
        int newValue = analogRead(potPins[i]);  
        int mappedValue = map(newValue, 0, 1023, 0, 100);  

        if (potValues[i] != mappedValue) {
            potValues[i] = mappedValue;
            changed = true;
        }
    }

    if (changed) {
        // Send data to deej in format: "0.XX 0.XX 0.XX 0.XX 0.XX\n"
        Serial.print(potValues[0] / 100.0);
        Serial.print(" ");
        Serial.print(potValues[1] / 100.0);
        Serial.print(" ");
        Serial.print(potValues[2] / 100.0);
        Serial.print(" ");
        Serial.print(potValues[3] / 100.0);
        Serial.print(" ");
        Serial.println(potValues[4] / 100.0);

        updateLEDs();  // Update LED visualization
    }

    delay(50);  // Small delay to avoid flooding serial
}

