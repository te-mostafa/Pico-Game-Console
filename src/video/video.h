#ifndef VIDEO_H
#define VIDEO_H

#define WIDTH 640
#define HEIGHT 480
#define TXCOUNT (WIDTH * HEIGHT)

void InitVideo(void);

void WaitForVblank(void);

#endif
