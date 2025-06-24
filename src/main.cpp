#include <stdio.h>
#include <stdlib.h>
#include "stream.h"
#include <vector>

#include <SDL3/SDL.h>

int main() {
    SDL_Init(SDL_INIT_VIDEO);

    SDL_Window *window = SDL_CreateWindow("RTSP Client", 1280, 720, 0);
    SDL_Renderer *renderer = SDL_CreateRenderer(window, NULL);

    std::vector<Stream> streams;
    int streamCount = 0;

    Stream stream;
    initStream(&stream, "rtsp://192.168.0.207:8554/stream", renderer);
    streams.push_back(stream);

    SDL_Event e;
    bool running = true;

    while(running) {
        while(SDL_PollEvent(&e)) {
            switch(e.type) {
                case SDL_EVENT_QUIT:
                    running = false;
                    break;
                default:
                    break;
            }
        }

        SDL_SetRenderDrawColor(renderer, 0x00, 0x00, 0x00, 0x00);
        SDL_RenderClear(renderer);

        for(auto& stream : streams) {
            SDL_FRect dst = {
                5,
                5,
                (float)stream.width,
                (float)stream.height
            };

            renderStream(&stream, renderer, &dst);
        }

        SDL_RenderPresent(renderer);
        SDL_Delay(10);
    }

    for (int i = 0; i < streamCount; i++) {
        closeStream(&streams[i]);
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
}