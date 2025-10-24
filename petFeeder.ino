#include <ESP8266WiFi.h>
#include <Adafruit_MQTT.h>
#include <Adafruit_MQTT_Client.h>
#include <Servo.h>

// WiFi credentials
const char* WIFI_SSID = "your_wifi_name";
const char* WIFI_PASS = "your_wifi_pass";

// Adafruit IO credentials
#define AIO_SERVER "io.adafruit.com"
#define AIO_SERVERPORT 1883
#define AIO_USERNAME "gnana_moorthi"
// #define AIO_KEY "xxxxxxxxxxxxxxxxxxxxxx"
#define AIO_FEED "pet"

// Servo setup
Servo myServo;
const int servoPin = D3;  // Pin for servo control

// WiFi & MQTT setup
WiFiClient client;
Adafruit_MQTT_Client mqtt(&client, AIO_SERVER, AIO_SERVERPORT, AIO_USERNAME, AIO_KEY);
Adafruit_MQTT_Subscribe motorControlFeed = Adafruit_MQTT_Subscribe(&mqtt, AIO_USERNAME "/feeds/" AIO_FEED);

void setup() {
  Serial.begin(115200);
  
  // Connect to Wi-Fi
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("WiFi connected");

  // Connect to Adafruit IO
  mqtt.subscribe(&motorControlFeed);

  // Attach servo to the correct pin
  myServo.attach(servoPin);

  Serial.println("Connected to Adafruit IO and ready to receive commands.");
}

void loop() {
  // Ensure the connection to Adafruit IO is maintained
  if (mqtt.connected()) {
    mqtt.processPackets(1000);  // Process MQTT packets
  } else {
    reconnectMQTT();  // Reconnect if disconnected
  }

  // Check if the motor control feed has received a message
  if (motorControlFeed.lastread != NULL) {
    String message = String((char*)motorControlFeed.lastread);
    Serial.print("Received command: ");
    Serial.println(message);

    // If the command is "1", rotate the motor
    if (message == "on") {
      runMotorForOneSecond();
      
      // Reset the feed to "0" after running the motor
      resetMotorFeed();
    }
  }
}

void runMotorForOneSecond() {
  // Rotate the servo motor for 1 second
  myServo.write(120);  // Move the servo to 90 degrees (or desired position)
  Serial.println("Motor running for 1 second...");
  delay(500);  // Wait for 1 second
  myServo.write(0);  // Return servo to 0 degrees
  Serial.println("feeding completed.");
}

void resetMotorFeed() {
  // Reset the motor feed to "0" so that it doesn't keep triggering the motor
  Adafruit_MQTT_Publish motorControlPublish = Adafruit_MQTT_Publish(&mqtt, AIO_USERNAME "/feeds/" AIO_FEED);
  motorControlPublish.publish("0");
  Serial.println("Feed reset to 0.");
}

void reconnectMQTT() {
  while (!mqtt.connected()) {
    Serial.print("Connecting to Adafruit IO...");
    if (mqtt.connect()) {
      Serial.println("Connected.");
      mqtt.subscribe(&motorControlFeed);  // Subscribe again to the motor control feed
    } else {
      Serial.print("Failed, retrying in 5 seconds...");
      delay(5000);
    }
  }
}
