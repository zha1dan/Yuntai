#ifndef __USART_DEBUG_H
#define __USART_DEBUG_H

#include "stm32f10x.h"

void USART_Debug_Init(uint32_t baud);         /* 初始化USART3 PB10/PB11 */
void USART_Debug_SendChar(char c);            /* 发送单字符 */
void USART_Debug_SendStr(const char *str);    /* 发送字符串 */
void USART_Debug_Printf(const char *fmt, ...); /* 简易格式化输出 */

#endif /* __USART_DEBUG_H */
