#include "stream.h"

int initStream(Stream *stream, const char *url, SDL_Renderer *renderer) {
    memset(stream, 0, sizeof(Stream));
    strncpy(stream->url, url, sizeof(stream->url) - 1);
    
    stream->pcFormat = avformat_alloc_context();

    AVDictionary *options = NULL;
    av_dict_set(&options, "rtsp_transport", "tcp", 0);
    av_dict_set(&options, "stimeout", "5000000", 0);

    if(avformat_open_input(&stream->pcFormat, stream->url, NULL, &options) != 0) { av_dict_free(&options); return EXIT_FAILURE; }
    av_dict_free(&options);
    if(avformat_find_stream_info(stream->pcFormat, NULL) < 0) return EXIT_FAILURE;

    stream->videoIndex = -1;
    for(int i = 0; i < stream->pcFormat->nb_streams; i++) {
        if (stream->pcFormat->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_VIDEO) {
            stream->videoIndex = i;
            break;
        }
    }
    if(stream->videoIndex == -1) return EXIT_FAILURE;
    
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

    return 0;
}

void closeStream(Stream *stream) {
    SDL_DestroyTexture(stream->texture);
    av_free(stream->buffer);
    av_frame_free(&stream->pFrame);
    av_frame_free(&stream->pFrameRGB);
    av_packet_free(&stream->pkt);
    sws_freeContext(stream->pcSws);
    avcodec_free_context(&stream->pcCodec);
    avformat_free_context(stream->pcFormat);
}

int decodeFrame(Stream *stream) {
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
    if(decodeFrame(stream)) {
        SDL_UpdateTexture(stream->texture, NULL, stream->pFrameRGB->data[0], stream->pFrameRGB->linesize[0]);
        SDL_RenderTexture(renderer, stream->texture, NULL, dst);
    }
}