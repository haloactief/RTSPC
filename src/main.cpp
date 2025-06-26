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

        static int selected = 0;
        static int removeSelected = 0;

        ImGui_ImplSDLRenderer3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();

        // ImGui::ShowDemoWindow();

        ImGui::Begin("RTSP Controls", __null, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove);

        ImGui::SetWindowPos(ImVec2(5, 5));

        if(ImGui::Button("Add RTSP connection"))
            ImGui::OpenPopup("Add RTSP connection");

        if(ImGui::BeginPopupModal("Add RTSP connection", NULL, ImGuiWindowFlags_AlwaysAutoResize))
        {
            static char name[64] = "defaultName";
            static char url[128] = "";
            ImGui::InputTextWithHint("Connection name", "Enter connection name", name, 64, 0);
            ImGui::InputTextWithHint("RTSP Address", "Enter RTSP address", url, 128, 0);

            if (ImGui::Button("Add", ImVec2(120, 0)))
            { 
                tasks.emplace_back();
                StreamInitTask& task = tasks.back();
                task.streamName = name;
                task.url = url;
                task.thread = std::thread([&task, renderer, &streamCount]() {
                    task.success = (initStream(&task.stream, task.url.c_str(), task.streamName.c_str(), renderer, &streamCount) == 0);
                    task.finished = true;
                });
                ImGui::CloseCurrentPopup(); 
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel", ImVec2(120, 0)))
                ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }

        ImGui::SameLine();

        if(ImGui::Button("Remove RTSP connection"))
            ImGui::OpenPopup("Remove RTSP connection");

        if(ImGui::BeginPopupModal("Remove RTSP connection", NULL, ImGuiWindowFlags_AlwaysAutoResize)) {
            if (ImGui::TreeNode("RTSP Connections"))
            {
                for(int i = 0; i < streams.size(); i++) {
                    if(ImGui::Selectable(streams[i].name, removeSelected == i))
                        removeSelected = streams[i].id;
                }
                ImGui::TreePop();
            }

            if (ImGui::Button("Remove", ImVec2(120, 0)))
            { 
                for(int i = 0; i < streams.size(); i++)
                    if(removeSelected == streams[i].id)
                        streams.erase(streams.begin() + i);
                ImGui::CloseCurrentPopup(); 
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel", ImVec2(120, 0)))
                ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }

        ImGui::End();

        ImGui::Begin("Camera Selection", __null, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove);
        ImGui::SetWindowPos(ImVec2(340, 5));
        if (ImGui::TreeNode("RTSP Connections"))
        {
            for(int i = 0; i < streams.size(); i++) {
                if(ImGui::Selectable(streams[i].name, selected == i))
                    selected = streams[i].id;
            }
            ImGui::TreePop();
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

        SDL_SetRenderScale(renderer, io.DisplayFramebufferScale.x, io.DisplayFramebufferScale.y);
        SDL_SetRenderDrawColorFloat(renderer, clearColor.x, clearColor.y, clearColor.z, clearColor.w);
        SDL_RenderClear(renderer);

        for(auto& stream : streams) {
            // printf("%.2f\n", (float)stream.count);
            printf("%s", stream.name);
            SDL_FRect dst = {
                5.0f,
                65.0f,
                1270.0f,
                720.0f - 65.0f / .90f
            };

            if(stream.id == selected)
                renderStream(&stream, renderer, &dst);
        }


        ImGui::Render();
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