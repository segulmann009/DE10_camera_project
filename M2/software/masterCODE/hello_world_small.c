// MasterCODE
#include "io.h"
#include "system.h"
#include "alt_types.h"
#include "altera_avalon_mutex.h"
#include "sys/alt_stdio.h"
#include "stdio.h"

#define RAW_BUF_BASE ((alt_u32)0x80400000)
#define RAW_BUF_BASE_2 ((alt_u32)0x80500000)

#define FLAG_RAW_READY ((volatile alt_u8*)0x80800000)

#define SORT_BUF_BASE ((alt_u32)0x80600000)
#define SORT_BUF_BASE_2 ((alt_u32)0x80700000)

#define FLAG_SORT_READY ((volatile alt_u8*)0x80800001)

#define RED_BUF ((alt_u8*)0x80900000)
#define GREEN_BUF ((alt_u8*)0x80920000)
#define BLUE_BUF ((alt_u8*)0x80940000)

#define X_PX 320
#define Y_PX 240

#define SMALL_X_PX 160
#define SMALL_Y_PX 120

#define DOUBLE_TAP_FLAG ((volatile alt_u8*)0x80800013)
#define SMALLIMGFLAG ((volatile alt_u8*)0x80800018)

/*
 * IMPORTANT:
 * These must match the data/comms processor exactly.
 * These are signed 16-bit accelerometer values.
 */
#define X_ACCEL ((volatile alt_16*)0x80800020)
#define Y_ACCEL ((volatile alt_16*)0x80800022)
#define Z_ACCEL ((volatile alt_16*)0x80800024)

/*
 * Adjust these if rotation is too sensitive or not sensitive enough.
 *
 * TILT_THRESHOLD:
 * The X-axis value needed to trigger a quad rotation.
 *
 * NEUTRAL_THRESHOLD:
 * The board must return inside this range before another rotation can occur.
 */
#define TILT_THRESHOLD 120
#define NEUTRAL_THRESHOLD 60

static int abs_int(int value) {
    if (value < 0) {
        return -value;
    }

    return value;
}

static alt_u8 clamp_4bit(int value) {
    if (value < 0) {
        return 0;
    }

    if (value > 15) {
        return 15;
    }

    return value;
}

static int is_neutral_tilt(int value) {
    return value > -NEUTRAL_THRESHOLD && value < NEUTRAL_THRESHOLD;
}

static alt_u8 get_red(int x, int y, int width) {
    return RED_BUF[y * width + x] & 0x0F;
}

static alt_u8 get_green(int x, int y, int width) {
    return GREEN_BUF[y * width + x] & 0x0F;
}

static alt_u8 get_blue(int x, int y, int width) {
    return BLUE_BUF[y * width + x] & 0x0F;
}

/*
 * VGA controller expects:
 * bits [11:8] = blue
 * bits [7:4]  = green
 * bits [3:0]  = red
 */
static alt_u16 pack_pixel(alt_u8 r, alt_u8 g, alt_u8 b) {
    return ((b & 0x0F) << 8) |
           ((g & 0x0F) << 4) |
           (r & 0x0F);
}

static alt_u16 original_pixel(int x, int y, int width) {
    return pack_pixel(
        get_red(x, y, width),
        get_green(x, y, width),
        get_blue(x, y, width)
    );
}

static alt_u16 flipped_pixel(int x, int y, int width, int height) {
    int src_x = width - 1 - x;
    int src_y = height - 1 - y;

    return pack_pixel(
        get_red(src_x, src_y, width),
        get_green(src_x, src_y, width),
        get_blue(src_x, src_y, width)
    );
}

static alt_u16 blurred_pixel(int x, int y, int width, int height) {
    if (x <= 0 || x >= width - 1 || y <= 0 || y >= height - 1) {
        return 0;
    }

    int r_sum = 0;
    int g_sum = 0;
    int b_sum = 0;

    for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
            int sx = x + dx;
            int sy = y + dy;

            r_sum += get_red(sx, sy, width);
            g_sum += get_green(sx, sy, width);
            b_sum += get_blue(sx, sy, width);
        }
    }

    return pack_pixel(
        clamp_4bit(r_sum / 9),
        clamp_4bit(g_sum / 9),
        clamp_4bit(b_sum / 9)
    );
}

static alt_u8 grayscale_pixel(int x, int y, int width) {
    int r = get_red(x, y, width);
    int g = get_green(x, y, width);
    int b = get_blue(x, y, width);

    /*
     * Integer approximation of:
     * grayscale = 0.299R + 0.587G + 0.114B
     */
    return (77 * r + 150 * g + 29 * b) >> 8;
}

static alt_u16 edge_pixel(int x, int y, int width, int height) {
    int threshold = 8;

    if (x <= 0 || x >= width - 1 || y <= 0 || y >= height - 1) {
        return 0;
    }

    int gx = 0;

    gx += grayscale_pixel(x - 1, y - 1, width);
    gx += 2 * grayscale_pixel(x - 1, y,     width);
    gx += grayscale_pixel(x - 1, y + 1, width);

    gx -= grayscale_pixel(x + 1, y - 1, width);
    gx -= 2 * grayscale_pixel(x + 1, y,     width);
    gx -= grayscale_pixel(x + 1, y + 1, width);

    int gy = 0;

    gy += grayscale_pixel(x - 1, y - 1, width);
    gy += 2 * grayscale_pixel(x,     y - 1, width);
    gy += grayscale_pixel(x + 1, y - 1, width);

    gy -= grayscale_pixel(x - 1, y + 1, width);
    gy -= 2 * grayscale_pixel(x,     y + 1, width);
    gy -= grayscale_pixel(x + 1, y + 1, width);

    int edge_strength = abs_int(gx) + abs_int(gy);

    if (edge_strength < threshold) {
        return 0;
    }

    return pack_pixel(15, 15, 15);
}

static alt_u16 processed_pixel(int image_mode, int x, int y, int width, int height) {
    if (image_mode == 0) {
        return original_pixel(x, y, width);
    }
    else if (image_mode == 1) {
        return flipped_pixel(x, y, width, height);
    }
    else if (image_mode == 2) {
        return blurred_pixel(x, y, width, height);
    }
    else {
        return edge_pixel(x, y, width, height);
    }
}

/*
 * Quadrants:
 * 0 = top-left
 * 1 = top-right
 * 2 = bottom-left
 * 3 = bottom-right
 *
 * Image modes:
 * 0 = original
 * 1 = flipped
 * 2 = blurred
 * 3 = edge detected
 */
static int get_quad_image_mode(int quadrant, int quad_rotation) {
    if (quad_rotation == 0) {
        if (quadrant == 0) return 0;
        if (quadrant == 1) return 1;
        if (quadrant == 2) return 2;
        return 3;
    }
    else if (quad_rotation == 1) {
        if (quadrant == 0) return 2;
        if (quadrant == 1) return 0;
        if (quadrant == 2) return 3;
        return 1;
    }
    else if (quad_rotation == 2) {
        if (quadrant == 0) return 3;
        if (quadrant == 1) return 2;
        if (quadrant == 2) return 1;
        return 0;
    }
    else {
        if (quadrant == 0) return 1;
        if (quadrant == 1) return 3;
        if (quadrant == 2) return 0;
        return 2;
    }
}

static void print_single_mode(int mode) {
    if (mode == 0) {
        alt_putstr("Single mode: Original\n");
    }
    else if (mode == 1) {
        alt_putstr("Single mode: Flipped\n");
    }
    else if (mode == 2) {
        alt_putstr("Single mode: Blurred\n");
    }
    else {
        alt_putstr("Single mode: Edge detection\n");
    }
}

static void print_quad_rotation(int quad_rotation) {
    if (quad_rotation == 0) {
        alt_putstr("Quad rotation 0: TL=Original, TR=Flipped, BL=Blurred, BR=Edge\n");
    }
    else if (quad_rotation == 1) {
        alt_putstr("Quad rotation 1: TL=Blurred, TR=Original, BL=Edge, BR=Flipped\n");
    }
    else if (quad_rotation == 2) {
        alt_putstr("Quad rotation 2: TL=Edge, TR=Blurred, BL=Flipped, BR=Original\n");
    }
    else {
        alt_putstr("Quad rotation 3: TL=Flipped, TR=Edge, BL=Original, BR=Blurred\n");
    }
}

int main() {
    alt_mutex_dev* mutex = altera_avalon_mutex_open(MUTEX_NAME);

    altera_avalon_mutex_lock(mutex, 1);
    *FLAG_RAW_READY  = 0;
    *FLAG_SORT_READY = 0;
    *SMALLIMGFLAG = 0;
    *DOUBLE_TAP_FLAG = 0;
    *X_ACCEL = 0;
    *Y_ACCEL = 0;
    *Z_ACCEL = 0;
    altera_avalon_mutex_unlock(mutex);

    int rawBuffToUse = 0;
    int sortBuffToFill = 0;

    int curX;
    int curY;

    alt_u8 quadMode = 0;
    alt_u8 prevKeys = 0xFF;

    /*
     * Single image mode:
     * 0 = original
     * 1 = flipped
     * 2 = blurred
     * 3 = edge detected
     */
    int single_image_mode = 0;

    /*
     * Quad rotation:
     * 0, 1, 2, 3 are the four possible quadrant arrangements.
     */
    int quad_rotation = 0;

    /*
     * This prevents an immediate rotation from a stale/non-neutral
     * accelerometer value when entering quad mode.
     */
    int tilt_ready = 0;

    int accel_print_counter = 0;

    alt_putstr("Master started\n");
    print_single_mode(single_image_mode);

    while (1) {
        // ------------------------------------------------------------
        // KEY1 controls single/quad mode
        // ------------------------------------------------------------
        alt_u8 keys = IORD(KEYS_BASE, 0);

        // KEY1 is bit 1.
        // DE10 keys are active-low, so pressed = 0.
        if ((prevKeys & 0x02) && !(keys & 0x02)) {
            quadMode = !quadMode;

            altera_avalon_mutex_lock(mutex, 1);
            *SMALLIMGFLAG = quadMode;
            altera_avalon_mutex_unlock(mutex);

            if (quadMode) {
                /*
                 * Require the board to be flat/neutral before allowing
                 * the first rotation in quad mode.
                 */
                tilt_ready = 0;

                alt_putstr("Quad mode enabled\n");
                print_quad_rotation(quad_rotation);
            }
            else {
                tilt_ready = 0;

                alt_putstr("Single mode enabled\n");
                print_single_mode(single_image_mode);
            }
        }

        prevKeys = keys;

        // ------------------------------------------------------------
        // Accelerometer controls quad rotation
        // ------------------------------------------------------------
        alt_16 xData;
        alt_16 yData;
        alt_16 zData;

        altera_avalon_mutex_lock(mutex, 1);
        xData = *X_ACCEL;
        yData = *Y_ACCEL;
        zData = *Z_ACCEL;
        altera_avalon_mutex_unlock(mutex);

        if (quadMode) {
            accel_print_counter++;

            if (accel_print_counter >= 30) {
                accel_print_counter = 0;
                printf("MASTER ACCEL: X=%d Y=%d Z=%d rotation=%d ready=%d\n",
                       xData,
                       yData,
                       zData,
                       quad_rotation,
                       tilt_ready);
            }

            /*
             * First arm the rotation only once the board is near neutral.
             * This stops it rotating instantly from an old/stale X value.
             */
            if (is_neutral_tilt(xData)) {
                tilt_ready = 1;
            }

            /*
             * Once armed, tilt one way to rotate clockwise,
             * or the other way to rotate anticlockwise.
             * After one rotation, it must return neutral again.
             */
            if (tilt_ready && xData > TILT_THRESHOLD) {
                quad_rotation++;

                if (quad_rotation >= 4) {
                    quad_rotation = 0;
                }

                tilt_ready = 0;

                alt_putstr("Quad rotated clockwise\n");
                print_quad_rotation(quad_rotation);
            }
            else if (tilt_ready && xData < -TILT_THRESHOLD) {
                quad_rotation--;

                if (quad_rotation < 0) {
                    quad_rotation = 3;
                }

                tilt_ready = 0;

                alt_putstr("Quad rotated anticlockwise\n");
                print_quad_rotation(quad_rotation);
            }
        }
        else {
            tilt_ready = 0;
            accel_print_counter = 0;
        }

        // ------------------------------------------------------------
        // Wait for raw data to be ready
        // ------------------------------------------------------------
        int rawDataReady = 0;
        alt_u8* raw;
        int isSmall = 0;

        if (rawBuffToUse == 0) {
            while (!rawDataReady) {
                altera_avalon_mutex_lock(mutex, 1);
                rawDataReady = *FLAG_RAW_READY & 0b01;
                isSmall = (*FLAG_RAW_READY & 0b0100) >> 2;
                altera_avalon_mutex_unlock(mutex);
            }

            raw = (alt_u8*)RAW_BUF_BASE;
        }
        else {
            while (!rawDataReady) {
                altera_avalon_mutex_lock(mutex, 1);
                rawDataReady = *FLAG_RAW_READY & 0b10;
                isSmall = (*FLAG_RAW_READY & 0b1000) >> 3;
                altera_avalon_mutex_unlock(mutex);
            }

            raw = (alt_u8*)RAW_BUF_BASE_2;
        }

        // ------------------------------------------------------------
        // Wait for sort buffer to be free
        // ------------------------------------------------------------
        alt_u16* sort;
        int sortBuffSent = 1;

        if (sortBuffToFill == 0) {
            while (sortBuffSent) {
                altera_avalon_mutex_lock(mutex, 1);
                sortBuffSent = *FLAG_SORT_READY & 0b01;
                altera_avalon_mutex_unlock(mutex);
            }

            sort = (alt_u16*)SORT_BUF_BASE;
        }
        else {
            while (sortBuffSent) {
                altera_avalon_mutex_lock(mutex, 1);
                sortBuffSent = *FLAG_SORT_READY & 0b10;
                altera_avalon_mutex_unlock(mutex);
            }

            sort = (alt_u16*)SORT_BUF_BASE_2;
        }

        if (isSmall) {
            curX = SMALL_X_PX;
            curY = SMALL_Y_PX;
        }
        else {
            curX = X_PX;
            curY = Y_PX;
        }

        // ------------------------------------------------------------
        // Unpack RGB packed data into separate 4-bit colour buffers
        // 3 bytes = 2 pixels
        // ------------------------------------------------------------
        alt_u8 *in = raw;
        int iterations = (curX * curY / 2);

        for (int i = 0; i < iterations; i++) {
            alt_u8 b0 = *in++;
            alt_u8 b1 = *in++;
            alt_u8 b2 = *in++;

            RED_BUF[2 * i]       = b0 & 0x0F;
            GREEN_BUF[2 * i]     = (b0 & 0xF0) >> 4;
            BLUE_BUF[2 * i]      = b1 & 0x0F;

            RED_BUF[2 * i + 1]   = (b1 & 0xF0) >> 4;
            BLUE_BUF[2 * i + 1]  = (b2 & 0xF0) >> 4;
            GREEN_BUF[2 * i + 1] = b2 & 0x0F;
        }

        // ------------------------------------------------------------
        // Handle double tap for single image processing mode
        // ------------------------------------------------------------
        altera_avalon_mutex_lock(mutex, 1);

        if (*DOUBLE_TAP_FLAG) {
            *DOUBLE_TAP_FLAG = 0;

            if (!quadMode) {
                single_image_mode++;

                if (single_image_mode >= 4) {
                    single_image_mode = 0;
                }

                print_single_mode(single_image_mode);
            }
            else {
                alt_putstr("Double tap ignored in quad mode\n");
            }
        }

        altera_avalon_mutex_unlock(mutex);

        // ------------------------------------------------------------
        // Image processing and output buffer generation
        // ------------------------------------------------------------
        alt_u16 *out = sort;

        if (isSmall) {
            /*
             * Quad mode output.
             *
             * The accelerometer changes quad_rotation, which changes
             * which processed image appears in each quadrant.
             */
            int tl_mode = get_quad_image_mode(0, quad_rotation);
            int tr_mode = get_quad_image_mode(1, quad_rotation);
            int bl_mode = get_quad_image_mode(2, quad_rotation);
            int br_mode = get_quad_image_mode(3, quad_rotation);

            for (int y = 0; y < SMALL_Y_PX; y++) {
                for (int x = 0; x < SMALL_X_PX; x++) {
                    alt_u16 tl_pixel = processed_pixel(tl_mode, x, y, curX, curY);
                    alt_u16 tr_pixel = processed_pixel(tr_mode, x, y, curX, curY);
                    alt_u16 bl_pixel = processed_pixel(bl_mode, x, y, curX, curY);
                    alt_u16 br_pixel = processed_pixel(br_mode, x, y, curX, curY);

                    // Top-left
                    out[y * X_PX + x] = tl_pixel;

                    // Top-right
                    out[y * X_PX + x + SMALL_X_PX] = tr_pixel;

                    // Bottom-left
                    out[(y + SMALL_Y_PX) * X_PX + x] = bl_pixel;

                    // Bottom-right
                    out[(y + SMALL_Y_PX) * X_PX + x + SMALL_X_PX] = br_pixel;
                }
            }
        }
        else {
            /*
             * Single mode output.
             *
             * Double tap cycles:
             * original -> flipped -> blurred -> edge -> original
             */
            for (int y = 0; y < Y_PX; y++) {
                for (int x = 0; x < X_PX; x++) {
                    *out++ = processed_pixel(single_image_mode, x, y, curX, curY);
                }
            }
        }

        alt_putstr("Frame processed\n");

        // ------------------------------------------------------------
        // Update shared buffer flags
        // ------------------------------------------------------------
        altera_avalon_mutex_lock(mutex, 1);

        if (rawBuffToUse == 0) {
            *FLAG_RAW_READY = *FLAG_RAW_READY & ~0b01;
        }
        else {
            *FLAG_RAW_READY = *FLAG_RAW_READY & ~0b10;
        }

        if (sortBuffToFill == 0) {
            *FLAG_SORT_READY = *FLAG_SORT_READY | 0b01;
        }
        else {
            *FLAG_SORT_READY = *FLAG_SORT_READY | 0b10;
        }

        altera_avalon_mutex_unlock(mutex);

        rawBuffToUse = !rawBuffToUse;
        sortBuffToFill = !sortBuffToFill;
    }

    return 0;
}
