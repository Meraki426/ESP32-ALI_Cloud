#include <stdio.h>
#include "esp_log.h"
#include "esp_system.h"
#include "math.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_continuous.h"

#include "driver/gpio.h"
#include "driver/ledc.h"

#include "My_BSP.h"


static const char *TAG = "My_BSP";

bool do_calibration1_chan0=0;
adc_oneshot_unit_handle_t adc1_handle;
adc_cali_handle_t adc1_cali_chan0_handle = NULL;
KalmanFilter kfp;

static bool example_adc_calibration_init(adc_unit_t unit, adc_channel_t channel, adc_atten_t atten, adc_cali_handle_t *out_handle);
static void kalmanFilterInit(KalmanFilter *kf, float Q, float R, float initialX, float initialP);
static float kalmanFilterUpdate(KalmanFilter *kf, float measurement);

void BSP_Init(void)
{

	//-------------空调控制接口，风扇---------------//
    gpio_config_t io_conf;                                  //配置GPIO结构体
    io_conf.intr_type = GPIO_INTR_DISABLE;                  //不使能GPIO中断
    io_conf.mode = GPIO_MODE_OUTPUT;                         //GPIO输入模式
    io_conf.pull_down_en = 0;                               //下拉不使能
    io_conf.pull_up_en = 0;                                 //上拉使能

    io_conf.pin_bit_mask = FAN_1_EN_PIN_SEL;  				//GPIO输入引脚选择
    gpio_config(&io_conf);                                  //配置IO参数

    // io_conf.pin_bit_mask = MUSIC_PLAY_PIN_SEL;  			//GPIO输入引脚选择
    // gpio_config(&io_conf);                                  //配置IO参数
//    MUSIC_PLAY_Slow_Audio();

    //-------------湿度控制接口---------------//
    io_conf.pin_bit_mask = HUM_IN_PIN_SEL;  				//GPIO输入引脚选择
    gpio_config(&io_conf);                                  //配置IO参数

    //-------------蜂鸣器控制接口---------------//
    io_conf.pin_bit_mask = BEEP_IN_PIN_SEL;  				//GPIO输入引脚选择
    gpio_config(&io_conf);                                  //配置IO参数

    //-------------红色LED引脚---------------//
    io_conf.pin_bit_mask = LED_RED_PIN_SEL;  				//GPIO输入引脚选择
    gpio_config(&io_conf);                                  //配置IO参数

    //-------------绿色LED引脚---------------//
    io_conf.pin_bit_mask = LED_BLUE_PIN_SEL;  				//GPIO输入引脚选择
    gpio_config(&io_conf);                                  //配置IO参数

    //-------------电机控制接口---------------//
    io_conf.pin_bit_mask = MOTOR_IN_A_PIN_SEL;  			//GPIO输入引脚选择
    gpio_config(&io_conf);                                  //配置IO参数

    io_conf.pin_bit_mask = MOTOR_IN_B_PIN_SEL;  			//GPIO输入引脚选择
    gpio_config(&io_conf);                                  //配置IO参数

    io_conf.pin_bit_mask = MOTOR_IN_C_PIN_SEL;  			//GPIO输入引脚选择
    gpio_config(&io_conf);                                  //配置IO参数

    io_conf.pin_bit_mask = MOTOR_IN_D_PIN_SEL;  			//GPIO输入引脚选择
    gpio_config(&io_conf);                                  //配置IO参数

    //-------------补光灯---------------//

    ledc_timer_config_t led_ledc_timer = {
    	.duty_resolution = LEDC_TIMER_10_BIT,	// PWM占空比分辨率
    	.freq_hz = 1000,						// PWM信号频率
    	.speed_mode = LEDC_LOW_SPEED_MODE,		// 定时器模式
    	.timer_num = LEDC_TIMER_0				// 定时器序号;使用哪个定时器0-3;
    };
    // 配置定时器0的高速通道
    ledc_timer_config(&led_ledc_timer);

    ledc_channel_config_t led_ledc_channel = {
    	.channel =	LEDC_CHANNEL_0,	// LED控制器通道号,
    	.duty = 0,
    	.gpio_num = LED_PWM_EN,				// LED控制器通道对应GPIO,
    	.speed_mode = LEDC_LOW_SPEED_MODE, // 模式,
    	.timer_sel = LEDC_TIMER_0,   		// 使用哪个定时器0-3
    };
    // 配置LED控制器
    ledc_channel_config(&led_ledc_channel);


    //-------------舵机 50Hz ---------------//

    ledc_timer_config_t sg90_ledc_timer = {
    	.duty_resolution = LEDC_TIMER_10_BIT,	// PWM占空比分辨率
    	.freq_hz = 50,						// PWM信号频率
    	.speed_mode = LEDC_LOW_SPEED_MODE,		// 定时器模式
    	.timer_num = LEDC_TIMER_1				// 定时器序号;使用哪个定时器0-3;
    };
    // 配置定时器0的高速通道
    ledc_timer_config(&sg90_ledc_timer);

    ledc_channel_config_t sg90_ledc_channel = {
    	.channel =	LEDC_CHANNEL_1,	// LED控制器通道号,
    	.duty = 0,
    	.gpio_num = SG90_PWM_EN,			// LED控制器通道对应GPIO,
    	.speed_mode = LEDC_LOW_SPEED_MODE, // 模式,
    	.timer_sel = LEDC_TIMER_1,   		// 使用哪个定时器0-3
    };
    // 配置LED控制器
    ledc_channel_config(&sg90_ledc_channel);

    SG90_PWM_EN_Set(25);//关门
//    SG90_PWM_EN_Set(75);//开门

    //-------------人体传感器---------------//
    io_conf.mode = GPIO_MODE_INPUT;                         //GPIO输入模式
    io_conf.pin_bit_mask = HCSR501_OUT_PIN_SEL;  			//GPIO输入引脚选择
    gpio_config(&io_conf);                                  //配置IO参数


    //-------------雨量传感器---------------//
    io_conf.mode = GPIO_MODE_INPUT;                         //GPIO输入模式
    io_conf.pin_bit_mask = RAIN_IN_PIN_SEL;  			//GPIO输入引脚选择
    gpio_config(&io_conf);                                  //配置IO参数


    //-------------CO传感器---------------//
    //-------------ADC1 Init---------------//

    adc_oneshot_unit_init_cfg_t init_config1 = {
        .unit_id = ADC_UNIT_1,
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&init_config1, &adc1_handle));

    //-------------ADC1 Config---------------//
    adc_oneshot_chan_cfg_t config = {
        .bitwidth = ADC_BITWIDTH_DEFAULT,
        .atten = EXAMPLE_ADC_ATTEN,
    };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc1_handle, EXAMPLE_ADC1_CHAN0, &config));

    //-------------ADC1 Calibration Init---------------//
    do_calibration1_chan0 = example_adc_calibration_init(ADC_UNIT_1, EXAMPLE_ADC1_CHAN0, EXAMPLE_ADC_ATTEN, &adc1_cali_chan0_handle);

    kalmanFilterInit(&kfp, 0.01, 0.1, 0, 1);


    //-------------指纹传感器---------------//
    io_conf.mode = GPIO_MODE_INPUT;                         //GPIO输入模式
    io_conf.pin_bit_mask = AS608_WAKE_OUT_PIN_SEL;  		//GPIO输入引脚选择
    gpio_config(&io_conf);                                  //配置IO参数


}


void FAN_1_Set( int32_t ON_OFF )
{
	if( ON_OFF ){
		gpio_set_level(FAN_1_EN,1);
	} else {
		gpio_set_level(FAN_1_EN,0);
	}
}

void LED_RED_Set( int32_t ON_OFF )
{
	if( ON_OFF ){
		gpio_set_level(LED_RED,1);
	} else {
		gpio_set_level(LED_RED,0);
	}
}

void LED_BLUE_Set( int32_t ON_OFF )
{
	if( ON_OFF ){
		gpio_set_level(LED_BLUE,1);
	} else {
		gpio_set_level(LED_BLUE,0);
	}
}


void RELAY_IN_Set( int32_t ON_OFF )
{
	if( ON_OFF ){
		gpio_set_level(HUM_IN,1);
	} else {
		gpio_set_level(HUM_IN,0);
	}
}

void Curtain_Motor_Set( int32_t MotorPosition )
{
	gpio_set_level(MOTOR_IN_A,1);
	gpio_set_level(MOTOR_IN_B,0);
	vTaskDelay( MotorPosition*100 / portTICK_PERIOD_MS);
	gpio_set_level(MOTOR_IN_A,0);
	gpio_set_level(MOTOR_IN_B,0);
}

void Windows_Motor_Set( int32_t MotorPosition )
{
	gpio_set_level(MOTOR_IN_C,1);
	gpio_set_level(MOTOR_IN_D,0);
	vTaskDelay( MotorPosition*100 / portTICK_PERIOD_MS);
	gpio_set_level(MOTOR_IN_C,0);
	gpio_set_level(MOTOR_IN_D,0);
}


void LED_PWM_EN_Set( int32_t ON_OFF , int32_t Luminance )
{
	if( ON_OFF ){
		ledc_set_duty(LEDC_LOW_SPEED_MODE,LEDC_CHANNEL_0,Luminance*10);
		ledc_update_duty(LEDC_LOW_SPEED_MODE,LEDC_CHANNEL_0);
	} else {
		ledc_set_duty(LEDC_LOW_SPEED_MODE,LEDC_CHANNEL_0,0);
		ledc_update_duty(LEDC_LOW_SPEED_MODE,LEDC_CHANNEL_0);
	}
}

/*
 * 20ms:50Hz
 * 0.5ms~2.5ms
 * 2.5%~12.5%
 * MAX:1000,range:25~125
 *
 * 25:  0°位置
 * 75:  中间位置
 * 125: 180°位置
 * */
//position:Duty
void SG90_PWM_EN_Set( int32_t position )
{
	ledc_set_duty(LEDC_LOW_SPEED_MODE,LEDC_CHANNEL_1,position);
	ledc_update_duty(LEDC_LOW_SPEED_MODE,LEDC_CHANNEL_1);
}


/*---------------------------------------------------------------
        ADC Calibration
---------------------------------------------------------------*/
static bool example_adc_calibration_init(adc_unit_t unit, adc_channel_t channel, adc_atten_t atten, adc_cali_handle_t *out_handle)
{
    adc_cali_handle_t handle = NULL;
    esp_err_t ret = ESP_FAIL;
    bool calibrated = false;

#if ADC_CALI_SCHEME_CURVE_FITTING_SUPPORTED
    if (!calibrated) {
        ESP_LOGI(TAG, "calibration scheme version is %s", "Curve Fitting");
        adc_cali_curve_fitting_config_t cali_config = {
            .unit_id = unit,
            .chan = channel,
            .atten = atten,
            .bitwidth = ADC_BITWIDTH_DEFAULT,
        };
        ret = adc_cali_create_scheme_curve_fitting(&cali_config, &handle);
        if (ret == ESP_OK) {
            calibrated = true;
        }
    }
#endif

    *out_handle = handle;
    if (ret == ESP_OK) {
        ESP_LOGI(TAG, "Calibration Success");
    } else if (ret == ESP_ERR_NOT_SUPPORTED || !calibrated) {
        ESP_LOGW(TAG, "eFuse not burnt, skip software calibration");
    } else {
        ESP_LOGE(TAG, "Invalid arg or no memory");
    }

    return calibrated;
}


float MQ7_CO_Get_Data(void)
{
	static int adc_raw=0;
	static int vol=0;

	static float RL = 10.00;  // RL阻值
	static float R0 = 8.00;
	static float Kalman_PPM = 0;

    ESP_ERROR_CHECK(adc_oneshot_read(adc1_handle, EXAMPLE_ADC1_CHAN0, &adc_raw));
//    ESP_LOGI(TAG, "ADC%d Channel[%d] Raw Data: %d", ADC_UNIT_1 + 1, EXAMPLE_ADC1_CHAN0, adc_raw);
    if (do_calibration1_chan0) {
        ESP_ERROR_CHECK(adc_cali_raw_to_voltage(adc1_cali_chan0_handle, adc_raw, &vol));
//        ESP_LOGI(TAG, "ADC%d Channel[%d] Cali Voltage: %d mV", ADC_UNIT_1 + 1, EXAMPLE_ADC1_CHAN0, voltage);

        float voltage = 3.3f * vol / 4096.f;
        voltage = ( (float)( (int)( (voltage+0.005)*100 ) ) )/100;
        float RS = (3.3f - ((float)voltage/1000)) / ((float)voltage/1000) * RL;
        Kalman_PPM = kalmanFilterUpdate( &kfp , (98.322f * pow(RS/R0, -1.458f))*1000000 );
//        ESP_LOGI(TAG, "CO: %f ppm", ppm);
        return Kalman_PPM;
    }
    return 0;
}

// 初始化卡尔曼滤波器
static void kalmanFilterInit(KalmanFilter *kf, float Q, float R, float initialX, float initialP) {
    kf->Q = Q;
    kf->R = R;
    kf->X = initialX;
    kf->P = initialP;
}

// 更新卡尔曼滤波器
static float kalmanFilterUpdate(KalmanFilter *kf, float measurement) {
    // 预测步骤
    kf->X = kf->X + 0;
    kf->P = kf->P + kf->Q;

    // 更新步骤
    kf->K = kf->P / (kf->P + kf->R);
    kf->X = kf->X + kf->K * (measurement - kf->X);
    kf->P = (1 - kf->K) * kf->P;

    return kf->X;
}


