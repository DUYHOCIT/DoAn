#ifndef CAU_HINH_PHAN_CUNG_H
#define CAU_HINH_PHAN_CUNG_H

#include <Arduino.h>

#define UU_TIEN_PHAT_WIFI_AP true

constexpr uint8_t CHAN_AIN1 = 26;
constexpr uint8_t CHAN_AIN2 = 27;
constexpr uint8_t CHAN_PWMA = 25;
constexpr uint8_t CHAN_BIN1 = 33;
constexpr uint8_t CHAN_BIN2 = 14;
constexpr uint8_t CHAN_PWMB = 32;
constexpr uint8_t CHAN_SERVO = 18;

constexpr uint8_t KENH_PWM_TRAI = 2;
constexpr uint8_t KENH_PWM_PHAI = 3;
constexpr uint8_t TIMER_PWM_DONG_CO = 1;
constexpr uint8_t TIMER_PWM_SERVO = 0;
constexpr uint32_t TAN_SO_PWM_DONG_CO = 20000;
constexpr uint8_t DO_PHAN_GIAI_PWM = 8;
constexpr uint8_t PWM_TOI_THIEU = 75;
constexpr uint8_t PWM_TOI_DA = 255;
constexpr uint8_t BUOC_TOC_DO_RAMP_MOI_CHU_KY = 12;

constexpr int16_t VUNG_CHET = 10;
constexpr int16_t VUNG_CHET_TAY_GAP = 8;
constexpr float HE_SO_XOAY_TAI_CHO = 0.85f;
constexpr uint8_t SO_1_CHAM = 45;
constexpr uint8_t SO_2_CHUAN = 75;
constexpr uint8_t SO_3_NHANH = 100;
constexpr float HE_SO_CAN_BANG_TOI_THIEU = 0.5f;
constexpr float HE_SO_CAN_BANG_TOI_DA = 1.5f;

constexpr float TOC_DO_GAP_TOI_DA = 110.0f;
constexpr float TOC_DO_GAP_TOI_THIEU = 12.0f;
constexpr bool DAO_CHIEU_TAY_GAP = false;
constexpr float GOC_KEP_AN_TOAN = 0.0f;
constexpr float GOC_MO_AN_TOAN = 90.0f;
constexpr float GOC_KHOI_DONG_TAY_GAP = 45.0f;
constexpr uint16_t XUNG_SERVO_TOI_THIEU_US = 500;
constexpr uint16_t XUNG_SERVO_TOI_DA_US = 2400;
constexpr uint16_t TAN_SO_SERVO_HZ = 50;

constexpr uint32_t CHU_KY_DIEU_KHIEN_MS = 20;
constexpr uint32_t CHU_KY_TRANG_THAI_MS = 200;
constexpr uint32_t CHU_KY_NHIP_TIM_MS = 300;
constexpr uint32_t THOI_GIAN_WATCHDOG_MS = 1500;
constexpr uint32_t THOI_GIAN_GIAI_PHONG_PHIEN_MS = 1500;
constexpr uint8_t TOI_DA_CLIENT_WEBSOCKET = 4;
constexpr size_t DO_DAI_JSON_TOI_DA = 384;
constexpr uint8_t SO_SU_KIEN_CHO_XU_LY = 12;

static_assert(((KENH_PWM_TRAI / 2) % 4) == TIMER_PWM_DONG_CO, "Kenh PWM trai phai nam tren Timer 1.");
static_assert(((KENH_PWM_PHAI / 2) % 4) == TIMER_PWM_DONG_CO, "Kenh PWM phai phai nam tren Timer 1.");

constexpr char TEN_WIFI_STA[] = "";
constexpr char MAT_KHAU_WIFI_STA[] = "";
constexpr char TEN_WIFI_AP[] = "RobotMini_ESP32";
constexpr char MAT_KHAU_WIFI_AP[] = "12345678";
constexpr char MA_PIN_QUAN_TRI[] = "5678";
constexpr char MA_PIN_DIEU_KHIEN[] = "1234";

#endif
