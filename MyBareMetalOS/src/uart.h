
#include "io.h"

// ============================================================================
// UART CONFIGURATION
// ============================================================================

#define DEFAULT_BAUD_RATE 115200U
#define UART_CLOCK        48000000U

// ============================================================================
// PL011 UART (UART0) BASE ADDRESS
// ============================================================================

#define UART0_BASE (MMIO_BASE + 0x201000)

// ============================================================================
// DATA REGISTER (DR)
// ============================================================================

/* On write, write 8 bits to send */
/* On receive, get 12 bits:       */
/*    Bit 11: Overrun Error      */
/*    Bit 10: Break Error        */
/*    Bit 9:  Parity Error       */
/*    Bit 8:  Frame Error        */
/*    Bits 7-0: Received data    */

#define UART0_DR \
    (*(volatile unsigned int *)(UART0_BASE + 0x00))

// ============================================================================
// RECEIVE STATUS / ERROR CLEAR REGISTER (RSRECR)
// ============================================================================

/* Has the same four error bits as DR */

#define UART0_RSRECR \
    (*(volatile unsigned int *)(UART0_BASE + 0x04))

// ============================================================================
// FLAGS REGISTER (FR)
// ============================================================================

#define UART0_FR \
    (*(volatile unsigned int *)(UART0_BASE + 0x18))

#define UART0_FR_TXFE  (1 << 7)  // Transmit FIFO empty
#define UART0_FR_RXFF  (1 << 6)  // Receive FIFO full
#define UART0_FR_TXFF  (1 << 5)  // Transmit FIFO full
#define UART0_FR_RXFE  (1 << 4)  // Receive FIFO empty
#define UART0_FR_BUSY  (1 << 3)  // UART is busy transmitting

// Bit 2: DCD (unsupported)
// Bit 1: DSR (unsupported)

#define UART0_FR_CTS   (1 << 0)  // Clear to Send status

// ============================================================================
// INFRARED LOW-POWER COUNTER REGISTER (ILPR)
// ============================================================================

/* Infrared functionality is unsupported on BCM2835 */

#define UART0_ILPR \
    (*(volatile unsigned int *)(UART0_BASE + 0x20))

// ============================================================================
// INTEGER BAUD RATE DIVISOR REGISTER (IBRD)
// ============================================================================

/* Uses the bottom 16 bits (bits 15:0) */
/* UART must be disabled before changing */

#define UART0_IBRD \
    (*(volatile unsigned int *)(UART0_BASE + 0x24))

// ============================================================================
// FRACTIONAL BAUD RATE DIVISOR REGISTER (FBRD)
// ============================================================================

/* Uses the bottom 6 bits (bits 5:0) */
/* Valid range: 0 to 63 */

/* Baud rate divisor:
 * BAUDDIV = UART_CLOCK / (16 * Baud rate)
 *
 * IBRD = Integer part of BAUDDIV
 * FBRD = Rounded fractional part multiplied by 64
 *
 * UART must be disabled before changing.
 */

#define UART0_FBRD \
    (*(volatile unsigned int *)(UART0_BASE + 0x28))

// ============================================================================
// LINE CONTROL REGISTER (LCRH)
// ============================================================================

#define UART0_LCRH \
    (*(volatile unsigned int *)(UART0_BASE + 0x2C))

#define UART0_LCRH_SPS        (1 << 7)  // Stick parity select

/* Word length selection */
#define UART0_LCRH_WLEN_5BIT  (0 << 5)
#define UART0_LCRH_WLEN_6BIT  (1 << 5)
#define UART0_LCRH_WLEN_7BIT  (2 << 5)
#define UART0_LCRH_WLEN_8BIT  (3 << 5)

#define UART0_LCRH_FEN        (1 << 4)  // Enable FIFOs
#define UART0_LCRH_STP2       (1 << 3)  // Enable two stop bits
#define UART0_LCRH_EPS        (1 << 2)  // Even parity select
#define UART0_LCRH_PEN        (1 << 1)  // Parity enable
#define UART0_LCRH_BRK        (1 << 0)  // Send break

// ============================================================================
// CONTROL REGISTER (CR)
// ============================================================================

/*
 * To enable transmission:
 * TXE and UARTEN must be set to 1.
 *
 * To enable reception:
 * RXE and UARTEN must be set to 1.
 */

#define UART0_CR \
    (*(volatile unsigned int *)(UART0_BASE + 0x30))

#define UART0_CR_CTSEN   (1 << 15)  // CTS hardware flow control
#define UART0_CR_RTSEN   (1 << 14)  // RTS hardware flow control

// Bit 13: OUT2 (unsupported)
// Bit 12: OUT1 (unsupported)

#define UART0_CR_RTS     (1 << 11)  // Request to Send

// Bit 10: DTR (unsupported)

#define UART0_CR_RXE     (1 << 9)   // Receive enable
#define UART0_CR_TXE     (1 << 8)   // Transmit enable
#define UART0_CR_LBE     (1 << 7)   // Loopback enable

// Bits 6-3: Reserved
// Bit 2: SIRLP (unsupported)
// Bit 1: SIREN (unsupported)

#define UART0_CR_UARTEN  (1 << 0)   // UART enable

// ============================================================================
// INTERRUPT FIFO LEVEL SELECT REGISTER (IFLS)
// ============================================================================

/*
 * Bits 5-3: RXIFLSEL (Receive FIFO interrupt level)
 * Bits 2-0: TXIFLSEL (Transmit FIFO interrupt level)
 *
 * 000 = 1/8 full
 * 001 = 1/4 full
 * 010 = 1/2 full
 * 011 = 3/4 full
 * 100 = 7/8 full
 */

#define UART0_IFLS \
    (*(volatile unsigned int *)(UART0_BASE + 0x34))

// ============================================================================
// INTERRUPT MASK SET/CLEAR REGISTER (IMSC)
// ============================================================================

#define UART0_IMSC \
    (*(volatile unsigned int *)(UART0_BASE + 0x38))

#define UART0_IMSC_OE   (1 << 10)  // Overrun interrupt mask
#define UART0_IMSC_BE   (1 << 9)   // Break interrupt mask
#define UART0_IMSC_PE   (1 << 8)   // Parity interrupt mask
#define UART0_IMSC_FE   (1 << 7)   // Framing interrupt mask
#define UART0_IMSC_RT   (1 << 6)   // Receive timeout interrupt mask
#define UART0_IMSC_TX   (1 << 5)   // Transmit interrupt mask
#define UART0_IMSC_RX   (1 << 4)   // Receive interrupt mask

// Bit 3: DSR interrupt mask (unsupported)
// Bit 2: DCD interrupt mask (unsupported)

#define UART0_IMSC_CTS  (1 << 1)   // CTS interrupt mask

// Bit 0: RI interrupt mask (unsupported)

// ============================================================================
// RAW INTERRUPT STATUS REGISTER (RIS)
// ============================================================================

#define UART0_RIS \
    (*(volatile unsigned int *)(UART0_BASE + 0x3C))

// ============================================================================
// MASKED INTERRUPT STATUS REGISTER (MIS)
// ============================================================================

/*
 * Bit 10: Overrun error masked interrupt status
 * Bit 9:  Break error masked interrupt status
 * Bit 8:  Parity error masked interrupt status
 * Bit 7:  Framing error masked interrupt status
 * Bit 6:  Receive timeout masked interrupt status
 * Bit 5:  Transmit masked interrupt status
 * Bit 4:  Receive masked interrupt status
 * Bit 1:  CTS masked interrupt status
 */

#define UART0_MIS \
    (*(volatile unsigned int *)(UART0_BASE + 0x40))

// ============================================================================
// INTERRUPT CLEAR REGISTER (ICR)
// ============================================================================

/*
 * Bit 10: Overrun error interrupt clear
 * Bit 9:  Break error interrupt clear
 * Bit 8:  Parity error interrupt clear
 * Bit 7:  Framing error interrupt clear
 * Bit 6:  Receive timeout interrupt clear
 * Bit 5:  Transmit interrupt clear
 * Bit 4:  Receive interrupt clear
 * Bit 1:  CTS interrupt clear
 */

#define UART0_ICR \
    (*(volatile unsigned int *)(UART0_BASE + 0x44))

// ============================================================================
// DMA CONTROL REGISTER (DMACR)
// ============================================================================

/* DMA functionality is unsupported on BCM2835 UART */

#define UART0_DMACR \
    (*(volatile unsigned int *)(UART0_BASE + 0x48))

// ============================================================================
// TEST REGISTERS
// ============================================================================

// Integration Test Control Register
#define UART0_ITCR \
    (*(volatile unsigned int *)(UART0_BASE + 0x80))

// Integration Test Input Register
#define UART0_ITIP \
    (*(volatile unsigned int *)(UART0_BASE + 0x84))

// Integration Test Output Register
#define UART0_ITOP \
    (*(volatile unsigned int *)(UART0_BASE + 0x88))

// Test Data Register
#define UART0_TDR \
    (*(volatile unsigned int *)(UART0_BASE + 0x8C))

// ============================================================================
// RASPBERRY PI 4 GPIO PULL-UP/DOWN REGISTERS
// ============================================================================

// GPIO 0-15
#define GPIO_PUP_PDN_CNTRL_REG0 \
    ((volatile unsigned int *)(MMIO_BASE + 0x002000E4))

// GPIO 16-31
#define GPIO_PUP_PDN_CNTRL_REG1 \
    ((volatile unsigned int *)(MMIO_BASE + 0x002000E8))

// GPIO 32-47
#define GPIO_PUP_PDN_CNTRL_REG2 \
    ((volatile unsigned int *)(MMIO_BASE + 0x002000EC))

// GPIO 48-57
#define GPIO_PUP_PDN_CNTRL_REG3 \
    ((volatile unsigned int *)(MMIO_BASE + 0x002000F0))

// ============================================================================
// UART FUNCTION PROTOTYPES
// ============================================================================

// ----------------------------------------------------------------------------
// 1. UART INITIALIZATION
// ----------------------------------------------------------------------------

// Initialize UART with default settings
void uart_init(void);

// ----------------------------------------------------------------------------
// 2. UART TRANSMISSION AND RECEPTION
// ----------------------------------------------------------------------------

// Transmit a single character
void uart_sendc(char c);

// Receive a single character (blocking)
char uart_getc(void);

// Transmit a string
void uart_puts(char *s);

// ----------------------------------------------------------------------------
// 3. DISPLAY NUMERICAL VALUES
// ----------------------------------------------------------------------------

// Display an unsigned integer in hexadecimal
void uart_hex(unsigned int d);

// Display an integer in decimal
void uart_dec(int num);

// ----------------------------------------------------------------------------
// 4. NON-BLOCKING UART INPUT
// ----------------------------------------------------------------------------

// Check whether a received character is available
unsigned int uart_ReadByteReady(void);

// Receive a character without waiting
unsigned char getUart(void);

// ----------------------------------------------------------------------------
// 5. UART BAUD RATE CONTROL
// ----------------------------------------------------------------------------

// Change the current UART baud rate
void uart_set_baudrate(unsigned int baudrate);

// Read the current UART baud rate
unsigned int uart_get_baudrate(void);

// ----------------------------------------------------------------------------
// 6. UART HARDWARE HANDSHAKING
// ----------------------------------------------------------------------------

// Enable (1) or disable (0) CTS/RTS hardware flow control
void uart_set_handshake(unsigned int enable);

// Return 1 if both CTS and RTS are enabled, otherwise return 0
unsigned int uart_get_handshake(void);

// Non-blocking UART input
unsigned int uart_ReadByteReady(void);
unsigned char getUart(void);