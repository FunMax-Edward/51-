#include <reg51.h>

sbit Sounder = P3^0;

static const unsigned int FreqTable[] = {
    61714, 62131, 62502, 62673, 62985, 63263, 63511,
    63628, 63836, 64016, 64100, 64260, 64400, 64520,
    64578, 64700, 64805, 64858, 64951, 65032, 65103,
    65135, 65191, 65238, 65263, 65306, 65342, 65372//音调频率
};

#define TEMPO_BPM 120
#define EN   (30000UL / TEMPO_BPM)

#define OCT_L   0
#define OCT_N   1//中音
#define OCT_H   2
#define OCT_VH  3

volatile unsigned char reloadHi, reloadLo;

static void Timer0_Init(void);
static void delay_ms(unsigned int ms);
static void play_compact_song(const unsigned char* score, unsigned int triplet_count);

static const unsigned char SCORE[] = {
    3, OCT_N, 2,   3, OCT_N, 2,   4, OCT_N, 2,   5, OCT_N, 2,
    5, OCT_N, 2,   4, OCT_N, 2,   3, OCT_N, 2,   2, OCT_N, 2,
    1, OCT_N, 2,   1, OCT_N, 2,   2, OCT_N, 2,   3, OCT_N, 2,
    3, OCT_N, 4,   2, OCT_N, 4,   2, OCT_N, 8,
};

void main(void) {
    Timer0_Init();
    EA = 1;

    while (1) {
        play_compact_song(SCORE, sizeof(SCORE)/3);
        delay_ms(2000);
    }
}

static void Timer0_Init(void) {//定时器
    TMOD &= 0xF0;
    TMOD |= 0x01;
    ET0 = 1;
    TR0 = 0;
}

void Timer0_ISR(void) interrupt 1 {
    TH0 = reloadHi;
    TL0 = reloadLo;
    Sounder = ~Sounder;
}

static void delay_ms(unsigned int ms) {//延时
    unsigned int i, j;
    for (i = 0; i < ms; i++) {
        for (j = 0; j < 120; j++);
    }
}

static void play_compact_song(const unsigned char* score, unsigned int triplet_count) {
    unsigned int t;
    for (t = 0; t < triplet_count; t++) {
        unsigned char note_code = score[3*t + 0];
        unsigned char octave    = score[3*t + 1];
        unsigned char beats_en  = score[3*t + 2];

        unsigned int duration_ms = (unsigned int)beats_en * EN;

        if (note_code == 0) {
            TR0 = 0;
            Sounder = 0;
            delay_ms(duration_ms);
        } else {
            unsigned char base_idx;
            if (note_code >= 1 && note_code <= 7) base_idx = (unsigned char)(note_code - 1);
            else base_idx = 0;

            unsigned char oct = (octave <= OCT_VH) ? octave : OCT_VH;
            unsigned char table_idx = (unsigned char)(oct * 7 + base_idx);

            unsigned int sound_ms = (duration_ms * 9) / 10;
            unsigned int gap_ms   = duration_ms - sound_ms;

            unsigned int reload = FreqTable[table_idx];
            reloadHi = (unsigned char)(reload >> 8);
            reloadLo = (unsigned char)(reload & 0xFF);
            TH0 = reloadHi;
            TL0 = reloadLo;
            TR0 = 1;
            delay_ms(sound_ms);
            TR0 = 0;
            Sounder = 0;
            if (gap_ms) delay_ms(gap_ms);
        }
    }
}
