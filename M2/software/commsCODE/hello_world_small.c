//commsCODE
#include "system.h"
#include "alt_types.h"
#include "altera_avalon_spi.h"
#include "altera_avalon_mutex.h"
#include "altera_avalon_pio_regs.h"
#include "altera_avalon_spi_regs.h"
#include "sys/alt_irq.h"
#include "sys/alt_stdio.h"
#include "io.h"
#include "stdio.h"

#define RAW_BUF_BASE ((alt_u32 *)0x80400000)
#define RAW_BUF_BASE_2 ((alt_u32 *)0x80500000)

#define FLAG_RAW_READY  ((volatile alt_u8*)0x80800000)
#define FLAG_SORT_READY ((volatile alt_u8*)0x80800001)

#define USECCOUNTER_BASE 0x4005030

#define DOUBLE_TAP_FLAG ((volatile alt_u8*)0x80800013)
#define SMALL_IMG_FLAG ((volatile alt_u8*)0x80800014)
#define SMALLIMGFLAG ((volatile alt_u8*)0x80800018)

/*
 * IMPORTANT:
 * These must match MasterCODE exactly.
 * These are signed 16-bit accelerometer values.
 */
#define X_ACCEL ((volatile alt_16*)0x80800020)
#define Y_ACCEL ((volatile alt_16*)0x80800022)
#define Z_ACCEL ((volatile alt_16*)0x80800024)

#define X_PX 320
#define Y_PX 240
#define RAW_SIZE (X_PX * Y_PX * 3 / 2)

#define BW_RATE        0x2c
#define POWER_CONTROL  0x2d
#define DATA_FORMAT    0x31
#define INT_ENABLE     0x2E
#define INT_MAP        0x2F
#define THRESH_ACT     0x24
#define THRESH_INACT   0x25
#define TIME_INACT     0x26
#define ACT_INACT_CTL  0x27
#define THRESH_FF      0x28
#define TIME_FF        0x29
#define TAP_AXES       0x2a
#define TAP_THRES      0x1d
#define LATENT         0x22
#define DUR            0x21
#define WINDOW         0x23

#define ACCELIRQ_IRQ 2
#define ACCELIRQ_IRQ_INTERRUPT_CONTROLLER_ID 0

#define INT_SOURCE     0x30
#define X_LB           0x32
#define Y_LB           0x34
#define Z_LB           0x36

#define READ_X_AXIS    (0xC0 | X_LB)
#define READ_Y_AXIS    (0xC0 | Y_LB)
#define READ_Z_AXIS    (0xC0 | Z_LB)

#define ACCELIRQ_BASE 0x4005020
#define CONFIG_LENGTH 32

alt_u8 gyro_config[CONFIG_LENGTH] = {
    DATA_FORMAT,   0x0b,
    THRESH_ACT,    0x04,
    THRESH_INACT,  0x02,
    TIME_INACT,    0x02,
    ACT_INACT_CTL, 0xff,
    THRESH_FF,     0x09,
    TIME_FF,       0x46,
    TAP_THRES,     0x20,
    TAP_AXES,      0x07,
    LATENT,        0x85,
    DUR,           0x40,
    WINDOW,        0xc0,
    BW_RATE,       0x0a,
    INT_ENABLE,    0x20,
    INT_MAP,       0x00,
    POWER_CONTROL, 0x08
};

alt_mutex_dev* mutex;

alt_u8 doubleTapFlag = 0;
alt_u8 gyro_data_out;

alt_u8 readX = READ_X_AXIS;
alt_u8 readY = READ_Y_AXIS;
alt_u8 readZ = READ_Z_AXIS;

alt_u16 loopNum = 0;
alt_u8 accelPrintDivider = 0;

static void accel_isr(void* context) {
    IOWR_ALTERA_AVALON_PIO_IRQ_MASK(ACCELIRQ_BASE, 0);
    doubleTapFlag = 1;
}

static alt_16 read_accel_axis(alt_u8 command) {
    alt_u8 rx[2] = {0, 0};

    /*
     * Read two bytes from the ADXL345 axis register.
     * rx[0] = low byte
     * rx[1] = high byte
     */
    alt_avalon_spi_command(SPI_BASE, 1, 1, &command, 2, rx, 0);

    return (alt_16)((rx[1] << 8) | rx[0]);
}

void poll() {
    if (doubleTapFlag) {
        doubleTapFlag = 0;

        alt_u8 tx = INT_SOURCE | 0x80;
        alt_u8 rx = 0;

        alt_avalon_spi_command(SPI_BASE, 1, 1, &tx, 1, &rx, 0);

        alt_putstr("Double tapped\n");

        altera_avalon_mutex_lock(mutex, 1);
        *DOUBLE_TAP_FLAG = 1;
        altera_avalon_mutex_unlock(mutex);

        IOWR_ALTERA_AVALON_PIO_EDGE_CAP(ACCELIRQ_BASE, 0x1);
        IOWR_ALTERA_AVALON_PIO_IRQ_MASK(ACCELIRQ_BASE, 1);
    }

    /*
     * Update accelerometer data regularly.
     *
     * The old condition was:
     *     if (loopNum == 0)
     *
     * That only updated when the 16-bit counter overflowed,
     * which was too infrequent.
     */
    loopNum += 1;

    if (loopNum >= 100) {
        loopNum = 0;

        alt_16 xData = read_accel_axis(readX);
        alt_16 yData = read_accel_axis(readY);
        alt_16 zData = read_accel_axis(readZ);

        altera_avalon_mutex_lock(mutex, 1);
        *X_ACCEL = xData;
        *Y_ACCEL = yData;
        *Z_ACCEL = zData;
        altera_avalon_mutex_unlock(mutex);

        accelPrintDivider++;

        if (accelPrintDivider >= 10) {
            accelPrintDivider = 0;
            printf("COMMS ACCEL: X=%d Y=%d Z=%d\n", xData, yData, zData);
        }
    }
}

int main() {
    mutex = altera_avalon_mutex_open(MUTEX_NAME);

    altera_avalon_mutex_lock(mutex, 1);
    *FLAG_RAW_READY = 0;
    *FLAG_SORT_READY = 0;
    *DOUBLE_TAP_FLAG = 0;
    *X_ACCEL = 0;
    *Y_ACCEL = 0;
    *Z_ACCEL = 0;
    altera_avalon_mutex_unlock(mutex);

    alt_u8 bufferToFill = 0;

    /*
     * Configure accelerometer.
     */
    for (int i = 0; i < CONFIG_LENGTH; i += 2) {
        alt_avalon_spi_command(SPI_BASE, 1, 2, &gyro_config[i], 0, &gyro_data_out, 0);
    }

    IOWR_ALTERA_AVALON_PIO_EDGE_CAP(ACCELIRQ_BASE, 0);
    IOWR_ALTERA_AVALON_PIO_IRQ_MASK(ACCELIRQ_BASE, 1);

    alt_u8 tx = INT_SOURCE | 0x80;
    alt_u8 rx = 0;

    alt_avalon_spi_command(SPI_BASE, 1, 1, &tx, 1, &rx, 0);

    alt_ic_isr_register(
        ACCELIRQ_IRQ_INTERRUPT_CONTROLLER_ID,
        ACCELIRQ_IRQ,
        accel_isr,
        NULL,
        NULL
    );

    while (1) {
        // Wait for master to consume the buffer before refilling it.
        alt_u32 *buff;
        int ready = 1;

        alt_u8 currentSettings;
        int currentRawSize;

        altera_avalon_mutex_lock(mutex, 1);
        alt_u8 isSmall = *SMALLIMGFLAG;
        altera_avalon_mutex_unlock(mutex);

        if (isSmall) {
            currentSettings = 0b11111;
            currentRawSize = (160 * 120 * 3 / 2);
        }
        else {
            currentSettings = 0b11101;
            currentRawSize = (320 * 240 * 3 / 2);
        }

        if (bufferToFill == 0) {
            // Wait until the first buffer has been emptied.
            while (ready) {
                altera_avalon_mutex_lock(mutex, 1);
                ready = *FLAG_RAW_READY & 0b01;
                altera_avalon_mutex_unlock(mutex);

                poll();
            }

            buff = RAW_BUF_BASE;
        }
        else {
            // Wait until the second buffer has been emptied.
            while (ready) {
                altera_avalon_mutex_lock(mutex, 1);
                ready = *FLAG_RAW_READY & 0b10;
                altera_avalon_mutex_unlock(mutex);

                poll();
            }

            buff = RAW_BUF_BASE_2;
        }

        while (IORD(CAMREADY_BASE, 0) != 1) {
            poll();
        }

        /*
         * Read the frame.
         *
         * Camera is slave 0.
         * Accelerometer is slave 1.
         */
        alt_avalon_spi_command(
            SPI_BASE,
            0,
            1,
            &currentSettings,
            currentRawSize,
            (alt_u8*)buff,
            0
        );

        while (IORD(CAMREADY_BASE, 0) != 0) {
            poll();
        }

        alt_putstr("Raw frame stored\n");

        // Tell master data is ready to be processed.
        altera_avalon_mutex_lock(mutex, 1);

        if (bufferToFill == 0) {
            *FLAG_RAW_READY = (*FLAG_RAW_READY & ~0b01) | 0b01;

            if (isSmall) {
                *FLAG_RAW_READY |= 0b0100; // Bit 2 means buffer 0 is small.
            }
            else {
                *FLAG_RAW_READY &= ~0b0100;
            }
        }
        else {
            *FLAG_RAW_READY = (*FLAG_RAW_READY & ~0b10) | 0b10;

            if (isSmall) {
                *FLAG_RAW_READY |= 0b1000; // Bit 3 means buffer 1 is small.
            }
            else {
                *FLAG_RAW_READY &= ~0b1000;
            }
        }

        altera_avalon_mutex_unlock(mutex);

        bufferToFill = !bufferToFill;

        poll();
    }

    return 0;
}
