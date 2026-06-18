#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include <GLFW/glfw3.h>
#include <iostream>
#include <vector>
#include <string>
#include <ctime>

using namespace std;

// ================= LOGIC CLASSES =================

class Prayer {
public:
    string name;
    string time;
    bool isPrayed;
    char timeBuf[16]; 

    Prayer(string n, string t) : name(n), time(t), isPrayed(false) {
        snprintf(timeBuf, sizeof(timeBuf), "%s", t.c_str());
    }
};

class DailyRecord {
public:
    string date;
    vector<Prayer> prayers;
    DailyRecord(string d) : date(d) {}
};

class TimeDatabase {
public:
    string cities[7] = { "Karachi","Lahore","Islamabad","Peshawar","Quetta","Multan","Faisalabad" };
    string pTimes[5][7] = {
        {"05:00","05:15","05:30","05:45","06:00","06:15","06:30"}, 
        {"13:30","13:45","14:00","14:15","14:30","14:45","15:00"}, 
        {"16:30","16:45","17:00","17:15","17:30","17:45","18:00"}, 
        {"18:50","19:00","19:10","19:20","19:30","19:40","19:50"}, 
        {"20:30","20:45","21:00","21:15","21:30","21:45","22:00"}  
    };
};

class TrackerApp {
public:
    TimeDatabase db;
    vector<DailyRecord> history;
    string userName, userEmail, userCity;
    bool loggedIn = false;
    bool editMode = false;

    // --- NAYE VARIABLES RUN-TIME TRACKING KE LIYE ---
    string currentViewingDate = "2026-05-01"; 
    char dateBuf[20] = "2026-05-01";

    char nameBuf[64] = "";
    char emailBuf[64] = "";
    int selectedCity = 0;

    void registerUser() {
        userName = nameBuf;
        userEmail = emailBuf;
        userCity = db.cities[selectedCity];
        
        DailyRecord today(currentViewingDate);
        string names[] = { "Fajr", "Dhuhr", "Asr", "Maghrib", "Isha" };
        for (int i = 0; i < 5; i++) {
            today.prayers.push_back(Prayer(names[i], db.pTimes[i][selectedCity]));
        }
        history.push_back(today);
        loggedIn = true;
    }

    void addDummyData() {
        DailyRecord old("2026-04-30");
        string names[] = { "Fajr", "Dhuhr", "Asr", "Maghrib", "Isha" };
        for (int i = 0; i < 5; i++) {
            Prayer p(names[i], "00:00");
            p.isPrayed = (i % 2 == 0); 
            old.prayers.push_back(p);
        }
        history.insert(history.begin(), old);
    }
};

// ================= MAIN GUI LOOP =================

int main() {
    if (!glfwInit()) return 1;
    GLFWwindow* window = glfwCreateWindow(1280, 800, "Prayer Tracker ", NULL, NULL);
    if (window == NULL) return 1;
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); 

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 130");

    TrackerApp app;

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ImGui::SetNextWindowSize(ImVec2(600, 750), ImGuiCond_FirstUseEver);
        ImGui::Begin("track your prayers");

        if (!app.loggedIn) {
            ImGui::Text("USER REGISTRATION");
            ImGui::Separator();
            ImGui::InputText("Full Name", app.nameBuf, 64);
            ImGui::InputText("Email Address", app.emailBuf, 64);
            const char* cityList[] = { "Karachi","Lahore","Islamabad","Peshawar","Quetta","Multan","Faisalabad" };
            ImGui::Combo("Select City", &app.selectedCity, cityList, 7);

            if (ImGui::Button("Register user", ImVec2(-1, 40))) {
                app.registerUser();
            }
        } 
        else {
            // --- 1. USER INFO ---
            ImGui::TextColored(ImVec4(0, 1, 1, 1), "USER PROFILE");
            ImGui::Text("Name:  %s", app.userName.c_str());
            ImGui::Text("City:  %s", app.userCity.c_str());
            ImGui::Separator();

            // --- 2. DATE SWITCHER (Isse date change hogi aur reset hoga) ---
            ImGui::TextColored(ImVec4(1, 1, 0, 1), "VIEWING DATE: %s", app.currentViewingDate.c_str());
            ImGui::InputText("New Date (YYYY-MM-DD)", app.dateBuf, 20);

            if (ImGui::Button("Switch Date & Reset View", ImVec2(-1, 30))) {
                app.currentViewingDate = app.dateBuf;
                
                bool found = false;
                for(auto& r : app.history) {
                    if(r.date == app.currentViewingDate) { found = true; break; }
                }
                
                if (!found) {
                    DailyRecord newDay(app.currentViewingDate);
                    string names[] = { "Fajr", "Dhuhr", "Asr", "Maghrib", "Isha" };
                    for (int i = 0; i < 5; i++) {
                        newDay.prayers.push_back(Prayer(names[i], app.db.pTimes[i][app.selectedCity]));
                    }
                    app.history.push_back(newDay);
                }
            }
            ImGui::Separator();

            // --- 3. TODAY'S TRACKER (Selected date ke mutabiq) ---
            DailyRecord* activeRecord = &app.history.back(); 
            for(auto& r : app.history) {
                if(r.date == app.currentViewingDate) { activeRecord = &r; break; }
            }
            
            if (ImGui::SmallButton(app.editMode ? "Save Times" : "Edit Prayer Times")) {
                app.editMode = !app.editMode;
                if(!app.editMode) { 
                    for(auto& p : activeRecord->prayers) p.time = p.timeBuf;
                }
            }

            ImGui::Columns(3, "Tracker");
            ImGui::Text("Prayer"); ImGui::NextColumn();
            ImGui::Text("Time"); ImGui::NextColumn();
            ImGui::Text("Status"); ImGui::NextColumn();
            ImGui::Separator();

            for (int i = 0; i < (int)activeRecord->prayers.size(); i++) {
                auto& p = activeRecord->prayers[i];
                ImGui::Text("%s", p.name.c_str()); ImGui::NextColumn();
                
                if (app.editMode) {
                    ImGui::SetNextItemWidth(80);
                    ImGui::InputText(("##t" + to_string(i)).c_str(), p.timeBuf, 16);
                } else {
                    ImGui::Text("%s", p.time.c_str());
                }
                ImGui::NextColumn();
                
                ImGui::Checkbox(("Done##" + to_string(i)).c_str(), &p.isPrayed);
                ImGui::NextColumn();
            }
            ImGui::Columns(1);
            ImGui::Separator();

            if (ImGui::Button("Save Progress Confirmation", ImVec2(-1, 30))) {
                ImGui::OpenPopup("SaveConfirm");
            }

            if (ImGui::BeginPopup("SaveConfirm")) {
                ImGui::Text("Logged to memory!");
                if (ImGui::Button("OK")) ImGui::CloseCurrentPopup();
                ImGui::EndPopup();
            }

            // --- 4. SUMMARY SECTION ---
            ImGui::Spacing();
            ImGui::TextColored(ImVec4(0, 1, 0.5f, 1), "HISTORY SUMMARY");
            
            ImGui::BeginChild("SummaryScroll", ImVec2(0, 200), true);
            for (int i = 0; i < (int)app.history.size() ; i++) {
                if (ImGui::TreeNode(app.history[i].date.c_str())) {
                    int doneCount = 0;
                    for (auto& pr : app.history[i].prayers) {
                        if (pr.isPrayed) doneCount++;
                        ImGui::BulletText("%s: %s", pr.name.c_str(), pr.isPrayed ? "Completed" : "Missed");
                    }
                    ImGui::TreePop();
                }
            }
            ImGui::EndChild();

            ImGui::Separator();
            if (ImGui::Button("Exit", ImVec2(100, 30))) glfwSetWindowShouldClose(window, true);
        }

        ImGui::End();

        ImGui::Render();
        int display_w, display_h;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}