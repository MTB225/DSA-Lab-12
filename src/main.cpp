#include "raylib.h"
#include "command_planning.hpp"
#include "mission_generation.hpp"
#include "simulation.hpp"

#include <string>

namespace {

constexpr int windowWidth = 960;
constexpr int windowHeight = 640;

constexpr int tileSize = 64;
constexpr int gridX = 64;
constexpr int gridY = 80;

Color tileColor(bool wall) {
    return wall ? Color{55, 60, 70, 255}
                : Color{225, 230, 220, 255};
}

void drawRobot(relay::Cell cell, Color color, const char* label) {
    int centerX = gridX + cell.col * tileSize + tileSize / 2;
    int centerY = gridY + cell.row * tileSize + tileSize / 2;

    DrawCircle(centerX, centerY, 23, color);

    int textWidth = MeasureText(label, 20);
    DrawText(
        label,
        centerX - textWidth / 2,
        centerY - 10,
        20,
        WHITE
    );
}

void drawObject(relay::Cell cell, Color color, const char* label) {
    int x = gridX + cell.col * tileSize;
    int y = gridY + cell.row * tileSize;

    DrawRectangle(x + 12, y + 12, 40, 40, color);

    int textWidth = MeasureText(label, 18);
    DrawText(
        label,
        x + tileSize / 2 - textWidth / 2,
        y + 23,
        18,
        WHITE
    );
}

void drawBoard(const relay::Simulation& simulation) {
    const relay::Level& level = simulation.level;

    for (int row = 0; row < static_cast<int>(level.terrain.size()); ++row) {
        for (int col = 0;
             col < static_cast<int>(level.terrain[row].size());
             ++col) {

            int x = gridX + col * tileSize;
            int y = gridY + row * tileSize;

            bool wall = level.terrain[row][col] == '#';

            DrawRectangle(
                x, y,
                tileSize, tileSize,
                tileColor(wall)
            );

            DrawRectangleLines(
                x, y,
                tileSize, tileSize,
                Color{150, 155, 150, 255}
            );
        }
    }

    // Exit and gate.
    drawObject(level.exit, GREEN, "EXIT");

    drawObject(
        level.gate,
        simulation.level.engineer == level.plate
            ? GREEN
            : RED,
        "G"
    );

    // Core disappears when collected.
    if (!simulation.carryingCore) {
        drawObject(level.core, GOLD, "CORE");
    }

    // Switch and plate.
    drawObject(level.plate, BLUE, "P");
    drawObject(level.switchTile, PURPLE, "S");

    // Cart.
    drawRobot(simulation.cart, DARKGRAY, "C");

    // Robots.
    drawRobot(level.engineer, BLUE, "E");
    drawRobot(level.scout, PURPLE, "S");
    drawRobot(level.runner, ORANGE, "R");
}


void drawStatus(const relay::Simulation& simulation) {
    const int panelX = 560;

    DrawText("CORE RELAY", panelX, 80, 28, DARKGRAY);

    DrawText(
        TextFormat("Tick: %d / %d", simulation.tick, relay::tickLimit),
        panelX, 130, 20, DARKGRAY
    );

    DrawText(
        simulation.carryingCore ? "Core: Collected" : "Core: Not collected",
        panelX, 165, 18, DARKGRAY
    );

    DrawText(
        simulation.cartFrozen ? "Cart: Frozen" : "Cart: Moving",
        panelX, 195, 18, DARKGRAY
    );

    DrawText(
        simulation.level.engineer == simulation.level.plate
            ? "Gate: OPEN"
            : "Gate: CLOSED",
        panelX, 225, 18, DARKGRAY
    );

    const char* result = "RUNNING";

    if (simulation.result == relay::ReplayResult::Delivered) {
        result = "DELIVERED";
    } else if (simulation.result == relay::ReplayResult::Failed) {
        result = "FAILED";
    }

    DrawText(
        TextFormat("Mission: %s", result),
        panelX, 265, 20, DARKGRAY
    );

    DrawText("Simulation Controls", panelX, 330, 20, DARKGRAY);

    DrawText("SPACE  Run / Pause", panelX, 365, 16, DARKGRAY);
    DrawText("N      Step", panelX, 390, 16, DARKGRAY);
    DrawText("R      Reset", panelX, 415, 16, DARKGRAY);

    DrawText("Planning", panelX, 465, 20, DARKGRAY);
    DrawText("Left-click: Select / Plan", panelX, 495, 16, DARKGRAY);
    DrawText("Right-click: Append Wait", panelX, 520, 16, DARKGRAY);
}


} // namespace

void drawPlannedRoute(
    const std::vector<relay::Plans::Command>& commands,
    Color color
) {
    for (const auto& command : commands) {
        if (!command.has_value()) {
            continue;
        }

        int x = gridX + command->col * tileSize + tileSize / 2;
        int y = gridY + command->row * tileSize + tileSize / 2;

        DrawCircle(x, y, 9, color);
    }
}

int main() {
    InitWindow(windowWidth, windowHeight, "Core Relay");
    SetTargetFPS(60);

    relay::GeneratedMission mission = relay::generateMission(42);

    relay::Plans userPlans;

    enum class SelectedRobot {
        None,
        Engineer,
        Scout,
        Runner
    };

    SelectedRobot selected = SelectedRobot::None;

    bool running = false;
    float tickTimer = 0.0f;

    relay::Simulation simulation;
    relay::startSimulation(simulation, mission.level, mission.plans);

    while (!WindowShouldClose()) {
        Vector2 mouse = GetMousePosition();

        int col = static_cast<int>((mouse.x - gridX) / tileSize);
        int row = static_cast<int>((mouse.y - gridY) / tileSize);

        bool insideGrid =
            mouse.x >= gridX &&
            mouse.y >= gridY &&
            col >= 0 && col < 7 &&
            row >= 0 && row < 7;

        if (insideGrid) {
            relay::Cell clicked{row, col};

            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                if (clicked == mission.level.engineer) {
                    selected = SelectedRobot::Engineer;
                }
                else if (clicked == mission.level.scout) {
                    selected = SelectedRobot::Scout;
                }
                else if (clicked == mission.level.runner) {
                    selected = SelectedRobot::Runner;
                }
                else if (mission.level.terrain[row][col] == '.') {
                    switch (selected) {
                        case SelectedRobot::Engineer:
                            relay::appendRoute(
                                userPlans.engineer,
                                mission.level,
                                mission.level.engineer,
                                clicked
                            );
                            break;

                        case SelectedRobot::Scout:
                            relay::appendRoute(
                                userPlans.scout,
                                mission.level,
                                mission.level.scout,
                                clicked
                            );
                            break;

                        case SelectedRobot::Runner:
                            relay::appendRoute(
                                userPlans.runner,
                                mission.level,
                                mission.level.runner,
                                clicked
                            );
                            break;

                        default:
                            break;
                    }
                }
            }
        }

        if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) &&
            selected != SelectedRobot::None) {

            switch (selected) {
                case SelectedRobot::Engineer:
                    relay::appendWait(userPlans.engineer);
                    break;

                case SelectedRobot::Scout:
                    relay::appendWait(userPlans.scout);
                    break;

                case SelectedRobot::Runner:
                    relay::appendWait(userPlans.runner);
                    break;

                default:
                    break;
            }
        }
        float deltaTime = GetFrameTime();

        if (running) {
            tickTimer += deltaTime;

            if (tickTimer >= 0.5f) {
                relay::stepTick(simulation);
                tickTimer = 0.0f;

                if (simulation.result != relay::ReplayResult::Running) {
                    running = false;
                }
            }
        }

        if (IsKeyPressed(KEY_R)) {
            relay::startSimulation(simulation, mission.level, userPlans);
            running = false;
            tickTimer = 0.0f;
        }

        if (IsKeyPressed(KEY_SPACE)) {
            running = !running;
        }

        if (IsKeyPressed(KEY_N)) {
            running = false;
            relay::stepTick(simulation);
        }

        if (IsKeyPressed(KEY_BACKSPACE)) {
            relay::startSimulation(simulation, mission.level, userPlans);
            running = false;
            tickTimer = 0.0f;
        }
        BeginDrawing();
        ClearBackground(RAYWHITE);

        DrawText("CORE RELAY - GENERATED MISSION", 64, 25, 24, DARKGRAY);

        drawBoard(simulation);
        drawStatus(simulation);

        

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
