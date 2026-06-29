#include "menu_ui.h"
#include <esp_log.h>
#include <esp_wifi.h>
#include <wifi_manager.h>
#include <esp_timer.h>

#define TAG "MenuUI"

MenuUI::MenuUI()
    : is_active_(false),
      state_(MenuState::Main),
      prev_state_(MenuState::Main),
      selected_index_(0),
      scroll_offset_(0),
      current_volume_(50),
      translation_mode_(false),
      rssi_(0),
      scan_selected_(0),
      scan_scroll_(0) {
    BuildMainMenu();
}

MenuUI::~MenuUI() {
    Stop();
}

void MenuUI::BuildMainMenu() {
    main_items_ = {
        {"Volume", "\xF0\x9F\x94\x8A", MenuState::Volume, MenuResult::None},
        {"WiFi", "\xF0\x9F\x93\xA1", MenuState::WifiScan, MenuResult::None},
        {"Network Info", "\xF0\x9F\x94\x8D", MenuState::NetworkInfo, MenuResult::None},
        {"Translation", "\xF0\x9F\x8C\x8D", MenuState::Main, MenuResult::ToggleTranslation},
        {"About", "\xF0\x9F\x94\x8D", MenuState::About, MenuResult::None},
        {"Exit", "\xE2\x9C\x96", MenuState::Main, MenuResult::Exit},
    };
}

void MenuUI::Start() {
    ESP_LOGI(TAG, "Menu started");
    is_active_ = true;
    state_ = MenuState::Main;
    selected_index_ = 0;
    scroll_offset_ = 0;
    DrawMainMenu();
}

void MenuUI::Stop() {
    if (!is_active_) return;
    is_active_ = false;
    lv_obj_t *screen = lv_scr_act();
    lv_obj_clean(screen);
    ESP_LOGI(TAG, "Menu stopped");
}

void MenuUI::HandleAction(MenuAction action) {
    if (!is_active_) return;

    switch (state_) {
        case MenuState::Main:
            HandleMainInput(action);
            break;
        case MenuState::Volume:
            HandleVolumeInput(action);
            break;
        case MenuState::NetworkInfo:
            HandleNetworkInfoInput(action);
            break;
        case MenuState::WifiScan:
            HandleWifiScanInput(action);
            break;
        case MenuState::WifiList:
            HandleWifiListInput(action);
            break;
        case MenuState::WifiPassword:
            HandleWifiPasswordInput(action);
            break;
        case MenuState::WifiConnecting:
            break;
        case MenuState::WifiResult:
            HandleWifiResultInput(action);
            break;
        case MenuState::About:
            HandleNetworkInfoInput(action);
            break;
    }
}

void MenuUI::SetNetworkInfo(const std::string &ip, const std::string &ssid, int rssi) {
    ip_address_ = ip;
    ssid_ = ssid;
    rssi_ = rssi;
}

void MenuUI::OnWifiScanResult(bool success) {
    if (!is_active_ || state_ != MenuState::WifiScan) return;
    DrawWifiList();
}

void MenuUI::OnWifiConnectResult(bool success) {
    if (!is_active_ || state_ != MenuState::WifiConnecting) return;
    state_ = MenuState::WifiResult;
    DrawWifiResult();
}

// ========== Drawing Helpers ==========

void MenuUI::DrawHeader(const char *title) {
    lv_obj_t *screen = lv_scr_act();
    lv_obj_t *label = lv_label_create(screen);
    lv_label_set_text(label, title);
    lv_obj_set_style_text_color(label, lv_color_hex(0x00FFFF), 0);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_20, 0);
    lv_obj_align(label, LV_ALIGN_TOP_MID, 0, 5);
}

void MenuUI::DrawFooter(const char *hint) {
    lv_obj_t *screen = lv_scr_act();
    lv_obj_t *label = lv_label_create(screen);
    lv_label_set_text(label, hint);
    lv_obj_set_style_text_color(label, lv_color_hex(0x888888), 0);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_12, 0);
    lv_obj_align(label, LV_ALIGN_BOTTOM_MID, 0, -5);
}

void MenuUI::DrawTextLine(int y, const char *text, bool selected) {
    lv_obj_t *screen = lv_scr_act();
    lv_obj_t *label = lv_label_create(screen);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_color(label, selected ? lv_color_hex(0x00FF00) : lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_16, 0);
    lv_obj_align(label, LV_ALIGN_TOP_LEFT, 10, y);
}

// ========== Main Menu ==========

void MenuUI::DrawMainMenu() {
    lv_obj_t *screen = lv_scr_act();
    lv_obj_clean(screen);

    DrawHeader("Menu");

    int y = 30;
    for (size_t i = 0; i < main_items_.size(); i++) {
        const char *toggle = "";
        if (main_items_[i].action == MenuResult::ToggleTranslation) {
            toggle = translation_mode_ ? " [ON]" : " [OFF]";
        }
        char text[48];
        snprintf(text, sizeof(text), "%s %s%s",
                 selected_index_ == (int)i ? ">" : " ",
                 main_items_[i].name,
                 toggle);
        DrawTextLine(y, text, selected_index_ == (int)i);
        y += 22;
    }

    DrawFooter("Select: short press  Back: long press");
}

void MenuUI::HandleMainInput(MenuAction action) {
    switch (action) {
        case MenuAction::Up:
            if (selected_index_ > 0) selected_index_--;
            DrawMainMenu();
            break;
        case MenuAction::Down:
            if (selected_index_ < (int)main_items_.size() - 1) selected_index_++;
            DrawMainMenu();
            break;
        case MenuAction::Select: {
            auto &item = main_items_[selected_index_];
            if (item.action == MenuResult::Exit) {
                if (callback_) callback_(MenuResult::Exit);
                Stop();
            } else if (item.action == MenuResult::ToggleTranslation) {
                translation_mode_ = !translation_mode_;
                if (callback_) callback_(MenuResult::ToggleTranslation);
                DrawMainMenu();
            } else if (item.target_state != MenuState::Main) {
                prev_state_ = MenuState::Main;
                state_ = item.target_state;
                selected_index_ = 0;
                switch (state_) {
                    case MenuState::Volume:
                        DrawVolume();
                        break;
                    case MenuState::NetworkInfo:
                        DrawNetworkInfo();
                        break;
                    case MenuState::WifiScan:
                        TriggerWifiScan();
                        break;
                    case MenuState::About:
                        DrawAbout();
                        break;
                    default:
                        break;
                }
            }
            break;
        }
        case MenuAction::Back:
        case MenuAction::Exit:
            if (callback_) callback_(MenuResult::Exit);
            Stop();
            break;
        default:
            break;
    }
}

// ========== Volume ==========

void MenuUI::DrawVolume() {
    lv_obj_t *screen = lv_scr_act();
    lv_obj_clean(screen);

    DrawHeader("Volume");

    char text[32];
    snprintf(text, sizeof(text), "Volume: %d%%", current_volume_);
    DrawTextLine(30, text, true);

    int bar_y = 60;
    int bar_width = 300;
    int bar_height = 24;
    int filled_width = (current_volume_ * bar_width) / 100;

    lv_obj_t *bar_bg = lv_obj_create(screen);
    lv_obj_set_size(bar_bg, bar_width, bar_height);
    lv_obj_set_style_radius(bar_bg, 4, 0);
    lv_obj_set_style_bg_color(bar_bg, lv_color_hex(0x333333), 0);
    lv_obj_set_style_border_width(bar_bg, 0, 0);
    lv_obj_align(bar_bg, LV_ALIGN_TOP_LEFT, 10, bar_y);

    lv_obj_t *bar_fill = lv_obj_create(bar_bg);
    lv_obj_set_style_radius(bar_fill, 4, 0);
    if (filled_width > 0) {
        lv_obj_set_size(bar_fill, filled_width, bar_height);
    } else {
        lv_obj_set_size(bar_fill, 1, bar_height);
    }
    lv_obj_set_style_bg_color(bar_fill, lv_color_hex(0x00FF00), 0);
    lv_obj_set_style_border_width(bar_fill, 0, 0);
    lv_obj_align(bar_fill, LV_ALIGN_LEFT_MID, 0, 0);

    DrawFooter("L/R: adjust  Back: long press");
}

void MenuUI::HandleVolumeInput(MenuAction action) {
    switch (action) {
        case MenuAction::Left:
            if (current_volume_ > 0) {
                current_volume_ = (current_volume_ < 10) ? 0 : current_volume_ - 10;
                if (callback_) callback_(MenuResult::VolumeDown);
                DrawVolume();
            }
            break;
        case MenuAction::Right:
            if (current_volume_ < 100) {
                current_volume_ = (current_volume_ > 90) ? 100 : current_volume_ + 10;
                if (callback_) callback_(MenuResult::VolumeUp);
                DrawVolume();
            }
            break;
        case MenuAction::Back:
        case MenuAction::Exit:
        case MenuAction::Select:
            state_ = prev_state_;
            DrawMainMenu();
            break;
        default:
            break;
    }
}

// ========== Network Info ==========

void MenuUI::DrawNetworkInfo() {
    lv_obj_t *screen = lv_scr_act();
    lv_obj_clean(screen);

    DrawHeader("Network Info");

    char text[64];
    int y = 30;

    if (ssid_.empty()) {
        snprintf(text, sizeof(text), "SSID: (not connected)");
    } else {
        snprintf(text, sizeof(text), "SSID: %s", ssid_.c_str());
    }
    DrawTextLine(y, text, false);
    y += 22;

    snprintf(text, sizeof(text), "IP: %s", ip_address_.empty() ? "0.0.0.0" : ip_address_.c_str());
    DrawTextLine(y, text, false);
    y += 22;

    snprintf(text, sizeof(text), "Signal: %d dBm", rssi_);
    DrawTextLine(y, text, false);
    y += 22;

    DrawFooter("Press to go back");
}

void MenuUI::HandleNetworkInfoInput(MenuAction action) {
    if (action == MenuAction::Select || action == MenuAction::Back || action == MenuAction::Exit) {
        state_ = prev_state_;
        DrawMainMenu();
    }
}

// ========== WiFi ==========

void MenuUI::TriggerWifiScan() {
    state_ = MenuState::WifiScan;

    lv_obj_t *screen = lv_scr_act();
    lv_obj_clean(screen);
    DrawHeader("Scanning WiFi...");
    DrawTextLine(30, "Please wait...", false);

    scan_results_.clear();
    scan_selected_ = 0;
    scan_scroll_ = 0;

    wifi_scan_config_t scan_config = {};
    scan_config.show_hidden = false;
    scan_config.scan_type = WIFI_SCAN_TYPE_ACTIVE;
    scan_config.scan_time.active.min = 100;
    scan_config.scan_time.active.max = 300;

    esp_err_t err = esp_wifi_scan_start(&scan_config, true);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "WiFi scan failed: %s", esp_err_to_name(err));
        DrawWifiList();
        return;
    }

    uint16_t ap_count = 0;
    esp_wifi_scan_get_ap_num(&ap_count);

    if (ap_count > 0) {
        wifi_ap_record_t *ap_records = new wifi_ap_record_t[ap_count];
        esp_wifi_scan_get_ap_records(&ap_count, ap_records);

        for (int i = 0; i < ap_count && i < 20; i++) {
            std::string ssid = std::string(reinterpret_cast<char*>(ap_records[i].ssid));
            if (!ssid.empty()) {
                scan_results_.push_back({ssid, ap_records[i].authmode != WIFI_AUTH_OPEN});
            }
        }
        delete[] ap_records;
    }

    ESP_LOGI(TAG, "Found %d networks", (int)scan_results_.size());
    DrawWifiList();
}

void MenuUI::DrawWifiList() {
    lv_obj_t *screen = lv_scr_act();
    lv_obj_clean(screen);

    if (scan_results_.empty()) {
        DrawHeader("No Networks Found");
        DrawTextLine(30, "No WiFi networks found", false);
        DrawTextLine(50, "Press to go back", false);
        DrawFooter("Short press: back");
        return;
    }

    char title[32];
    snprintf(title, sizeof(title), "WiFi (%d)", (int)scan_results_.size());
    DrawHeader(title);

    int y = 30;
    int visible = std::min((int)scan_results_.size() - scan_scroll_, MAX_VISIBLE_ITEMS);

    for (int i = 0; i < visible; i++) {
        int idx = scan_scroll_ + i;
        bool sel = (idx == scan_selected_);
        const auto &r = scan_results_[idx];

        char text[48];
        snprintf(text, sizeof(text), "%s %s%s",
                 sel ? ">" : " ",
                 r.first.substr(0, 16).c_str(),
                 r.second ? " *" : " ");
        DrawTextLine(y, text, sel);
        y += 22;
    }

    DrawFooter("U/D: select  Press: connect  Long: back");
}

void MenuUI::DrawWifiPassword() {
    lv_obj_t *screen = lv_scr_act();
    lv_obj_clean(screen);

    DrawHeader("WiFi Password");

    char text[48];
    snprintf(text, sizeof(text), "Network: %s", selected_ssid_.c_str());
    DrawTextLine(25, text, false);

    std::string display_pwd(password_input_.length(), '*');
    snprintf(text, sizeof(text), "Password: %s", display_pwd.c_str());
    DrawTextLine(50, text, true);

    DrawFooter("Hold to connect  Long: cancel");
}

void MenuUI::DrawWifiConnecting() {
    lv_obj_t *screen = lv_scr_act();
    lv_obj_clean(screen);

    DrawHeader("Connecting...");

    char text[48];
    snprintf(text, sizeof(text), "Connecting to: %s", selected_ssid_.c_str());
    DrawTextLine(30, text, false);
    DrawTextLine(50, "Please wait...", false);
}

void MenuUI::DrawWifiResult() {
    lv_obj_t *screen = lv_scr_act();
    lv_obj_clean(screen);

    DrawHeader("Connection Result");
    DrawTextLine(30, "WiFi credentials saved!", false);
    DrawTextLine(50, "Press to continue", false);

    DrawFooter("Press: back to menu");
}

void MenuUI::HandleWifiScanInput(MenuAction action) {
    if (action == MenuAction::Select || action == MenuAction::Back || action == MenuAction::Exit) {
        state_ = prev_state_;
        DrawMainMenu();
    }
}

void MenuUI::HandleWifiListInput(MenuAction action) {
    switch (action) {
        case MenuAction::Up:
            if (scan_selected_ > 0) {
                scan_selected_--;
                if (scan_selected_ < scan_scroll_) {
                    scan_scroll_ = scan_selected_;
                }
                DrawWifiList();
            }
            break;
        case MenuAction::Down:
            if (scan_selected_ < (int)scan_results_.size() - 1) {
                scan_selected_++;
                if (scan_selected_ >= scan_scroll_ + MAX_VISIBLE_ITEMS) {
                    scan_scroll_ = scan_selected_ - MAX_VISIBLE_ITEMS + 1;
                }
                DrawWifiList();
            }
            break;
        case MenuAction::Select:
            if (!scan_results_.empty()) {
                selected_ssid_ = scan_results_[scan_selected_].first;
                if (scan_results_[scan_selected_].second) {
                    password_input_.clear();
                    state_ = MenuState::WifiPassword;
                    DrawWifiPassword();
                } else {
                    password_input_.clear();
                    state_ = MenuState::WifiConnecting;
                    DrawWifiConnecting();
                    TriggerWifiConnect();
                }
            }
            break;
        case MenuAction::Back:
        case MenuAction::Exit:
            state_ = prev_state_;
            DrawMainMenu();
            break;
        default:
            break;
    }
}

void MenuUI::HandleWifiPasswordInput(MenuAction action) {
    switch (action) {
        case MenuAction::Select:
            if (!password_input_.empty()) {
                state_ = MenuState::WifiConnecting;
                DrawWifiConnecting();
                TriggerWifiConnect();
            }
            break;
        case MenuAction::Back:
        case MenuAction::Exit:
            password_input_.clear();
            state_ = MenuState::WifiList;
            DrawWifiList();
            break;
        default:
            break;
    }
}

void MenuUI::HandleWifiResultInput(MenuAction action) {
    if (action == MenuAction::Select || action == MenuAction::Back || action == MenuAction::Exit) {
        state_ = MenuState::Main;
        DrawMainMenu();
    }
}

void MenuUI::TriggerWifiConnect() {
    auto &ssid_manager = SsidManager::GetInstance();
    ssid_manager.AddSsid(selected_ssid_, password_input_);

    auto &wifi_manager = WifiManager::GetInstance();
    wifi_manager.StartConnect(selected_ssid_, password_input_);

    if (callback_) callback_(MenuResult::None);
}

// ========== About ==========

void MenuUI::DrawAbout() {
    lv_obj_t *screen = lv_scr_act();
    lv_obj_clean(screen);

    DrawHeader("About");
    DrawTextLine(30, "Xiaozhi ESP32", false);
    DrawTextLine(50, "Freenove Media Kit", false);
    DrawTextLine(70, "ST7796 480x320", false);
    DrawTextLine(90, "ESP32-S3 8MB PSRAM", false);
    DrawFooter("Press to go back");
}
