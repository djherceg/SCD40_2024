#include "mqtt_client.h"
#include "MqttHandler.h"
#include "esp_log.h"
#include "cert.h"


namespace MqttHandler {
esp_mqtt_client_handle_t client;

static String site_;
static String location_;
static String baseTopic_;          // base topic for the device
static String locationBaseTopic_;  // base topic for the location
static String locationAlarmsTopic_;
static String clientId_;
static String username_;
static String password_;
static String uri_;

// Allowed channel suffixes
const char* CHN_REQ_POLL = "req/poll";
const char* CHN_RESP_POLL = "resp/poll";
const char* CHN_REQ_CMD = "req/cmd";
const char* CHN_RESP_CMD = "resp/cmd";
const char* CHN_STATUS = "status";
const char* CHN_ALARMS = "alarms";

static const char* TAG = "MqttHandler";




void begin(const char* broker, int port,
           const char* site, const char* location,
           const char* clientId,
           const char* username, const char* password) {

  uri_ = "mqtts://" + String(broker);
  site_ = site;
  location_ = location;
  //device_ = device;    // device is clientId
  clientId_ = clientId;
  username_ = username;
  password_ = password;

  locationBaseTopic_ = "sites/" + site_ + "/locations/" + location_;
  locationAlarmsTopic_ = locationBaseTopic_ + "/alarms";
  baseTopic_ = locationBaseTopic_ + "/devices/" + clientId_;

  // ESP-IDF 4.4 style config
  esp_mqtt_client_config_t mqtt_cfg = {};
  mqtt_cfg.broker.address.uri = uri_.c_str();  // broker address (hostname or IP)
  mqtt_cfg.broker.address.port = port;         // broker port
  mqtt_cfg.credentials.username = username;    // credentials
  mqtt_cfg.credentials.authentication.password = password;
  mqtt_cfg.credentials.client_id = clientId;

  // TLS config: secure but skip server verification
  Serial.println("Setting mqtt client certificate config...");
  mqtt_cfg.broker.verification.certificate = ca_cert;  // CA cert
  mqtt_cfg.broker.verification.skip_cert_common_name_check = false;
  mqtt_cfg.broker.verification.use_global_ca_store = false;
  Serial.println("...Done!");
  Serial.println("Starting mqtt client...");
  client = esp_mqtt_client_init(&mqtt_cfg);

  connect();

  Serial.printf("Initialized MQTT with URI %s\n", uri_.c_str());
}



bool connect() {
  esp_err_t err = esp_mqtt_client_start(client);
  if (err == ESP_OK) {
    Serial.println("MQTT client started");
    publishLocationAlarm("Device connected: " + clientId_);
    return true;
  } else {
    Serial.println("MQTT start failed");
    return false;
  }
}



void subscribe() {
  String fullTopic = baseTopic_ + "/req/#";
  return subscribe(fullTopic.c_str());
}

void subscribe(const char* topic) {
  int msg_id = esp_mqtt_client_subscribe(client, topic, 0);
  Serial.printf("Subscribed to %s, msg_id=%d\n", topic, msg_id);
}

bool publish(const char* channelSuffix, const String& payload) {
  String topic = baseTopic_ + "/" + channelSuffix;
  int msg_id = esp_mqtt_client_publish(client, topic.c_str(),
                                       payload.c_str(), 0, 1, 0);
  return msg_id != -1;
}

bool publishLocationAlarm(const String& payload) {
  int msg_id = esp_mqtt_client_publish(client, locationAlarmsTopic_.c_str(),
                                       payload.c_str(), 0, 1, 0);
  return msg_id != -1;
}

void setMessageHandler(esp_event_handler_t cb) {
  esp_mqtt_client_register_event(client, MQTT_EVENT_ANY, cb, NULL);
}



ParsedMessage parseTopic(const String& topic) {
  ParsedMessage result;
  result.valid = false;

  // Split into parts
  int partsCount = 0;
  String parts[7];  // we expect 7 segments: sites, siteGuid, locations, locationId, devices, deviceId, channel

  int start = 0;
  int end = topic.indexOf('/');
  while (end != -1 && partsCount < 7) {
    parts[partsCount++] = topic.substring(start, end);
    start = end + 1;
    end = topic.indexOf('/', start);
  }
  // last part
  if (partsCount < 7) {
    parts[partsCount++] = topic.substring(start);
  }

  // Validate structure
  if (partsCount == 7 && parts[0] == "sites" && parts[2] == "locations" && parts[4] == "devices") {

    result.siteGuid = parts[1];
    result.locationId = parts[3];
    result.deviceId = parts[5];
    result.channel = parts[6];
    result.valid = true;
  }

  return result;
}
}