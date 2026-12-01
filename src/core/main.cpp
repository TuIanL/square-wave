#include <raylib.h>

int main() {
    InitWindow(800, 600, "Square Wave");
    if (!IsWindowReady()) {
        return 1;
    }

    SetTargetFPS(60);
    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(BLACK);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
