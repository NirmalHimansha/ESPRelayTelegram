#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <WiFiManager.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>

// -----------------------------
// Configuration
// -----------------------------
#define BOT_TOKEN "Token"   // <-- Add your token manually
String TELEGRAM_CHAT_ID = "";                 // Will auto-fill once user sends /start

WiFiClientSecure secured_client;
UniversalTelegramBot bot(BOT_TOKEN, secured_client);

// Relay pins
const int relayPins[] = {5, 4, 0, 2, 14, 12, 13, 15}; // D1, D2, D3, D4, D5, D6, D7, D8
const int relayCount = 8;

// Web server
ESP8266WebServer server(80);

// HTML page (unchanged)
const char webpage[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>

<head>
    <title>8-Relay Control</title>
    <style>
        body {
            font-family: "Poppins", Arial, sans-serif;
            text-align: center;
            margin: 0;
            background: #f5f7fa;
            padding: 30px;
        }

        h1 {
            margin-bottom: 10px;
            color: #2d3748;
        }

        p {
            margin-bottom: 30px;
            color: #4a5568;
            font-size: 18px;
        }

        .relay-grid {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(220px, 1fr));
            gap: 20px;
            max-width: 900px;
            margin: auto;
        }

        .relay-card {
            background: #ffffff;
            padding: 20px;
            border-radius: 12px;
            box-shadow: 0 4px 10px rgba(0, 0, 0, 0.08);
            text-align: center;
        }

        .relay-title {
            font-size: 20px;
            margin-bottom: 15px;
            font-weight: 600;
            color: #2d3748;
        }

        button {
            font-size: 16px;
            padding: 12px 18px;
            margin: 5px;
            cursor: pointer;
            border: none;
            border-radius: 8px;
            transition: 0.25s;
            width: 100px;
        }

        .on-btn {
            background: #16a34a;
            color: white;
        }

        .on-btn:hover {
            background: #15803d;
            transform: translateY(-2px);
        }

        .off-btn {
            background: #dc2626;
            color: white;
        }

        .off-btn:hover {
            background: #b91c1c;
            transform: translateY(-2px);
        }
    </style>
</head>

<body>
    <h1>8-Relay Control</h1>
    <p>Click a button to control the relays:</p>

    <script>
        function sendCommand(command) {
            fetch('/' + command)
                .then(response => response.text())
                .then(data => alert(data))
                .catch(error => alert('Error: ' + error));
        }
    </script>

    <div class="relay-grid">
        <!-- Relay 1 -->
        <div class="relay-card">
            <div class="relay-title">Relay 1</div>
            <button class="on-btn" onclick="sendCommand('relay1/ON')">ON</button>
            <button class="off-btn" onclick="sendCommand('relay1/OFF')">OFF</button>
        </div>

        <!-- Relay 2 -->
        <div class="relay-card">
            <div class="relay-title">Relay 2</div>
            <button class="on-btn" onclick="sendCommand('relay2/ON')">ON</button>
            <button class="off-btn" onclick="sendCommand('relay2/OFF')">OFF</button>
        </div>

        <!-- Relay 3 -->
        <div class="relay-card">
            <div class="relay-title">Relay 3</div>
            <button class="on-btn" onclick="sendCommand('relay3/ON')">ON</button>
            <button class="off-btn" onclick="sendCommand('relay3/OFF')">OFF</button>
        </div>

        <!-- Relay 4 -->
        <div class="relay-card">
            <div class="relay-title">Relay 4</div>
            <button class="on-btn" onclick="sendCommand('relay4/ON')">ON</button>
            <button class="off-btn" onclick="sendCommand('relay4/OFF')">OFF</button>
        </div>

        <!-- Relay 5 -->
        <div class="relay-card">
            <div class="relay-title">Relay 5</div>
            <button class="on-btn" onclick="sendCommand('relay5/ON')">ON</button>
            <button class="off-btn" onclick="sendCommand('relay5/OFF')">OFF</button>
        </div>

        <!-- Relay 6 -->
        <div class="relay-card">
            <div class="relay-title">Relay 6</div>
            <button class="on-btn" onclick="sendCommand('relay6/ON')">ON</button>
            <button class="off-btn" onclick="sendCommand('relay6/OFF')">OFF</button>
        </div>

        <!-- Relay 7 -->
        <div class="relay-card">
            <div class="relay-title">Relay 7</div>
            <button class="on-btn" onclick="sendCommand('relay7/ON')">ON</button>
            <button class="off-btn" onclick="sendCommand('relay7/OFF')">OFF</button>
        </div>

        <!-- Relay 8 -->
        <div class="relay-card">
            <div class="relay-title">Relay 8</div>
            <button class="on-btn" onclick="sendCommand('relay8/ON')">ON</button>
            <button class="off-btn" onclick="sendCommand('relay8/OFF')">OFF</button>
        </div>

    </div>

</body>

</html>
)rawliteral";

// ----------------------------------------
// Helper: Relay control
// ----------------------------------------
void setRelay(int index, bool state) {
  digitalWrite(relayPins[index], state ? LOW : HIGH);
}

String getStatusText() {
  String s = "Relay Status:\n";
  for (int i = 0; i < relayCount; i++) {
    s += "Relay " + String(i + 1) + ": ";
    s += (digitalRead(relayPins[i]) == LOW) ? "ON" : "OFF";
    s += "\n";
  }
  return s;
}

// ----------------------------------------
// Telegram reply keyboard
// ----------------------------------------
String mainKeyboard = 
  "[[\"R1 ON\",\"R1 OFF\"],"
  " [\"R2 ON\",\"R2 OFF\"],"
  " [\"R3 ON\",\"R3 OFF\"],"
  " [\"R4 ON\",\"R4 OFF\"],"
  " [\"R5 ON\",\"R5 OFF\"],"
  " [\"R6 ON\",\"R6 OFF\"],"
  " [\"R7 ON\",\"R7 OFF\"],"
  " [\"R8 ON\",\"R8 OFF\"],"
  " [\"ALL ON\",\"ALL OFF\"],"
  " [\"STATUS\"]]";

// ----------------------------------------
// Handle Telegram text messages
// ----------------------------------------
void handleTelegramMessage(int i) {
  String chat_id = bot.messages[i].chat_id;
  String text = bot.messages[i].text;

  // Save chat ID on first contact
  if (TELEGRAM_CHAT_ID.length() == 0) {
    TELEGRAM_CHAT_ID = chat_id;
  }

  if (text == "/start") {
    bot.sendMessageWithReplyKeyboard(chat_id,
      "Welcome!\nUse the buttons below to control relays.",
      "",
      mainKeyboard,
      true
    );
    return;
  }

  // Relay controls
  for (int r = 1; r <= 8; r++) {
    if (text == "R" + String(r) + " ON") {
      setRelay(r - 1, true);
      bot.sendMessage(chat_id, "Relay " + String(r) + " turned ON");
      return;
    }
    if (text == "R" + String(r) + " OFF") {
      setRelay(r - 1, false);
      bot.sendMessage(chat_id, "Relay " + String(r) + " turned OFF");
      return;
    }
  }

  if (text == "ALL ON") {
    for (int r = 0; r < relayCount; r++) setRelay(r, true);
    bot.sendMessage(chat_id, "All relays turned ON");
    return;
  }

  if (text == "ALL OFF") {
    for (int r = 0; r < relayCount; r++) setRelay(r, false);
    bot.sendMessage(chat_id, "All relays turned OFF");
    return;
  }

  if (text == "STATUS") {
    bot.sendMessage(chat_id, getStatusText());
    return;
  }
}

// ----------------------------------------
// Setup
// ----------------------------------------
void setup() {
  Serial.begin(115200);

  for (int i = 0; i < relayCount; i++) {
    pinMode(relayPins[i], OUTPUT);
    digitalWrite(relayPins[i], HIGH); // OFF (active LOW)
  }

  WiFiManager wifiManager;
  // wifiManager.resetSettings();
  wifiManager.autoConnect("ESP-Setup", "12345678");

  Serial.println("Connected. IP:");
  Serial.println(WiFi.localIP());

  // TLS requirement for Telegram
  secured_client.setInsecure();

  // Web routes
  server.on("/", HTTP_GET, []() { server.send(200, "text/html", webpage); });

  for (int i = 0; i < relayCount; i++) {
    int idx = i;
    server.on("/relay" + String(i + 1) + "/ON", HTTP_GET, [idx]() {
      setRelay(idx, true);
      server.send(200, "text/plain", "Relay ON");
    });
    server.on("/relay" + String(i + 1) + "/OFF", HTTP_GET, [idx]() {
      setRelay(idx, false);
      server.send(200, "text/plain", "Relay OFF");
    });
  }

  server.begin();
}

// ----------------------------------------
// Loop
// ----------------------------------------
unsigned long lastBotCheck = 0;

void loop() {
  server.handleClient();

  if (millis() - lastBotCheck > 1200) {
    int num = bot.getUpdates(bot.last_message_received + 1);
    while (num) {
      for (int i = 0; i < num; i++) handleTelegramMessage(i);
      num = bot.getUpdates(bot.last_message_received + 1);
    }
    lastBotCheck = millis();
  }
}
