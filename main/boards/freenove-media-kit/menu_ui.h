#ifndef MENU_UI_H
#define MENU_UI_H

#include <string>
#include <vector>
#include <functional>
#include <driver/gpio.h>

enum class MenuAction {
    None,
    Up,
    Down,
    Left,
    Right,
    Select,
    Back,
    Exit,
};

enum class MenuResult {
    None,
    Exit,
    VolumeUp,
    VolumeDown,
    ToggleTranslation,
    WifiScan,
    ShowNetworkInfo,
    Reboot,
    About,
};

class MenuUI {
public:
    using ActionCallback = std::function<void(MenuResult)>;

    MenuUI();
    ~MenuUI();

    void Start();
    void Stop();
    bool IsActive() const { return is_active_; }

    void HandleAction(MenuAction action);

    void SetCallback(ActionCallback cb) { callback_ = cb; }

    void SetVolume(int volume) { current_volume_ = volume; }
    void SetTranslationMode(bool enabled) { translation_mode_ = enabled; }
    void SetNetworkInfo(const std::string &ip, const std::string &ssid, int rssi);

    void OnWifiScanResult(bool success);
    void OnWifiConnectResult(bool success);

private:
    enum class MenuState {
        Main,
        Volume,
        NetworkInfo,
        WifiScan,
        WifiList,
        WifiPassword,
        WifiConnecting,
        WifiResult,
        About,
    };

    struct MenuItem {
        const char *name;
        const char *icon;
        MenuState target_state;
        MenuResult action;
    };

    bool is_active_;
    MenuState state_;
    MenuState prev_state_;
    int selected_index_;
    int scroll_offset_;
    ActionCallback callback_;

    int current_volume_;
    bool translation_mode_;
    std::string ip_address_;
    std::string ssid_;
    int rssi_;

    std::vector<std::pair<std::string, bool>> scan_results_;
    int scan_selected_;
    int scan_scroll_;
    std::string selected_ssid_;
    std::string password_input_;

    static constexpr int MAX_VISIBLE_ITEMS = 5;
    static constexpr int MAX_INPUT_LENGTH = 64;

    std::vector<MenuItem> main_items_;

    void BuildMainMenu();
    void DrawMainMenu();
    void DrawVolume();
    void DrawNetworkInfo();
    void DrawWifiScan();
    void DrawWifiList();
    void DrawWifiPassword();
    void DrawWifiConnecting();
    void DrawWifiResult();
    void DrawAbout();

    void DrawHeader(const char *title);
    void DrawFooter(const char *hint);
    void DrawTextLine(int y, const char *text, bool selected);

    void HandleMainInput(MenuAction action);
    void HandleVolumeInput(MenuAction action);
    void HandleNetworkInfoInput(MenuAction action);
    void HandleWifiScanInput(MenuAction action);
    void HandleWifiListInput(MenuAction action);
    void HandleWifiPasswordInput(MenuAction action);
    void HandleWifiResultInput(MenuAction action);

    void TriggerWifiScan();
    void TriggerWifiConnect();
    void ExitMenu();
};

#endif
