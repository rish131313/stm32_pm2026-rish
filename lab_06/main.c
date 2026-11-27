#include <stdint.h>
#include <stm32f10x.h>

/* ================= UART ================= */

void UART_Init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_USART1EN;

    /* PA9 = TX */
    GPIOA->CRH &= ~(GPIO_CRH_CNF9 | GPIO_CRH_MODE9);
    GPIOA->CRH |= GPIO_CRH_CNF9_1 | GPIO_CRH_MODE9_0 | GPIO_CRH_MODE9_1;

    /* PA10 = RX (Pull-up) */
    GPIOA->CRH &= ~(GPIO_CRH_CNF10 | GPIO_CRH_MODE10);
    GPIOA->CRH |= GPIO_CRH_CNF10_0;
    GPIOA->ODR |= GPIO_ODR_ODR10;

    USART1->BRR = 69; // 115200 @ 8MHz
    USART1->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
}

void UART_Write(char c)
{
    while (!(USART1->SR & USART_SR_TXE));
    USART1->DR = c;
    for(volatile int i=0; i<500; i++); // задержка
}

void UART_WriteString(const char *str)
{
    while (*str) UART_Write(*str++);
}

void UART_WriteInt(int32_t num)
{
    char buf[12];
    uint8_t i = 0;
    uint8_t neg = 0;

    if (num < 0) { neg = 1; num = -num; }
    if (num == 0) { UART_Write('0'); return; }

    while (num > 0) {
        buf[i++] = '0' + (num % 10);
        num /= 10;
    }
    if (neg) UART_Write('-');
    while (i > 0) UART_Write(buf[--i]);
}

/* ================= CALCULATOR ================= */

int main(void)
{
    RCC->CR |= RCC_CR_HSION;
    while (!(RCC->CR & RCC_CR_HSIRDY));
    RCC->CFGR &= ~RCC_CFGR_SW;
    RCC->CFGR |= RCC_CFGR_SW_HSI;

    UART_Init();

    int32_t a = 0, b = 0, result = 0;
    char op = 0;
    uint8_t state = 0; // 0 = вводим первое число, 1 = вводим оператор, 2 = вводим второе число
    char c;

    UART_WriteString("\r\n=== CALCULATOR ===\r\n");
    UART_WriteString("Enter first number (digits), then operator (+ - * /), then second number, then '='\r\n> ");

    while (1)
    {
        if (USART1->SR & USART_SR_RXNE)
        {
            c = (char)(USART1->DR & 0xFF);

            /* Игнорируем \r и \n */
            if (c == '\r' || c == '\n') continue;

            /* Эхо */
            UART_Write(c);

            /* Состояние 0: вводим первое число */
            if (state == 0)
            {
                if (c >= '0' && c <= '9')
                {
                    a = a * 10 + (c - '0');
                }
                else if (c == '-' && a == 0) /* минус в начале первого числа */
                {
                    // Пока не поддерживаем отрицательные числа для простоты
                    // UART_WriteString("\r\nNegative numbers not supported.\r\n");
                }
                else if (c == '+' || c == '-' || c == '*' || c == '/')
                {
                    op = c;
                    state = 1;
                    UART_WriteString("\r\nEnter second number: ");
                }
                else if (c == '=')
                {
                    UART_WriteString("\r\nError: no second number\r\n> ");
                }
            }
            /* Состояние 1: вводим второе число */
            else if (state == 1)
            {
                if (c >= '0' && c <= '9')
                {
                    b = b * 10 + (c - '0');
                }
                else if (c == '-' && b == 0) /* минус перед вторым числом */
                {
                    // Пока не поддерживаем
                }
                else if (c == '=')
                {
                    UART_WriteString("\r\nResult: ");

                    if (op == '+') result = a + b;
                    else if (op == '-') result = a - b;
                    else if (op == '*') result = a * b;
                    else if (op == '/')
                    {
                        if (b == 0)
                        {
                            UART_WriteString("Division by zero!");
                            goto reset_calc;
                        }
                        result = a / b;
                    }

                    UART_WriteInt(result);
                    reset_calc:
                    UART_WriteString("\r\n\r\nNew calculation:\r\n> ");

                    a = 0;
                    b = 0;
                    result = 0;
                    op = 0;
                    state = 0;
                }
            }
        }
    }
}