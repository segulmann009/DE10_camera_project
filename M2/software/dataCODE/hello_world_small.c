//dataCODE
#include "io.h"
#include "system.h"
#include "alt_types.h"
#include "altera_avalon_mutex.h"
#include "sys/alt_stdio.h"
#include "stdio.h"
#define SORT_BUF_BASE ((alt_u32)0x80600000)
#define SORT_BUF_BASE_2 ((alt_u32)0x80700000)
#define FLAG_SORT_READY ((volatile alt_u8*)0x80800001)
#define USECCOUNTER_BASE 0x4005030
#define X_PX 320
#define HEX53_BASE 0x4005010
#define HEX20_BASE 0x4005000
#define Y_PX 240

static const alt_u8 bcdTable[10] = {
    0b11000000,
    0b11111001,
    0b10100100,
    0b10110000,
    0b10011001,
    0b10010010,
    0b10000010,
    0b11111000,
    0b10000000,
    0b10010000
};
int currHex20 = 0xFFFFFF;
int currHex53 = 0xFFFFFF;
void write_num_to_hex(int num, int idx, int decimal){
	alt_u8 seg = bcdTable[num];
	int shift = (idx % 3) * 8;
	int mask = 0xFF << shift;
	if (decimal){
		seg = seg & 0b01111111;
	}
	if (idx >= 0 && idx <3){
		currHex20 = currHex20 & ~mask;
		currHex20 = currHex20 | ((seg & 0xFF) << shift);
		IOWR(HEX20_BASE,0,currHex20);
	}
	else{
		currHex53 = currHex53 & ~mask;
		currHex53 = currHex53 | ((seg & 0xFF) << shift);
		IOWR(HEX53_BASE,0,currHex53);
	}
}
int main() {
    alt_mutex_dev* mutex = altera_avalon_mutex_open(MUTEX_NAME);
    altera_avalon_mutex_lock(mutex, 1);
    *FLAG_SORT_READY = 0;
    altera_avalon_mutex_unlock(mutex);
    alt_u8 buffToSend = 0;
    alt_u32 prevTime = 0;
    while (1) {
        // Wait for sorted data to be ready
    	alt_u16* pixels;
        int ready = 0;
        if (buffToSend == 0){
        	while (!ready){
				altera_avalon_mutex_lock(mutex, 1);
				ready = *FLAG_SORT_READY & 0b01;
				altera_avalon_mutex_unlock(mutex);
			}
        	pixels = (alt_u16*)SORT_BUF_BASE;
        }
        else{
        	while (!ready){
				altera_avalon_mutex_lock(mutex, 1);
				ready = *FLAG_SORT_READY & 0b10;
				altera_avalon_mutex_unlock(mutex);
			}
        	pixels = (alt_u16*)SORT_BUF_BASE_2;
        }
        alt_u32 currentTime = IORD(USECCOUNTER_BASE, 0);
		alt_u32 usecsPassed = currentTime - prevTime;
		prevTime = currentTime;

        for (int i = 0; i < X_PX*Y_PX; i++) {
            IOWR(WRDATA_BASE, 0, pixels[i]);
            IOWR(WRADDR_BASE, 0, i);
        }
        // Tell master we've sent

        altera_avalon_mutex_lock(mutex, 1);
        if (buffToSend == 0){
			*FLAG_SORT_READY = *FLAG_SORT_READY & ~0b01;
		}
		else{
			*FLAG_SORT_READY = *FLAG_SORT_READY & ~0b10;
		}
        altera_avalon_mutex_unlock(mutex);
        alt_u32 fps = 100000000/usecsPassed;
        write_num_to_hex(fps % 10,0,0);
        write_num_to_hex((fps % 100)/10,1,0);
        write_num_to_hex((fps % 1000)/100,2,1);
		write_num_to_hex(0,3,0);
        buffToSend = !buffToSend;
    }
    return 0;
}
