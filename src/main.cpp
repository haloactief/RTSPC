#include <stdio.h>
#include <stdlib.h>
#include "stream.h"

#include <SDL3/SDL.h>

#define MAX_STREAMS 6

int main() {
    SDL_Init(SDL_INIT_VIDEO);

    SDL_Window *window = SDL_CreateWindow("RTSP Client", 1280, 720, 0);
    SDL_Renderer *renderer = SDL_CreateRenderer(window, NULL);

    const char *urls[MAX_STREAMS] = {
        "rtsp://192.168.0.208:8554/stream"
    };

    Stream streams[MAX_STREAMS];
    int streamCount = 0;

    for(int i = 0; i < MAX_STREAMS && urls[i]; i++) {
        if(!initStream(&streams[i], urls[i], renderer)) {
            streamCount++;
        }
    }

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

        for (int i = 0; i < streamCount; i++) {
            SDL_FRect dst = {
                5,
                5,
                (float)streams[i].width,
                (float)streams[i].height
            };

            renderStream(&streams[i], renderer, &dst);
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