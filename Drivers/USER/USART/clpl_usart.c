#include "clpl_usart.h"
#include "oled.h"

/*串口缓冲区*/
 uint8_t RxBuffer_mn1[RXBUFFER_MAXSIZE];  //接收缓冲区
 uint8_t RxBuffer_mn2[RXBUFFER_MAXSIZE];  //接收缓冲区
 uint8_t Target[TARGET_SIZE];
uint16_t TargetLength = 0;  // 实际存储的数据长度
 uint8_t* activeRxBuffer = RxBuffer_mn1;  // 当前活动接收缓冲区
volatile uint8_t* readyToSendBuffer = NULL;    // 待发送缓冲区
volatile uint16_t sendSize = 0;                // 待发送数据长度
uint8_t RxBuffer_dtu[DTU_RXBUFFER_MAXSIZE];  // DTU接收缓冲区
static uint8_t DtuSendBuffer[TXBUFFER_MAXSIZE]; // DTU发送缓冲区（改为静态）
volatile uint16_t dtuDataSize = 0;

uint8_t RxBuffer_usart2[64];


//数据包验证
/* 帧头和帧尾定义 */
const uint8_t PACKET_HEADER[PACKET_HEADER_SIZE] = {0xF0, 0xF1};  // 帧头
const uint8_t PACKET_TRAILER[PACKET_TRAILER_SIZE] = {0xe0, 0xe1}; // 帧尾


/*串口通讯区*/
//预处理新数据
uint8_t Pretreat_Target(volatile uint8_t* source, uint16_t length)
{
    //检查输入有效性
    if(source == NULL || length == 0) {
        return 0;  // 无效输入
    }
    // 确保不超过目标数组容量
    if(length > TARGET_SIZE) {
        length = TARGET_SIZE;  // 截断超长数据
    }
    //复制数据到目标数组
    memcpy(Target,  (const uint8_t*) source, length);
    //数据录入
    //初始数据
    if (Target[0] == PACKET_HEADER[0] && Target[9] == PACKET_TRAILER[0] ){
    	PointA.m =( (uint16_t)Target[5] << 8) | Target[6];
    	PointA.n =( (uint16_t)Target[7] << 8) | Target[8];
    }
    if (Target[0] == PACKET_HEADER[1] && Target[6] == PACKET_TRAILER[1] ){
    	if (Target[1] == 1){
    		angle_calculation_requested = 1;// 设置角度计算标志
    		PUMP_requested = Target[1]; //有清洗请求，水泵状态标志1
    		Homing_Mark = Target[1];//归位状态标志
        	PointB.m =( (uint16_t)Target[2] << 8) | Target[3];
        	PointB.n =( (uint16_t)Target[4] << 8) | Target[5];
    	}
    	else if  (Target[1] == 0){
    		angle_calculation_requested = 0;// 设置角度计算标志
    		PUMP_requested = Target[1];
    		Homing_Mark = Target[1];//归位状态标志
    		//count ++; // 计数器自增
    	}
     }

    if (Target[0] == PACKET_HEADER[1] && Target[2] == PACKET_TRAILER[1]){
    	if  (Target[1] == 0){
    		angle_calculation_requested = 0;// 设置角度计算标志
    		PUMP_requested = Target[1];
    		Homing_Mark = Target[1];//归位状态标志
    	}
    }
    if (Target[0] == PACKET_HEADER[2] && Target[6] == PACKET_TRAILER[2]){
    	Clpl_number.fae =( (uint16_t)Target[1] << 8) | Target[2];
    	Clpl_number.pig =( (uint16_t)Target[3] << 8) | Target[4];
    	Warning_Mark = Target[5];
    }


    // 更新存储长度
    TargetLength = length;

    return 1;  // 存储成功
}

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
    if (huart == &huart1) {
        // 原有主控串口数据处理
        readyToSendBuffer = activeRxBuffer;
        sendSize = Size;
        activeRxBuffer = (activeRxBuffer == RxBuffer_mn1) ? RxBuffer_mn2 : RxBuffer_mn1;
        HAL_UARTEx_ReceiveToIdle_DMA(&huart1, (uint8_t*)activeRxBuffer, sizeof(RxBuffer_mn1));
        __HAL_DMA_DISABLE_IT(&hdma_usart1_rx, DMA_IT_HT);


        if (readyToSendBuffer != NULL) {
            Pretreat_Target(readyToSendBuffer, Size);
            // 发送原始数据到串口2调试
            HAL_UART_Transmit_IT(&huart2, (uint8_t*)readyToSendBuffer, sendSize);
            // 也发送给 DTU（使用阻塞发送）
            DTU_Send((uint8_t*)readyToSendBuffer, sendSize);
            readyToSendBuffer = NULL;
            sendSize = 0;
        }
    }
    else if (huart == &huart2) {
        HAL_UARTEx_ReceiveToIdle_DMA(&huart2, RxBuffer_mn2, sizeof(RxBuffer_mn2));
        __HAL_DMA_DISABLE_IT(&hdma_usart2_rx, DMA_IT_HT);  // 禁用半传输中断
        RxBuffer_usart2[Size] = '\0'; // 字符串结束符，防止打印乱码

        // OLED 打印串口2收到的数据（如果有 OLED）
        OLED_NewFrame();
        OLED_PrintString(0, 0, (char*)RxBuffer_mn2, &font16x16, OLED_COLOR_NORMAL);
        OLED_ShowFrame();

        // 重启接收
        HAL_UARTEx_ReceiveToIdle_DMA(&huart2, RxBuffer_mn2, sizeof(RxBuffer_mn2));
        __HAL_DMA_DISABLE_IT(&hdma_usart2_rx, DMA_IT_HT);
    }
}

// 添加错误处理
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart == &huart1) {
        __HAL_UART_CLEAR_FLAG(huart, UART_CLEAR_OREF | UART_CLEAR_NEF | UART_CLEAR_PEF | UART_CLEAR_FEF);
        HAL_UARTEx_ReceiveToIdle_DMA(&huart1, (uint8_t*)activeRxBuffer, sizeof(RxBuffer_mn1));
        __HAL_DMA_DISABLE_IT(&hdma_usart1_rx, DMA_IT_HT);
    } else if (huart == &huart3) {
        __HAL_UART_CLEAR_FLAG(huart, UART_CLEAR_OREF | UART_CLEAR_NEF | UART_CLEAR_PEF | UART_CLEAR_FEF);
        HAL_UARTEx_ReceiveToIdle_DMA(&huart3, RxBuffer_dtu, sizeof(RxBuffer_dtu));
        __HAL_DMA_DISABLE_IT(&hdma_usart3_rx, DMA_IT_HT);
    }
}

/**
 * @brief  通过DTU发送数据（兼容旧版本调用）
 * @param  pData: 发送数据指针
 * @param  len: 发送数据长度
 */
void DTU_Send(uint8_t *pData, uint16_t len)
{
    // 调用统一的DTU发送接口
    DTU_Send_Custom_Data(pData, len);
}

///* ========== 第四步：修改 main.c 中的回调函数 ========== */
//// 在 main.c 中修改 HAL_UART_TxCpltCallback：
//
//void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
//{
//    // 调用DTU的发送完成处理
//    HAL_UART_TxCpltCallback_DTU(huart);
//
//    // 处理其他串口的发送完成
//    // if (huart == &huart1) { ... }
//    // if (huart == &huart2) { ... }
//}
