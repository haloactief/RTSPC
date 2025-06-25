#include <stdio.h>
#include <stdlib.h>
#include "stream.h"
#include <vector>

#include <SDL3/SDL.h>

#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlrenderer3.h>

int main() {
    SDL_Init(SDL_INIT_VIDEO);

    float main_scale = SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay());
    SDL_Window *window = SDL_CreateWindow("RTSP Client", (int)(1280 * main_scale), (int)(720 * main_scale), 0);
    SDL_Renderer *renderer = SDL_CreateRenderer(window, NULL);

    std::vector<Stream> streams;

    Stream stream;
    // initStream(&stream, "rtsp://192.168.0.185:8554/stream", renderer);
    // streams.push_back(stream);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io; // ??
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.ScaleAllSizes(main_scale);
    style.FontScaleDpi = main_scale;

    ImGui_ImplSDL3_InitForSDLRenderer(window, renderer);
    ImGui_ImplSDLRenderer3_Init(renderer);

    ImVec4 clearColor = ImVec4(.90f, .90f, .90f, 1.0f);

    SDL_Event e;
    bool running = true;

    while(running) {
        while(SDL_PollEvent(&e)) {
            ImGui_ImplSDL3_ProcessEvent(&e);
            switch(e.type) {
                case SDL_EVENT_QUIT:
                    running = false;
                    break;
                default:
                    break;
            }
        }

        ImGui_ImplSDLRenderer3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();

        ImGui::Begin("RTSP Controls", __null, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove);

        ImGui::SetWindowPos(ImVec2(5, 5));

        if (ImGui::Button("Add RTSP connection"))
            ImGui::OpenPopup("Add RTSP connection");

        if (ImGui::BeginPopupModal("Add RTSP connection", NULL, ImGuiWindowFlags_AlwaysAutoResize))
        {
            static char url[128] = "";
            ImGui::InputTextWithHint("RTSP Address", "Enter RTSP address", url, 50, 0);

            if (ImGui::Button("Add", ImVec2(120, 0)))
            { 
                initStream(&stream, url, renderer);
                streams.push_back(stream);
                ImGui::CloseCurrentPopup(); 
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel", ImVec2(120, 0))) { ImGui::CloseCurrentPopup(); }
            ImGui::EndPopup();
        }

        ImGui::End();

        ImGui::Render();
        SDL_SetRenderScale(renderer, io.DisplayFramebufferScale.x, io.DisplayFramebufferScale.y);
        SDL_SetRenderDrawColorFloat(renderer, clearColor.x, clearColor.y, clearColor.z, clearColor.w);
        SDL_RenderClear(renderer);

        for(auto& stream : streams) {
            SDL_FRect dst = {
                5,
                5,
                800,
                600
            };

            renderStream(&stream, renderer, &dst);
        }

        ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer);
        SDL_RenderPresent(renderer);
        SDL_Delay(10);
    }

    for (auto& stream : streams) {
        closeStream(&stream);
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
}