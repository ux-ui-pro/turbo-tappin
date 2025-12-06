#include <windows.h>
#include <chrono>
#include <random>
#include <thread>
#include <atomic>
#include <vector>

#define IDI_TURBOTAPPIN_MAIN 101

constexpr int ID_BUTTON_START = 1001;
constexpr int ID_BUTTON_STOP  = 1002;

namespace
{
    std::mt19937& rng()
    {
        static std::mt19937 engine{
            static_cast<unsigned int>(
                std::chrono::high_resolution_clock::now().time_since_epoch().count()
            )
        };
        return engine;
    }

    int random_int(int min_inclusive, int max_inclusive)
    {
        std::uniform_int_distribution<int> dist(min_inclusive, max_inclusive);
        return dist(rng());
    }

    void send_key(WORD vk, int hold_ms)
    {
        INPUT inputs[2] = {};

        inputs[0].type = INPUT_KEYBOARD;
        inputs[0].ki.wVk = vk;
        inputs[0].ki.dwFlags = 0;

        inputs[1].type = INPUT_KEYBOARD;
        inputs[1].ki.wVk = vk;
        inputs[1].ki.dwFlags = KEYEVENTF_KEYUP;

        SendInput(1, &inputs[0], sizeof(INPUT));
        std::this_thread::sleep_for(std::chrono::milliseconds(hold_ms));
        SendInput(1, &inputs[1], sizeof(INPUT));
    }

    void perform_mouse_move()
    {
        const int steps = random_int(3, 6);
        for (int i = 0; i < steps; ++i)
        {
            INPUT input = {};
            input.type = INPUT_MOUSE;
            input.mi.dwFlags = MOUSEEVENTF_MOVE;
            input.mi.dx = random_int(-20, 20);
            input.mi.dy = random_int(-20, 20);

            SendInput(1, &input, sizeof(INPUT));

            std::this_thread::sleep_for(
                std::chrono::milliseconds(random_int(80, 160))
            );
        }
    }

    void perform_action()
    {
        enum class Action
        {
            I_I,
            W_S,
            N_N,
            A_D,
            UP_UP,
            MOUSE_MOVE
        };

        static const std::vector<Action> actions = {
            Action::I_I,
            Action::W_S,
            Action::N_N,
            Action::A_D,
            Action::UP_UP,
            Action::MOUSE_MOVE,
            Action::MOUSE_MOVE,
            Action::MOUSE_MOVE
        };

        const int idx = random_int(0, static_cast<int>(actions.size()) - 1);
        const Action action = actions[idx];

        switch (action)
        {
        case Action::I_I:
            send_key(0x49, random_int(70, 120));
            std::this_thread::sleep_for(
                std::chrono::seconds(random_int(3, 7))
            );
            send_key(0x49, random_int(70, 120));
            break;

        case Action::W_S:
            send_key(0x57, random_int(60, 80));
            std::this_thread::sleep_for(
                std::chrono::seconds(random_int(3, 7))
            );
            send_key(0x53, random_int(60, 80));
            break;

        case Action::N_N:
            send_key(0x4E, random_int(70, 120));
            std::this_thread::sleep_for(
                std::chrono::seconds(random_int(3, 7))
            );
            send_key(0x4E, random_int(70, 120));
            break;

        case Action::A_D:
            send_key(0x41, random_int(60, 80));
            std::this_thread::sleep_for(
                std::chrono::seconds(random_int(3, 7))
            );
            send_key(0x44, random_int(60, 80));
            break;

        case Action::UP_UP:
            send_key(VK_UP, random_int(70, 120));
            std::this_thread::sleep_for(
                std::chrono::seconds(random_int(3, 7))
            );
            send_key(VK_UP, random_int(70, 120));
            break;

        case Action::MOUSE_MOVE:
            perform_mouse_move();
            break;
        }
    }

    std::atomic_bool g_running{ false };
    std::atomic_bool g_stopThread{ false };
    std::thread      g_worker;

    void worker_thread()
    {
        static auto nextSpecial =
            std::chrono::steady_clock::now() + std::chrono::minutes(30);

        while (!g_stopThread.load())
        {
            if (!g_running.load())
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(200));
                continue;
            }

            auto now = std::chrono::steady_clock::now();

            if (now >= nextSpecial)
            {
                send_key(0x31, random_int(70, 120));

                for (int passed = 0;
                     passed < 30 * 1000 && !g_stopThread.load() && g_running.load();
                     passed += 200)
                {
                    std::this_thread::sleep_for(std::chrono::milliseconds(200));
                }

                nextSpecial =
                    std::chrono::steady_clock::now() + std::chrono::minutes(30);

                continue;
            }

            int delay_ms = random_int(30 * 1000, 90 * 1000);

            auto ms_to_special =
                std::chrono::duration_cast<std::chrono::milliseconds>(nextSpecial - now)
                    .count();
            if (ms_to_special >= 0 && ms_to_special < delay_ms)
            {
                delay_ms = static_cast<int>(ms_to_special);
            }

            for (int passed = 0;
                 passed < delay_ms && !g_stopThread.load() && g_running.load();
                 passed += 200)
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(200));
            }

            if (g_stopThread.load() || !g_running.load())
                continue;

            perform_action();
        }
    }

    void start_work()
    {
        g_running.store(true);
    }

    void stop_work()
    {
        g_running.store(false);
    }

    void cleanup_thread()
    {
        g_stopThread.store(true);
        g_running.store(false);
        if (g_worker.joinable())
        {
            g_worker.join();
        }
    }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_CREATE:
    {
        CreateWindowW(L"BUTTON", L"Старт",
                      WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
                      20, 20, 80, 30,
                      hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_BUTTON_START)),
                      GetModuleHandle(nullptr), nullptr);

        CreateWindowW(L"BUTTON", L"Стоп",
                      WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                      130, 20, 80, 30,
                      hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_BUTTON_STOP)),
                      GetModuleHandle(nullptr), nullptr);

        EnableWindow(GetDlgItem(hwnd, ID_BUTTON_STOP), FALSE);
        break;
    }

    case WM_COMMAND:
    {
        const int id = LOWORD(wParam);
        if (id == ID_BUTTON_START)
        {
            start_work();
            EnableWindow(GetDlgItem(hwnd, ID_BUTTON_START), FALSE);
            EnableWindow(GetDlgItem(hwnd, ID_BUTTON_STOP), TRUE);
        }
        else if (id == ID_BUTTON_STOP)
        {
            stop_work();
            EnableWindow(GetDlgItem(hwnd, ID_BUTTON_START), TRUE);
            EnableWindow(GetDlgItem(hwnd, ID_BUTTON_STOP), FALSE);
        }
        break;
    }

    case WM_DESTROY:
        cleanup_thread();
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProc(hwnd, msg, wParam, lParam);
    }

    return 0;
}

int APIENTRY wWinMain(HINSTANCE hInstance, HINSTANCE, LPWSTR, int nCmdShow)
{
    const wchar_t CLASS_NAME[] = L"TurboTappinWindowClass";

    WNDCLASSEX wc{};
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hIcon = static_cast<HICON>(LoadImage(
        hInstance,
        MAKEINTRESOURCE(IDI_TURBOTAPPIN_MAIN),
        IMAGE_ICON,
        0, 0,
        LR_DEFAULTSIZE
    ));
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszClassName = CLASS_NAME;
    wc.hIconSm = wc.hIcon;

    if (!RegisterClassEx(&wc))
    {
        return 0;
    }

    HWND hwnd = CreateWindowExW(
        0,
        CLASS_NAME,
        L"TurboTappin",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT,
        260, 120,
        nullptr,
        nullptr,
        hInstance,
        nullptr
    );

    if (!hwnd)
    {
        return 0;
    }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    g_stopThread.store(false);
    g_running.store(false);
    g_worker = std::thread(worker_thread);

    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return static_cast<int>(msg.wParam);
}
