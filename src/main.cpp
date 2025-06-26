#include <stdio.h>
#include <stdlib.h>
#include "stream.h"
#include <vector>

#include <SDL3/SDL.h>

#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlrenderer3.h>

static std::vector<StreamInitTask> tasks;

int main() {
    SDL_Init(SDL_INIT_VIDEO);

    float main_scale = SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay());
    SDL_Window *window = SDL_CreateWindow("RTSP Client", (int)(1280 * main_scale), (int)(720 * main_scale), 0);
    SDL_Renderer *renderer = SDL_CreateRenderer(window, NULL);

    std::vector<Stream> streams;

    int streamCount = -1;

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
                tasks.emplace_back();
                StreamInitTask& task = tasks.back();
                task.url = url;
                task.thread = std::thread([&task, renderer, &streamCount]() {
                    task.success = (initStream(&task.stream, task.url.c_str(), renderer, &streamCount) == 0);
                    task.finished = true;
                });
                // if(!initStream(&stream, url, renderer, &streamCount))
                    // streams.emplace_back(std::move(stream));

                ImGui::CloseCurrentPopup(); 
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel", ImVec2(120, 0)))
                ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }

        ImGui::End();

        for(int i = 0; i < tasks.size();) {
            StreamInitTask& task = tasks[i];
            if(task.finished) {
                task.thread.join();
                if(task.success) {
                    streams.emplace_back(std::move(task.stream));
                } else {
                    fprintf(stderr, "Failed to initialize stream: %s\n", task.url.c_str());
                }
                tasks.erase(tasks.begin() + i);
            } else {
                ++i;
            }

        }

        ImGui::Render();
        SDL_SetRenderScale(renderer, io.DisplayFramebufferScale.x, io.DisplayFramebufferScale.y);
        SDL_SetRenderDrawColorFloat(renderer, clearColor.x, clearColor.y, clearColor.z, clearColor.w);
        SDL_RenderClear(renderer);

        for(auto& stream : streams) {
            // printf("%.2f\n", (float)stream.count);
            SDL_FRect dst = {
                stream.count == 0 ? 5.0f : stream.count <= 3 ? (float)stream.width * stream.count : stream.count == 4 ? 5.0f : (float)stream.width * (stream.count - (stream.count - 1)),
                stream.count > 3 ? (float)stream.height + 65.0f: 65.0f,
                300.0f,
                250.0f
            };

            renderStream(&stream, renderer, &dst);
        }

        ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer);
        SDL_RenderPresent(renderer);
        SDL_Delay(10);
    }

    for (auto& stream : streams)
        closeStream(&stream);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
}