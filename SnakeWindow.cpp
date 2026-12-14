// Compile: g++ -std=c++17 SnakeWindows.cpp -o snake.exe -lgdi32
// Run:     ./snake.exe

#include <windows.h>
#include <string>
#include <fstream>
#include <cstdlib>
#include <ctime>
using namespace std;

// -------------------- SETTINGS --------------------
const int ROWS = 15;
const int COLS = 25;
const int CELL = 26;
const int PANEL_W = 270;
const char SCORE_FILE[] = "highscores.txt";

// ============================================================
// 1. GAME BOARD - 2D ARRAY
// ============================================================
class GameBoard {
public:
    char grid[ROWS][COLS];

    GameBoard() { reset(); }

    void reset() {
        for (int r = 0; r < ROWS; r++) {
            for (int c = 0; c < COLS; c++) {
                if (r == 0 || r == ROWS - 1 || c == 0 || c == COLS - 1)
                    grid[r][c] = '#';
                else
                    grid[r][c] = ' ';
            }
        }
    }

    char get(int r, int c) const {
        if (r < 0 || r >= ROWS || c < 0 || c >= COLS) return '#';
        return grid[r][c];
    }

    void set(int r, int c, char symbol) {
        if (r >= 0 && r < ROWS && c >= 0 && c < COLS)
            grid[r][c] = symbol;
    }

    bool isEmpty(int r, int c) const {
        return get(r, c) == ' ';
    }
};

// ============================================================
// 2. SNAKE - SINGLY LINKED LIST
// ============================================================
struct SnakeNode {
    int row, col;
    SnakeNode* next;
    SnakeNode(int r, int c) { row = r; col = c; next = nullptr; }
};

class Snake {
public:
    SnakeNode* head = nullptr;
    SnakeNode* tail = nullptr;
    int length = 0;

    ~Snake() { clear(); }

    void clear() {
        while (head != nullptr) {
            SnakeNode* temp = head;
            head = head->next;
            delete temp;
        }
        tail = nullptr;
        length = 0;
    }

    void reset() {
        clear();
        addHead(7, 7);
        addHead(7, 8);
        addHead(7, 9);
    }

    void addHead(int r, int c) {
        SnakeNode* newNode = new SnakeNode(r, c);
        newNode->next = head;
        head = newNode;
        if (tail == nullptr) tail = newNode;
        length++;
    }

    void removeTail() {
        if (head == nullptr) return;
        if (head == tail) {
            delete head;
            head = tail = nullptr;
            length = 0;
            return;
        }
        SnakeNode* current = head;
        while (current->next != tail) current = current->next;
        delete tail;
        tail = current;
        tail->next = nullptr;
        length--;
    }

    bool hitsBody(int r, int c, bool eatingFood) const {
        SnakeNode* current = head;
        while (current != nullptr) {
            bool isTail = (current->next == nullptr);
            if (current->row == r && current->col == c) {
                if (eatingFood || !isTail) return true;
            }
            current = current->next;
        }
        return false;
    }
};

// ============================================================
// 3. STACK - GAME EVENT HISTORY (LIFO)
// ============================================================
struct Event {
    string description;
    int score;
};

struct StackNode {
    Event data;
    StackNode* next;
};

class Stack {
public:
    StackNode* top = nullptr;

    ~Stack() { clear(); }

    void push(string desc, int sc) {
        StackNode* newNode = new StackNode;
        newNode->data.description = desc;
        newNode->data.score = sc;
        newNode->next = top;
        top = newNode;
    }

    bool pop(Event& result) {
        if (top == nullptr) return false;
        StackNode* temp = top;
        result = temp->data;
        top = top->next;
        delete temp;
        return true;
    }

    void clear() {
        Event temp;
        while (pop(temp)) {}
    }
};

// ============================================================
// 4. QUEUE - MOVEMENT COMMANDS (FIFO)
// ============================================================
struct QueueNode {
    char direction;
    QueueNode* next;
};

class Queue {
public:
    QueueNode* front = nullptr;
    QueueNode* rear = nullptr;
    int count = 0;

    ~Queue() { clear(); }

    bool enqueue(char cmd) {
        if (count >= 3) return false;
        QueueNode* newNode = new QueueNode;
        newNode->direction = cmd;
        newNode->next = nullptr;
        if (rear == nullptr) {
            front = rear = newNode;
        } else {
            rear->next = newNode;
            rear = newNode;
        }
        count++;
        return true;
    }

    bool dequeue(char& cmd) {
        if (front == nullptr) return false;
        QueueNode* temp = front;
        cmd = temp->direction;
        front = front->next;
        if (front == nullptr) rear = nullptr;
        delete temp;
        count--;
        return true;
    }

    void clear() {
        char temp;
        while (dequeue(temp)) {}
    }
};

// ============================================================
// 5. LEADERBOARD - BINARY SEARCH TREE (BST)
// ============================================================
struct ScoreNode {
    string name;
    int score;
    ScoreNode* left = nullptr;
    ScoreNode* right = nullptr;
    ScoreNode(string n, int s) { name = n; score = s; }
};

class ScoreBST {
private:
    void insertNode(ScoreNode*& node, string name, int score) {
        if (node == nullptr) {
            node = new ScoreNode(name, score);
            return;
        }
        if (score < node->score) insertNode(node->left, name, score);
        else                     insertNode(node->right, name, score);
    }

    void savePreorder(ScoreNode* node, ofstream& file) const {
        if (node == nullptr) return;
        file << node->name << " " << node->score << '\n';
        savePreorder(node->left, file);
        savePreorder(node->right, file);
    }

    void destroy(ScoreNode* node) {
        if (node == nullptr) return;
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

public:
    ScoreNode* root = nullptr;

    ~ScoreBST() { destroy(root); }

    void insert(string name, int score) { insertNode(root, name, score); }

    void saveToFile() const {
        ofstream file(SCORE_FILE);
        if (file) savePreorder(root, file);
    }

    void loadFromFile() {
        ifstream file(SCORE_FILE);
        string name;
        int score;
        while (file >> name >> score) insert(name, score);
    }
};

// ============================================================
// GAME DATA & LOGIC
// ============================================================
GameBoard board;
Snake snake;
Stack history;
Queue moves;
ScoreBST leaderboard;

int screen = 0;           // 0 = Menu, 1 = Playing, 2 = High Scores, 3 = Game Over
int score = 0;
int foodRow = 0, foodCol = 0;
char currentDir = 'D', lastQueuedDir = 'D';
bool scoreSaved = false, skipChar = false;
string endReason = "", playerName = "";

void updateBoard(bool foodActive) {
    board.reset();
    if (foodActive) board.set(foodRow, foodCol, '*');

    SnakeNode* cur = snake.head;
    while (cur != nullptr) {
        board.set(cur->row, cur->col, (cur == snake.head) ? 'O' : 'o');
        cur = cur->next;
    }
}

void spawnFood() {
    for (int tries = 0; tries < 500; tries++) {
        int r = 1 + rand() % (ROWS - 2);
        int c = 1 + rand() % (COLS - 2);
        if (board.isEmpty(r, c)) { foodRow = r; foodCol = c; return; }
    }
}

bool isOpposite(char a, char b) {
    return (a == 'W' && b == 'S') || (a == 'S' && b == 'W') ||
           (a == 'A' && b == 'D') || (a == 'D' && b == 'A');
}

void startGame(HWND hwnd) {
    snake.reset();
    history.clear();
    moves.clear();
    score = 0;
    currentDir = 'D';
    lastQueuedDir = 'D';
    playerName = "";
    scoreSaved = false;

    updateBoard(false);
    spawnFood();
    updateBoard(true);
    history.push("Game started", score);

    screen = 1;
    SetTimer(hwnd, 1, 150, nullptr);
}

void endGame(HWND hwnd, string reason) {
    KillTimer(hwnd, 1);
    endReason = reason;
    history.push(reason, score);
    scoreSaved = (score == 0);
    screen = 3;
}

void moveSnake(HWND hwnd) {
    if (screen != 1) return;

    char nextCmd;
    if (moves.dequeue(nextCmd)) currentDir = nextCmd;

    int newRow = snake.head->row;
    int newCol = snake.head->col;
    if (currentDir == 'W') newRow--;
    if (currentDir == 'S') newRow++;
    if (currentDir == 'A') newCol--;
    if (currentDir == 'D') newCol++;

    if (board.get(newRow, newCol) == '#') {
        endGame(hwnd, "Hit the wall");
        return;
    }

    bool eatingFood = (newRow == foodRow && newCol == foodCol);
    if (snake.hitsBody(newRow, newCol, eatingFood)) {
        endGame(hwnd, "Hit snake body");
        return;
    }

    snake.addHead(newRow, newCol);
    if (!eatingFood) {
        snake.removeTail();
    } else {
        score += 10;
        history.push("Ate food (+10)", score);
        updateBoard(false);
        spawnFood();
    }
    updateBoard(true);
}

// ============================================================
// WINDOWS GUI DRAWING & WINDOW HANDLER
// ============================================================
void drawBox(HDC hdc, int x, int y, int w, int h, COLORREF color) {
    HBRUSH brush = CreateSolidBrush(color);
    RECT rect = {x, y, x + w, y + h};
    FillRect(hdc, &rect, brush);
    DeleteObject(brush);
}

void drawText(HDC hdc, int x, int y, string text, COLORREF color) {
    SetTextColor(hdc, color);
    SetBkMode(hdc, TRANSPARENT);
    TextOutA(hdc, x, y, text.c_str(), (int)text.length());
}

void drawTopScores(ScoreNode* node, HDC hdc, int& y, int& rank) {
    if (node == nullptr || rank > 10) return;
    drawTopScores(node->right, hdc, y, rank);
    if (rank <= 10) {
        string line = to_string(rank) + ".  " + node->name + " : " + to_string(node->score);
        drawText(hdc, 280, y, line, RGB(240, 240, 240));
        y += 26;
        rank++;
    }
    drawTopScores(node->left, hdc, y, rank);
}

void drawScreen(HDC hdc, int w, int h) {
    HFONT font = CreateFontA(20, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, "Consolas");
    HGDIOBJ oldFont = SelectObject(hdc, font);

    drawBox(hdc, 0, 0, w, h, RGB(20, 24, 32));

    if (screen == 0) {
        drawText(hdc, 310, 60,  "=== SNAKE GAME (GUI) ===", RGB(80, 220, 120));
        drawText(hdc, 330, 130, "[1]  Start New Game",       RGB(255, 255, 255));
        drawText(hdc, 330, 175, "[2]  High Scores (BST)",    RGB(250, 200, 50));
        drawText(hdc, 330, 220, "[3]  Exit",                 RGB(240, 100, 100));
        drawText(hdc, 260, 300, "Controls: Arrow Keys / WASD, Q = Quit", RGB(160, 170, 190));
    }
    else if (screen == 1) {
        for (int r = 0; r < ROWS; r++) {
            for (int c = 0; c < COLS; c++) {
                int x = c * CELL, y = r * CELL;
                char ch = board.grid[r][c];
                drawBox(hdc, x, y, CELL - 1, CELL - 1, RGB(30, 36, 48));
                if (ch == '#') drawBox(hdc, x, y, CELL - 1, CELL - 1, RGB(90, 100, 120));
                if (ch == 'O') drawBox(hdc, x + 1, y + 1, CELL - 3, CELL - 3, RGB(80, 240, 130));
                if (ch == 'o') drawBox(hdc, x + 2, y + 2, CELL - 5, CELL - 5, RGB(40, 180, 90));
                if (ch == '*') drawBox(hdc, x + 4, y + 4, CELL - 9, CELL - 9, RGB(255, 210, 40));
            }
        }
        int px = COLS * CELL + 15;
        drawText(hdc, px, 15,  "SNAKE GAME", RGB(80, 220, 120));
        drawText(hdc, px, 50,  "Score  : " + to_string(score), RGB(255, 210, 40));
        drawText(hdc, px, 78,  "Length : " + to_string(snake.length), RGB(255, 255, 255));
        drawText(hdc, px, 106, "Queue  : " + to_string(moves.count) + " moves", RGB(170, 140, 255));

        drawText(hdc, px, 150, "Events (Stack):", RGB(255, 150, 70));
        StackNode* cur = history.top;
        for (int i = 0; cur != nullptr && i < 8; i++) {
            drawText(hdc, px, 180 + i * 24, "- " + cur->data.description, RGB(210, 220, 230));
            cur = cur->next;
        }
    }
    else if (screen == 2) {
        drawText(hdc, 280, 30, "=== HIGH SCORES (BST) ===", RGB(250, 200, 50));
        if (leaderboard.root == nullptr) {
            drawText(hdc, 300, 100, "No scores saved yet.", RGB(180, 180, 180));
        } else {
            int y = 80, rank = 1;
            drawTopScores(leaderboard.root, hdc, y, rank);
        }
        drawText(hdc, 280, 355, "Press ESC or SPACE for Menu", RGB(160, 170, 190));
    }
    else if (screen == 3) {
        drawText(hdc, 310, 40,  "=== GAME OVER ===", RGB(240, 100, 100));
        drawText(hdc, 310, 85,  endReason, RGB(250, 200, 50));
        drawText(hdc, 310, 125, "Final Score  : " + to_string(score), RGB(255, 255, 255));
        drawText(hdc, 310, 155, "Snake Length : " + to_string(snake.length), RGB(255, 255, 255));

        if (!scoreSaved) {
            drawText(hdc, 250, 215, "Enter name & press ENTER:", RGB(180, 220, 255));
            drawBox(hdc, 250, 248, 320, 34, RGB(40, 50, 70));
            drawText(hdc, 260, 255, playerName + "_", RGB(80, 240, 130));
        } else {
            drawText(hdc, 250, 240, "Press ENTER or SPACE for Menu...", RGB(80, 220, 120));
        }
    }

    SelectObject(hdc, oldFont);
    DeleteObject(font);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM key, LPARAM lParam) {
    if (msg == WM_TIMER) {
        moveSnake(hwnd);
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }

    if (msg == WM_CHAR && screen == 3 && !scoreSaved) {
        if (skipChar) { skipChar = false; return 0; }
        if (key == VK_BACK && !playerName.empty()) {
            playerName.pop_back();
        } else if (key == VK_RETURN) {
            if (playerName.empty()) playerName = "Player";
            leaderboard.insert(playerName, score);
            leaderboard.saveToFile();
            scoreSaved = true;
        } else if (key > 32 && key < 127 && playerName.length() < 15) {
            playerName += (char)key;
        }
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }

    if (msg == WM_KEYDOWN) {
        if (screen == 0) {
            if (key == '1') startGame(hwnd);
            if (key == '2') screen = 2;
            if (key == '3') PostQuitMessage(0);
        }
        else if (screen == 1) {
            char cmd = 0;
            if (key == VK_UP    || key == 'W') cmd = 'W';
            if (key == VK_DOWN  || key == 'S') cmd = 'S';
            if (key == VK_LEFT  || key == 'A') cmd = 'A';
            if (key == VK_RIGHT || key == 'D') cmd = 'D';

            if (cmd != 0 && cmd != lastQueuedDir && !isOpposite(cmd, lastQueuedDir)) {
                if (moves.enqueue(cmd)) lastQueuedDir = cmd;
            }
            if (key == 'Q') { skipChar = true; endGame(hwnd, "You quit"); }
        }
        else if (screen == 2) {
            if (key == VK_ESCAPE || key == VK_SPACE || key == VK_RETURN) screen = 0;
        }
        else if (screen == 3 && scoreSaved) {
            if (key == VK_ESCAPE || key == VK_SPACE || key == VK_RETURN) screen = 0;
        }
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }

    if (msg == WM_PAINT) {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);

        HDC memDC = CreateCompatibleDC(hdc);
        HBITMAP bmp = CreateCompatibleBitmap(hdc, rc.right, rc.bottom);
        HGDIOBJ oldBmp = SelectObject(memDC, bmp);

        drawScreen(memDC, rc.right, rc.bottom);
        BitBlt(hdc, 0, 0, rc.right, rc.bottom, memDC, 0, 0, SRCCOPY);

        SelectObject(memDC, oldBmp);
        DeleteObject(bmp);
        DeleteDC(memDC);
        EndPaint(hwnd, &ps);
        return 0;
    }

    if (msg == WM_DESTROY) {
        KillTimer(hwnd, 1);
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcA(hwnd, msg, key, lParam);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nShow) {
    srand((unsigned)time(nullptr));
    leaderboard.loadFromFile();

    WNDCLASSA wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = "SnakeWindowsGUI";
    RegisterClassA(&wc);

    RECT rc = {0, 0, COLS * CELL + PANEL_W, ROWS * CELL};
    AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX, FALSE);

    HWND hwnd = CreateWindowA("SnakeWindowsGUI", "Snake Game - DSA Project",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top,
        nullptr, nullptr, hInst, nullptr);

    ShowWindow(hwnd, nShow);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return 0;
}