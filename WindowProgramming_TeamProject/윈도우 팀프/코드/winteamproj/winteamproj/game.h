#ifndef GAME_H
#define GAME_H

#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <vector>
#include <atlimage.h>
#include <cstdlib>
#include <string>
#include <atlimage.h>
#include <commdlg.h>
#include <fstream>
#include <iostream>
#include <windows.h>

const int WINDOW_WIDTH = 1280;
const int WINDOW_HEIGHT = 960;
const int BALL_SIZE = 16;
const int CELL_SIZE = 32;
const int GRID_WIDTH = 40;
const int GRID_HEIGHT = 30;
const int BLOCK_COUNT = 22; // star id 20
const int TOOL_WINDOW_WIDTH = 400;
const int TOOL_WINDOW_HEIGHT = 200;

extern bool gameOver;
extern bool paused;
extern bool moveLeft;
extern bool moveRight;
extern int selectedBlock;
extern bool mapToolActive;
extern bool settingBallPosition;
extern bool gameStarted;
extern RECT startButtonRect;
extern POINT initialBallPosition;

extern int Reset_position_x;
extern int Reset_position_y;

struct Ball {
    float x, y;
    float dx, dy;
    int size;
    COLORREF color;
};

struct Block {
    CImage image;
    int id;
};

extern Ball ball;
extern std::vector<std::vector<int>> grid;
extern std::vector<Block> blocks;

extern HDC memDC;
extern HBITMAP memBitmap;
extern HBITMAP oldBitmap;
extern HWND hwnd;
extern HWND childHwnd;

extern std::vector<std::pair<int, int>> originalDisappearingBlocks;
extern std::vector<std::pair<int, int>> originalStarBlocks;

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK ChildWindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
void InitializeGame();
void Render(HDC hdc);
void Update(float deltaTime);
void HandleKeyDown(WPARAM wParam);
void HandleKeyUp(WPARAM wParam);
void LoadBlocks();
void DrawBlock(HDC hdc, int blockId, int x, int y);
void ToggleCell(int x, int y);
void CreateChildWindow();
void ShowChildWindow(bool show);
void HandlePlayerMovement(float deltaTime);
bool CheckCollisionWithObstacle(int x, int y);
int CheckCollisionWithItem(int x, int y);
void HandleCollision(int direction);

#endif // GAME_H
