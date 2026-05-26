#include <windows.h>
#include <string>

HWND hLabel; // Biến lưu trữ dòng chữ (số) trên màn hình
int counter = 99; // Bắt đầu đếm ngược từ 10

// Đây là "trái tim" của giao diện, nơi xử lý các sự kiện thay đổi trên cửa sổ
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch(msg) {
        case WM_CREATE: {
            // Tạo một cái nhãn (Label) để hiển thị số ở giữa cửa sổ
            hLabel = CreateWindowA("STATIC", "10",
                                  WS_CHILD | WS_VISIBLE | SS_CENTER,
                                  10, 25, 180, 50, hwnd, NULL, NULL, NULL);

            // Chỉnh font chữ cho to đùng (Size 48) và in đậm
            HFONT hFont = CreateFontA(48, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                      DEFAULT_CHARSET, OUT_OUTLINE_PRECIS,
                                      CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                      VARIABLE_PITCH, "Arial");
            SendMessage(hLabel, WM_SETFONT, (WPARAM)hFont, TRUE);

            // Cài đặt đồng hồ: Cứ đúng 1000ms (1 giây) thì gọi sự kiện WM_TIMER 1 lần
            SetTimer(hwnd, 1, 1000, NULL);
            break;
        }
        case WM_TIMER: {
            counter--; // Giảm đi 1 giây
            if (counter > 0) {
                // Cập nhật lại con số mới lên giao diện
                SetWindowTextA(hLabel, std::to_string(counter).c_str());
            } else {
                // Khi về 0: Dừng đồng hồ, báo xong và đóng app
                KillTimer(hwnd, 1);
                SetWindowTextA(hLabel, "XONG!");
                MessageBoxA(hwnd, "Đã đếm xong 10 giây!", "Hoàn thành", MB_OK | MB_ICONINFORMATION);
                DestroyWindow(hwnd); // Đóng giao diện UI
            }
            break;
        }
        case WM_DESTROY:
            PostQuitMessage(0); // Thoát ứng dụng hoàn toàn
            break;
        default:
            return DefWindowProcA(hwnd, msg, wParam, lParam);
    }
    return 0;
}

int main() {
    // Giấu cái màn hình Console đen đi, chỉ để lại cửa sổ UI trắng trẻo thôi
    FreeConsole();

    // Các thủ tục đăng ký bản vẽ cửa sổ với Windows
    HINSTANCE hInstance = GetModuleHandle(NULL);
    WNDCLASSA wc = {0};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW+1); // Set nền màu trắng
    wc.lpszClassName = "CountdownUI";

    RegisterClassA(&wc);

    // Bắt đầu tạo và bật cửa sổ lên giữa màn hình
    HWND hwnd = CreateWindowA("CountdownUI", "Đếm ngược",
                             WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                             CW_USEDEFAULT, CW_USEDEFAULT, 220, 150, // Kích thước cửa sổ: Rộng 220, Cao 150
                             NULL, NULL, hInstance, NULL);

    // Vòng lặp duy trì sự sống cho cửa sổ (để nó không tắt ngay lập tức khi vừa mở lên)
    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}