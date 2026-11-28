#include <stdint.h>
#include "stm32f10x.h"

#define RX_BUFFER_SIZE 32

// 1. Инициализация USART1 (PA9 = TX, PA10 = RX, скорость 9600 бит/с)
void UART_Init(void) {
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_AFIOEN | RCC_APB2ENR_USART1EN;

    GPIOA->CRH &= ~((GPIO_CRH_CNF9 | GPIO_CRH_MODE9) |
                    (GPIO_CRH_CNF10 | GPIO_CRH_MODE10));

    GPIOA->CRH |= GPIO_CRH_CNF9_1 | GPIO_CRH_MODE9_0;

    GPIOA->CRH |= GPIO_CRH_CNF10_0;

    USART1->BRR = (468 << 4) | 12;

    USART1->CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE;
}

// 2. Отправка одного байта по UART
void UART_Write(uint8_t data) {
    while ((USART1->SR & USART_SR_TXE) == 0);
    USART1->DR = data;
}

// 3. Прием одного байта по UART
uint8_t UART_Read(void) {
    while ((USART1->SR & USART_SR_RXNE) == 0);
    return (uint8_t)USART1->DR;
}

// Отправка строки в терминал
void UART_SendString(const char *str) {
    while (*str) {
        UART_Write((uint8_t)(*str));
        str++;
    }
}

// Отправка целого числа со знаком в терминал
void UART_SendInt(int32_t num) {
    char buf[12];
    int i = 0;

    if (num == 0) {
        UART_Write('0');
        return;
    }

    if (num < 0) {
        UART_Write('-');
        uint32_t unsigned_num = (uint32_t)(-(num + 1)) + 1;
        while (unsigned_num > 0) {
            buf[i++] = (char)('0' + (unsigned_num % 10));
            unsigned_num /= 10;
        }
    } else {
        uint32_t unsigned_num = (uint32_t)num;
        while (unsigned_num > 0) {
            buf[i++] = (char)('0' + (unsigned_num % 10));
            unsigned_num /= 10;
        }
    }

    while (i > 0) {
        UART_Write((uint8_t)buf[--i]);
    }
}

// Парсинг строки вида "a + b" (поддерживает пробелы и отрицательные числа)
uint8_t ParseExpression(const char *str, int32_t *a, char *op, int32_t *b) {
    int i = 0;
    int32_t sign1 = 1, sign2 = 1;
    int32_t val1 = 0, val2 = 0;

    while (str[i] == ' ') i++;

    if (str[i] == '-') {
        sign1 = -1;
        i++;
    } else if (str[i] == '+') {
        i++;
    }

    if (str[i] < '0' || str[i] > '9') return 0;
    while (str[i] >= '0' && str[i] <= '9') {
        val1 = val1 * 10 + (str[i] - '0');
        i++;
    }
    *a = val1 * sign1;

    while (str[i] == ' ') i++;

    if (str[i] == '+' || str[i] == '-' || str[i] == '*' || str[i] == '/') {
        *op = str[i];
        i++;
    } else {
        return 0;
    }

    while (str[i] == ' ') i++;

    if (str[i] == '-') {
        sign2 = -1;
        i++;
    } else if (str[i] == '+') {
        i++;
    }

    if (str[i] < '0' || str[i] > '9') return 0;
    while (str[i] >= '0' && str[i] <= '9') {
        val2 = val2 * 10 + (str[i] - '0');
        i++;
    }
    *b = val2 * sign2;

    while (str[i] == ' ') i++;
    return (str[i] == '\0') ? 1 : 0;
}

int main(void) {
    UART_Init();

    UART_SendString("STM32 UART Calculator ready!\r\n");
    UART_SendString("IMPORTANT: Use ONLY 'No line ending' mode.\r\n");
    UART_SendString("Enter expression 1 character at a time and finish with '='.\r\n");
    UART_SendString("Example: send '1', '2', '+', '3', '4', '='.\r\n> ");

    char rx_buf[RX_BUFFER_SIZE];
    uint8_t idx = 0;

    while (1) {
        uint8_t ch = UART_Read();

        // Конец ввода по '=', '\r' или '\n'
        if (ch == '=' || ch == '\r' || ch == '\n') {
            if (idx == 0) {
                continue;
            }

            rx_buf[idx] = '\0';

            int32_t a = 0, b = 0;
            char op = 0;

            if (ParseExpression(rx_buf, &a, &op, &b)) {
                if (op == '/' && b == 0) {
                    UART_SendString("\r\nError: division by zero!\r\n> ");
                } else {
                    int32_t res = 0;
                    switch (op) {
                        case '+': res = a + b; break;
                        case '-': res = a - b; break;
                        case '*': res = a * b; break;
                        case '/': res = a / b; break;
                    }
                    UART_SendString(" = ");
                    UART_SendInt(res);
                    UART_SendString("\r\n> ");
                }
            } else {
                UART_SendString("\r\nError: invalid format!\r\n> ");
            }

            idx = 0;
        }
        else if (ch == '\b' || ch == 0x7F) {
            if (idx > 0) {
                idx--;
                UART_SendString("\b \b");
            }
        }
        else if (idx < (RX_BUFFER_SIZE - 1)) {
            rx_buf[idx++] = (char)ch;
            UART_Write(ch);
        }
    }
}