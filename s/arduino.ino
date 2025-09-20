#include <WiFi.h>
#include <HTTPClient.h>
#include <ESP_Mail_Client.h>
#include <DHT.h>

#define DHTPIN 27
#define DHTTYPE DHT11
DHT dht11(DHTPIN, DHTTYPE);

// 🔧 Update with your actual details below:
#define WIFI_SSID "Redmi 10 Prime"
#define WIFI_PASSWORD "kirti@01"

#define SMTP_server "smtp.gmail.com"
#define SMTP_Port 465
#define sender_email "kirtikanse10@gmail.com"
#define sender_password "uineqzdxpphajegu"  // Gmail App Password
#define Recipient_email "gayatridalvi24@gmail.com
#define Recipient_name "Gayatri Dalvi"

const int AOUT_PIN = 32;
const int AO_PIN = 35;  // GPIO 37 doesn't exist on ESP32, using GPIO 35

const char *URL = "http://yourserver.com/s/home/main.php";  // Replace with actual server URL

SMTPSession smtp;
int moisture = 0;
int value = 0;
float humidity = 0;
float temperature = 0;

void connectWiFi();
void Load_Moisture_Data();
void Load_carbon_Data();
void Load_DHT11_Data();
void sendemail();

void setup() {
  Serial.begin(115200);
  connectWiFi();
  dht11.begin();
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
  }

  Load_Moisture_Data();
  Load_carbon_Data();
  Load_DHT11_Data();

  String postData = "moisture=" + String(moisture) +
                    "&carbon=" + String(value) +
                    "&temperature=" + String(temperature) +
                    "&humidity=" + String(humidity);

  HTTPClient http;
  http.begin(URL);
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");

  int httpCode = http.POST(postData);
  Serial.println("HTTP response code: " + String(httpCode));

  if (httpCode > 0) {
    String payload = http.getString();
    Serial.println("Response: " + payload);
  } else {
    Serial.println("HTTP POST failed");
  }

  http.end();

  Serial.println("Sent Data:");
  Serial.println(postData);

  sendemail();

  delay(10000);  // Wait 10 seconds
}

void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nConnected to WiFi");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
}

void Load_Moisture_Data() {
  moisture = analogRead(AOUT_PIN);
  Serial.print("Moisture value: ");
  Serial.println(moisture);
}

void Load_carbon_Data() {
  value = analogRead(AO_PIN);
  Serial.print("MQ2 sensor value: ");
  Serial.println(value);
}

void Load_DHT11_Data() {
  humidity = dht11.readHumidity();
  temperature = dht11.readTemperature();

  if (!isnan(temperature) && !isnan(humidity)) {
    Serial.printf("Temperature: %.2f °C\n", temperature);
    Serial.printf("Humidity: %.2f %%\n", humidity);
  } else {
    Serial.println("Failed to read from DHT11 sensor!");
    temperature = 0;
    humidity = 0;
  }
}

void sendemail() {
  smtp.debug(1);

  ESP_Mail_Session session;
  session.server.host_name = SMTP_server;
  session.server.port = SMTP_Port;
  session.login.email = sender_email;
  session.login.password = sender_password;
  session.login.user_domain = "";

  SMTP_Message message;
  message.sender.name = "ESP32 Sensor";
  message.sender.email = sender_email;
  message.subject = "ESP32 Sensor Data";
  message.addRecipient(Recipient_name, Recipient_email);

  String htmlMsg = "<div style=\"color:#000000;\"><h2>Sensor Data Report</h2></div>";
  htmlMsg += "<p>🌱 Moisture: " + String(moisture) + "</p>";
  htmlMsg += "<p>💨 Carbon: " + String(value) + "</p>";
  htmlMsg += "<p>🌡️ Temperature: " + String(temperature, 2) + " °C</p>";
  htmlMsg += "<p>💧 Humidity: " + String(humidity, 2) + " %</p>";

  message.html.content = htmlMsg.c_str();
  message.html.charSet = "utf-8";
  message.html.transfer_encoding = Content_Transfer_Encoding::enc_7bit;

  if (!smtp.connect(&session)) {
    Serial.println("Failed to connect to SMTP server.");
    return;
  }

  if (!MailClient.sendMail(&smtp, &message)) {
    Serial.println("Error sending Email: " + smtp.errorReason());
  } else {
    Serial.println("Email sent successfully.");
  }

  smtp.closeSession();
}
