#include "stream.h"

int initStream(Stream *stream, const char *url, SDL_Renderer *renderer, int *count) {
    memset(stream, 0, sizeof(Stream));
    strncpy(stream->url, url, sizeof(stream->url) - 1);
    stream->pcFormat = avformat_alloc_context();

    AVDictionary *options = NULL;
    av_dict_set(&options, "rtsp_transport", "tcp", 0);
    av_dict_set(&options, "stimeout", "5000000", 0);
    av_dict_set(&options, "rw_timeout", "5000000", 0);

    if(avformat_open_input(&stream->pcFormat, stream->url, NULL, &options) != 0) { fprintf(stderr, "Failed to open input for %s\n", url); av_dict_free(&options); return EXIT_FAILURE; }
    av_dict_free(&options);
    if(avformat_find_stream_info(stream->pcFormat, NULL) < 0) {fprintf(stderr, "Could not find stream info for %s\n", url); return EXIT_FAILURE; }

    stream->videoIndex = -1;
    for(int i = 0; i < stream->pcFormat->nb_streams; i++) {
        if (stream->pcFormat->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_VIDEO) {
            stream->videoIndex = i;
            break;
        }
    }
    if(stream->videoIndex == -1) {fprintf(stderr, "No video stream found in %s\n", url); return EXIT_FAILURE; }
    *count += 1;
    stream->count = *count;

    const AVCodec *pCodec = avcodec_find_decoder(stream->pcFormat->streams[stream->videoIndex]->codecpar->codec_id);
    stream->pcCodec = avcodec_alloc_context3(pCodec);
    avcodec_parameters_to_context(stream->pcCodec, stream->pcFormat->streams[stream->videoIndex]->codecpar);
    if(avcodec_open2(stream->pcCodec, pCodec, NULL) < 0) return EXIT_FAILURE;
    
    stream->width = stream->pcCodec->width;
    stream->height = stream->pcCodec->height;

    stream->pcSws = sws_getContext(
        stream->pcCodec->width, stream->pcCodec->height, stream->pcCodec->pix_fmt,
        stream->pcCodec->width, stream->pcCodec->height, AV_PIX_FMT_RGB24,
        SWS_BILINEAR, NULL, NULL, NULL
    );

    stream->pkt = av_packet_alloc();
    stream->pFrame = av_frame_alloc();
    stream->pFrameRGB = av_frame_alloc();

    int numBytes = av_image_get_buffer_size(AV_PIX_FMT_RGB24, stream->pcCodec->width, stream->pcCodec->height, 1);
    stream->buffer = (uint8_t*)av_malloc(numBytes * sizeof(uint8_t));
    av_image_fill_arrays(stream->pFrameRGB->data, stream->pFrameRGB->linesize, stream->buffer, AV_PIX_FMT_RGB24, stream->pcCodec->width, stream->pcCodec->height, 1);

    stream->texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB24, SDL_TEXTUREACCESS_STREAMING, stream->width, stream->height);
    if(!stream->texture)
        return EXIT_FAILURE;

    return 0;
}

void closeStream(Stream *stream) {
    if (!stream) return;
    if (stream->texture) SDL_DestroyTexture(stream->texture); stream->texture = NULL;
    if (stream->buffer) av_free(stream->buffer); stream->buffer = NULL;
    if (stream->pFrame) av_frame_free(&stream->pFrame); stream->pFrame = NULL;
    if (stream->pFrameRGB) av_frame_free(&stream->pFrameRGB); stream->pFrameRGB = NULL;
    if (stream->pkt) av_packet_free(&stream->pkt); stream->pkt = NULL;
    if (stream->pcSws) sws_freeContext(stream->pcSws); stream->pcSws = NULL;
    if (stream->pcCodec) avcodec_free_context(&stream->pcCodec); stream->pcCodec = NULL;
    if (stream->pcFormat) avformat_close_input(&stream->pcFormat); stream->pcFormat = NULL;
}

int decodeFrame(Stream *stream) {
    if (!stream || !stream->pcCodec || !stream->pcFormat)
        return 0;

    while(av_read_frame(stream->pcFormat, stream->pkt) >= 0) {
        if(stream->pkt->stream_index == stream->videoIndex) {
            if(avcodec_send_packet(stream->pcCodec, stream->pkt) == 0) {
                while(avcodec_receive_frame(stream->pcCodec, stream->pFrame) == 0) {
                    sws_scale(stream->pcSws, (const uint8_t* const*)stream->pFrame->data, stream->pFrame->linesize, 0,
                    stream->height, stream->pFrameRGB->data, stream->pFrameRGB->linesize
                );
                av_packet_unref(stream->pkt);
                return 1;
                }
            }
        }
        av_packet_unref(stream->pkt);
    }
    return 0;
}

void renderStream(Stream *stream, SDL_Renderer *renderer, const SDL_FRect *dst) {
    if(!stream || !stream->texture || !stream->pFrameRGB || !stream->pcCodec)
        return;

    if(decodeFrame(stream)) {
        SDL_UpdateTexture(stream->texture, NULL, stream->pFrameRGB->data[0], stream->pFrameRGB->linesize[0]);
        SDL_RenderTexture(renderer, stream->texture, NULL, dst);
    }
}