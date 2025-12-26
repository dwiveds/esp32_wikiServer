#include <WiFi.h>
#include <WebServer.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

const char* ssid = "Airtel_OnePlus Nord 2 5G";
const char* password = "JimmyAnderson800@";

WebServer server(80);

void handleRoot() {
  String html = "<!DOCTYPE html><html><head>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1'>";
  html += "<style>";
  html += "body { font-family: Arial, sans-serif; background-color: #f2f2f2; margin: 20px; }";
  html += "h2 { color: #333; }";
  html += "form { margin-bottom: 20px; }";
  html += "input[type=text] { padding: 5px; width: 70%; max-width: 300px; }";
  html += "input[type=submit], input[type=button] { padding: 5px 10px; margin-left: 5px; }";
  html += ".result { background: #fff; padding: 10px; margin-bottom: 15px; border-radius: 5px; box-shadow: 1px 1px 5px rgba(0,0,0,0.1); }";
  html += ".result img { float: left; margin-right: 10px; width: 80px; height: 80px; object-fit: cover; }";
  html += ".result p { margin: 5px 0; }";
  html += "a { text-decoration: none; color: #007BFF; }";
  html += "</style>";
  html += "</head><body>";
  html += "<h2>Wikipedia Search</h2>";
  html += "<form action='/search' method='get'>";
  html += "Search term: <input name='q' type='text' id='searchBox'>";
  html += "<input type='submit' value='Search'>";
  html += "<input type='button' value='Clear' onclick='document.getElementById(\"searchBox\").value=\"\"'>";
  html += "</form>";
  html += "</body></html>";
  server.send(200, "text/html", html);
}

void handleSearch() {
  if (!server.hasArg("q")) {
    server.send(400, "text/plain", "Missing search term");
    return;
  }

  String term = server.arg("q");
  String encodedTerm = term;
  encodedTerm.replace(" ", "%20");

  // Wikipedia API to get titles, extracts, and images
  String url = "https://en.wikipedia.org/w/api.php?action=query&format=json&generator=search&gsrsearch=" + encodedTerm + "&gsrlimit=5&prop=pageimages|extracts&exintro&explaintext&pilimit=max&pithumbsize=150";

  HTTPClient http;
  http.begin(url);
  int httpCode = http.GET();
  String payload = "";

  if (httpCode > 0) {
    payload = http.getString();
  } else {
    payload = "";
  }
  http.end();

  // Parse JSON and create HTML results
  String html = "<!DOCTYPE html><html><head>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1'>";
  html += "<style>";
  html += "body { font-family: Arial, sans-serif; background-color: #f2f2f2; margin: 20px; }";
  html += "h2 { color: #333; }";
  html += ".result { background: #fff; padding: 10px; margin-bottom: 15px; border-radius: 5px; box-shadow: 1px 1px 5px rgba(0,0,0,0.1); overflow: hidden; }";
  html += ".result img { float: left; margin-right: 10px; width: 80px; height: 80px; object-fit: cover; }";
  html += ".result p { margin: 5px 0; }";
  html += "a { text-decoration: none; color: #007BFF; }";
  html += "</style>";
  html += "</head><body>";
  html += "<h2>Results for '" + term + "'</h2>";
  html += "<a href='/'>Back to search</a><br><br>";

  // Parse JSON
  const size_t capacity = 60 * 1024; // adjust if needed
  DynamicJsonDocument doc(capacity);
  DeserializationError error = deserializeJson(doc, payload);

  if (!error) {
    JsonObject query = doc["query"];
    if (!query.isNull()) {
      JsonObject pages = query["pages"];
      for (JsonPair kv : pages) {
        JsonObject page = kv.value().as<JsonObject>();
        String title = page["title"] | "";
        String extract = page["extract"] | "";
        String img = page["thumbnail"]["source"] | "";

        html += "<div class='result'>";
        if (img != "") {
          html += "<img src='" + img + "'>";
        }
        html += "<p><strong>" + title + "</strong></p>";
        html += "<p>" + extract + "</p>";
        html += "</div>";
      }
    } else {
      html += "<p>No results found.</p>";
    }
  } else {
    html += "<p>Error parsing JSON.</p>";
  }

  html += "</body></html>";
  server.send(200, "text/html", html);
}

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  Serial.print("Connecting to Wi-Fi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConnected!");
  Serial.println("ESP32 IP Address: ");
  Serial.println(WiFi.localIP());

  server.on("/", handleRoot);
  server.on("/search", handleSearch);
  server.begin();
  Serial.println("HTTP server started");
}

void loop() {
  server.handleClient();
}
