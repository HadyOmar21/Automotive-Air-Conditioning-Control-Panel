#ifndef UART_H
#define UART_H

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

/* UART functions */
void Uart_Init(void);
void Uart_SetBaudRate(unsigned short BaudRate);
void Uart_SendChar(unsigned char DataByte);
unsigned char Uart_IsDataAvailable(void);
unsigned char Uart_ReadData(void);
void Uart_SendString(const char DataString[], unsigned char Size);

/* Used by the project's Serial Monitor debug messages. */
void Uart_SendUnsigned(unsigned int Value);

#endif /* UART_H */
