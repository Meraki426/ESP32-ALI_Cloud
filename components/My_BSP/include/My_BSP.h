#ifndef _MY_BSP_
#define _MY_BSP_

//风扇输出控制
#define     LED_RED     41
#define     LED_RED_PIN_SEL      ((1ULL<<LED_RED))

//风扇输出控制
#define     LED_BLUE     42
#define     LED_BLUE_PIN_SEL      ((1ULL<<LED_BLUE))

//风扇输出控制
#define     FAN_1_EN     45
#define     FAN_1_EN_PIN_SEL      ((1ULL<<FAN_1_EN))


//继电器输出控制
#define     HUM_IN     7
#define     HUM_IN_PIN_SEL      ((1ULL<<HUM_IN))

//蜂鸣器控制
#define     BEEP_IN     15
#define     BEEP_IN_PIN_SEL      ((1ULL<<BEEP_IN))

//电机输出控制
#define     MOTOR_IN_A   12
#define     MOTOR_IN_B   11
#define     MOTOR_IN_C   10
#define     MOTOR_IN_D   9
#define     MOTOR_IN_A_PIN_SEL      ((1ULL<<MOTOR_IN_A))
#define     MOTOR_IN_B_PIN_SEL      ((1ULL<<MOTOR_IN_B))
#define     MOTOR_IN_C_PIN_SEL      ((1ULL<<MOTOR_IN_C))
#define     MOTOR_IN_D_PIN_SEL      ((1ULL<<MOTOR_IN_D))

//高亮LED灯的PWM输出
#define     LED_PWM_EN     21
#define     LED_PWM_EN_PIN_SEL      ((1ULL<<LED_PWM_EN))

//高亮LED灯的PWM输出
#define     SG90_PWM_EN     40
#define     SG90_PWM_EN_PIN_SEL      ((1ULL<<SG90_PWM_EN))

//人体红外感应输入
#define     HCSR501_OUT     13
#define     HCSR501_OUT_PIN_SEL      ((1ULL<<HCSR501_OUT))

//指纹识别模块的中断输入信号
#define     AS608_WAKE_OUT     16
#define     AS608_WAKE_OUT_PIN_SEL      ((1ULL<<AS608_WAKE_OUT))

//雨量传感器控制
#define     RAIN_IN     39
#define     RAIN_IN_PIN_SEL      ((1ULL<<RAIN_IN))

// //火灾传感器
// #define     FIRE_IN     38
// #define     FIRE_IN_PIN_SEL      ((1ULL<<FIRE_IN))



#define EXAMPLE_ADC1_CHAN0          ADC_CHANNEL_0
#define EXAMPLE_ADC_ATTEN           ADC_ATTEN_DB_11


// 定义卡尔曼滤波器的结构体
typedef struct {
    float Q; // 测量过程的协方差
    float R; // 测量误差的协方差
    float X; // 状态估计值
    float P; // 估计误差的协方差
    float K; // 卡尔曼增益
} KalmanFilter;




void BSP_Init(void);

void FAN_1_Set( int32_t ON_OFF );
void MUSIC_PLAY_Slow_Audio( void );
void MUSIC_PLAY_Set( void );
void RELAY_IN_Set( int32_t ON_OFF );
void Curtain_Motor_Set( int32_t MotorPosition );
void Windows_Motor_Set( int32_t MotorPosition );
void LED_PWM_EN_Set( int32_t ON_OFF , int32_t Luminance );
void SG90_PWM_EN_Set( int32_t position );
float MQ7_CO_Get_Data(void);

void LED_RED_Set( int32_t ON_OFF );
void LED_BLUE_Set( int32_t ON_OFF );

#endif
