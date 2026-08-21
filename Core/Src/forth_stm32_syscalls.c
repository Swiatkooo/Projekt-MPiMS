#include <errno.h>
#include <sys/unistd.h>
#include "main.h"

extern UART_HandleTypeDef huart3;

#define FORTH_UART  (&huart3)
#define FORTH_UART_TIMEOUT  HAL_MAX_DELAY


int _write(int file, char *ptr, int len)
{
    (void)file;
    HAL_UART_Transmit(FORTH_UART, (uint8_t *)ptr, (uint16_t)len, FORTH_UART_TIMEOUT);
    return len;
}

int _read(int file, char *ptr, int len)
{
    (void)file;
    (void)len;
    uint8_t c;
    HAL_UART_Receive(FORTH_UART, &c, 1, FORTH_UART_TIMEOUT);

    if (c == '\r')
    {
        c = '\n';
        uint8_t crlf[2] = { '\r', '\n' };
        HAL_UART_Transmit(FORTH_UART, crlf, 2, FORTH_UART_TIMEOUT);
    }
    else
    {
        HAL_UART_Transmit(FORTH_UART, &c, 1, FORTH_UART_TIMEOUT);
    }

    *ptr = (char)c;
    return 1;
}
