#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <IRremoteESP8266.h>
#include <IRsend.h>
#include <ir_Gree.h>
#include <ir_Daikin.h>
#include <ir_Panasonic.h>
#include <ir_LG.h>
#include <ir_Mitsubishi.h>
#include <ir_Sharp.h>
#include <ir_Toshiba.h>
#include <vector>

const char* ssid = "Arico's Galaxy A11.  B";
const char* password = "12345678";
const char* mqtt_server = "10.65.241.169";
const char* mqtt_user = "mqtt_user";
const char* mqtt_pass = "Raspberry3";

#define DEVICE_ID "esp32_01" 
String currentRoom = "";        

WiFiClient espClient;
PubSubClient client(espClient);

enum ACBrand {
  BRAND_GREE,
  BRAND_DAIKIN,
  BRAND_PANASONIC,
  BRAND_LG,
  BRAND_MITSUBISHI,
  BRAND_SHARP,
  BRAND_TOSHIBA
};

struct ACDevice;
void sendIR(ACDevice &ac);
String brandToStrX(ACBrand brand);

int getPinById(int id) {
  switch (id) {
    case 1:  return 14;
    case 2:  return 27;
    case 3:  return 26;
    case 4:  return 25;
    case 5:  return 33;
    case 6:  return 32;
    case 7:  return 23;
    case 8:  return 22;
    case 9:  return 21;
    case 10: return 19;
    case 11: return 18;
    case 12: return 15;
    case 13: return 13;
    case 14: return 12;
    case 15: return 5;
    case 16: return 4;
    default: return -1;
  }
}

String brandToStrX(ACBrand brand) {
  switch (brand) {
    case BRAND_GREE:       return "GREE";
    case BRAND_DAIKIN:     return "DAIKIN";
    case BRAND_PANASONIC:  return "PANASONIC";
    case BRAND_LG:         return "LG";
    case BRAND_MITSUBISHI: return "MITSUBISHI";
    case BRAND_SHARP:      return "SHARP";
    case BRAND_TOSHIBA:    return "TOSHIBA";
    default:               return "UNKNOWN";
  }
}

struct ACDevice {
  int id;
  ACBrand brand;
  bool power;
  int setTemp;
  String mode;
  uint8_t irPin;

  IRGreeAC gree;
  IRDaikinESP daikin;
  IRPanasonicAc panasonic;
  IRLgAc lg;
  IRMitsubishiAC mitsubishi;
  IRSharpAc sharp;
  IRToshibaAC toshiba;

  ACDevice(int _id, ACBrand _brand, uint8_t _pin)
    : id(_id), brand(_brand),
      power(false), setTemp(24), mode("AUTO"), irPin(_pin),
      gree(_pin),
      daikin(_pin),
      panasonic(_pin),
      lg(_pin),
      mitsubishi(_pin),
      sharp(_pin),
      toshiba(_pin)
  {
    gree.begin();
    daikin.begin();
    panasonic.begin();
    lg.begin();
    mitsubishi.begin();
    sharp.begin();
    toshiba.begin();
  }
};

std::vector<ACDevice> acList;

void addAC(int id, ACBrand brand = BRAND_GREE) {
  for (auto &ac : acList)
    if (ac.id == id) return;

  int pin = getPinById(id);
  if (pin == -1) {
    Serial.println("❌ ID AC tidak memiliki mapping PIN!");
    return;
  }

  acList.push_back(ACDevice(id, brand, pin));

  Serial.print("✅ AC ditambahkan | ROOM: ");
  Serial.print(currentRoom);
  Serial.print(" | ID: ");
  Serial.print(id);
  Serial.print(" | BRAND: ");
  Serial.print(brandToStrX(brand));
  Serial.print(" | IR PIN: ");
  Serial.println(pin);
}

void removeAC(int id) {
  for (int i = 0; i < acList.size(); i++) {
    if (acList[i].id == id) {
      acList.erase(acList.begin() + i);
      Serial.println("❌ AC dihapus ID: " + String(id));
      return;
    }
  }
}

void applyMode(ACDevice &ac) {

  if (ac.brand == BRAND_GREE) {
    if (ac.mode == "COOL") ac.gree.setMode(kGreeCool);
    else if (ac.mode == "HEAT") ac.gree.setMode(kGreeHeat);
    else if (ac.mode == "DRY")  ac.gree.setMode(kGreeDry);
    else if (ac.mode == "FAN")  ac.gree.setMode(kGreeFan);
    else                        ac.gree.setMode(kGreeAuto);
  }

  else if (ac.brand == BRAND_DAIKIN) {
    if (ac.mode == "COOL") ac.daikin.setMode(kDaikinCool);
    else if (ac.mode == "HEAT") ac.daikin.setMode(kDaikinHeat);
    else if (ac.mode == "DRY")  ac.daikin.setMode(kDaikinDry);
    else if (ac.mode == "FAN")  ac.daikin.setMode(kDaikinFan);
    else                        ac.daikin.setMode(kDaikinAuto);
  }

  else if (ac.brand == BRAND_PANASONIC) {
    if (ac.mode == "COOL") ac.panasonic.setMode(kPanasonicAcCool);
    else if (ac.mode == "HEAT") ac.panasonic.setMode(kPanasonicAcHeat);
    else if (ac.mode == "DRY")  ac.panasonic.setMode(kPanasonicAcDry);
    else if (ac.mode == "FAN")  ac.panasonic.setMode(kPanasonicAcFan);
    else                        ac.panasonic.setMode(kPanasonicAcAuto);
  }

  else if (ac.brand == BRAND_LG) {
    if (ac.mode == "COOL") ac.lg.setMode(kLgAcCool);
    else if (ac.mode == "HEAT") ac.lg.setMode(kLgAcHeat);
    else if (ac.mode == "DRY")  ac.lg.setMode(kLgAcDry);
    else if (ac.mode == "FAN")  ac.lg.setMode(kLgAcFan);
    else                        ac.lg.setMode(kLgAcAuto);
  }

  else if (ac.brand == BRAND_MITSUBISHI) {
    if (ac.mode == "COOL") ac.mitsubishi.setMode(kMitsubishiAcCool);
    else if (ac.mode == "HEAT") ac.mitsubishi.setMode(kMitsubishiAcHeat);
    else if (ac.mode == "DRY")  ac.mitsubishi.setMode(kMitsubishiAcDry);
    else if (ac.mode == "FAN")  ac.mitsubishi.setMode(kMitsubishiAcFan);
    else                        ac.mitsubishi.setMode(kMitsubishiAcAuto);
  }

  else if (ac.brand == BRAND_SHARP) {
    if (ac.mode == "COOL") ac.sharp.setMode(kSharpAcCool);
    else if (ac.mode == "HEAT") ac.sharp.setMode(kSharpAcHeat);
    else if (ac.mode == "DRY")  ac.sharp.setMode(kSharpAcDry);
    else if (ac.mode == "FAN")  ac.sharp.setMode(kSharpAcFan);
    else                        ac.sharp.setMode(kSharpAcAuto);
  }

  else if (ac.brand == BRAND_TOSHIBA) {
    if (ac.mode == "COOL") ac.toshiba.setMode(kToshibaAcCool);
    else if (ac.mode == "HEAT") ac.toshiba.setMode(kToshibaAcHeat);
    else if (ac.mode == "DRY")  ac.toshiba.setMode(kToshibaAcDry);
    else if (ac.mode == "FAN")  ac.toshiba.setMode(kToshibaAcFan);
    else                        ac.toshiba.setMode(kToshibaAcAuto);
  }
}

void sendIR(ACDevice &ac) {
  applyMode(ac);
  switch (ac.brand) {

    case BRAND_GREE:
      ac.power ? ac.gree.on() : ac.gree.off();
      ac.gree.setTemp(ac.setTemp);
      ac.gree.send();
      break;

    case BRAND_DAIKIN:
      ac.power ? ac.daikin.on() : ac.daikin.off();
      ac.daikin.setTemp(ac.setTemp);
      ac.daikin.send();
      break;

    case BRAND_PANASONIC:
      ac.power ? ac.panasonic.on() : ac.panasonic.off();
      ac.panasonic.setTemp(ac.setTemp);
      ac.panasonic.send();
      break;

    case BRAND_LG:
      ac.power ? ac.lg.on() : ac.lg.off();
      ac.lg.setTemp(ac.setTemp);
      ac.lg.send();
      break;

    case BRAND_MITSUBISHI:
      ac.power ? ac.mitsubishi.on() : ac.mitsubishi.off();
      ac.mitsubishi.setTemp(ac.setTemp);
      ac.mitsubishi.send();
      break;

    case BRAND_SHARP:
      ac.power ? ac.sharp.on() : ac.sharp.off();
      ac.sharp.setTemp(ac.setTemp);
      ac.sharp.send();
      break;

    case BRAND_TOSHIBA:
      ac.power ? ac.toshiba.on() : ac.toshiba.off();
      ac.toshiba.setTemp(ac.setTemp);
      ac.toshiba.send();
      break;
  }
}

unsigned long lastPublish = 0;
const long publishInterval = 3000;

void publishData() {
  if (acList.empty()) return;
  if (currentRoom == "") return;
  if (millis() - lastPublish < publishInterval) return;
  lastPublish = millis();

  for (auto &ac : acList) {
    StaticJsonDocument<256> doc;
    doc["room"] = currentRoom;
    doc["ac_id"] = ac.id;
    doc["brand"] = brandToStrX(ac.brand);
    doc["power"] = ac.power ? "ON" : "OFF";
    doc["ac_temp"] = ac.setTemp;
    doc["mode"] = ac.mode;

    char buffer[256];
    serializeJson(doc, buffer, sizeof(buffer));

    char topic[80];
    sprintf(topic, "room/%s/ac/%d/status", currentRoom.c_str(), ac.id);
    client.publish(topic, buffer);
  }
}

void callback(char* topic, uint8_t* payload, unsigned int length) {
  char msg[256];
  if (length >= sizeof(msg)) return;
  memcpy(msg, payload, length);
  msg[length] = '\0';

  StaticJsonDocument<256> doc;
  if (deserializeJson(doc, msg)) return;

  String t = String(topic);

  String configTopic = "device/" + String(DEVICE_ID) + "/config";
  if (t == configTopic) {

    if (!doc.containsKey("room")) {
    Serial.println("⚠️ CONFIG tidak valid: field 'room' tidak ada");
    return;
    }

    if (currentRoom != "") {
      char old1[80];
      sprintf(old1, "room/%s/ac/+/control", currentRoom.c_str());
      client.unsubscribe(old1);

      char old2[80];
      sprintf(old2, "room/%s/ac/add", currentRoom.c_str());
      client.unsubscribe(old2);

      char old3[80];
      sprintf(old3, "room/%s/ac/remove", currentRoom.c_str());
      client.unsubscribe(old3);

      Serial.println("🔁 Unsubscribed dari room lama");
    }

    currentRoom = doc["room"].as<String>();
    Serial.print("📌 ROOM diset dari server: ");
    Serial.println(currentRoom);

    char sub1[80];
    sprintf(sub1, "room/%s/ac/+/control", currentRoom.c_str());
    client.subscribe(sub1);

    char sub2[80];
    sprintf(sub2, "room/%s/ac/add", currentRoom.c_str());
    client.subscribe(sub2);

    char sub3[80];
    sprintf(sub3, "room/%s/ac/remove", currentRoom.c_str());
    client.subscribe(sub3);

    Serial.println("SUBSCRIBED:");
    Serial.println(sub1);
    Serial.println(sub2);
    Serial.println(sub3);
    acList.clear();
    Serial.println("♻️ Daftar AC di-reset untuk room baru");
    return;
  }


  String clearTopic = "device/" + String(DEVICE_ID) + "/clear";
  if (t == clearTopic) {
    Serial.println("🧹 ROOM dihapus oleh server");

    if (currentRoom != "") {
      char sub1[80];
      sprintf(sub1, "room/%s/ac/+/control", currentRoom.c_str());
      client.unsubscribe(sub1);

      char sub2[80];
      sprintf(sub2, "room/%s/ac/add", currentRoom.c_str());
      client.unsubscribe(sub2);

      char sub3[80];
      sprintf(sub3, "room/%s/ac/remove", currentRoom.c_str());
      client.unsubscribe(sub3);

      Serial.println("🔕 Unsubscribed dari semua topic room lama");
    }

    currentRoom = "";
    acList.clear();

    Serial.println("❌ Semua AC dihapus");
    Serial.println("📭 ESP sekarang tidak terdaftar di room manapun");
    return;
  }


  if (currentRoom == "") return;

  String addTopic = "room/" + currentRoom + "/ac/add";
  if (t == addTopic) {
    int id = doc["id"];
    String b = doc["brand"] | "GREE";

    if (b == "DAIKIN") addAC(id, BRAND_DAIKIN);
    else if (b == "PANASONIC") addAC(id, BRAND_PANASONIC);
    else if (b == "LG") addAC(id, BRAND_LG);
    else if (b == "MITSUBISHI") addAC(id, BRAND_MITSUBISHI);
    else if (b == "SHARP") addAC(id, BRAND_SHARP);
    else if (b == "TOSHIBA") addAC(id, BRAND_TOSHIBA);
    else addAC(id, BRAND_GREE);
    return;
  }

  String removeTopic = "room/" + currentRoom + "/ac/remove";
  if (t == removeTopic) {
    removeAC(doc["id"]);
    return;
  }

  char room[50];
  int ac_id = 0;
  if (sscanf(topic, "room/%[^/]/ac/%d/control", room, &ac_id) != 2) return;
  if (String(room) != currentRoom) return;

  for (auto &ac : acList) {
    if (ac.id != ac_id) continue;

    bool needSend = false;

    if (doc.containsKey("power")) {
      ac.power = (doc["power"].as<String>() == "ON");
      needSend = true;
    }
    if (doc.containsKey("mode") && ac.power) {
      ac.mode = doc["mode"].as<String>();
      ac.mode.toUpperCase();
      needSend = true;
    }
    if (doc.containsKey("temp") && ac.power) {
      ac.setTemp = constrain(doc["temp"].as<int>(), 16, 30);
      needSend = true;
    }

    if (needSend) {
      sendIR(ac);
      Serial.print("IR SEND → ROOM ");
      Serial.print(currentRoom);
      Serial.print(" | AC ");
      Serial.print(ac.id);
      Serial.print(" | ");
      Serial.print(brandToStrX(ac.brand));
      Serial.print(" | ");
      Serial.print(ac.power ? "ON" : "OFF");
      Serial.print(" | TEMP: ");
      Serial.print(ac.setTemp);
      Serial.print(" | MODE: ");
      Serial.println(ac.mode);
    }
  }
}

void setup_wifi() {
  Serial.print("Connecting WiFi: ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi CONNECTED");
  Serial.print("IP ESP: ");
  Serial.println(WiFi.localIP());
}

void reconnect() {
  while (!client.connected()) {
    uint64_t chipid = ESP.getEfuseMac();
    String cid = "ESP32_" + String(DEVICE_ID) + "_" + String((uint32_t)(chipid >> 32), HEX);

    if (client.connect(cid.c_str(), mqtt_user, mqtt_pass)) {
      Serial.println("=================================");
      Serial.println("MQTT CONNECTED");
      Serial.print("DEVICE: ");
      Serial.println(DEVICE_ID);
      Serial.print("Broker: ");
      Serial.println(mqtt_server);
      Serial.print("Client ID: ");
      Serial.println(cid);
      Serial.println("=================================");

      char subConfig[80];
      sprintf(subConfig, "device/%s/config", DEVICE_ID);
      client.subscribe(subConfig);

      char subClear[80];
      sprintf(subClear, "device/%s/clear", DEVICE_ID);
      client.subscribe(subClear);

      Serial.println("SUBSCRIBED:");
      Serial.println(subConfig);
      Serial.println(subClear);
    } else {
      delay(2000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  setup_wifi();
  client.setServer(mqtt_server, 1883);
  client.setCallback(callback);
}

void loop() {
  if (!client.connected()) reconnect();
  client.loop();
  publishData();
}

//tambah room
//mosquitto_pub -h localhost -t device/esp32_01/config -u mqtt_user -P Raspberry3 -m '{"room":"Kamar_Tidur"}'

//tambah id ac
//mosquitto_pub -h localhost -t room/Kamar_Tidur/ac/add -u mqtt_user -P Raspberry3 -m '{"id":1,"brand":"GREE"}'

//hapus id
//mosquitto_pub -h localhost -t room/Kamar_Tidur/ac/remove -u mqtt_user -P Raspberry3 -m '{"id":1}'

//hapus room
//mosquitto_pub -h localhost -t device/esp32_01/clear -u mqtt_user -P Raspberry3 -m '{}'

//kontrol ac
//mosquittpub -h localhost -t room/Kamar_Tidur/ac/1/control -u mqtt_user -P Raspberry3 -m '{"power":"ON"}'
//mosquitto_pub -h localhost -t room/Kamar_Tidur/ac/1/control -u mqtt_user -P Raspberry3 -m '{"mode":"COOL"}'
//mosquitto_pub -h localhost -t room/Kamar_Tidur/ac/1/control -u mqtt_user -P Raspberry3 -m '{"temp":16}'

//kontrol gabungan
//mosquitto_pub -h localhost -t room/Kamar_Tidur/ac/1/control -u mqtt_user -P Raspberry3 -m '{"power":"ON","mode":"COLL","temp":20}'

//lihat status semua
//mosquitto_sub -h localhost -t room/+/ac/+/status -u mqtt_user -P Raspberry3
