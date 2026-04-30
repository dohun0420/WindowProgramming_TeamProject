#include "game.h"


using namespace std;

bool gameOver = false;
bool paused = false;
bool moveLeft = false;
bool moveRight = false;
int selectedBlock = 0;
bool mapToolActive = false;
bool settingBallPosition = false;
bool gameStarted = false;
bool stageSelectionActive = false;
bool isLeftButtonDown = false; // 마우스 왼쪽 버튼 눌림 상태
bool isRightButtonDown = false; // 마우스 오른쪽 버튼 눌림 상태
POINT initialBallPosition;
RECT startButtonRect = { WINDOW_WIDTH / 2 - 200, WINDOW_HEIGHT / 2 - 50, WINDOW_WIDTH / 2 + 200, WINDOW_HEIGHT / 2 + 50 };

int Reset_position_x = 48;
int Reset_position_y = 720;

int currentStage = 1;
float stageClearTimer = 0.0f;

Ball ball;
std::vector<std::vector<int>> grid(GRID_HEIGHT, std::vector<int>(GRID_WIDTH, -1));
std::vector<Block> blocks(BLOCK_COUNT);

HDC memDC;
HBITMAP memBitmap;
HBITMAP oldBitmap;
HDC startMemDC;
HBITMAP startMemBitmap;
HBITMAP startOldBitmap;
HWND hwnd;
HWND childHwnd;

std::vector<std::pair<int, int>> originalDisappearingBlocks;
std::vector<std::pair<int, int>> originalStarBlocks;

class Timer {
public:
    Timer() {
        QueryPerformanceFrequency(&frequency);
        QueryPerformanceCounter(&previousCount);
    }

    float GetDeltaTime() {
        LARGE_INTEGER currentCount;
        QueryPerformanceCounter(&currentCount);
        float deltaTime = static_cast<float>(currentCount.QuadPart - previousCount.QuadPart) / frequency.QuadPart;
        previousCount = currentCount;
        return deltaTime;
    }

private:
    LARGE_INTEGER frequency;
    LARGE_INTEGER previousCount;
};
Timer timer;
int frameCount = 0;
float elapsedTime = 0.0f;
float fps = 0.0f;

void InitializeGame() {
    ball.x = Reset_position_x;
    ball.y = Reset_position_y;
    ball.dx = 0;
    ball.dy = 0;
    ball.size = BALL_SIZE;
    ball.color = RGB(255, 255, 0);

    // 소멸 블록과 별 블록 위치 초기화
    for (int y = 0; y < GRID_HEIGHT; ++y) {
        for (int x = 0; x < GRID_WIDTH; ++x) {
            if (grid[y][x] == 21) {
                originalDisappearingBlocks.push_back({ x, y });
            }
            else if (grid[y][x] == 20) {
                originalStarBlocks.push_back({ x, y });
            }
        }
    }
}

void InitializeStage(int stage) {
    gameOver = false; // 게임 오버 상태 초기화
    // 기존 소멸 블록과 별 블록 위치 초기화
    originalDisappearingBlocks.clear();
    originalStarBlocks.clear();

    // 실행 파일이 있는 디렉토리에서 스테이지 파일을 불러오기 위한 상대 경로 설정
    std::wstring fileName = std::to_wstring(stage) + L".txt";
    std::wstring filePath = fileName; // 파일이 실행 파일과 같은 디렉토리에 있다고 가정

    std::wifstream inFile(filePath);
    if (inFile.is_open()) {
        // 모든 블록 제거
        for (int y = 0; y < GRID_HEIGHT; ++y) {
            for (int x = 0; x < GRID_WIDTH; ++x) {
                grid[y][x] = -1;
            }
        }

        // Reset_position_x와 Reset_position_y 읽기
        inFile >> Reset_position_x >> Reset_position_y;

        // 블록 데이터 읽기
        int x, y, id;
        while (inFile >> x >> y >> id) {
            grid[y][x] = id;
            if (id == 21) {
                originalDisappearingBlocks.push_back({ x, y });
            }
            else if (id == 20) {
                originalStarBlocks.push_back({ x, y });
            }
        }
        inFile.close();
    }
    else {
        MessageBox(NULL, L"Failed to open stage file.", L"Error", MB_OK);
    }
    ball.x = Reset_position_x;
    ball.y = Reset_position_y;
    ball.dx = 0;
    ball.dy = 0;
    ball.size = BALL_SIZE;
    ball.color = RGB(255, 255, 0);
}


void LoadBlocks() {
    CImage image;
    HRESULT hr = image.Load(L"blocks.bmp");
    if (FAILED(hr)) {
        MessageBox(NULL, L"Failed to load bitmap.", L"Error", MB_OK);
        return;
    }

    for (int i = 0; i < BLOCK_COUNT; ++i) {
        blocks[i].image.Create(CELL_SIZE, CELL_SIZE, 32);
        HDC hdcBlock = blocks[i].image.GetDC();
        image.BitBlt(hdcBlock, 0, 0, CELL_SIZE, CELL_SIZE, i * CELL_SIZE, 0);
        blocks[i].image.ReleaseDC();
        blocks[i].id = i;
    }
    image.Destroy();
}

void DrawBlock(HDC hdc, int blockId, int x, int y) {
    if (blockId >= 0 && blockId < BLOCK_COUNT) {
        blocks[blockId].image.Draw(hdc, x, y);
    }
}

void RenderStartScreen(HDC hdc) {
    // 배경 초기화
    HBRUSH bgBrush = CreateSolidBrush(RGB(0, 0, 0));
    RECT bgRect = { 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT };
    FillRect(startMemDC, &bgRect, bgBrush);
    DeleteObject(bgBrush);

    // 그리드 채우기
    int offsetX = (WINDOW_WIDTH - GRID_WIDTH * CELL_SIZE) / 2;
    int offsetY = (WINDOW_HEIGHT - GRID_HEIGHT * CELL_SIZE) / 2;

    for (int y = 0; y < GRID_HEIGHT; ++y) {
        for (int x = 0; x < GRID_WIDTH; ++x) {
            int blockId = grid[y][x];
            if (blockId >= 0) {
                DrawBlock(startMemDC, blockId, offsetX + x * CELL_SIZE, offsetY + y * CELL_SIZE);
            }
            else {
                HBRUSH cellBrush = CreateSolidBrush(RGB(255, 255, 255));
                RECT cellRect = { offsetX + x * CELL_SIZE, offsetY + y * CELL_SIZE, offsetX + (x + 1) * CELL_SIZE, offsetY + (y + 1) * CELL_SIZE };
                FillRect(startMemDC, &cellRect, cellBrush);
                DeleteObject(cellBrush);
            }
        }
    }

    // 그리드 그리기
    HPEN gridPen = CreatePen(PS_SOLID, 1, RGB(200, 200, 200));
    HPEN oldPen = (HPEN)SelectObject(startMemDC, gridPen);

    for (int y = 0; y <= GRID_HEIGHT; ++y) {
        MoveToEx(startMemDC, offsetX, offsetY + y * CELL_SIZE, NULL);
        LineTo(startMemDC, offsetX + GRID_WIDTH * CELL_SIZE, offsetY + y * CELL_SIZE);
    }
    for (int x = 0; x <= GRID_WIDTH; ++x) {
        MoveToEx(startMemDC, offsetX + x * CELL_SIZE, offsetY, NULL);
        LineTo(startMemDC, offsetX + x * CELL_SIZE, offsetY + GRID_HEIGHT * CELL_SIZE);
    }

    SelectObject(startMemDC, oldPen);
    DeleteObject(gridPen);

    // START 버튼 그리기
    HBRUSH buttonBrush = CreateSolidBrush(RGB(100, 200, 250));
    FillRect(startMemDC, &startButtonRect, buttonBrush);


    SetTextColor(startMemDC, RGB(0, 0, 0));
    SetBkMode(startMemDC, TRANSPARENT);
    HFONT hFont = CreateFont(50, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, ANSI_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_SWISS, TEXT("Arial"));
    HFONT oldFont = (HFONT)SelectObject(startMemDC, hFont);
    DrawText(startMemDC, L"START", -1, &startButtonRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    // Sandbox 버튼 그리기
    RECT sandboxButtonRect = { startButtonRect.left, startButtonRect.bottom + 20, startButtonRect.right, startButtonRect.bottom + 70 };
    FillRect(startMemDC, &sandboxButtonRect, buttonBrush);
    DrawText(startMemDC, L"SANDBOX", -1, &sandboxButtonRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    // Quit 버튼 그리기
    RECT quitButtonRect = { startButtonRect.left, sandboxButtonRect.bottom + 20, startButtonRect.right, sandboxButtonRect.bottom + 70 };
    FillRect(startMemDC, &quitButtonRect, buttonBrush);
    DrawText(startMemDC, L"QUIT", -1, &quitButtonRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    DeleteObject(buttonBrush);
    // 게임 제목 그리기
    hFont = CreateFont(200, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, ANSI_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_SWISS, TEXT("Arial"));
    oldFont = (HFONT)SelectObject(startMemDC, hFont);
    RECT titleRect = { WINDOW_WIDTH / 2 - 600, WINDOW_HEIGHT / 4 - 200, WINDOW_WIDTH / 2 + 600, WINDOW_HEIGHT / 4 + 200 };
    DrawText(startMemDC, L"Bounce Ball", -1, &titleRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(startMemDC, oldFont);
    DeleteObject(hFont);

    // 메모리 DC에서 화면 DC로 복사
    BitBlt(hdc, 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, startMemDC, 0, 0, SRCCOPY);
}

void RenderStageSelectionScreen(HDC hdc) {
    // 배경 초기화
    HBRUSH bgBrush = CreateSolidBrush(RGB(240, 240, 240));  // 아주 연한 회색
    RECT bgRect = { 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT };
    FillRect(startMemDC, &bgRect, bgBrush);
    DeleteObject(bgBrush);

    // 스테이지 버튼 그리기
    HBRUSH buttonBrush = CreateSolidBrush(RGB(100, 200, 250));
    RECT stage1ButtonRect = { WINDOW_WIDTH / 2 - 100, WINDOW_HEIGHT / 2 - 150, WINDOW_WIDTH / 2 + 100, WINDOW_HEIGHT / 2 - 50 };
    RECT stage2ButtonRect = { WINDOW_WIDTH / 2 - 100, WINDOW_HEIGHT / 2, WINDOW_WIDTH / 2 + 100, WINDOW_HEIGHT / 2 + 100 };
    RECT stage3ButtonRect = { WINDOW_WIDTH / 2 - 100, WINDOW_HEIGHT / 2 + 150, WINDOW_WIDTH / 2 + 100, WINDOW_HEIGHT / 2 + 250 };

    FillRect(startMemDC, &stage1ButtonRect, buttonBrush);
    FillRect(startMemDC, &stage2ButtonRect, buttonBrush);
    FillRect(startMemDC, &stage3ButtonRect, buttonBrush);

    SetTextColor(startMemDC, RGB(0, 0, 0));
    SetBkMode(startMemDC, TRANSPARENT);
    HFONT hFont = CreateFont(50, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, ANSI_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_SWISS, TEXT("Arial"));
    HFONT oldFont = (HFONT)SelectObject(startMemDC, hFont);

    DrawText(startMemDC, L"STAGE 1", -1, &stage1ButtonRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    DrawText(startMemDC, L"STAGE 2", -1, &stage2ButtonRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    DrawText(startMemDC, L"STAGE 3", -1, &stage3ButtonRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    SelectObject(startMemDC, oldFont);
    DeleteObject(hFont);
    DeleteObject(buttonBrush);

    // 메모리 DC에서 화면 DC로 복사
    BitBlt(hdc, 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, startMemDC, 0, 0, SRCCOPY);
}


void Render(HDC hdc) {
    if (!gameStarted) {
        RenderStartScreen(hdc);
        return;
    }

    if (gameOver) {
        SetTextColor(hdc, RGB(255, 0, 0));
        SetBkMode(hdc, TRANSPARENT);
        HFONT hFont = CreateFont(350, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, ANSI_CHARSET,
            OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
            DEFAULT_PITCH | FF_SWISS, TEXT("Arial"));
        HFONT oldFont = (HFONT)SelectObject(hdc, hFont);
        RECT rect = { 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT };
        const wchar_t* gameOverText = L"CLEAR";
        DrawText(hdc, gameOverText, -1, &rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SelectObject(hdc, oldFont);
        DeleteObject(hFont);

        if (stageClearTimer > 0) {
            stageClearTimer -= timer.GetDeltaTime();
            if (stageClearTimer <= 0) {
                if (currentStage < 4) {
                    InitializeStage(currentStage);
                    gameOver = false;
                    gameStarted = true; // 다음 스테이지 시작
                }
                else {
                    InitializeGame();
                    gameStarted = false;
                }
            }
        }
        return;
    }

    // 배경 초기화
    HBRUSH bgBrush = CreateSolidBrush(RGB(0, 0, 0));
    RECT bgRect = { 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT };
    FillRect(memDC, &bgRect, bgBrush);
    DeleteObject(bgBrush);

    // 그리드 채우기
    int offsetX = (WINDOW_WIDTH - GRID_WIDTH * CELL_SIZE) / 2;
    int offsetY = (WINDOW_HEIGHT - GRID_HEIGHT * CELL_SIZE) / 2;

    for (int y = 0; y < GRID_HEIGHT; ++y) {
        for (int x = 0; x < GRID_WIDTH; ++x) {
            int blockId = grid[y][x];
            if (blockId >= 0) {
                DrawBlock(memDC, blockId, offsetX + x * CELL_SIZE, offsetY + y * CELL_SIZE);
            }
            else {
                HBRUSH cellBrush = CreateSolidBrush(RGB(255, 255, 255));
                RECT cellRect = { offsetX + x * CELL_SIZE, offsetY + y * CELL_SIZE, offsetX + (x + 1) * CELL_SIZE, offsetY + (y + 1) * CELL_SIZE };
                FillRect(memDC, &cellRect, cellBrush);
                DeleteObject(cellBrush);
            }
        }
    }

    // 그리드 그리기
    HPEN gridPen = CreatePen(PS_SOLID, 1, RGB(200, 200, 200));
    HPEN oldPen = (HPEN)SelectObject(memDC, gridPen);

    for (int y = 0; y <= GRID_HEIGHT; ++y) {
        MoveToEx(memDC, offsetX, offsetY + y * CELL_SIZE, NULL);
        LineTo(memDC, offsetX + GRID_WIDTH * CELL_SIZE, offsetY + y * CELL_SIZE);
    }
    for (int x = 0; x <= GRID_WIDTH; ++x) {
        MoveToEx(memDC, offsetX + x * CELL_SIZE, offsetY, NULL);
        LineTo(memDC, offsetX + x * CELL_SIZE, offsetY + GRID_HEIGHT * CELL_SIZE);
    }

    SelectObject(memDC, oldPen);
    DeleteObject(gridPen);

    // 공 그리기
    HBRUSH brush = CreateSolidBrush(ball.color);
    HBRUSH oldBrush = (HBRUSH)SelectObject(memDC, brush);
    Ellipse(memDC, ball.x - ball.size / 2, ball.y - ball.size / 2, ball.x + ball.size / 2, ball.y + ball.size / 2);
    SelectObject(memDC, oldBrush);
    DeleteObject(brush);

    // 메모리 DC에서 화면 DC로 복사
    BitBlt(hdc, 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, memDC, 0, 0, SRCCOPY);
}


std::wstring ConvertToWideString(const std::string& str) {
    int size_needed = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), (int)str.size(), NULL, 0);
    std::wstring wstr(size_needed, 0);
    MultiByteToWideChar(CP_UTF8, 0, str.c_str(), (int)str.size(), &wstr[0], size_needed);
    return wstr;
}

bool IsGameClear() {
    if (currentStage == 0) {
        return false; // Sandbox 모드에서는 클리어를 감지하지 않음
    }

    for (int y = 0; y < GRID_HEIGHT; ++y) {
        for (int x = 0; x < GRID_WIDTH; ++x) {
            if (grid[y][x] == 20) {
                return false; // ID가 20인 블록이 하나라도 남아있으면 클리어 아님
            }
        }
    }
    return true; // 모든 ID가 20인 블록을 제거했으면 클리어
}

void CheckGameStatus() {
    if (IsGameClear()) {
        gameOver = true;
        stageClearTimer = 1.0f;  // 1초 동안 클리어 상태 유지

        if (currentStage < 3) {
            currentStage++;
        }
        else {
            currentStage = 1;
            stageSelectionActive = true;
            gameStarted = false; // 게임 시작 상태 초기화
        }
    }
}



void HandleCollision(int direction) {
    switch (direction) {
    case 0: // 상단 충돌
        ball.dy = fabs(ball.dy) / 2; // 아래로 반사
        break;
    case 1: // 하단 충돌
        ball.dy = -1.5f; // 위로 반사
        break;
    case 2: // 좌측 충돌
        ball.dx = 0.2f; // 오른쪽으로 반사
        break;
    case 3: // 우측 충돌
        ball.dx = -0.2f; // 왼쪽으로 반사
        break;
    }
}

bool CheckCollisionWithObstacle(int x, int y) {
    int gridX = x / CELL_SIZE;
    int gridY = y / CELL_SIZE;

    if (gridX >= 0 && gridX < GRID_WIDTH && gridY >= 0 && gridY < GRID_HEIGHT) {
        int blockId = grid[gridY][gridX];
        // 감전 블럭 (ID 19)과의 충돌 체크 추가
        if (blockId == 19) {
            int centerX = gridX * CELL_SIZE + CELL_SIZE / 2;
            int centerY = gridY * CELL_SIZE + CELL_SIZE / 2;
            return (abs(x - centerX) <= 8 && abs(y - centerY) <= 8);
        }
        return blockId >= 0 && blockId <= 18 || blockId == 21; // 소멸 블록 (ID 21)과의 충돌 체크
    }
    return false;
}


int CheckCollisionWithItem(int x, int y) {
    int gridX = x / CELL_SIZE;
    int gridY = y / CELL_SIZE;

    if (gridX >= 0 && gridX < GRID_WIDTH && gridY >= 0 && gridY < GRID_HEIGHT) {
        int blockId = grid[gridY][gridX];
        if (blockId == 20 || blockId == 21) {
            return blockId;
        }
        // 추가적인 아이템 및 블록 ID들을 여기서 확인할 수 있습니다.
        if (blockId >= 0 && blockId < BLOCK_COUNT) {
            return blockId;
        }
    }
    return -1;
}

void HandleCollision(int direction, int blockId) {
    switch (direction) {
    case 0: // 상단 충돌
        ball.dy = fabs(ball.dy) / 2; // 아래로 반사
        break;
    case 1: // 하단 충돌
        ball.dy = -1.5f; // 위로 반사
        if (blockId == 21) {
            int gridX = ball.x / CELL_SIZE;
            int gridY = (ball.y + ball.size / 2) / CELL_SIZE;
            grid[gridY][gridX] = -1; // 소멸 블록 제거
        }
        break;
    case 2: // 좌측 충돌
        ball.dx = 0.2f; // 오른쪽으로 반사
        break;
    case 3: // 우측 충돌
        ball.dx = -0.2f; // 왼쪽으로 반사
        break;
    }

    // 감전 블럭과의 충돌 시 플레이어 재배치
    if (blockId == 19) {
        ball.x = Reset_position_x;
        ball.y = Reset_position_y;
        ball.dx = 0;
        ball.dy = 0;

        // 원래의 소멸 블럭과 별 블럭 위치로 복원
        for (const auto& block : originalDisappearingBlocks) {
            grid[block.second][block.first] = 21;
        }

        for (const auto& block : originalStarBlocks) {
            grid[block.second][block.first] = 20;
        }
    }
}


void HandlePlayerMovement(float deltaTime) {
    float nextX = ball.x + ball.dx * 100.0f * deltaTime;
    float nextY = ball.y + ball.dy * 100.0f * deltaTime;

    // 상단 충돌 감지 (중앙과 좌우 측면)
    if (CheckCollisionWithObstacle(ball.x, ball.y - ball.size / 2) ||
        CheckCollisionWithObstacle(ball.x - ball.size / 4, ball.y - ball.size / 2) ||
        CheckCollisionWithObstacle(ball.x + ball.size / 4, ball.y - ball.size / 2)) {
        int blockId = grid[(ball.y - ball.size / 2) / CELL_SIZE][ball.x / CELL_SIZE];
        if (blockId == 19) {
            ball.x = Reset_position_x;
            ball.y = Reset_position_y;
            ball.dx = 0;
            ball.dy = 0;
            // 원래의 소멸 블럭과 별 블럭 위치로 복원
            for (const auto& block : originalDisappearingBlocks) {
                grid[block.second][block.first] = 21;
            }

            for (const auto& block : originalStarBlocks) {
                grid[block.second][block.first] = 20;
            }
            return;
        }
        else {
            HandleCollision(0, blockId);
        }
    }

    // 하단 충돌 감지 (중앙과 좌우 측면)
    if (CheckCollisionWithObstacle(ball.x, ball.y + ball.size / 2) ||
        CheckCollisionWithObstacle(ball.x - ball.size / 4, ball.y + ball.size / 2) ||
        CheckCollisionWithObstacle(ball.x + ball.size / 4, ball.y + ball.size / 2)) {
        int gridX = ball.x / CELL_SIZE;
        int gridY = (ball.y + ball.size / 2) / CELL_SIZE;
        int blockId = grid[gridY][gridX];
        if (blockId == 19) {
            ball.x = Reset_position_x;
            ball.y = Reset_position_y;
            ball.dx = 0;
            ball.dy = 0;
            // 원래의 소멸 블럭과 별 블럭 위치로 복원
            for (const auto& block : originalDisappearingBlocks) {
                grid[block.second][block.first] = 21;
            }

            for (const auto& block : originalStarBlocks) {
                grid[block.second][block.first] = 20;
            }
            return;
        }
        else {
            if (gridY < GRID_HEIGHT && grid[gridY][gridX] == 21 &&
                ball.y + ball.size / 2 >= gridY * CELL_SIZE) {
                grid[gridY][gridX] = -1; // 소멸 블록 제거
                originalDisappearingBlocks.push_back({ gridX, gridY }); // 원래 위치 저장
            }
            HandleCollision(1, blockId);
        }
    }

    // 좌측 충돌 감지 (중앙과 상하 측면)
    if (CheckCollisionWithObstacle(ball.x - ball.size / 2, ball.y) ||
        CheckCollisionWithObstacle(ball.x - ball.size / 2, ball.y - ball.size / 4) ||
        CheckCollisionWithObstacle(ball.x - ball.size / 2, ball.y + ball.size / 4)) {
        int blockId = grid[ball.y / CELL_SIZE][(ball.x - ball.size / 2) / CELL_SIZE];
        if (blockId == 19) {
            ball.x = Reset_position_x;
            ball.y = Reset_position_y;
            ball.dx = 0;
            ball.dy = 0;
            // 원래의 소멸 블럭과 별 블럭 위치로 복원
            for (const auto& block : originalDisappearingBlocks) {
                grid[block.second][block.first] = 21;
            }

            for (const auto& block : originalStarBlocks) {
                grid[block.second][block.first] = 20;
            }
            return;
        }
        else {
            HandleCollision(2, blockId);
        }
    }

    // 우측 충돌 감지 (중앙과 상하 측면)
    if (CheckCollisionWithObstacle(ball.x + ball.size / 2, ball.y) ||
        CheckCollisionWithObstacle(ball.x + ball.size / 2, ball.y - ball.size / 4) ||
        CheckCollisionWithObstacle(ball.x + ball.size / 2, ball.y + ball.size / 4)) {
        int blockId = grid[ball.y / CELL_SIZE][(ball.x + ball.size / 2) / CELL_SIZE];
        if (blockId == 19) {
            ball.x = Reset_position_x;
            ball.y = Reset_position_y;
            ball.dx = 0;
            ball.dy = 0;
            // 원래의 소멸 블럭과 별 블럭 위치로 복원
            for (const auto& block : originalDisappearingBlocks) {
                grid[block.second][block.first] = 21;
            }

            for (const auto& block : originalStarBlocks) {
                grid[block.second][block.first] = 20;
            }
            return;
        }
        else {
            HandleCollision(3, blockId);
        }
    }

    // 장애물과의 충돌 감지 후 위치 업데이트
    if (!CheckCollisionWithObstacle(nextX, nextY)) {
        ball.x = nextX;
        ball.y = nextY;
    }

    // 아이템과의 충돌 감지
    int collidedItemId = CheckCollisionWithItem(ball.x, ball.y);
    switch (collidedItemId) {
    case 20:
        // 별 블럭을 먹었을 때의 처리
    {
        int gridX = ball.x / CELL_SIZE;
        int gridY = ball.y / CELL_SIZE;
        grid[gridY][gridX] = -1; // 별 블럭 제거
        originalStarBlocks.push_back({ gridX, gridY }); // 원래 위치 저장
        CheckGameStatus(); // 게임 상태 확인
    }
    break;
    case 21:
        // 소멸 블럭을 밟았을 때의 처리
    {
        int gridX = ball.x / CELL_SIZE;
        int gridY = ball.y / CELL_SIZE;
        grid[gridY][gridX] = -1; // 블록 제거
        originalDisappearingBlocks.push_back({ gridX, gridY }); // 원래 위치 저장
        HandleCollision(1, 21); // 하단 충돌로 처리
    }
    break;
    case 19:
        // 감전 블럭을 밟았을 때의 처리
        ball.x = Reset_position_x;
        ball.y = Reset_position_y;
        ball.dx = 0;
        ball.dy = 0;
        // 원래의 소멸 블럭과 별 블럭 위치로 복원
        for (const auto& block : originalDisappearingBlocks) {
            grid[block.second][block.first] = 21;
        }

        for (const auto& block : originalStarBlocks) {
            grid[block.second][block.first] = 20;
        }
        break;
    default:
        break;
    }
}






void Update(float deltaTime) {
    if (paused || mapToolActive) {
        return;
    }

    elapsedTime += deltaTime;
    frameCount++;

    if (elapsedTime >= 1.0f) {
        fps = frameCount / elapsedTime;
        frameCount = 0;
        elapsedTime = 0.0f;

        std::string title = "Bounce Ball Game - FPS: " + std::to_string(fps);
        std::wstring wideTitle = ConvertToWideString(title);
        SetWindowText(hwnd, wideTitle.c_str());
    }

    if (moveLeft && ball.dx > -1.2f) ball.dx -= 2.5f * deltaTime;
    if (moveRight && ball.dx < 1.2f) ball.dx += 2.5f * deltaTime;

    ball.x += ball.dx * 100.0f * deltaTime;
    ball.y += ball.dy * 100.0f * deltaTime;

    if (ball.dx != 0 && !moveLeft && !moveRight) {
        if (ball.dx > 0) {
            ball.dx -= 2 * deltaTime;
        }
        if (ball.dx < 0) {
            ball.dx += 2 * deltaTime;
        }
    }

    if (ball.dy < 3) {
        ball.dy += 5 * deltaTime;
    }

    if (ball.y - ball.size / 2 < 0 || ball.y + ball.size / 2 > WINDOW_HEIGHT) {
        ball.dy = -1.5f;
    }

    if (ball.x - ball.size / 2 < 0 || ball.x + ball.size / 2 > WINDOW_WIDTH) {
        if (ball.x - ball.size / 2 < 0) {
            ball.x = ball.size / 2;
        }
        if (ball.x + ball.size / 2 > WINDOW_WIDTH) {
            ball.x = WINDOW_WIDTH - ball.size / 2;
        }
        ball.dx = 0;
    }

    if (ball.y - ball.size / 2 < 0 || ball.y + ball.size / 2 > WINDOW_HEIGHT) {
        ball.x = Reset_position_x;
        ball.y = Reset_position_y;
        ball.dx = 0;
        ball.dy = 0;

        for (const auto& block : originalDisappearingBlocks) {
            grid[block.second][block.first] = 21;
        }

        for (const auto& block : originalStarBlocks) {
            grid[block.second][block.first] = 20;
        }
    }

    HandlePlayerMovement(deltaTime);
}


void HandleKeyDown(WPARAM wParam) {
    if (!gameStarted) return;

    switch (wParam) {
    case 'P':
        paused = !paused;
        break;
    case 'A':
        moveLeft = true;
        break;
    case 'D':
        moveRight = true;
        break;
    case 'Q':
        PostQuitMessage(0);
        break;
    case 'M':
        if (currentStage == 0) {  // 맵툴을 열고 닫는 기능을 Sandbox 모드에서만 활성화
            mapToolActive = !mapToolActive;
            ShowChildWindow(mapToolActive);
            paused = mapToolActive;
        }
        break;
    case 'S':
        if (mapToolActive) {
            OPENFILENAME ofn;
            wchar_t szFile[260] = { 0 };
            ZeroMemory(&ofn, sizeof(ofn));
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = hwnd;
            ofn.lpstrFile = szFile;
            ofn.nMaxFile = sizeof(szFile);
            ofn.lpstrFilter = L"Text Files\0*.txt\0All Files\0*.*\0";
            ofn.nFilterIndex = 1;
            ofn.lpstrFileTitle = NULL;
            ofn.nMaxFileTitle = 0;
            ofn.lpstrInitialDir = NULL;
            ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;

            if (GetSaveFileName(&ofn) == TRUE) {
                std::wstring fileName = ofn.lpstrFile;
                if (fileName.find(L".txt") == std::wstring::npos) {
                    fileName += L".txt";
                }
                std::wofstream outFile(fileName);
                outFile << Reset_position_x << L" " << Reset_position_y << std::endl;
                for (int y = 0; y < GRID_HEIGHT; ++y) {
                    for (int x = 0; x < GRID_WIDTH; ++x) {
                        if (grid[y][x] != -1) {
                            outFile << x << L" " << y << L" " << grid[y][x] << std::endl;
                        }
                    }
                }
                outFile.close();
            }
        }
        break;

    case 'L':
        if (mapToolActive) {
            OPENFILENAME ofn;
            wchar_t szFile[260] = { 0 };
            ZeroMemory(&ofn, sizeof(ofn));
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = hwnd;
            ofn.lpstrFile = szFile;
            ofn.nMaxFile = sizeof(szFile);
            ofn.lpstrFilter = L"Text Files\0*.txt\0All Files\0*.*\0";
            ofn.nFilterIndex = 1;
            ofn.lpstrFileTitle = NULL;
            ofn.nMaxFileTitle = 0;
            ofn.lpstrInitialDir = NULL;
            ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;

            if (GetOpenFileName(&ofn) == TRUE) {
                std::wifstream inFile(ofn.lpstrFile);
                if (inFile.is_open()) {
                    // 모든 블록 제거
                    for (int y = 0; y < GRID_HEIGHT; ++y) {
                        for (int x = 0; x < GRID_WIDTH; ++x) {
                            grid[y][x] = -1;
                        }
                    }

                    // Reset_position_x와 Reset_position_y 읽기
                    inFile >> Reset_position_x >> Reset_position_y;

                    // 블록 데이터 읽기
                    int x, y, id;
                    while (inFile >> x >> y >> id) {
                        grid[y][x] = id;
                    }
                    inFile.close();
                }
            }
            InitializeGame();
        }
        break;

    case VK_LEFT:
        moveLeft = true;
        break;
    case VK_RIGHT:
        moveRight = true;
        break;

    case VK_ESCAPE:
        gameStarted = false;
        stageSelectionActive = true;
        gameOver = false; // 게임 오버 상태 초기화
        if (mapToolActive) {
            mapToolActive = false;
            ShowChildWindow(false); // 맵툴 닫기
        }
        InvalidateRect(hwnd, NULL, TRUE);
        break;


    }
}



void HandleKeyUp(WPARAM wParam) {
    switch (wParam) {
    case 'A':
        moveLeft = false;
        break;
    case 'D':
        moveRight = false;
        break;
    case VK_LEFT:
        moveLeft = false;
        break;
    case VK_RIGHT:
        moveRight = false;
        break;
    }
}

void ToggleCell(int x, int y) {
    int offsetX = (WINDOW_WIDTH - GRID_WIDTH * CELL_SIZE) / 2;
    int offsetY = (WINDOW_HEIGHT - GRID_HEIGHT * CELL_SIZE) / 2;
    int gridX = (x - offsetX) / CELL_SIZE;
    int gridY = (y - offsetY) / CELL_SIZE;

    if (gridX >= 0 && gridX < GRID_WIDTH && gridY >= 0 && gridY < GRID_HEIGHT) {
        grid[gridY][gridX] = selectedBlock;
    }
}

void RemoveCell(int x, int y) {
    int offsetX = (WINDOW_WIDTH - GRID_WIDTH * CELL_SIZE) / 2;
    int offsetY = (WINDOW_HEIGHT - GRID_HEIGHT * CELL_SIZE) / 2;
    int gridX = (x - offsetX) / CELL_SIZE;
    int gridY = (y - offsetY) / CELL_SIZE;

    if (gridX >= 0 && gridX < GRID_WIDTH && gridY >= 0 && gridY < GRID_HEIGHT) {
        grid[gridY][gridX] = -1;  // 블록 제거
    }
}

void CreateChildWindow() {
    childHwnd = CreateWindowEx(
        0, L"ChildClass", L"Map Tool",
        WS_POPUP | WS_VISIBLE | WS_BORDER,
        1300, 100, TOOL_WINDOW_WIDTH, TOOL_WINDOW_HEIGHT,
        hwnd, NULL, GetModuleHandle(NULL), NULL);
    ShowWindow(childHwnd, SW_HIDE); // Initially hide the child window
}

void ShowChildWindow(bool show) {
    ShowWindow(childHwnd, show ? SW_SHOW : SW_HIDE);
}

void RenderChildWindow(HDC hdc) {
    int offsetX = 10;
    int offsetY = 10;
    for (int i = 0; i < BLOCK_COUNT; ++i) {
        DrawBlock(hdc, i, offsetX + (i % 10) * (CELL_SIZE + 5), offsetY + (i / 10) * (CELL_SIZE + 5));
    }

    // 공 아이콘 그리기
    HBRUSH brush = CreateSolidBrush(ball.color);
    HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, brush);
    Ellipse(hdc, offsetX + (BLOCK_COUNT % 10) * (CELL_SIZE + 5), offsetY + (BLOCK_COUNT / 10) * (CELL_SIZE + 5),
        offsetX + (BLOCK_COUNT % 10) * (CELL_SIZE + 5) + ball.size, offsetY + (BLOCK_COUNT / 10) * (CELL_SIZE + 5) + ball.size);
    SelectObject(hdc, oldBrush);
    DeleteObject(brush);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    static RECT sandboxButtonRect = { startButtonRect.left, startButtonRect.bottom + 20, startButtonRect.right, startButtonRect.bottom + 70 };
    static RECT quitButtonRect = { startButtonRect.left, sandboxButtonRect.bottom + 20, startButtonRect.right, sandboxButtonRect.bottom + 70 };

    static RECT stage1ButtonRect = { WINDOW_WIDTH / 2 - 100, WINDOW_HEIGHT / 2 - 150, WINDOW_WIDTH / 2 + 100, WINDOW_HEIGHT / 2 - 50 };
    static RECT stage2ButtonRect = { WINDOW_WIDTH / 2 - 100, WINDOW_HEIGHT / 2, WINDOW_WIDTH / 2 + 100, WINDOW_HEIGHT / 2 + 100 };
    static RECT stage3ButtonRect = { WINDOW_WIDTH / 2 - 100, WINDOW_HEIGHT / 2 + 150, WINDOW_WIDTH / 2 + 100, WINDOW_HEIGHT / 2 + 250 };

    static bool stageSelectionActive = false;

    switch (uMsg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        if (stageSelectionActive) {
            RenderStageSelectionScreen(hdc);
        }
        else {
            Render(hdc);
        }
        EndPaint(hwnd, &ps);
    } break;
    case WM_KEYDOWN:
        HandleKeyDown(wParam);
        break;
    case WM_KEYUP:
        HandleKeyUp(wParam);
        break;
    case WM_LBUTTONDOWN:
        if (!gameStarted) {
            POINT pt = { LOWORD(lParam), HIWORD(lParam) };
            if (stageSelectionActive) {
                if (PtInRect(&stage1ButtonRect, pt)) {
                    gameStarted = true;
                    currentStage = 1;
                    stageSelectionActive = false;
                    InitializeStage(1);  // Stage 1 초기화
                }
                else if (PtInRect(&stage2ButtonRect, pt)) {
                    gameStarted = true;
                    currentStage = 2;
                    stageSelectionActive = false;
                    InitializeStage(2);  // Stage 2 초기화
                }
                else if (PtInRect(&stage3ButtonRect, pt)) {
                    gameStarted = true;
                    currentStage = 3;
                    stageSelectionActive = false;
                    InitializeStage(3);  // Stage 3 초기화
                }
                InvalidateRect(hwnd, NULL, TRUE);
            }
            else {
                if (PtInRect(&sandboxButtonRect, pt)) {
                    InitializeGame();
                    gameStarted = true;
                    mapToolActive = true;
                    ShowChildWindow(true);
                    currentStage = 0; // Sandbox 모드를 Stage 0으로 설정
                    InvalidateRect(hwnd, NULL, TRUE);
                }
                else if (PtInRect(&quitButtonRect, pt)) {
                    PostQuitMessage(0);
                }
                else if (PtInRect(&startButtonRect, pt)) {
                    stageSelectionActive = true;
                    if (mapToolActive) {
                        mapToolActive = false;
                        ShowChildWindow(false); // 맵툴 닫기
                    }
                    InvalidateRect(hwnd, NULL, TRUE);
                }
                else if (PtInRect(&quitButtonRect, pt)) {
                    PostQuitMessage(0);
                }
            }
            return 0;
        }

        isLeftButtonDown = true;
        if (mapToolActive) {
            if (settingBallPosition) {
                Reset_position_x = LOWORD(lParam);
                Reset_position_y = HIWORD(lParam);
                settingBallPosition = false;
            }
            else {
                ToggleCell(LOWORD(lParam), HIWORD(lParam));
            }
            InvalidateRect(hwnd, NULL, FALSE);
        }
        break;
    case WM_RBUTTONDOWN:
        isRightButtonDown = true;
        if (mapToolActive) {
            RemoveCell(LOWORD(lParam), HIWORD(lParam));
            InvalidateRect(hwnd, NULL, FALSE);
        }
        break;

    case WM_RBUTTONUP:
        isRightButtonDown = false;
        break;

    case WM_LBUTTONUP:
        isLeftButtonDown = false;
        break;
    case WM_MOUSEMOVE:
        if (mapToolActive) {
            if (isLeftButtonDown) {
                if (settingBallPosition) {
                    ball.x = LOWORD(lParam);
                    ball.y = HIWORD(lParam);
                }
                else {
                    ToggleCell(LOWORD(lParam), HIWORD(lParam));
                }
                InvalidateRect(hwnd, NULL, FALSE);
            }
            if (isRightButtonDown) {
                RemoveCell(LOWORD(lParam), HIWORD(lParam));
                InvalidateRect(hwnd, NULL, FALSE);
            }
        }
        break;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

LRESULT CALLBACK ChildWindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    static bool settingBallPosition = false;
    static POINT initialBallPosition;

    switch (uMsg) {
    case WM_LBUTTONDOWN: {
        int x = LOWORD(lParam);
        int y = HIWORD(lParam);
        int index = (x / (CELL_SIZE + 5)) + (y / (CELL_SIZE + 5)) * 10;
        if (index >= 0 && index < BLOCK_COUNT) {
            selectedBlock = index;
        }
        else if (index == BLOCK_COUNT) { // 공 아이콘 클릭
            settingBallPosition = true;
            initialBallPosition.x = ball.x;
            initialBallPosition.y = ball.y;
        }
        InvalidateRect(hwnd, NULL, FALSE);
    } break;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RenderChildWindow(hdc);
        EndPaint(hwnd, &ps);
    } break;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PWSTR pCmdLine, int nCmdShow) {
    const wchar_t CLASS_NAME[] = L"Bounce Ball Game";
    WNDCLASS wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    RegisterClass(&wc);

    wc.lpszClassName = L"ChildClass";
    wc.lpfnWndProc = ChildWindowProc;
    RegisterClass(&wc);

    hwnd = CreateWindowEx(
        0, CLASS_NAME, L"Bounce Ball Game",
        WS_OVERLAPPEDWINDOW, 0, 0,
        WINDOW_WIDTH + 16, WINDOW_HEIGHT + 39,
        NULL, NULL, hInstance, NULL);

    if (hwnd == NULL) {
        return 0;
    }

    ShowWindow(hwnd, nCmdShow);

    HDC hdc = GetDC(hwnd);
    memDC = CreateCompatibleDC(hdc);
    memBitmap = CreateCompatibleBitmap(hdc, WINDOW_WIDTH, WINDOW_HEIGHT);
    oldBitmap = (HBITMAP)SelectObject(memDC, memBitmap);
    startMemDC = CreateCompatibleDC(hdc);
    startMemBitmap = CreateCompatibleBitmap(hdc, WINDOW_WIDTH, WINDOW_HEIGHT);
    startOldBitmap = (HBITMAP)SelectObject(startMemDC, startMemBitmap);
    ReleaseDC(hwnd, hdc);

    InitializeGame();
    LoadBlocks();
    CreateChildWindow();

    MSG msg = {};
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
        float deltaTime = timer.GetDeltaTime();
        Update(deltaTime);
        InvalidateRect(hwnd, NULL, FALSE);
    }

    SelectObject(memDC, oldBitmap);
    DeleteObject(memBitmap);
    DeleteDC(memDC);

    SelectObject(startMemDC, startOldBitmap);
    DeleteObject(startMemBitmap);
    DeleteDC(startMemDC);

    return 0;
}
