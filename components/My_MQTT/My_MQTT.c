#include "My_MQTT.h"

#include <stdio.h>
#include "esp_log.h"
#include "esp_system.h"
#include "mqtt_client.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "cJSON.h"
#include "esp_sntp.h"
#include "time.h"
#include "window.c"
#include "window.h"
#include "My_BSP.h"
#include "DHT11.h"
#include "BH1750.h"
#include "AS608.h"

static const char *TAG = "MQTT_EXAMPLE";
esp_mqtt_client_handle_t client=NULL;

#define ENV_LUX_YUZHI 5000
#define TEMP_YUZHI 30
#define CO_YUZHI 50

float temperature = 0;
float Humidity = 0;
float CO = 0;
float Env_lux = 0;
int32_t LightSwitch = 0;
int32_t LightLuminance = 10;
int32_t CurtainPosition = 0;
int32_t Windows_position = 0;
int32_t VehACSwitch = 0;
int32_t LocalTimer = 0;
int32_t SRuntime = 0;
int32_t LockState = 0;
int32_t Rice_cooker_state = 0;

int32_t Now_CurtainPosition = 0;
int32_t Now_Windows_position = 0;

static void mqtt_test_task(void *pvParameters);
static void mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data);

static void decode_cJSON_Data(esp_mqtt_event_handle_t mqtt_event);
static void CurtainPosition_adjust_task(void *pvParameters);
static void Windows_position_adjust_task(void *pvParameters);

static void BSP_Get_Sensor_Data(void *pvParameters);
static void HCSR501_Task(void *pvParameters);
// static void FIRE_DETECT_Task(void *pvParameters);



static void Rice_cooker_work_task(void *pvParameters);
static void Before_Start_timer_callback(void* arg);
static void Work_timer_callback(void* arg);

static void initialize_sntp_cb(void);
void time_sync_notification_cb(struct timeval *tv);

struct tm get_time(void);

esp_timer_handle_t Before_Start_timer ,Work_timer;



void mqtt_app_start(void)
{
    esp_mqtt_client_config_t mqtt_cfg = {
    	.broker.address.hostname = Aliyun_host,
		.broker.address.transport = MQTT_TRANSPORT_OVER_TCP,
		.broker.address.port = Aliyun_port,
		.credentials.client_id = Aliyun_client_id,
		.credentials.username = Aliyun_username,
		.credentials.authentication.password = Aliyun_password,
    };

    client = esp_mqtt_client_init(&mqtt_cfg);
    /* The last argument may be used to pass data to the event handler, in this example mqtt_event_handler */
    esp_mqtt_client_register_event(client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);
    esp_mqtt_client_start(client);

    xTaskCreate(&mqtt_test_task, "mqtt_test_task", 4096, NULL, 5, NULL);
    xTaskCreate(&BSP_Get_Sensor_Data, "BSP_Get_Sensor_Data", 4096, NULL, 5, NULL);
    xTaskCreate(&HCSR501_Task, "HCSR501_Task", 4096, NULL, 5, NULL);
    // xTaskCreate(&FIRE_DETECT_Task, "FIRE_DETECT_Task", 4096, NULL, 5, NULL);

}



static void mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data)
{
    ESP_LOGD(TAG, "Event dispatched from event loop base=%s, event_id=%" PRIi32 "", base, event_id);
    esp_mqtt_event_handle_t event = event_data;
    switch ((esp_mqtt_event_id_t)event_id) {
    case MQTT_EVENT_DATA:
        
        decode_cJSON_Data(event);

        break;
    default:

        break;
    }
}


static void mqtt_test_task(void *pvParameters)
{

    char * mqtt_publish_data = NULL;

    cJSON * root =  cJSON_CreateObject();
    cJSON * item =  cJSON_CreateObject();

    cJSON_AddItemToObject(root, "id", cJSON_CreateNumber(1713970627185) );//根节点下添加
    cJSON_AddItemToObject(root, "version", cJSON_CreateString("1.0") );//根节点下添加
    cJSON_AddItemToObject(root, "method", cJSON_CreateString("thing.event.property.post") );//根节点下添加

    cJSON_AddItemToObject(root, "params", item);//root节点下添加semantic节点
    cJSON_AddItemToObject(item, "temperature", cJSON_CreateNumber(0) );
    cJSON_AddItemToObject(item, "Humidity", cJSON_CreateNumber(0) );
    cJSON_AddItemToObject(item, "CO", cJSON_CreateNumber(0) );
    cJSON_AddItemToObject(item, "Env_lux", cJSON_CreateNumber(0) );
    cJSON_AddItemToObject(item, "LightSwitch", cJSON_CreateNumber(0) );
    cJSON_AddItemToObject(item, "LightLuminance", cJSON_CreateNumber(0) );
    cJSON_AddItemToObject(item, "CurtainPosition", cJSON_CreateNumber(0) );
    cJSON_AddItemToObject(item, "Windows_position", cJSON_CreateNumber(0) );
    cJSON_AddItemToObject(item, "VehACSwitch", cJSON_CreateNumber(0) );
    cJSON_AddItemToObject(item, "LocalTimer", cJSON_CreateNumber(0) );
    cJSON_AddItemToObject(item, "SRuntime", cJSON_CreateNumber(0) );
    cJSON_AddItemToObject(item, "LockState", cJSON_CreateNumber(0) );

    mqtt_publish_data = cJSON_PrintUnformatted(root);

    while(1)
    {
    	cJSON_ReplaceItemInObject(item, "temperature", cJSON_CreateNumber(temperature) );
    	cJSON_ReplaceItemInObject(item, "Humidity", cJSON_CreateNumber(Humidity) );
    	cJSON_ReplaceItemInObject(item, "CO", cJSON_CreateNumber(CO) );
    	cJSON_ReplaceItemInObject(item, "Env_lux", cJSON_CreateNumber(Env_lux) );
    	cJSON_ReplaceItemInObject(item, "LightSwitch", cJSON_CreateNumber(LightSwitch) );
    	cJSON_ReplaceItemInObject(item, "LightLuminance", cJSON_CreateNumber(LightLuminance) );
    	cJSON_ReplaceItemInObject(item, "CurtainPosition", cJSON_CreateNumber(CurtainPosition) );
    	cJSON_ReplaceItemInObject(item, "Windows_position", cJSON_CreateNumber(Windows_position) );
    	cJSON_ReplaceItemInObject(item, "VehACSwitch", cJSON_CreateNumber(VehACSwitch) );
    	cJSON_ReplaceItemInObject(item, "LocalTimer", cJSON_CreateNumber(LocalTimer) );
    	cJSON_ReplaceItemInObject(item, "SRuntime", cJSON_CreateNumber(SRuntime) );
    	cJSON_ReplaceItemInObject(item, "LockState", cJSON_CreateNumber(LockState) );
        mqtt_publish_data = cJSON_PrintUnformatted(root);

       esp_mqtt_client_publish(client, Aliyun_topic, mqtt_publish_data, strlen(mqtt_publish_data), 1, 0);

       vTaskDelay(1000 / portTICK_PERIOD_MS);
	}
    vTaskDelete(NULL);
}


//https://www.cnblogs.com/catgatp/p/6379955.html
static void decode_cJSON_Data(esp_mqtt_event_handle_t mqtt_event)
{
	esp_mqtt_event_handle_t event = mqtt_event;

	cJSON * root = NULL;
	cJSON * item = NULL;//cjson对象
	cJSON * para = NULL;//cjson对象

    root = cJSON_Parse(event->data);
    item = cJSON_GetObjectItem(root, "params");

    //调节灯的开关
	para = cJSON_GetObjectItem(item, "LightSwitch");
	if( para ){
		LightSwitch = para->valueint;
		LED_PWM_EN_Set(LightSwitch,LightLuminance);
		printf("LightSwitch:%d\n", para->valueint);
	}
	//调节灯的亮度
	para = cJSON_GetObjectItem(item, "LightLuminance");
	if( para ){
		LightLuminance = para->valueint;
		LED_PWM_EN_Set(LightSwitch,LightLuminance);
		printf("LightLuminance:%d\n", para->valueint);
	}
	//调节窗帘的位置
	para = cJSON_GetObjectItem(item, "CurtainPosition");
	if( para ){
		CurtainPosition = para->valueint;
		xTaskCreate(&CurtainPosition_adjust_task, "CurtainPosition_adjust_task", 4096, NULL, 5, NULL);
		printf("CurtainPosition:%d\n", para->valueint);
	}
	//调节窗户的位置
	para = cJSON_GetObjectItem(item, "Windows_position");
	if( para ){
		Windows_position = para->valueint;
		xTaskCreate(&Windows_position_adjust_task, "Windows_position_adjust_task", 4096, NULL, 5, NULL);
		printf("Windows_position:%d\n", para->valueint);
	}
	//调节空调的开关
	para = cJSON_GetObjectItem(item, "VehACSwitch");
	if( para ){
		VehACSwitch = para->valueint;
		FAN_1_Set(VehACSwitch);
		printf("VehACSwitch:%d\n", para->valueint);
	}
	//调节电饭煲多久开启
	para = cJSON_GetObjectItem(item, "LocalTimer");
	if( para ){
		LocalTimer = para->valueint;
//		xTaskCreate(&Rice_cooker_work_task, "Rice_cooker_work_task", 4096, NULL, 5, NULL);
		printf("LocalTimer:%d\n", para->valueint);

		//调节电饭煲开启多久
		para = cJSON_GetObjectItem(item, "SRuntime");
		if( para ){
			SRuntime = para->valueint;
			xTaskCreate(&Rice_cooker_work_task, "Rice_cooker_work_task", 4096, NULL, 5, NULL);
			printf("SRuntime:%d\n", para->valueint);
		}
	}
}


static void CurtainPosition_adjust_task(void *pvParameters)
{
	Curtain_Motor_Set(abs(CurtainPosition-Now_CurtainPosition));
	Now_CurtainPosition = CurtainPosition;
	vTaskDelete(NULL);
}


static void Windows_position_adjust_task(void *pvParameters)
{
	Windows_Motor_Set(abs(Windows_position-Now_Windows_position));
	Now_Windows_position = Windows_position;
	vTaskDelete(NULL);
}


static void BSP_Get_Sensor_Data(void *pvParameters)
{

	DHT11_init();
	BH1750_System_Init();
	initialize_sntp_cb();

    //-------------指纹识别模块初始化---------------//
    AS608_init();

	while(1)
	{
		CO = MQ7_CO_Get_Data();
		if( CO - CO_YUZHI >= 0 ){
			Windows_position = 20;
			xTaskCreate(&Windows_position_adjust_task, "Windows_position_adjust_task", 4096, NULL, 5, NULL);
		}else{
			if( 0 == gpio_get_level(RAIN_IN) ){
				vTaskDelay(50 / portTICK_PERIOD_MS);
				if( 0 == gpio_get_level(RAIN_IN) ){
					Windows_position = 0;
					xTaskCreate(&Windows_position_adjust_task, "Windows_position_adjust_task", 4096, NULL, 5, NULL);
				}else{;}
			}else{
				Windows_position = 10;
				xTaskCreate(&Windows_position_adjust_task, "Windows_position_adjust_task", 4096, NULL, 5, NULL);
			}
		}

		temperature = DHT11_read().temperature;
		Humidity = DHT11_read().humidity;

		if( (temperature - TEMP_YUZHI) > 0 ){
			VehACSwitch = 1;
			FAN_1_Set(VehACSwitch);
		} else {
			VehACSwitch = 0;
			FAN_1_Set(VehACSwitch);
		}

		Env_lux = f32BH1750_GetAmbientLight(&mySensor);
		if( Env_lux <= ENV_LUX_YUZHI ){
			CurtainPosition = 20;
			xTaskCreate(&CurtainPosition_adjust_task, "CurtainPosition_adjust_task", 4096, NULL, 5, NULL);
		} else {
			CurtainPosition = 0;
			xTaskCreate(&CurtainPosition_adjust_task, "CurtainPosition_adjust_task", 4096, NULL, 5, NULL);
		}

		//指纹识别模块有手按下
		if( 1 == gpio_get_level(AS608_WAKE_OUT) ){
			LED_PWM_EN_Set(!LightSwitch,LightLuminance);
			vTaskDelay(50 / portTICK_PERIOD_MS);
			LED_PWM_EN_Set(LightSwitch,LightLuminance);
			char state_door = press_FR();
			if(1==state_door){
				LockState = 0; //门禁状态正常
				//开门
			    SG90_change(90);
				LED_RED_Set(0);
				vTaskDelay(2000 / portTICK_PERIOD_MS);
				SG90_PWM_EN_Set(25);//关门
//				MUSIC_PLAY_Set();
			}else if ( 0 == state_door ) {
				LockState = 1;//门禁状态不正常，有人非法进入
				//SG90_PWM_EN_Set(25);//关门
				SG90_change(0);
				LED_RED_Set(1);
			}else{
				;
			}
		}

		vTaskDelay( 1000 / portTICK_PERIOD_MS);
	}
	vTaskDelete(NULL);
}



static void Rice_cooker_work_task(void *pvParameters)
{
	if( 0 == esp_timer_is_active(Before_Start_timer) )
	{
	    const esp_timer_create_args_t Before_Start_timer_args = {
	            .callback = &Before_Start_timer_callback,
	            .name = "one-shot"
	    };//单次定时器配置
	    ESP_ERROR_CHECK(esp_timer_create(&Before_Start_timer_args, &Before_Start_timer));
	    ESP_ERROR_CHECK(esp_timer_start_once(Before_Start_timer, 1000000*60 ));
	    printf("esp_timer_start Before_Start_timer\r\n");
	}


	vTaskDelete(NULL);
}


static void Before_Start_timer_callback(void* arg)
{
	LocalTimer = LocalTimer - 1 ;

	if( LocalTimer == 0 )
	{
		Rice_cooker_state = 1;
		RELAY_IN_Set(Rice_cooker_state);
		printf("Rice_cooker is working...\r\n");

		const esp_timer_create_args_t Work_timer_args = {
				.callback = &Work_timer_callback,
				.name = "one-shot"
		};//单次定时器配置
		ESP_ERROR_CHECK(esp_timer_create(&Work_timer_args, &Work_timer));
		ESP_ERROR_CHECK(esp_timer_start_once(Work_timer, 1000000*60 ));
		printf("esp_timer_start Work_timer\r\n");
	}
	else
	{
		ESP_ERROR_CHECK(esp_timer_start_once(Before_Start_timer, 1000000*60 ));
	}

}


static void Work_timer_callback(void* arg)
{
	SRuntime = SRuntime - 1 ;

	if( 0 == SRuntime )
	{
		Rice_cooker_state = 0;
		RELAY_IN_Set(Rice_cooker_state);
		printf("Rice_cooker is work finish\r\n");
	}
	else
	{
		ESP_ERROR_CHECK(esp_timer_start_once(Work_timer, 1000000*60 ));
	}

}


static void initialize_sntp_cb(void)
{
    ESP_LOGI(TAG, "Initializing SNTP");
    esp_sntp_setoperatingmode(SNTP_OPMODE_POLL);
    esp_sntp_setservername(0, "cn.ntp.org.cn");     // 设置访问服务器
    esp_sntp_setservername(1, "pool.ntp.org");
    esp_sntp_setservername(2, "210.72.145.44");     // 国家授时中心服务器 IP 地址
    //开启一个 SNTP server(节省资源考虑), 如果用户需开启多个 SNTP server, 请配置menuconfig
    esp_sntp_set_time_sync_notification_cb(time_sync_notification_cb);
    //设置时间同步模式
    esp_sntp_set_sync_mode(SNTP_SYNC_MODE_SMOOTH);

    esp_sntp_init();
}



void time_sync_notification_cb(struct timeval *tv)
{
    time_t now = 0;
    struct tm timeinfo = {0};

    time(&now);
    localtime_r(&now, &timeinfo);

    char strftime_buf[64];

    setenv("TZ", "CST-8", 1);
    tzset();
    localtime_r(&now, &timeinfo);
    strftime(strftime_buf, sizeof(strftime_buf), "%c", &timeinfo);
    ESP_LOGI(TAG,  "The time in time_zone:%s\r\n", strftime_buf);
    printf("===============set sntp config successfully==================\r\n");
}



struct tm get_time(void)
{
	struct tm timeinfo = {0};

    time_t now;
    time(&now);                         // 获取网络时间, 64bit的秒计数

    localtime_r(&now, &timeinfo);       // 转换成具体的时间参数
    ESP_LOGI("get_time", "%4d-%02d-%02d %02d:%02d:%02d week:%d", timeinfo.tm_year + 1900, timeinfo.tm_mon + 1,
        timeinfo.tm_mday, timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec, timeinfo.tm_wday);
    return timeinfo;
}


static void HCSR501_Task(void *pvParameters)
{
	while(1)
	{
		//人体红外识别模块识别到人体
		if( 1 == gpio_get_level(HCSR501_OUT) ){
			ESP_LOGI("HCSR501_Task","HCSR501_OUT");
			LED_BLUE_Set(1);
			vTaskDelay(5000 / portTICK_PERIOD_MS);
			LED_BLUE_Set(0);
		} else {
			LED_BLUE_Set(0);
		}
		vTaskDelay(1000 / portTICK_PERIOD_MS);
	}
}









