// ROBO-303: key and mouse button levels that keep a press until it is read.
// dki reads input once per 30 Hz game step. Without the latch, a press and release that both arrive between two
// reads (a trackpad tap, a quick click, a slow frame) are never seen, so menu buttons miss clicks.
#ifndef DKWI_LATCH_H
#define DKWI_LATCH_H

// After an input event: remember every input that is down now (0x80) until the next read.
inline void dkwLatchPresses(const unsigned char* level, unsigned char* pressed, int count)
{
	for (int i = 0; i < count; i++)
		pressed[i] |= level[i];
}

// What a read sees: held, or pressed since the last read. A tap reads down once, then up on the next read.
inline void dkwReadLatched(const unsigned char* level, unsigned char* pressed, unsigned char* out, int count)
{
	for (int i = 0; i < count; i++)
	{
		out[i] = level[i] | pressed[i];
		pressed[i] = 0;
	}
}

#endif
