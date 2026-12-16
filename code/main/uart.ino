#include "uart.h"
#include <avr/io.h>

void Uart_Init(void)
{
    Uart_SetBaudRate(9600U);

    /* Enable both transmitter and receiver. */
    UCSR0B = (1U << TXEN0) | (1U << RXEN0);

    /* 8 data bits, no parity, 1 stop bit. */
    UCSR0C = (1U << UCSZ01) | (1U << UCSZ00);
}

void Uart_SetBaudRate(unsigned short BaudRate)
{
    unsigned short UBBR;

    if (BaudRate == 0U) {
        return;
    }

    UBBR = (unsigned short)(((F_CPU / 16UL) / BaudRate) - 1UL);
    UBRR0L = (unsigned char)(UBBR & 0xFFU);
    UBRR0H = (unsigned char)((UBBR >> 8) & 0xFFU);
}

void Uart_SendChar(unsigned char DataByte)
{
    /* Wait until the transmit buffer is empty. */
    while ((UCSR0A & (1U << UDRE0)) == 0U) {
    }

    UDR0 = DataByte;
}

unsigned char Uart_IsDataAvailable(void)
{
    /* Return immediately: 1 means a byte is waiting to be read. */
    if ((UCSR0A & (1U << RXC0)) != 0U) {
        return 1U;
    }

    return 0U;
}

unsigned char Uart_ReadData(void)
{
    /* Wait until a byte has been received. */
    while ((UCSR0A & (1U << RXC0)) == 0U) {
    }

    return UDR0;
}

void Uart_SendString(const char DataString[], unsigned char Size)
{
    unsigned char Index;

    /* Send no more than Size characters, and stop at the string terminator. */
    for (Index = 0U; (Index < Size) && (DataString[Index] != '\0'); Index++) {
        Uart_SendChar((unsigned char)DataString[Index]);
    }
}

void Uart_SendUnsigned(unsigned int Value)
{
    unsigned char Digits[5];
    unsigned char Count = 0U;

    if (Value == 0U) {
        Uart_SendChar('0');
        return;
    }

    while (Value > 0U) {
        Digits[Count] = (unsigned char)(Value % 10U);
        Value = (unsigned int)(Value / 10U);
        Count++;
    }

    while (Count > 0U) {
        Count--;
        Uart_SendChar((unsigned char)('0' + Digits[Count]));
    }
}
