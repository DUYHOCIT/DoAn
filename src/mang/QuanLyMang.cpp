#include "QuanLyMang.h"

#include <ESPmDNS.h>
#include <WiFi.h>

#include "CauHinhPhanCung.h"

QuanLyMang::QuanLyMang()
    : dnsSanSang(false),
      daKhoiDongMdns(false),
      daInTrangThaiMang(false),
      dangChoSta(false),
      thoiDiemBatDauSta(0),
      cheDoMang("DANG_KHOI_DONG") {}

void QuanLyMang::khoiTao() {
    WiFi.persistent(false);
    WiFi.setAutoReconnect(false);
    WiFi.setSleep(false);
    WiFi.mode(WIFI_STA);

#if UU_TIEN_PHAT_WIFI_AP
    batDiemTruyCap();
#else
    WiFi.begin(TEN_WIFI_STA, MAT_KHAU_WIFI_STA);
    dangChoSta = true;
    thoiDiemBatDauSta = millis();
    cheDoMang = "STA_DANG_KET_NOI";
    Serial.printf("Wi-Fi STA: đang kết nối tới %s\n", TEN_WIFI_STA);
#endif
}

void QuanLyMang::capNhat() {
    capNhatTrangThaiWifi();
    if (dnsSanSang) {
        mayChuDns.processNextRequest();
    }
}

const String &QuanLyMang::layCheDoMang() const {
    return cheDoMang;
}

void QuanLyMang::batMdns() {
    if (daKhoiDongMdns) {
        return;
    }
    daKhoiDongMdns = MDNS.begin("robot");
    if (daKhoiDongMdns) {
        MDNS.addService("http", "tcp", 80);
    }
    if (!daInTrangThaiMang) {
        Serial.printf("mDNS: %s\n", daKhoiDongMdns ? "robot.local sẵn sàng" : "khởi tạo thất bại");
    }
}

void QuanLyMang::batDiemTruyCap() {
    WiFi.mode(WIFI_AP);
    const IPAddress diaChiIp(192, 168, 4, 1);
    const IPAddress congVao(192, 168, 4, 1);
    const IPAddress subnet(255, 255, 255, 0);
    const bool daCauHinhIp = WiFi.softAPConfig(diaChiIp, congVao, subnet);
    const bool daPhat = daCauHinhIp && WiFi.softAP(TEN_WIFI_AP, MAT_KHAU_WIFI_AP);
    dangChoSta = false;
    cheDoMang = daPhat ? "AP" : "AP_LOI";
    if (daPhat) {
        dnsSanSang = mayChuDns.start(53, "*", diaChiIp);
        batMdns();
        Serial.printf("Wi-Fi AP: %s, IP: %s, trạng thái: sẵn sàng\n",
                      TEN_WIFI_AP,
                      WiFi.softAPIP().toString().c_str());
        if (!dnsSanSang) {
            Serial.println("DNS captive portal: khởi động thất bại.");
        }
    } else {
        Serial.printf("Wi-Fi AP: %s, trạng thái: cấu hình IP hoặc khởi động thất bại\n", TEN_WIFI_AP);
    }
    daInTrangThaiMang = true;
}

void QuanLyMang::capNhatTrangThaiWifi() {
    if (!dangChoSta) {
        return;
    }
    if (WiFi.status() == WL_CONNECTED) {
        dangChoSta = false;
        cheDoMang = "STA";
        batMdns();
        Serial.printf("Wi-Fi STA: đã kết nối, IP: %s, trạng thái: sẵn sàng\n",
                      WiFi.localIP().toString().c_str());
        daInTrangThaiMang = true;
        return;
    }
    if (static_cast<uint32_t>(millis() - thoiDiemBatDauSta) >= 10000) {
        WiFi.disconnect(false, false);
        batDiemTruyCap();
    }
}
