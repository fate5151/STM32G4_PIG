#include "clpl_calculate_servo.h"

/*云台变量声明区*/
uint8_t is_homing;  //归位标志
Gimbal_Para Cloud_Console_gimbal ={90,  90,  90,  90,  0,  0};  // 初始状态

/*数据处理区*/
// 计算OA和AB距离
void Calculate_Distances(Point A, Point B, float* OA, float* AB)
{
    *OA = sqrtf(A.m * A.m + A.n * A.n);
    *AB = sqrtf((B.m - A.m) * (B.m - A.m) + (B.n - A.n) * (B.n - A.n));
}
//坐标转化为角度
//XAngle角度计算
uint16_t Calculate_XAngle(int16_t delta_m, int16_t delta_n)
{
	int16_t Angle_Requested = 0;
	uint16_t Angle_Aim = 0;
	// 避免除零错误
	if (delta_m == 0) {
		// 垂直线，角度为90度
		Angle_Requested  = 90;
		Angle_Aim = Angle_Requested;
	} else {
		// 计算正切值并转换为角度
		float tangent = (float)delta_n / (float)delta_m;
		Angle_Requested  = atanf(tangent) * (180.0/ M_PI);
	}
	if ( delta_n == 0){
		// 平行线，角度为0或180度
		Angle_Requested  =  (delta_m > 0) ? 0 : 180;
		Angle_Aim = Angle_Requested;
	}else if (delta_m > 0 && delta_n > 0){
		Angle_Aim = Angle_Requested;
	}else if (delta_m < 0 && delta_n > 0){
		Angle_Aim = 180 + Angle_Requested;
	}else if (delta_m > 0 && delta_n < 0){
		Angle_Aim = 0;
	}else if (delta_m < 0 && delta_n < 0){
		Angle_Aim = 0;
	}
	return Angle_Aim;
}
//YAngle角度计算
uint16_t Calculate_YAngle(Point A, Point B)
{
    float OA, AB;
    Calculate_Distances(A, B, &OA, &AB);
    // 检查OA是否为0（避免除零错误）
    if (fabsf(OA) < 1e-6f) {
        return 90; // 默认水平角度
    }
    // 计算参数AB之间的实际距离abr
    float abr = (AB / OA) * C3;
    // 计算中间变量R = √(abr² + ALT²)
    float R = sqrtf(abr * abr + ALT * ALT);
    // 检查R是否为0（避免除零错误）
    if (fabsf(R) < 1e-6f) {
        return 90; // 默认水平角度
    }
    // 检查参数有效性（| INR/R | ≤ 1）
    float arg = INR / R;
    if (fabsf(arg) > 1.0f) {
        return 90; // 默认水平角度
    }
    // 计算角度
    float theta = atan2f(abr, ALT); // 使用atan2函数处理象限
    float alpha = asinf(arg);    // 计算反正弦
    // 使用k=1计算y值：y = theta + π - alpha
    //float y_rad = theta + M_PI - alpha;
    // 使用k=0计算y值：y = theta + alpha
    float y_rad = theta +  alpha;
    // 转换为角度 (0-360度)
    float y_deg = y_rad * (180.0f / M_PI);
    // 云台Y轴角度范围是0-180度
    if (y_deg > 180) {
        // 如果超过180度，映射回0-180范围
        y_deg = 360 - y_deg;
    }
    return (uint16_t)y_deg;
}

void Calculate_Angle_Init(void)
{
	int16_t delta_m = PointA.m - PointB.m;
	int16_t delta_n = PointA.n - PointB.n;

	// 计算X轴角度（水平方向）
	 uint16_t x_angle = Calculate_XAngle(delta_m, delta_n);
	 // 计算Y轴角度（俯仰方向）使用数学推导的x角度
	 uint16_t y_angle = Calculate_YAngle(PointA, PointB);
	//更新目标角度
	Cloud_Console_gimbal.target_x = x_angle;
	Cloud_Console_gimbal.target_y = y_angle;
	//设置运动状态
	Cloud_Console_gimbal.is_moving = 1;
	// 设置角度计算标志
	angle_calculation_requested = 0;
}

/*云台控制区*/
//设置云台角度
void Cloud_Console_Set_Angle(uint16_t x_angle, uint16_t y_angle)
{
	// 角度限幅保护
	x_angle = (x_angle > 180) ? 180 : (x_angle < 0) ? 0 : x_angle;
	y_angle = (y_angle > 180) ? 180 : (y_angle < 0) ? 0 : y_angle;

	// 计算PWM脉宽 (500-2500μs对应0-180°)
	uint16_t x_duty = 500 +  (x_angle * 2000) / 180;
	uint16_t y_duty = 500 +  (y_angle * 2000) / 180;

	// 更新PWM输出
	__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_3, x_duty);
	__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, y_duty);

	//更新当前角度状态值
	Cloud_Console_gimbal.current_x = x_angle;

	Cloud_Console_gimbal.current_y = y_angle;

}

// 非阻塞式角度更新函数 (在主循环中调用)
void Cloud_Console_Update_Angle(void)
{
	static uint32_t last_update = 0;
	uint32_t now = HAL_GetTick();

	// 20ms更新一次 (50Hz)
	if (now - last_update < 20) return;
	last_update = now;

	// 不需要移动时直接返回
	if (! Cloud_Console_gimbal.is_moving) return;

	// 计算移动方向
	int8_t x_direction = (Cloud_Console_gimbal.current_x < Cloud_Console_gimbal.target_x) ? 1 :
				  (Cloud_Console_gimbal.current_x > Cloud_Console_gimbal.target_x) ? -1 : 0;

	int8_t y_direction = (Cloud_Console_gimbal.current_y < Cloud_Console_gimbal.target_y) ? 1 :
				  (Cloud_Console_gimbal.current_y > Cloud_Console_gimbal.target_y) ? -1 : 0;

	 // 计算移动步长 (根据距离动态调整)
	uint8_t step = 1;
	uint16_t x_dist = abs(Cloud_Console_gimbal.current_x - Cloud_Console_gimbal.target_x);
	uint16_t y_dist = abs(Cloud_Console_gimbal.current_y - Cloud_Console_gimbal.target_y);

	if (x_dist > 30 || y_dist > 30) step = 3;  // 远距离快速移动
	else if (x_dist > 10 || y_dist > 10) step = 2;  // 中距离中速

	// 更新角度
	uint16_t new_x = Cloud_Console_gimbal.current_x ;
	uint16_t new_y = Cloud_Console_gimbal.current_y ;

	if (x_direction != 0){
		int16_t potential_x = new_x + (x_direction * step);
		// 检查是否会超过目标
		if ( (x_direction > 0 && potential_x > Cloud_Console_gimbal.target_x) ||
			 (x_direction < 0 && potential_x < Cloud_Console_gimbal.target_x)) {
			new_x = Cloud_Console_gimbal.target_x;
		} else {
			new_x = potential_x;
		}
	}

	if (y_direction != 0) {
		int16_t potential_y = new_y + (y_direction * step);

		// 检查是否会超过目标
		if ( (y_direction > 0 && potential_y > Cloud_Console_gimbal.target_y) ||
			 (y_direction < 0 && potential_y < Cloud_Console_gimbal.target_y)) {
			new_y = Cloud_Console_gimbal.target_y;
		} else {
			new_y = potential_y;
		}
	}
	// 设置新角度
	Cloud_Console_Set_Angle(new_x, new_y);

	// 检查是否到达目标
	if (new_x == Cloud_Console_gimbal.target_x &&
	    new_y == Cloud_Console_gimbal.target_y) {
		Cloud_Console_gimbal.is_moving = 0;
	}
}

//云台初始化
void Cloud_Console_Init(void)
{
	// 启动PWM
	HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);
	HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_3);

	// 设置初始位置
	Cloud_Console_Set_Angle(90, 90);
	//HAL_Delay(500);  // 等待舵机稳定

	// 标记初始化完成
	Cloud_Console_gimbal.is_initialized = 1;

}

//云台归位函数
void Cloud_Console_homing(void)
{
	 // 设置目标位置
	Cloud_Console_gimbal.target_x = 90;
	Cloud_Console_gimbal.target_y = 90;
	Cloud_Console_gimbal.is_moving = 1;

	// 等待归位完成
	while (Cloud_Console_gimbal.is_moving != 2) {
	Cloud_Console_Update_Angle( );
	}

	Cloud_Console_gimbal.is_moving = 1;

}


