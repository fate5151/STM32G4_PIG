/*
 * clpl_calculate_servo.h
 *
 *  Created on: Jul 3, 2025
 *      Author: ASUS
 */

#ifndef USER_CLOUD_CONSOLE_CLPL_CALCULATE_SERVO_H_
#define USER_CLOUD_CONSOLE_CLPL_CALCULATE_SERVO_H_
#include "main.h"

#define ALT 34.1f   // 系统高度（根据实际需求调整）
#define INR  10.0f  // 固有半径（根据实际需求调整）
#define C3 38.0f   // 底座到原点距离（根据实际需求调整）

/*云台变量声明区*/
extern uint8_t is_homing;  //归位标志
typedef struct Gimbal_Para {
	    uint16_t current_x;      // 当前X轴角度
	    uint16_t current_y;      // 当前Y轴角度
	    uint16_t target_x;       // 目标X轴角度
	    uint16_t target_y;       // 目标Y轴角度
	    uint8_t is_initialized;  // 初始化完成标志
	    uint8_t is_moving;       // 运动状态标志
} Gimbal_Para;

extern Gimbal_Para Cloud_Console_gimbal;  // 初始状态

/*云台控制区*/
//坐标转换成角度
void Calculate_Angle_Init(void);
//角度更新函数
void Cloud_Console_Update_Angle(void);
//云台初始化
void Cloud_Console_Init(void);
//云台归位函数
void Cloud_Console_homing(void);
#endif /* USER_CLOUD_CONSOLE_CLPL_CALCULATE_SERVO_H_ */
