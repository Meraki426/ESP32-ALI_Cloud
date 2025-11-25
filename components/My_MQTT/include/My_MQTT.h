#ifndef _MY_MQTT_
#define _MY_MQTT_


/* ESP32-S3 智能家居设备 */
/*Broker Address：${YourProductKey}.iot-as-mqtt.${YourRegionId}.aliyuncs.com*/
#define   Aliyun_host       "iot-06z00f8h6ravzqy.mqtt.iothub.aliyuncs.com"
#define   Aliyun_port       1883
/*Client ID：     ${ClientID}|securemode=${Mode},signmethod=${SignMethod}|*/
#define   Aliyun_client_id  "k18kpIktyls.ESP32-SMART-HOME|securemode=2,signmethod=hmacsha256,timestamp=1715354813742|"
/*User Name：     ${DeviceName}&${ProductKey}*/
#define   Aliyun_username   "ESP32-SMART-HOME&k18kpIktyls"
#define   Aliyun_password   "b336366d1396ce60f89d96c0bcdd170e7035b8ac36ab63947435114f037166e4"
#define   Aliyun_topic "/sys/k18kpIktyls/ESP32-SMART-HOME/thing/event/property/post"

void mqtt_app_start(void);

#endif
