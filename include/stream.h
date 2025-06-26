#ifndef stream_h_
#define stream_h_

#include <SDL3/SDL.h>
#include <string>
#include <thread>

extern "C" {
    #include <libavcodec/avcodec.h>
    #include <libavformat/avformat.h>
    #include <libavutil/avutil.h>
    #include <libavutil/imgutils.h>
    #include <libswscale/swscale.h>
}

typedef struct {
    char url[128];
    AVFormatContext *pcFormat;
    AVCodecContext *pcCodec;
    AVFrame *pFrame;
    AVFrame *pFrameRGB;
    AVPacket *pkt;
    SwsContext *pcSws;
    uint8_t *buffer;
    int videoIndex, width, height;
    SDL_Texture *texture;
    int count;
} Stream;

typedef struct {
    std::string url;
    bool finished = false;
    bool success = false;
    Stream stream;
    std::thread thread;
} StreamInitTask;

int initStream(Stream *stream, const char *url, SDL_Renderer *renderer, int *count);
void closeStream(Stream *stream);
int decodeFrame(Stream *stream);
void renderStream(Stream *stream, SDL_Renderer *renderer, const SDL_FRect *dst);

#endif